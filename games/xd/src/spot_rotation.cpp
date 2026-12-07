// Poke Spot rotation and Poke Spot speed.
//
// The game checks the three Poke Spots on every step through one callback (esaba.cpp _esabaCallBackFunc, registered by
// esabaHeroCallBackInit with heroMoveAddStepCallback). games/xd/CMakeLists.txt renames that registration in esaba.cpp to
// PortXD_SpotAddStepCallback, so the port's Step() runs around the game's own check:
//   - rotation (gameplay.spot_rotation): each spot deals its Pokemon from one deck of every species, shuffled from the
//     trainer number. When the Pokemon at a spot leaves (caught, beaten, ran, snacks eaten), it gives its place to the next
//     species from the deck; species already caught are skipped. Only the species numbers of the spot tables change: the
//     levels and odds stay. A table is never changed while a Pokemon it does not list sits at the spot (the battle reads
//     that Pokemon's level from the table by its species). The windows and the deck position are kept in the save
//     extension (section "spot_rotation"), so it works with a save made before.
//     Levels: a dealt species is never below the earliest level it can have. For an evolution by level that is the
//     level it evolves at (Reuniclus: Solosis 32 -> Duosion 41 -> Reuniclus, so 41); any other evolution (stone, trade,
//     friendship) at least needs the level of the form before it. A slot whose range starts lower is moved up to start
//     there (its upper end keeps half the spot's spread above that); the disc's range stays for everything else.
//     Evolution lines: once you have caught any member of a line (Pichu, Pikachu or Raichu; Eevee or any of its
//     evolutions), no member of that line is dealt any more, and one already on a spot's list is dropped from it.
//   - speed (gameplay.spot_speed): the steps before a Pokemon comes (esabaappdata) are divided for the length of the
//     game's check only, then put back, so nothing else ever sees the changed numbers.
//   - the log: every deal, every Pokemon that comes and leaves, and the state read from the save, as "[spots] ...".
#include "xd_spot_rotation.h"

#include "xd_gen4.h"
#include "xd_pokedex.h"
#include "xd_save_ext.h"

#include <settings.h>

#include <dolphin/types.h>
#include <game/pxdvs/app/esaba/esabaData.h>
#include <game/pxdvs/app/pokemon/pokemonDB.hpp>
#include <game/relglobal.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

enum FootStepCounter { FOOT_STEP_COUNTER_0 };

extern "C" {
u32 GSflagGet(u32 id);
uintptr_t heroGetStatus(void* hero, u32 selector, u16 index);
s32 heroMoveAddStepCallback(void (*callback)(s32, FootStepCounter, s32), s32 arg);
u16* GSmsgGetGSchar(u32 msg);
}

namespace {

namespace es = engine::settings;

constexpr int kSpots = 3;
constexpr uint32_t kMaxRows = 64;
constexpr uint32_t kNationalLast = 807;
const char* const kSpotName[kSpots] = {"Rock Poke Spot", "Oasis Poke Spot", "Cave Poke Spot"};

using StepFn = void (*)(s32, FootStepCounter, s32);
StepFn sGameStep = nullptr;

bool EnvIs(const char* name, const char* value) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, value) == 0;
}

// --- settings ---------------------------------------------------------------------------------------------------------

enum class Rotation { Off, On, Legendaries };

struct Choices {
  bool ready = false;
  es::EnumSetting rotation, speed;
  int32_t rotOn = -1, rotLegend = -1;
  int32_t sp2 = -1, sp4 = -1, sp8 = -1, spInstant = -1;
} sSet;

void ReadyChoices() {
  if (sSet.ready) return;
  sSet.ready = true;
  const es::Registry& r = es::Global();
  sSet.rotation = r.Enum("gameplay.spot_rotation");
  sSet.rotOn = r.ChoiceIndex("gameplay.spot_rotation", "on");
  sSet.rotLegend = r.ChoiceIndex("gameplay.spot_rotation", "legendaries");
  sSet.speed = r.Enum("gameplay.spot_speed");
  sSet.sp2 = r.ChoiceIndex("gameplay.spot_speed", "2x");
  sSet.sp4 = r.ChoiceIndex("gameplay.spot_speed", "4x");
  sSet.sp8 = r.ChoiceIndex("gameplay.spot_speed", "8x");
  sSet.spInstant = r.ChoiceIndex("gameplay.spot_speed", "instant");
}

Rotation RotationNow() {
  ReadyChoices();
  if (!sSet.rotation.Valid() || EnvIs("XD_REQUIRE_ORIGINAL", "1")) return Rotation::Off;
  const int32_t v = sSet.rotation.Get();
  return v == sSet.rotLegend ? Rotation::Legendaries : v == sSet.rotOn ? Rotation::On : Rotation::Off;
}

// 1: as on the disc; 2, 4, 8: the steps divided by that; 0: on the next step.
uint32_t SpeedNow() {
  ReadyChoices();
  if (!sSet.speed.Valid() || EnvIs("XD_REQUIRE_ORIGINAL", "1")) return 1;
  const int32_t v = sSet.speed.Get();
  return v == sSet.sp2 ? 2 : v == sSet.sp4 ? 4 : v == sSet.sp8 ? 8 : v == sSet.spInstant ? 0 : 1;
}

// --- the game's spot tables -------------------------------------------------------------------------------------------

EsaData* Places() { return static_cast<EsaData*>(esabadata); }

int PlaceCount() {
  if (esabadata == nullptr || esabadata_number == nullptr) return 0;
  return static_cast<int>(std::min<uint32_t>(*esabadata_number, kSpots));
}

EsaTable* TableOf(int place) {
  if (place >= PlaceCount()) return nullptr;
  EsaTable** t = Places()[place].table;
  return t != nullptr ? *t : nullptr;
}

uint32_t RowsOf(const EsaTable* t) {
  return t != nullptr && t->head != nullptr && t->entries != nullptr ? std::min<uint32_t>(t->head->count, kMaxRows) : 0;
}

uint16_t Present(int place) { return static_cast<uint16_t>(GSflagGet(Places()[place].flagID)); }

std::string Name(uint16_t id) {
  if (id == 0) return "-";
  if (pokemon_data == nullptr || pokemon_data_number == nullptr || id >= *pokemon_data_number) return "#" + std::to_string(id);
  const std::string n = xd::pokedex::Utf8(GSmsgGetGSchar(pokemon_data[id].name));
  return n.empty() ? "#" + std::to_string(id) : n;
}

bool IsVisitor(uint16_t id) {
  const auto* ex = static_cast<const EsaEntry*>(esabapokemondata_EX);
  const uint32_t n = esabapokemondata_EX_number != nullptr ? std::min<uint32_t>(*esabapokemondata_EX_number, 8) : 0;
  for (uint32_t i = 0; ex != nullptr && i < n; i++) {
    if (ex[i].id == id) return true;
  }
  return false;
}

std::string Describe(int place) {
  const EsaTable* t = TableOf(place);
  std::string out;
  for (uint32_t k = 0; k < RowsOf(t); k++) {
    if (k > 0) out += ", ";
    const EsaEntry& e = t->entries[k];
    out += Name(e.id) + " " + std::to_string(e.prob) + "% Lv. " + std::to_string(e.minLevel) + "-" + std::to_string(e.maxLevel);
  }
  return out.empty() ? "(empty)" : out;
}

// What each table held before the port touched it (the disc's, a mod's or the randomizer's Pokemon).
struct Original {
  const EsaEntry* entries = nullptr;
  uint32_t rows = 0;
  std::vector<uint16_t> ids;
  std::vector<uint8_t> minLv, maxLv;
};
Original sOriginal[kSpots];
bool sTouched[kSpots] = {false, false, false};

void CaptureOriginals() {
  for (int place = 0; place < PlaceCount(); place++) {
    const EsaTable* t = TableOf(place);
    const uint32_t rows = RowsOf(t);
    Original& o = sOriginal[place];
    if (t == nullptr || (t->entries == o.entries && rows == o.rows)) continue;
    o.entries = t->entries;
    o.rows = rows;
    o.ids.clear(), o.minLv.clear(), o.maxLv.clear();
    for (uint32_t k = 0; k < rows; k++) {
      o.ids.push_back(t->entries[k].id);
      o.minLv.push_back(t->entries[k].minLevel);
      o.maxLv.push_back(t->entries[k].maxLevel);
    }
    sTouched[place] = false;
    std::fprintf(stderr, "[spots] %s: its own Pokemon: %s\n", kSpotName[place], Describe(place).c_str());
  }
}

// --- the deck ---------------------------------------------------------------------------------------------------------

struct Deck {
  std::vector<uint16_t> order;
  uint32_t trainer = 0;
  uint32_t speciesRows = 0;
  bool legend = false;
  bool built = false;
} sDeck;

uint64_t Mix(uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

bool LegendaryNational(uint32_t n) {
  return (n >= 144 && n <= 146) || n == 150 || n == 151 || (n >= 243 && n <= 245) || (n >= 249 && n <= 251) ||
         (n >= 377 && n <= 386) || (n >= 480 && n <= 494) || (n >= 638 && n <= 649) || (n >= 716 && n <= 721) || n == 772 ||
         n == 773 || (n >= 785 && n <= 807);
}

void BuildNeed(uint32_t n);

bool EnsureDeck(bool legend) {
  if (pokemon_data == nullptr || pokemon_data_number == nullptr) return false;
  const uint32_t trainer = static_cast<uint32_t>(heroGetStatus(nullptr, 2, 0));
  if (trainer == 0) return false;
  const uint32_t n = std::min<uint32_t>(*pokemon_data_number, 0x2000);
  if (sDeck.built && sDeck.trainer == trainer && sDeck.speciesRows == n && sDeck.legend == legend) return true;
  std::vector<bool> isLegend(n, false);
  if (legendPokemonData != nullptr && legendPokemonData_number != nullptr) {
    for (uint32_t i = 0; i < *legendPokemonData_number && i < 256; i++) {
      if (legendPokemonData[i] != 0 && legendPokemonData[i] < n) isLegend[legendPokemonData[i]] = true;
    }
  }
  std::set<uint32_t> nationals;
  std::vector<uint16_t> order;
  size_t legends = 0;
  for (uint32_t id = 1; id < n; id++) {
    const PokemonData& d = pokemon_data[id];
    const uint32_t nat = d.numPokemon;
    if (d.name == 0 || nat == 0 || nat > kNationalLast || IsVisitor(static_cast<uint16_t>(id))) continue;
    const BasisStatus& b = d.basisStatus[0];
    if (b.maxHp + b.phyAtk + b.phyDef + b.speAtk + b.speDef + b.nimbleness == 0) continue;
    const bool isLeg = isLegend[id] || LegendaryNational(nat);
    if (isLeg && !legend) continue;
    if (!nationals.insert(nat).second) continue;
    if (isLeg) legends++;
    order.push_back(static_cast<uint16_t>(id));
  }
  if (order.empty()) return false;
  uint64_t s = Mix(0x53504F54ull ^ trainer);
  for (size_t i = order.size() - 1; i > 0; i--) {
    s = Mix(s);
    std::swap(order[i], order[static_cast<size_t>(s % (i + 1))]);
  }
  BuildNeed(n);
  sDeck.order = std::move(order);
  sDeck.trainer = trainer, sDeck.speciesRows = n, sDeck.legend = legend, sDeck.built = true;
  std::fprintf(stderr, "[spots] deck for this save: %zu species (%zu legendary), shuffled from the trainer number %08X\n",
               sDeck.order.size(), legends, trainer);
  return true;
}

// The earliest level each species can have (1 for one that evolves from nothing). Level evolutions (the game's kinds 4,
// 11-14, 20, 21 and the packs' 23 carry the level) need that level; any other kind needs the level of the form before it.
std::vector<uint8_t> sNeed;
// The evolution line of each species: the lowest species number in it (every branch of a line counts as one line).
std::vector<uint16_t> sLine;

bool LevelKind(uint8_t kind) { return kind == 4 || (kind >= 11 && kind <= 14) || kind == 20 || kind == 21 || kind == 23; }

void BuildNeed(uint32_t n) {
  struct Link {
    uint16_t from, to;
    uint8_t kind;
    uint16_t param;
  };
  std::vector<Link> links;
  for (uint32_t id = 1; id < n; id++) {
    for (const Sinka& e : pokemon_data[id].sinka) {
      if (e.kind != 0 && e.pokemonDataId != 0 && e.pokemonDataId < n) links.push_back({static_cast<uint16_t>(id), e.pokemonDataId, e.kind, e.buff});
    }
  }
  for (const xd::gen4::ExtraEvolution& e : xd::gen4::ExtraEvolutions()) {
    if (e.species < n && e.target != 0 && e.target < n) links.push_back({e.species, e.target, e.kind, e.param});
  }
  sLine.resize(n);
  for (uint32_t id = 0; id < n; id++) sLine[id] = static_cast<uint16_t>(id);
  auto root = [&](uint16_t x) {
    while (sLine[x] != x) x = sLine[x] = sLine[sLine[x]];
    return x;
  };
  for (const Link& l : links) {
    const uint16_t a = root(l.from), b = root(l.to);
    if (a != b) sLine[std::max(a, b)] = std::min(a, b);
  }
  for (uint32_t id = 0; id < n; id++) sLine[id] = root(static_cast<uint16_t>(id));
  sNeed.assign(n, 1);
  for (int pass = 0; pass < 8; pass++) {
    bool changed = false;
    for (const Link& l : links) {
      uint32_t need = sNeed[l.from];
      if (LevelKind(l.kind) && l.param >= 1 && l.param <= 100) need = std::max<uint32_t>(need, l.param);
      if (need > sNeed[l.to]) sNeed[l.to] = static_cast<uint8_t>(need), changed = true;
    }
    if (!changed) break;
  }
  size_t raised = 0;
  for (uint8_t v : sNeed) raised += v > 1 ? 1 : 0;
  std::fprintf(stderr, "[spots] levels: %zu species can only come from a later level (from %zu evolutions)\n", raised, links.size());
}

uint8_t NeedOf(uint16_t id) { return id < sNeed.size() ? sNeed[id] : 1; }
uint16_t LineOf(uint16_t id) { return id < sLine.size() ? sLine[id] : id; }

// The level range slot k of a spot gets for species id: the spot's own, moved up to the species' earliest level.
void LevelsFor(int place, uint32_t k, uint16_t id, uint8_t& lo, uint8_t& hi) {
  const Original& o = sOriginal[place];
  const uint32_t a = k < o.minLv.size() ? o.minLv[k] : 10, b = k < o.maxLv.size() ? std::max<uint32_t>(o.maxLv[k], a) : a;
  const uint32_t need = NeedOf(id);
  if (need <= a) {
    lo = static_cast<uint8_t>(a), hi = static_cast<uint8_t>(b);
    return;
  }
  lo = static_cast<uint8_t>(std::min<uint32_t>(need, 100));
  hi = static_cast<uint8_t>(std::min<uint32_t>(100, std::max<uint32_t>(b, lo + (b - a) / 2)));
}

std::set<uint16_t> Caught() {
  xd::pokedex::RefreshPlayer();
  return xd::pokedex::Player().caught;
}

// --- this save's rotation ---------------------------------------------------------------------------------------------

struct State {
  uint32_t deckPos = 0;
  uint32_t dealt = 0;
  std::vector<uint16_t> window[kSpots];
} sState;
bool sKept = false;
bool sAnnounce = true;
int32_t sLastSeen[kSpots] = {-1, -1, -1};
// Every spot's list is checked against what you have caught: right after loading, every kPruneEvery steps and whenever a
// Pokemon leaves a spot (so a catch elsewhere, a snag or a trade also clears that line from all three lists).
constexpr uint32_t kPruneEvery = 120;
uint32_t sPruneSteps = 0;
std::set<uint16_t> sPrunedFor;
bool sPrunedOnce = false;

bool InAnyWindow(uint16_t id) {
  for (const auto& w : sState.window) {
    if (std::find(w.begin(), w.end(), id) != w.end()) return true;
  }
  return false;
}

// A species you have, or one of whose evolution line you have.
struct Owned {
  const std::set<uint16_t>& caught;
  std::set<uint16_t> lines;
  explicit Owned(const std::set<uint16_t>& c) : caught(c) {
    for (uint16_t id : c) lines.insert(LineOf(id));
  }
  bool operator()(uint16_t id) const { return caught.count(id) != 0 || lines.count(LineOf(id)) != 0; }
};

// Drops the species of the lines you have caught from the spot's list and fills it up to the table's rows from the deck.
void Refill(int place, uint32_t rows, const std::set<uint16_t>& caught) {
  const Owned owned(caught);
  auto& w = sState.window[place];
  std::string dropped;
  for (uint16_t id : w) {
    if (owned(id) && caught.count(id) == 0) dropped += (dropped.empty() ? "" : ", ") + Name(id);
  }
  if (!dropped.empty()) std::fprintf(stderr, "[spots] %s: dropped, a Pokemon of their line is caught: %s\n", kSpotName[place], dropped.c_str());
  w.erase(std::remove_if(w.begin(), w.end(), owned), w.end());
  if (w.size() > rows) w.resize(rows);
  const size_t n = sDeck.order.size();
  for (int pass = 0; pass < 2 && w.size() < rows && n > 0; pass++) {
    for (size_t step = 0; step < n && w.size() < rows; step++) {
      const uint16_t id = sDeck.order[sState.deckPos % n];
      sState.deckPos = static_cast<uint32_t>((sState.deckPos + 1) % n);
      if (pass == 0 && owned(id)) continue;
      if (InAnyWindow(id)) continue;
      w.push_back(id);
      sState.dealt++;
    }
  }
  const Original& o = sOriginal[place];
  while (w.size() < rows) w.push_back(w.size() < o.ids.size() ? o.ids[w.size()] : o.ids.empty() ? 1 : o.ids[0]);
}

// Puts the spot's list into its table: only while the spot is empty or its Pokemon is on the list.
bool Write(int place) {
  EsaTable* t = TableOf(place);
  const uint32_t rows = RowsOf(t);
  const auto& w = sState.window[place];
  if (rows == 0 || w.size() != rows) return false;
  const uint16_t present = Present(place);
  if (present != 0 && std::find(w.begin(), w.end(), present) == w.end()) return false;
  std::vector<uint8_t> lo(rows), hi(rows);
  bool same = true;
  for (uint32_t k = 0; k < rows; k++) {
    LevelsFor(place, k, w[k], lo[k], hi[k]);
    same = same && t->entries[k].id == w[k] && t->entries[k].minLevel == lo[k] && t->entries[k].maxLevel == hi[k];
  }
  if (same) return false;
  for (uint32_t k = 0; k < rows; k++) t->entries[k].id = w[k], t->entries[k].minLevel = lo[k], t->entries[k].maxLevel = hi[k];
  sTouched[place] = true;
  xd::pokedex::InvalidateWhere();
  return true;
}

void LogDeal(int place, const std::string& why, size_t caughtCount) {
  std::fprintf(stderr, "[spots] %s: %s; now %s (deck %u of %zu, %u dealt so far, %zu species caught)\n", kSpotName[place], why.c_str(),
               Describe(place).c_str(), sState.deckPos, sDeck.order.size(), sState.dealt, caughtCount);
}

void RestoreOriginals() {
  for (int place = 0; place < PlaceCount(); place++) {
    if (!sTouched[place]) continue;
    EsaTable* t = TableOf(place);
    const Original& o = sOriginal[place];
    const uint32_t rows = RowsOf(t);
    if (rows != o.ids.size()) continue;
    const uint16_t present = Present(place);
    if (present != 0 && std::find(o.ids.begin(), o.ids.end(), present) == o.ids.end()) continue;
    for (uint32_t k = 0; k < rows; k++) {
      t->entries[k].id = o.ids[k];
      if (k < o.minLv.size()) t->entries[k].minLevel = o.minLv[k], t->entries[k].maxLevel = o.maxLv[k];
    }
    sTouched[place] = false;
    xd::pokedex::InvalidateWhere();
    std::fprintf(stderr, "[spots] rotation off: %s has its own Pokemon again: %s\n", kSpotName[place], Describe(place).c_str());
  }
}

std::string ListOf(const std::vector<uint16_t>& w) {
  std::string out;
  for (size_t i = 0; i < w.size(); i++) out += (i > 0 ? ", " : "") + Name(w[i]);
  return out.empty() ? "(none yet)" : out;
}

void Announce(Rotation rot, size_t caughtCount) {
  sAnnounce = false;
  std::fprintf(stderr, "[spots] rotation on (%s): deck position %u of %zu, %u dealt so far, %zu species caught; %s\n",
               rot == Rotation::Legendaries ? "legendaries too" : "no legendaries", sState.deckPos, sDeck.order.size(), sState.dealt,
               caughtCount, sKept ? "kept with this save" : "nothing kept with this save yet: the first deal starts now");
  for (int place = 0; place < PlaceCount(); place++) {
    const uint16_t present = Present(place);
    std::fprintf(stderr, "[spots]   %s: list %s; at the spot now: %s\n", kSpotName[place], ListOf(sState.window[place]).c_str(),
                 present != 0 ? Name(present).c_str() : "nobody");
  }
}

// Takes the lines you have caught off every spot's list (once per change of what you have caught). A spot whose Pokemon
// is waiting and was dropped keeps its table as it is until that Pokemon leaves, since the battle reads its level there.
void Prune(const std::set<uint16_t>& caught) {
  if (sPrunedOnce && caught == sPrunedFor) return;
  sPrunedOnce = true;
  sPrunedFor = caught;
  const Owned owned(caught);
  for (int place = 0; place < PlaceCount(); place++) {
    const uint32_t rows = RowsOf(TableOf(place));
    auto& w = sState.window[place];
    if (rows == 0 || w.empty() || std::none_of(w.begin(), w.end(), owned)) continue;
    Refill(place, rows, caught);
    if (Write(place)) {
      LogDeal(place, "lines you have caught taken off the list", caught.size());
    } else {
      std::fprintf(stderr, "[spots] %s: list now %s; the spot takes it once %s leaves\n", kSpotName[place], ListOf(w).c_str(),
                   Name(Present(place)).c_str());
    }
  }
  // Progress: an evolution line (a species with everything it evolves from and into) counts once.
  std::set<uint16_t> deckLines, missing;
  for (uint16_t id : sDeck.order) deckLines.insert(LineOf(id));
  for (uint16_t line : deckLines) {
    if (owned.lines.count(line) == 0) missing.insert(line);
  }
  std::set<uint16_t> onLists;
  for (int place = 0; place < PlaceCount(); place++) {
    for (uint16_t id : sState.window[place]) {
      if (missing.count(LineOf(id)) != 0) onLists.insert(LineOf(id));
    }
  }
  std::fprintf(stderr, "[spots] progress: %zu species caught; %zu of %zu evolution lines still to catch (%zu caught), %zu of them on the spot lists now\n",
               caught.size(), missing.size(), deckLines.size(), deckLines.size() - missing.size(), onLists.size());
}

// Before the game's own check: a Pokemon that left (caught or beaten in battle) makes room, a fresh save gets its first
// deal, a list read from the save goes back into the table.
void Before(Rotation rot) {
  CaptureOriginals();
  if (rot == Rotation::Off) {
    RestoreOriginals();
    return;
  }
  if (!EnsureDeck(rot == Rotation::Legendaries)) return;
  std::set<uint16_t> caught;
  bool haveCaught = false;
  auto need = [&]() -> const std::set<uint16_t>& {
    if (!haveCaught) caught = Caught(), haveCaught = true;
    return caught;
  };
  if (sAnnounce) Announce(rot, need().size());
  for (int place = 0; place < PlaceCount(); place++) {
    const uint16_t present = Present(place);
    const uint32_t rows = RowsOf(TableOf(place));
    if (rows == 0) continue;
    auto& w = sState.window[place];
    std::string why;
    if (sLastSeen[place] > 0 && present == 0) {
      const uint16_t gone = static_cast<uint16_t>(sLastSeen[place]);
      const bool first = w.empty();
      const auto at = std::find(w.begin(), w.end(), gone);
      if (at != w.end()) w.erase(at);
      Refill(place, rows, need());
      why = Name(gone) + (need().count(gone) != 0 ? " left (caught)" : " left (not caught)") + (first ? ", first deal for this save" : "");
    } else if (present == 0 && w.size() != rows) {
      why = w.empty() ? "first deal for this save" : "the spot has " + std::to_string(rows) + " places now";
      Refill(place, rows, need());
    }
    if (Write(place)) LogDeal(place, why.empty() ? "this save's list put back" : why, haveCaught ? caught.size() : xd::pokedex::Player().caught.size());
    sLastSeen[place] = present;
  }
  if (haveCaught || sPruneSteps == 0) Prune(need());
  sPruneSteps = (sPruneSteps + 1) % kPruneEvery;
}

// After the game's own check: log who came, and a Pokemon that ate up the snacks and left makes room.
void After(Rotation rot, const uint16_t before[kSpots]) {
  for (int place = 0; place < PlaceCount(); place++) {
    const uint16_t now = Present(place);
    if (before[place] == 0 && now != 0) {
      const EsaTable* t = TableOf(place);
      std::string where = " (a visitor)";
      for (uint32_t k = 0; k < RowsOf(t); k++) {
        if (t->entries[k].id != now) continue;
        where = " (Lv. " + std::to_string(t->entries[k].minLevel) + "-" + std::to_string(t->entries[k].maxLevel) + ", " +
                std::to_string(t->entries[k].prob) + "% of the time)";
        break;
      }
      std::fprintf(stderr, "[spots] %s: %s came%s\n", kSpotName[place], Name(now).c_str(), where.c_str());
    } else if (before[place] != 0 && now == 0) {
      if (rot == Rotation::Off) {
        std::fprintf(stderr, "[spots] %s: %s ate the snacks and left\n", kSpotName[place], Name(before[place]).c_str());
      } else {
        const std::set<uint16_t> caught = Caught();
        auto& w = sState.window[place];
        const auto at = std::find(w.begin(), w.end(), before[place]);
        if (at != w.end()) w.erase(at);
        Refill(place, RowsOf(TableOf(place)), caught);
        Write(place);
        LogDeal(place, Name(before[place]) + " ate the snacks and left", caught.size());
        Prune(caught);
      }
    }
    sLastSeen[place] = now;
  }
}

// --- speed ------------------------------------------------------------------------------------------------------------

struct Timing {
  u16 limitA, limitB, stepMax, randMod;
};

bool ScaleTiming(Timing& saved) {
  auto* app = static_cast<EsaAppData*>(esabaappdata);
  const uint32_t speed = SpeedNow();
  static uint32_t logged = 1;
  if (app == nullptr || speed == 1) {
    logged = speed;
    return false;
  }
  saved = {app->limitA, app->limitB, app->stepMax, app->randMod};
  if (speed == 0) {
    app->limitA = app->limitB = app->stepMax = app->randMod = 1;
  } else {
    app->limitA = static_cast<u16>(std::max<uint32_t>(1, saved.limitA / speed));
    app->limitB = static_cast<u16>(std::max<uint32_t>(app->limitA, saved.limitB / speed));
    app->stepMax = static_cast<u16>(std::max<uint32_t>(1, saved.stepMax / speed));
    app->randMod = std::max<u16>(1, saved.randMod);
  }
  if (logged != speed) {
    logged = speed;
    std::fprintf(stderr,
                 "[spots] speed %s: a Pokemon can come after %u steps, then 1 in %u every %u steps, at the latest after %u "
                 "(the game's own: %u, 1 in %u every %u, %u)\n",
                 speed == 0 ? "instant" : (std::to_string(speed) + "x").c_str(), app->limitA, app->randMod, app->stepMax, app->limitB,
                 saved.limitA, saved.randMod, saved.stepMax, saved.limitB);
  }
  return true;
}

void Step(s32 arg, FootStepCounter counter, s32 amount) {
  if (sGameStep == nullptr) return;
  if (PlaceCount() == 0) {
    sGameStep(arg, counter, amount);
    return;
  }
  const Rotation rot = RotationNow();
  Before(rot);
  uint16_t before[kSpots] = {0, 0, 0};
  for (int place = 0; place < PlaceCount(); place++) before[place] = Present(place);
  Timing saved{};
  const bool scaled = ScaleTiming(saved);
  sGameStep(arg, counter, amount);
  if (scaled) {
    auto* app = static_cast<EsaAppData*>(esabaappdata);
    app->limitA = saved.limitA, app->limitB = saved.limitB, app->stepMax = saved.stepMax, app->randMod = saved.randMod;
  }
  After(rot, before);
}

// --- the save extension -----------------------------------------------------------------------------------------------

void Reset() {
  sState = State{};
  sKept = false;
  sAnnounce = true;
  for (auto& s : sLastSeen) s = -1;
  sPruneSteps = 0;
  sPrunedFor.clear();
  sPrunedOnce = false;
}

std::vector<uint8_t> SaveSection() {
  std::vector<uint8_t> out;
  bool any = sState.deckPos != 0 || sState.dealt != 0;
  for (const auto& w : sState.window) any = any || !w.empty();
  if (!any) return out;
  const auto put32 = [&](uint32_t v) {
    for (int i = 0; i < 4; i++) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
  };
  put32(sState.deckPos);
  put32(sState.dealt);
  out.push_back(static_cast<uint8_t>(kSpots));
  for (const auto& w : sState.window) {
    out.push_back(static_cast<uint8_t>(std::min<size_t>(w.size(), kMaxRows)));
    for (size_t i = 0; i < w.size() && i < kMaxRows; i++) {
      out.push_back(static_cast<uint8_t>(w[i]));
      out.push_back(static_cast<uint8_t>(w[i] >> 8));
    }
  }
  return out;
}

bool LoadSection(const uint8_t* d, size_t size, uint16_t version) {
  if (version != 1 || size < 9) return false;
  const auto get32 = [&](size_t at) {
    return static_cast<uint32_t>(d[at]) | static_cast<uint32_t>(d[at + 1]) << 8 | static_cast<uint32_t>(d[at + 2]) << 16 |
           static_cast<uint32_t>(d[at + 3]) << 24;
  };
  State in;
  in.deckPos = get32(0);
  in.dealt = get32(4);
  const int spots = d[8];
  size_t at = 9;
  for (int place = 0; place < spots; place++) {
    if (at >= size) return false;
    const size_t n = d[at++];
    if (at + n * 2 > size) return false;
    for (size_t i = 0; i < n; i++, at += 2) {
      if (place < kSpots) in.window[place].push_back(static_cast<uint16_t>(d[at] | (d[at + 1] << 8)));
    }
  }
  Reset();
  sState = std::move(in);
  sKept = true;
  std::fprintf(stderr, "[spots] this save's rotation read: deck position %u, %u dealt so far\n", sState.deckPos, sState.dealt);
  return true;
}

}

namespace xd::spots {

void RegisterSaveExt() {
  xd::saveext::Handler h;
  h.name = "spot_rotation";
  h.version = 1;
  h.required = false;
  h.save = SaveSection;
  h.load = LoadSection;
  h.reset = Reset;
  xd::saveext::Register(h);
}

void NewPlaythrough() {
  Reset();
  std::fprintf(stderr, "[spots] a new game: the rotation starts from the top of the deck\n");
}

}

extern "C" s32 PortXD_SpotAddStepCallback(void (*callback)(s32, FootStepCounter, s32), s32 arg) {
  sGameStep = callback;
  static bool logged = false;
  if (!logged) {
    logged = true;
    std::fprintf(stderr, "[spots] the Poke Spot step check runs through the port (rotation %s, speed %s)\n",
                 RotationNow() == Rotation::Off ? "off" : "on", SpeedNow() == 1 ? "normal" : SpeedNow() == 0 ? "instant" : "faster");
  }
  return heroMoveAddStepCallback(Step, arg);
}
