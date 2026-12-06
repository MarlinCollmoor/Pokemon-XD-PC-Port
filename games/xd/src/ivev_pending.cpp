// IVs and EVs changed on the summary's IV/EV page count from the next level-up on (games/xd/src/ivev_page.cpp draws the page).
//
// The page writes the new values into the Pokemon at once, so everything that reads them sees them. What it keeps here is only
// the difference it made in each stat and the level the Pokemon had then (found again by its personality value and trainer).
// Whenever the game works its stats out (decomp pokemon.cpp, _pokemonGetLevelOneStatus: PortXD_IvEvStatValues) and the level
// its experience makes is not above that level, the stats are worked out with that difference taken off again. So vitamins,
// EVs from battles, the Harder base stats, a Fire Stone or a rules battle work out the stats exactly as before, and only the
// page's change waits. A level-up (battle, Rare Candy, Day Care, purification) raises the level past it: from then on the
// stats use the values as they are, and the record is dropped at the next save. Hidden Power follows the same rule.
// The records are kept in the save extension ("ivev", optional) and in save states.

#include "xd_ivev.h"

#include "savestate_features.h"
#include "xd_pc_boxes.h"
#include "xd_save_ext.h"

#include <settings.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

extern "C" {
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
void pokemonSetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index, uint32_t value);
uint32_t pokemonBiosGetRnd(void* pokemon);
uint32_t pokemonBiosGetCatchTrainerRnd(void* pokemon);
uint32_t pokemonBiosGetPokemonDataId(void* pokemon);
uint32_t pokemonBiosGetExp(void* pokemon);
uint32_t pokemonDB_GetGrowDataId(uint16_t species);
uint8_t pokemonGetExpToLevel(uint8_t growDataId, uint32_t exp);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
void* pcboxGetPokemonBoxName(void* pcbox, int8_t box);
void PortXD_PokemonSetLevelStats(void* poke, uint8_t level);
void pokemonGetEffortFromPokemon(void* pokemon, uint16_t item, uint8_t machoBrace, uint16_t enemyDataId);
int PortXD_CheatIvEvEditorOn(void);
}

namespace xd::ivev {
namespace {

namespace es = engine::settings;

constexpr uint16_t kIvKind = 0x93;    // the game's status kinds: IVs 0x93..0x98, EVs 0x8D..0x92, stats 0x87..0x8C,
constexpr uint16_t kEvKind = 0x8D;    // base stats 3..8, each in the order HP, Attack, Defense, Sp. Atk, Sp. Def, Speed
constexpr uint16_t kStatKind = 0x87;
constexpr uint16_t kBaseKind = 3;
constexpr size_t kPokemonBytes = 0xC4;
constexpr size_t kMaxRecords = 4096;

struct Record {
  uint32_t pid = 0, ot = 0;
  uint8_t level = 0;            // the level its experience made when the page first changed it
  int8_t iv[kStats] = {};       // what the page changed (new minus the value the stats are built on)
  int16_t ev[kStats] = {};
  uint8_t ivBefore[kStats] = {};   // the values before the page's first change
  uint16_t evBefore[kStats] = {};
};

std::mutex sLock;
std::vector<Record> sRecords;
std::atomic<bool> sAny{false};
bool sNewValues = false;  // StatsWithNewValues: the hook stays out

bool Valid(void* p) { return p != nullptr && (pokemonBiosGetPokemonDataId(p) & 0xFFFF) != 0; }

Record* FindLocked(uint32_t pid, uint32_t ot) {
  for (Record& r : sRecords) {
    if (r.pid == pid && r.ot == ot) return &r;
  }
  return nullptr;
}

bool AllZero(const Record& r) {
  for (int i = 0; i < kStats; i++) {
    if (r.iv[i] != 0 || r.ev[i] != 0) return false;
  }
  return true;
}

void Changed() { sAny.store(!sRecords.empty(), std::memory_order_relaxed); }

// The difference the stats must not see yet, when the Pokemon has not grown past the level of the change.
// A copy made before the change (the game's save work, an old record) still has every changed value as it was: its values are
// already the ones its stats are built on, so nothing is taken off.
bool CopyFromBefore(void* p, const Record& r) {
  bool any = false;
  for (int i = 0; i < kStats; i++) {
    if (r.iv[i] != 0) {
      any = true;
      if (static_cast<uint8_t>(pokemonGetStatus(p, 0, static_cast<uint16_t>(kIvKind + i), 0)) != r.ivBefore[i]) return false;
    }
    if (r.ev[i] != 0) {
      any = true;
      if (static_cast<uint16_t>(pokemonGetStatus(p, 0, static_cast<uint16_t>(kEvKind + i), 0)) != r.evBefore[i]) return false;
    }
  }
  return any;
}

bool HeldBack(void* p, Record& out) {
  if (!sAny.load(std::memory_order_relaxed) || sNewValues || !Valid(p)) return false;
  const uint32_t pid = pokemonBiosGetRnd(p), ot = pokemonBiosGetCatchTrainerRnd(p);
  const int level = ExpLevel(p);
  {
    std::lock_guard<std::mutex> l(sLock);
    const Record* r = FindLocked(pid, ot);
    if (r == nullptr || level > r->level) return false;
    out = *r;
  }
  if (CopyFromBefore(p, out)) {
    static int told = 0;
    if (told++ < 8) {
      std::fprintf(stderr, "[ivev] species %u at %p still has its values from before the change: nothing held back\n",
                   pokemonBiosGetPokemonDataId(p) & 0xFFFF, p);
    }
    return false;
  }
  return true;
}

int Clamp(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

// Every Pokemon of the party and the PC boxes, for the clean-up at a save.
template <class F> void ForEachKept(F f) {
  for (uint16_t slot = 0; slot < 6; slot++) {
    void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, slot));
    if (Valid(p)) f(p);
  }
  for (int b = 0; b < xd::pcboxes::Count(); b++) {
    uint8_t* box = static_cast<uint8_t*>(pcboxGetPokemonBoxName(nullptr, static_cast<int8_t>(b)));
    if (box == nullptr) continue;
    for (int i = 0; i < xd::pcboxes::kSlots; i++) {
      void* p = box + xd::pcboxes::kNameChars * 2 + static_cast<size_t>(i) * kPokemonBytes;
      if (Valid(p)) f(p);
    }
  }
}

// At a save: records whose Pokemon has grown a level since are done. Records of Pokemon not found (in the Day Care, traded
// away, released) stay: they cost nothing, and one in the Day Care still needs its record.
void Prune() {
  if (!sAny.load()) return;
  struct Seen { uint32_t pid, ot; int level; };
  std::vector<Seen> seen;
  ForEachKept([&](void* p) { seen.push_back({pokemonBiosGetRnd(p), pokemonBiosGetCatchTrainerRnd(p), ExpLevel(p)}); });
  std::lock_guard<std::mutex> l(sLock);
  const size_t before = sRecords.size();
  sRecords.erase(std::remove_if(sRecords.begin(), sRecords.end(),
                                [&](const Record& r) {
                                  for (const Seen& s : seen) {
                                    if (s.pid == r.pid && s.ot == r.ot) return s.level > r.level;
                                  }
                                  return false;
                                }),
                 sRecords.end());
  if (sRecords.size() > kMaxRecords) sRecords.erase(sRecords.begin(), sRecords.end() - kMaxRecords);
  if (sRecords.size() != before) {
    std::fprintf(stderr, "[ivev] save: %zu change(s) counted by a level-up since, %zu still wait for one\n", before - sRecords.size(),
                 sRecords.size());
  }
  Changed();
}

void PutU32(std::vector<uint8_t>& o, uint32_t v) {
  for (int i = 0; i < 4; i++) o.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
uint32_t GetU32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

constexpr size_t kRecordBytes = 4 + 4 + 1 + kStats + kStats * 2 + kStats + kStats * 2;

std::vector<uint8_t> Encode(const std::vector<Record>& records) {
  std::vector<uint8_t> o;
  if (records.empty()) return o;
  PutU32(o, static_cast<uint32_t>(records.size()));
  for (const Record& r : records) {
    PutU32(o, r.pid);
    PutU32(o, r.ot);
    o.push_back(r.level);
    for (int i = 0; i < kStats; i++) o.push_back(static_cast<uint8_t>(r.iv[i]));
    for (int i = 0; i < kStats; i++) {
      o.push_back(static_cast<uint8_t>(static_cast<uint16_t>(r.ev[i]) & 0xFF));
      o.push_back(static_cast<uint8_t>(static_cast<uint16_t>(r.ev[i]) >> 8));
    }
    for (int i = 0; i < kStats; i++) o.push_back(r.ivBefore[i]);
    for (int i = 0; i < kStats; i++) {
      o.push_back(static_cast<uint8_t>(r.evBefore[i] & 0xFF));
      o.push_back(static_cast<uint8_t>(r.evBefore[i] >> 8));
    }
  }
  return o;
}

bool Decode(const uint8_t* data, size_t size, std::vector<Record>& out) {
  out.clear();
  if (size == 0) return true;
  if (data == nullptr || size < 4) return false;
  const uint32_t n = GetU32(data);
  if (n > kMaxRecords || size != 4 + static_cast<size_t>(n) * kRecordBytes) return false;
  const uint8_t* p = data + 4;
  for (uint32_t k = 0; k < n; k++, p += kRecordBytes) {
    Record r;
    r.pid = GetU32(p);
    r.ot = GetU32(p + 4);
    r.level = p[8];
    for (int i = 0; i < kStats; i++) r.iv[i] = static_cast<int8_t>(p[9 + i]);
    for (int i = 0; i < kStats; i++) r.ev[i] = static_cast<int16_t>(p[15 + 2 * i] | p[16 + 2 * i] << 8);
    for (int i = 0; i < kStats; i++) r.ivBefore[i] = p[27 + i];
    for (int i = 0; i < kStats; i++) r.evBefore[i] = static_cast<uint16_t>(p[33 + 2 * i] | p[34 + 2 * i] << 8);
    out.push_back(r);
  }
  return true;
}

std::vector<uint8_t> SaveSection() {
  Prune();
  std::lock_guard<std::mutex> l(sLock);
  return Encode(sRecords);
}

bool LoadSection(const uint8_t* data, size_t size, uint16_t version) {
  if (version != 1) return false;
  std::vector<Record> records;
  if (!Decode(data, size, records)) return false;
  std::lock_guard<std::mutex> l(sLock);
  sRecords = std::move(records);
  Changed();
  std::fprintf(stderr, "[ivev] save read: %zu Pokemon with IV/EV changes that wait for their next level-up\n", sRecords.size());
  return true;
}

void Reset() {
  std::lock_guard<std::mutex> l(sLock);
  sRecords.clear();
  Changed();
}

const xd::savestate::BytesFeature sStateFeature(
    "ivev",
    [](portstate::Out& o) {
      std::lock_guard<std::mutex> l(sLock);
      o.vec(Encode(sRecords));
    },
    [](portstate::In& in) {
      const std::vector<uint8_t> b = in.vec<uint8_t>();
      if (!in.ok()) return false;
      std::vector<Record> records;
      if (!Decode(b.data(), b.size(), records)) return false;
      std::lock_guard<std::mutex> l(sLock);
      sRecords = std::move(records);
      Changed();
      return true;
    });

bool SettingOn(const char* id) {
  const es::BoolSetting s = es::Global().Bool(id);
  return s.Valid() && s.Get();
}

bool OriginalRun() {
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return true;
  return es::Global().IsOriginal();
}

}

int ExpLevel(void* p) {
  if (!Valid(p)) return 0;
  const uint16_t species = static_cast<uint16_t>(pokemonBiosGetPokemonDataId(p));
  return pokemonGetExpToLevel(static_cast<uint8_t>(pokemonDB_GetGrowDataId(species)), pokemonBiosGetExp(p));
}

Values Read(void* p) {
  Values v;
  if (!Valid(p)) return v;
  for (int i = 0; i < kStats; i++) {
    v.iv[i] = static_cast<uint8_t>(pokemonGetStatus(p, 0, static_cast<uint16_t>(kIvKind + i), 0));
    v.ev[i] = static_cast<uint16_t>(pokemonGetStatus(p, 0, static_cast<uint16_t>(kEvKind + i), 0));
  }
  return v;
}

Values Applied(void* p) {
  Values v = Read(p);
  Record r;
  if (!HeldBack(p, r)) return v;
  for (int i = 0; i < kStats; i++) {
    v.iv[i] = static_cast<uint8_t>(Clamp(v.iv[i] - r.iv[i], 0, kMaxIv));
    v.ev[i] = static_cast<uint16_t>(Clamp(v.ev[i] - r.ev[i], 0, 255));
  }
  return v;
}

bool Pending(void* p) {
  Record r;
  return HeldBack(p, r) && !AllZero(r);
}

void Set(void* p, int stat, bool ev, int value) {
  if (!Valid(p) || stat < 0 || stat >= kStats) return;
  const uint16_t kind = static_cast<uint16_t>((ev ? kEvKind : kIvKind) + stat);
  const int old = static_cast<int>(pokemonGetStatus(p, 0, kind, 0));
  value = ev ? Clamp(value, 0, 255) : Clamp(value, 0, kMaxIv);
  if (value == old) return;
  pokemonSetStatus(p, 0, kind, 0, static_cast<uint32_t>(value));
  const uint32_t pid = pokemonBiosGetRnd(p), ot = pokemonBiosGetCatchTrainerRnd(p);
  const int level = ExpLevel(p);
  std::lock_guard<std::mutex> l(sLock);
  Record* r = FindLocked(pid, ot);
  if (r != nullptr && level > r->level) {
    *r = Record();  // grown since: what it held back counts already
    r->pid = pid;
    r->ot = ot;
    r->level = static_cast<uint8_t>(level);
  }
  if (r == nullptr) {
    Record n;
    n.pid = pid;
    n.ot = ot;
    n.level = static_cast<uint8_t>(level);
    sRecords.push_back(n);
    r = &sRecords.back();
  }
  if (ev) {
    if (r->ev[stat] == 0) r->evBefore[stat] = static_cast<uint16_t>(old);  // the first change of this value
    r->ev[stat] = static_cast<int16_t>(r->ev[stat] + (value - old));
  } else {
    if (r->iv[stat] == 0) r->ivBefore[stat] = static_cast<uint8_t>(old);
    r->iv[stat] = static_cast<int8_t>(r->iv[stat] + (value - old));
  }
  std::fprintf(stderr, "[ivev] species %u: %s %d %d -> %d (waits for level %d; %+d held back)\n", pokemonBiosGetPokemonDataId(p) & 0xFFFF,
               ev ? "EV" : "IV", stat, old, value, level + 1, ev ? r->ev[stat] : r->iv[stat]);
  if (AllZero(*r)) sRecords.erase(sRecords.begin() + (r - sRecords.data()));
  Changed();
}

void Revert(void* p) {
  Record r;
  if (!HeldBack(p, r)) return;
  const Values now = Applied(p);
  for (int i = 0; i < kStats; i++) {
    pokemonSetStatus(p, 0, static_cast<uint16_t>(kIvKind + i), 0, now.iv[i]);
    pokemonSetStatus(p, 0, static_cast<uint16_t>(kEvKind + i), 0, now.ev[i]);
  }
  std::lock_guard<std::mutex> l(sLock);
  sRecords.erase(std::remove_if(sRecords.begin(), sRecords.end(), [&](const Record& x) { return x.pid == r.pid && x.ot == r.ot; }),
                 sRecords.end());
  Changed();
  std::fprintf(stderr, "[ivev] species %u: the waiting IV/EV changes were undone\n", pokemonBiosGetPokemonDataId(p) & 0xFFFF);
}

bool StatsWithNewValues(void* p, uint16_t out[kStats]) {
  if (!Valid(p)) return false;
  alignas(16) uint8_t copy[0x100];
  std::memset(copy, 0, sizeof copy);
  std::memcpy(copy, p, kPokemonBytes);
  sNewValues = true;
  PortXD_PokemonSetLevelStats(copy, static_cast<uint8_t>(std::max(1, ExpLevel(p))));
  sNewValues = false;
  for (int i = 0; i < kStats; i++) out[i] = static_cast<uint16_t>(pokemonGetStatus(copy, 0, static_cast<uint16_t>(kStatKind + i), 0));
  return true;
}

void BaseStats(void* p, uint16_t out[kStats]) {
  const uint16_t species = Valid(p) ? static_cast<uint16_t>(pokemonBiosGetPokemonDataId(p)) : 0;
  for (int i = 0; i < kStats; i++) {
    out[i] = species != 0 ? static_cast<uint16_t>(pokemonGetStatus(nullptr, species, static_cast<uint16_t>(kBaseKind + i), 0)) : 0;
  }
}

bool PageOn() {
  if (OriginalRun()) return false;
  return SettingOn("gameplay.ivev_page") || EditorOn();
}

bool EditorOn() { return PortXD_CheatIvEvEditorOn() != 0; }

bool GenRulesOn() { return PageOn(); }

void RegisterSaveExt() {
  xd::saveext::Handler h;
  h.name = "ivev";
  h.version = 1;
  h.required = false;
  h.save = SaveSection;
  h.load = LoadSection;
  h.reset = Reset;
  xd::saveext::Register(h);
}

void NewPlaythrough() { Reset(); }

}

extern "C" {

// Decomp pokemon.cpp, _pokemonGetLevelOneStatus: the IV and EV one stat is worked out with.
void PortXD_IvEvStatValues(void* pokemon, uint16_t rndKind, uint16_t* rnd, uint16_t* effort) {
  using namespace xd::ivev;
  const int i = static_cast<int>(rndKind) - 0x93;
  if (i < 0 || i >= kStats || rnd == nullptr || effort == nullptr) return;
  Record r;
  if (!HeldBack(pokemon, r)) return;
  static int told = 0;
  if (i == 0 && told < 24) {
    told++;
    std::fprintf(stderr, "[ivev] stats of species %u worked out (level %d) with the page's changes held back until level %d\n",
                 pokemonBiosGetPokemonDataId(pokemon) & 0xFFFF, ExpLevel(pokemon), r.level + 1);
  }
  *rnd = static_cast<uint16_t>(Clamp(static_cast<int>(*rnd) - r.iv[i], 0, kMaxIv));
  *effort = static_cast<uint16_t>(Clamp(static_cast<int>(*effort) - r.ev[i], 0, 255));
}

// Decomp pokemon.cpp, pokemonGetMezamerupower: Hidden Power's type and power from the IVs (HP, Atk, Def, SpA, SpD, Spe).
void PortXD_IvEvHiddenPowerIvs(void* pokemon, uint8_t* ivs) {
  using namespace xd::ivev;
  if (ivs == nullptr) return;
  Record r;
  if (!HeldBack(pokemon, r)) return;
  for (int i = 0; i < kStats; i++) ivs[i] = static_cast<uint8_t>(Clamp(static_cast<int>(ivs[i]) - r.iv[i], 0, kMaxIv));
}

// fightPokemon.cpp's call of pokemonGetEffortFromPokemon (games/xd/CMakeLists.txt): EVs from a battle stop at 252 in one stat,
// as in the newest games (the game's own limit is 255). A value above 252 from before stays as it is.
void PortXD_IvEvGainEffort(void* pokemon, uint16_t item, uint8_t machoBrace, uint16_t enemyDataId) {
  using namespace xd::ivev;
  const bool rules = pokemon != nullptr && GenRulesOn();
  Values before;
  if (rules) before = Read(pokemon);
  pokemonGetEffortFromPokemon(pokemon, item, machoBrace, enemyDataId);
  if (!rules) return;
  const Values after = Read(pokemon);
  for (int i = 0; i < kStats; i++) {
    if (after.ev[i] > kMaxEv && after.ev[i] > before.ev[i]) {
      pokemonSetStatus(pokemon, 0, static_cast<uint16_t>(kEvKind + i), 0, std::max<uint32_t>(before.ev[i], kMaxEv));
    }
  }
}

}
