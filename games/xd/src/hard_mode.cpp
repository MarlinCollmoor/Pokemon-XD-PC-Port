#include "xd_hard_mode.h"

#include "gen_numbers.h"
#include "online_battle.h"
#include "xd_gen_rules.h"
#include "xd_xg.h"

#include <settings.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

extern "C" {
uint8_t fightOutPokemonIsJoutaiDataId(void* fop, uint16_t id);
int16_t wazaDB_GetIryoku(uint16_t waza);
uintptr_t heroGetStatus(void* hero, uint32_t selector, uint16_t index);
uint32_t pokemonBiosGetPokemonDataId(void* pokemon);
uint8_t pokemonIsDarkPokemon(void* pokemon);
void pokemonResetBasisStatus(void* pokemon);
int32_t pokemon_GetHp(void* pokemon);
int32_t pokemon_GetMaxHp(void* pokemon);
void pokemon_SetHp(void* pokemon, uint16_t hp);
uint8_t fightIsFight(void);
int32_t GSfloorGetCurrent(void);
extern void* floordata;
uint8_t fightTrainerAiDB_GetWazaDamageFlag(uint16_t id);
uint8_t fightTrainerAiDB_GetIrekaeValue(uint16_t id);
uint32_t deckGetTrainerSize(void);
uint8_t fightOutPokemonIsGcHeroFightOutPokemon(void* fop);
void* fightOutPokemonGetPokemonPtr(void* fop);
uint8_t pokemonGetDarkPokemonHyperJoutaiKakuritu(void* pokemon);
uint16_t fightTrainerDB_GetAiDataId(uint16_t id);
uint16_t pokemonDB_GetBasisMaxHp(uint16_t species);
uint16_t pokemonDB_GetBasisPhyAtk(uint16_t species);
uint16_t pokemonDB_GetBasisPhyDef(uint16_t species);
uint16_t pokemonDB_GetBasisSpeAtk(uint16_t species);
uint16_t pokemonDB_GetBasisSpeDef(uint16_t species);
uint16_t pokemonDB_GetBasisNimbleness(uint16_t species);
}

namespace em = engine::mods;
namespace es = engine::settings;

namespace {

bool sTrainerAi = false, sFoeReverse = false, sScaledExp = false, sBaseStats = false, sTrainerTeams = false;
bool sRead = false;
std::string sLayer;

constexpr uint16_t kReverseMode = 0x3E;

// --- Smarter trainers ----------------------------------------------------------------------------------------------
// Pokemon XG's "offensive" trainer AI, the one of the Orre Colosseum (StarsMmd's GoD Tool, enums/XGDecks.swift,
// kOffensiveDTAI): works out damage, types and abilities, picks its target, switches out of bad match-ups (80) and weighs
// accuracy and knock-outs. The disc's story trainers mostly don't work out damage and never switch.
const char* const kOffensiveAi =
    "\"selectRandomPokemon\": 0, \"notSameWeekPoint\": 0, \"order\": 0, \"selectAceBoss\": 0, \"respectKeyPlayer\": 1, "
    "\"attrDetermination\": 1, \"abilityDetermination\": 1, \"calcWazaDamage\": 1, \"selectRandomDefence\": 0, "
    "\"selectRandomWaza\": 0, \"respectWazaAssmntVal\": 1, \"respectRole\": 1, \"respectWazaHit\": 1, "
    "\"respectWazaRiskJudge\": 0, \"respectPokemonCondJuge\": 1, "
    "\"statusDetermVal.max\": [7, 7, 7, 7, 7, 7, 8, 0], \"statusDetermVal.min\": [3, 3, 4, 3, 3, 4, 2, 0], "
    "\"statusDetermValTotalMax\": 44, \"statusDetermValTotalMin\": 39, \"pokeChgRate\": 80, \"itemUseRate\": 0, "
    "\"hitRate\": 80, \"annihilateDetermRate\": 50, \"lowHPDetermRate\": 20, \"lastPPDetermRate\": 10, "
    "\"attrTypeID\": [9, 9], \"attrTypeParam\": [50, 50], \"wazaKindID\": [9, 9], \"wazaKindParam\": [50, 50], "
    "\"totalCorrection\": 8";
// Story AI rows 0 (empty) and 1 (the gift "trainer") are left as they are.
constexpr uint32_t kFirstTrainerAi = 2;

// --- Base stats -----------------------------------------------------------------------------------------------------
struct StatTarget {
  uint16_t species;
  int16_t stat[6];
};
const StatTarget kDiscStats[] = {
#include "hard_mode_stats.inc"
};

// The Pokemon of the Gen 4-7 packs that are weak for a fully evolved Pokemon (under about 460 in all), lifted to about
// 445-490 in the same way: mostly the stats they already use, a little from a stat they can't use. -1: the stat stays.
// Diggersby (Huge Power), Rotom (its appliance forms), Wishiwashi and Minior (their second forms) are weak on purpose.
struct PackTarget {
  const char* name;
  int16_t stat[6];
};
const PackTarget kPackStats[] = {
    {"Kricketune", {-1, 120, 61, 45, 66, 95}},        // 384 -> 464
    {"Pachirisu", {-1, -1, 80, 75, -1, 105}},         // 405 -> 455
    {"Bibarel", {-1, 105, 75, -1, 75, -1}},           // 410 -> 460
    {"Chatot", {-1, 55, 60, 112, 62, 101}},           // 411 -> 466
    {"Wormadam", {70, -1, -1, 99, -1, 46}},           // 424 -> 464
    {"Wormadam (Sandy)", {70, 99, -1, -1, -1, 46}},   // 424 -> 464
    {"Wormadam (Trash)", {70, 79, -1, 79, -1, 46}},   // 424 -> 464
    {"Mothim", {-1, -1, 60, -1, 60, 96}},             // 424 -> 474
    {"Purugly", {81, 97, -1, -1, -1, -1}},            // 452 -> 477
    {"Carnivine", {84, -1, -1, -1, -1, 66}},          // 454 -> 484
    {"Pyukumuku", {75, -1, -1, -1, -1, -1}},          // 410 -> 430
    {"Vivillon", {-1, 42, 65, 105, 65, 99}},          // 411 -> 456
    {"Raticate (Alola)", {-1, 91, -1, -1, -1, 87}},   // 413 -> 443
    {"Gumshoos", {-1, -1, 75, -1, 75, 55}},           // 418 -> 458
    {"Watchog", {75, 100, -1, -1, -1, 87}},           // 420 -> 460
    {"Swoobat", {-1, -1, 65, 97, 65, -1}},            // 425 -> 465
    {"Dugtrio (Alola)", {60, -1, -1, -1, -1, -1}},    // 425 -> 450 (as Grand Colosseum's Dugtrio)
    {"Marowak (Alola)", {75, -1, -1, -1, -1, -1}},    // 425 -> 440 (as Grand Colosseum's Marowak)
    {"Emolga", {65, 85, -1, 95, -1, -1}},             // 428 -> 468
    {"Dedenne", {-1, -1, 67, 101, 77, -1}},           // 431 -> 471
    {"Togedemaru", {-1, 108, 78, -1, -1, -1}},        // 435 -> 460
    {"Persian (Alola)", {75, -1, 70, 95, 75, -1}},    // 440 -> 490 (as Grand Colosseum's Persian)
    {"Audino", {-1, 70, -1, 75, -1, -1}},             // 445 -> 470
    {"Liepard", {-1, 98, 60, -1, 60, -1}},            // 446 -> 476
};

const char* const kStatField[6] = {"maxHp", "phyAtk", "phyDef", "speAtk", "speDef", "nimbleness"};

// --- Tougher trainer teams ------------------------------------------------------------------------------------------
// XD's story trainers have no individual or effort values at all, almost always a neutral nature and hardly ever an
// item. Here: individual values that rise with the Pokemon's level (31 from level 50), effort values in its best
// attacking stat and Speed (or HP), a nature for that, and an item when it holds none. Species, levels and moves stay.
enum : uint16_t {
  kOranBerry = 139, kSitrusBerry = 142, kLeftovers = 200,
};
// The item that powers up each type's moves (XD's type numbers; 9 is the ??? type).
const uint16_t kTypeItem[18] = {217, 207, 210, 211, 203, 204, 188, 213, 199, 0, 215, 209, 205, 208, 214, 212, 216, 206};
constexpr int kAdamant = 3, kTimid = 10, kJolly = 13, kModest = 15;

bool NeutralNature(uint32_t n) { return n == 0 || n == 6 || n == 12 || n == 18 || n == 24; }

const em::DataField* FieldOf(const em::DataTable& t, const char* name) {
  for (const em::DataField& f : t.fields) {
    if (f.name == name) return &f;
  }
  return nullptr;
}

struct Table {
  const em::DataTable* t = nullptr;
  std::vector<uint8_t> bytes;
  uint32_t offset = 0;
  const uint8_t* Row(uint32_t i) const {
    if (t == nullptr || i >= t->count) return nullptr;
    const size_t at = offset + static_cast<size_t>(i) * t->entrySize;
    return at + t->entrySize <= bytes.size() ? bytes.data() + at : nullptr;
  }
  uint32_t Get(uint32_t row, const char* field, uint32_t element = 0) const {
    const uint8_t* r = Row(row);
    const em::DataField* f = t != nullptr ? FieldOf(*t, field) : nullptr;
    return r != nullptr && f != nullptr && element < f->count ? em::ReadDataField(r, *f, element) : 0;
  }
};

bool Load(const em::DataCatalog& catalog, const em::EntryReader& read, const char* name, Table& out) {
  out.t = catalog.FindTable(name);
  if (out.t == nullptr || out.t->places.empty()) return false;
  const em::DataPlace& p = out.t->places[0];
  if (!read(p.archive, p.entry, out.bytes)) return false;
  out.offset = p.offset;
  return out.Row(0) != nullptr;
}

std::string List(const int* v, int n) {
  std::string s = "[";
  for (int i = 0; i < n; i++) s += (i != 0 ? ", " : "") + std::to_string(v[i]);
  return s + "]";
}

em::DataModFile File(const char* name, std::string body, const char* note) {
  em::DataModFile f;
  f.mod = "harder";
  f.builtIn = true;
  f.modName = "Harder";
  f.label = std::string("harder/") + name + ".json";
  f.text = "{\n \"_note\": \"made by the port (games/xd/src/hard_mode.cpp): " + std::string(note) + "\",\n" + body + "\n}\n";
  return f;
}

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

// A pack row is named by its key in the pack's file ("Kricketune": { ...).
bool PackHas(const std::vector<std::string>& lowered, const std::string& name) {
  const std::string key = "\"" + Lower(name) + "\": {";
  for (const std::string& text : lowered) {
    if (text.find(key) != std::string::npos) return true;
  }
  return false;
}

void MakeTrainerAi(const em::DataCatalog& catalog, const em::EntryReader& read, std::vector<em::DataModFile>& out) {
  Table ai;
  if (!Load(catalog, read, "story_ai", ai)) {
    std::fprintf(stderr, "[harder] the story trainers' AI table could not be read: trainers stay as they are\n");
    return;
  }
  std::string rows;
  int n = 0, before = 0;
  for (uint32_t i = kFirstTrainerAi; i < ai.t->count; i++) {
    if (ai.Get(i, "calcWazaDamage") != 0) before++;
    rows += std::string(rows.empty() ? "" : ",\n") + "  \"#" + std::to_string(i) + "\": {" + kOffensiveAi + "}";
    n++;
  }
  if (n == 0) return;
  out.push_back(File("trainer_ai", " \"story_ai\": {\n" + rows + "\n }", "Pokemon XG's offensive trainer AI for the story trainers"));
  std::fprintf(stderr, "[harder] smarter trainers: %d story trainers use XG's offensive AI (on the disc %d of them worked out damage, none switched)\n",
               n, before);
}

void MakeBaseStats(const std::vector<em::DataModFile>& packs, std::vector<em::DataModFile>& out) {
  const xd::gennum::GenTable* gen = xd::rulegen::NumbersLoaded() >= 4 ? xd::gennum::Table(xd::rulegen::NumbersLoaded()) : nullptr;
  std::string rows;
  int disc = 0, pack = 0;
  for (const StatTarget& s : kDiscStats) {
    const xd::gennum::SpeciesDiff* later = nullptr;
    for (size_t i = 0; gen != nullptr && i < gen->nSpecies; i++) {
      if (gen->species[i].gameId == s.species) later = &gen->species[i];
    }
    std::string body;
    for (int k = 0; k < 6; k++) {
      if (s.stat[k] < 0) continue;
      int v = s.stat[k];
      // With the rule set's own numbers a later game may already have more: a raise never takes that away.
      if (later != nullptr && later->stat[k] != 0 && later->stat[k] > v) continue;
      body += std::string(body.empty() ? "" : ", ") + "\"basisStatus[0]." + kStatField[k] + "\": " + std::to_string(v);
    }
    if (body.empty()) continue;
    rows += std::string(rows.empty() ? "" : ",\n") + "  \"#" + std::to_string(s.species) + "\": {" + body + "}";
    disc++;
  }
  std::vector<std::string> lowered;
  for (const em::DataModFile& f : packs) lowered.push_back(Lower(f.text));
  for (const PackTarget& s : kPackStats) {
    if (!PackHas(lowered, s.name)) continue;
    std::string body;
    for (int k = 0; k < 6; k++) {
      if (s.stat[k] >= 0) body += std::string(body.empty() ? "" : ", ") + "\"basisStatus[0]." + kStatField[k] + "\": " + std::to_string(s.stat[k]);
    }
    rows += std::string(rows.empty() ? "" : ",\n") + "  \"" + s.name + "\": {" + body + "}";
    pack++;
  }
  if (rows.empty()) return;
  out.push_back(File("base_stats", " \"pokemon\": {\n" + rows + "\n }",
                     "base stats of weak Pokemon raised (Pokemon Grand Colosseum's list for the disc's Pokemon, the port's own for Gen 4-7)"));
  std::fprintf(stderr, "[harder] base stats: %d of the disc's Pokemon and %d of the Gen 4-7 packs' changed\n", disc, pack);
}

void MakeTrainerTeams(const em::DataCatalog& catalog, const em::EntryReader& read, bool randomized, std::vector<em::DataModFile>& out) {
  Table mons, species, shadows;
  if (!Load(catalog, read, "story_pokemon", mons) || !Load(catalog, read, "pokemon_data", species)) {
    std::fprintf(stderr, "[harder] the story trainers' Pokemon could not be read: teams stay as they are\n");
    return;
  }
  std::set<uint32_t> shadowRows;
  if (Load(catalog, read, "darkpokemon_shadow", shadows)) {
    for (uint32_t i = 0; i < shadows.t->count; i++) {
      if (const uint32_t row = shadows.Get(i, "deckPokemonID"); row != 0) shadowRows.insert(row);
    }
  }
  std::string rows;
  int n = 0, items = 0, natures = 0;
  for (uint32_t r = 1; r < mons.t->count; r++) {
    const uint32_t sp = mons.Get(r, "pokemonID");
    const int level = static_cast<int>(mons.Get(r, "level"));
    // A Shadow Pokemon's row is also the Pokemon you snag: it keeps the disc's values.
    if (sp == 0 || level == 0 || shadowRows.count(r) != 0) continue;
    const int iv = std::min(31, (level * 31 + 25) / 50);
    int ivs[6], evs[6] = {0, 0, 0, 0, 0, 0};
    std::fill(ivs, ivs + 6, iv);
    const int total = std::min(508, level * 10) / 4 * 4;
    std::string body = "\"statusRnd\": " + List(ivs, 6);
    if (randomized || sp >= species.t->count) {
      // The randomizer picks other Pokemon this start: their strengths aren't known here, so the effort is spread evenly.
      for (int k = 0; k < 6; k++) evs[k] = total / 6 / 4 * 4;
      body += ", \"statusEffort\": " + List(evs, 6);
    } else {
      int base[6];
      for (int k = 0; k < 6; k++) base[k] = static_cast<int>(species.Get(sp, "basisStatus", static_cast<uint32_t>(k)));
      const bool physical = base[1] >= base[3];
      const int attack = physical ? 1 : 3;
      const bool fast = base[5] >= 80;
      const int second = base[5] >= 70 ? 5 : 0;
      const int third = second == 0 ? (base[2] >= base[4] ? 2 : 4) : 0;
      int left = total;
      for (int k : {attack, second, third}) {
        const int put = std::min(252, left);
        evs[k] += put;
        left -= put;
      }
      body += ", \"statusEffort\": " + List(evs, 6);
      if (NeutralNature(mons.Get(r, "seikakuID"))) {
        const int nature = physical ? (fast ? kJolly : kAdamant) : (fast ? kTimid : kModest);
        body += ", \"seikakuID\": " + std::to_string(nature);
        natures++;
      }
      if (mons.Get(r, "holdItem") == 0) {
        uint16_t item = 0;
        const uint32_t type1 = species.Get(sp, "zokuseiDataId", 0), type2 = species.Get(sp, "zokuseiDataId", 1);
        const uint32_t type = type1 == 0 && type2 < 18 && type2 != 9 ? type2 : type1;
        if (level < 20) {
          item = kOranBerry;
        } else if (base[0] + base[2] + base[4] >= 270) {
          item = kLeftovers;
        } else if (r % 4 == 0) {
          item = kSitrusBerry;
        } else if (type < 18) {
          item = kTypeItem[type];
        }
        if (item != 0) {
          body += ", \"holdItem\": " + std::to_string(item);
          items++;
        }
      }
    }
    rows += std::string(rows.empty() ? "" : ",\n") + "  \"#" + std::to_string(r) + "\": {" + body + "}";
    n++;
  }
  if (rows.empty()) return;
  out.push_back(File("trainer_teams", " \"story_pokemon\": {\n" + rows + "\n }",
                     "the story trainers' Pokemon get individual and effort values, a nature and an item"));
  std::fprintf(stderr, "[harder] tougher teams: %d story trainer Pokemon (%zu Shadow Pokemon rows left alone), %d natures, %d items%s\n", n,
               shadowRows.size(), natures, items, randomized ? " (randomizer on: only individual and effort values)" : "");
}

bool Live() { return !xd::online::Active(); }

}

namespace xd::hard {

void ReadSettings(const char* why) {
  sRead = true;
  sTrainerAi = sFoeReverse = sScaledExp = sBaseStats = sTrainerTeams = false;
  sLayer.clear();
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return;
  const es::Registry& r = es::Global();
  if (r.IsOriginal()) return;
  const auto on = [&](const char* id) {
    const es::BoolSetting s = r.Bool(id);
    return s.Valid() && s.Get();
  };
  const bool any = on(kTrainerAi) || on(kFoeReverse) || on(kScaledExp) || on(kBaseStats) || on(kTrainerTeams);
  if (xd::xg::On()) {
    if (any) std::fprintf(stderr, "[harder] %s: Pokemon XG has its own trainers, rules and stats: the Harder settings are off on it\n", why);
    return;
  }
  sTrainerAi = on(kTrainerAi);
  sFoeReverse = on(kFoeReverse);
  sScaledExp = on(kScaledExp);
  sBaseStats = on(kBaseStats);
  sTrainerTeams = on(kTrainerTeams);
  std::string list;
  const auto add = [&](bool b, const char* what) {
    if (b) list += (list.empty() ? "" : ", ") + std::string(what);
  };
  add(sTrainerAi, "smarter trainers");
  add(sFoeReverse, "foes' Reverse Mode");
  add(sScaledExp, "scaled experience");
  add(sBaseStats, "base stats");
  add(sTrainerTeams, "tougher teams");
  if (!list.empty()) std::fprintf(stderr, "[harder] %s: %s\n", why, list.c_str());
  if (sTrainerAi || sBaseStats || sTrainerTeams) {
    std::string data;
    if (sTrainerAi) data += "trainer AI";
    if (sTrainerTeams) data += std::string(data.empty() ? "" : ", ") + "trainer teams";
    if (sBaseStats) data += std::string(data.empty() ? "" : ", ") + "base stats";
    sLayer = " > Harder (" + data + ")";
  }
}

bool TrainerAi() { return sTrainerAi; }
bool FoeReverse() { return sFoeReverse && Live(); }
bool ScaledExp() { return sScaledExp && Live(); }
bool BaseStats() { return sBaseStats; }
bool TrainerTeams() { return sTrainerTeams; }
bool WantsData() { return sTrainerAi || sBaseStats || sTrainerTeams; }
std::string LayerText() { return sLayer; }

bool Generate(const em::DataCatalog& catalog, const em::EntryReader& read, const std::vector<em::DataModFile>& packs, bool randomized,
              std::vector<em::DataModFile>& out, std::string& error) {
  (void)error;
  const size_t first = out.size();
  if (sTrainerAi) MakeTrainerAi(catalog, read, out);
  if (sTrainerTeams) MakeTrainerTeams(catalog, read, randomized, out);
  if (sBaseStats) MakeBaseStats(packs, out);
  // XD_HARD_DUMP=<folder>: the made files are written there too (to look at them, or to try them with xd_data_mods).
  if (const char* dump = std::getenv("XD_HARD_DUMP"); dump != nullptr && dump[0] != '\0') {
    for (size_t i = first; i < out.size(); i++) {
      const std::string path = std::string(dump) + "/" + out[i].label.substr(out[i].label.find('/') + 1);
      if (std::FILE* f = std::fopen(path.c_str(), "wb")) {
        std::fwrite(out[i].text.data(), 1, out[i].text.size(), f);
        std::fclose(f);
      }
    }
  }
  return true;
}

// A Pokemon keeps the stats it was given until it grows a level, so with the stronger base stats your party is worked
// out again now and then outside battles (only a Pokemon whose numbers really change is touched; its lost HP stay lost).
// Shadow Pokemon are left until they are purified.
void Frame() {
  static int calm = 0, told = 0;
  // XD_HARD_CHECK=<species,...> (tests): in the first battle, what the game reads from its trainer AI table and the
  // base stats of those species.
  static bool checked = false;
  static int inFight = 0;
  inFight = fightIsFight() != 0 ? inFight + 1 : 0;
  if (!checked && inFight == 600 && std::getenv("XD_HARD_CHECK") != nullptr) {
    checked = true;
    std::fprintf(stderr, "[harder] check: the deck in use has %u trainers; trainer 17 uses AI row %u\n", deckGetTrainerSize(),
                 fightTrainerDB_GetAiDataId(17));
    for (uint16_t id : {2, 17, 20, 100, 199, 232}) {
      std::fprintf(stderr, "[harder] check: story AI %u works out damage %u, switch rate %u\n", id, fightTrainerAiDB_GetWazaDamageFlag(id),
                   fightTrainerAiDB_GetIrekaeValue(id));
    }
    for (const char* p = std::getenv("XD_HARD_CHECK"); *p != '\0';) {
      char* end = nullptr;
      const unsigned long sp = std::strtoul(p, &end, 10);
      if (end == p) break;
      if (sp != 0) {
        const uint16_t s = static_cast<uint16_t>(sp);
        std::fprintf(stderr, "[harder] check: species %u base stats %u/%u/%u/%u/%u/%u\n", s, pokemonDB_GetBasisMaxHp(s), pokemonDB_GetBasisPhyAtk(s),
                     pokemonDB_GetBasisPhyDef(s), pokemonDB_GetBasisSpeAtk(s), pokemonDB_GetBasisSpeDef(s), pokemonDB_GetBasisNimbleness(s));
      }
      p = *end == ',' ? end + 1 : end;
    }
  }
  if (!sBaseStats) return;
  if (fightIsFight() != 0 || floordata == nullptr || GSfloorGetCurrent() == 0) {
    calm = 0;
    return;
  }
  if (++calm % 120 != 1) return;
  for (uint16_t slot = 0; slot < 6; slot++) {
    void* p = reinterpret_cast<void*>(heroGetStatus(nullptr, 3, slot));
    if (p == nullptr || pokemonBiosGetPokemonDataId(p) == 0) break;
    if (pokemonIsDarkPokemon(p) != 0) continue;
    const int32_t hp = pokemon_GetHp(p), maxHp = pokemon_GetMaxHp(p);
    pokemonResetBasisStatus(p);
    const int32_t newMax = pokemon_GetMaxHp(p);
    if (hp > 0) pokemon_SetHp(p, static_cast<uint16_t>(std::max(1, std::min(newMax, hp + (newMax - maxHp)))));
    if (newMax != maxHp && told++ < 12) {
      std::fprintf(stderr, "[harder] base stats: party Pokemon %u (species %u) worked out again, most HP %d -> %d\n", slot + 1,
                   pokemonBiosGetPokemonDataId(p), maxHp, newMax);
    }
  }
}

int ReverseModeFor(void* fop) {
  if (!FoeReverse()) return -1;
  static int told = 0;
  if (fop != nullptr && told < 6 && std::getenv("XD_HARD_CHECK") != nullptr && fightOutPokemonIsGcHeroFightOutPokemon(fop) == 0) {
    void* p = fightOutPokemonGetPokemonPtr(fop);
    if (p != nullptr && pokemonIsDarkPokemon(p) != 0) {
      told++;
      std::fprintf(stderr, "[harder] check: a foe's Shadow Pokemon (species %u) may go into Reverse Mode: %u%% this turn\n",
                   pokemonBiosGetPokemonDataId(p), pokemonGetDarkPokemonHyperJoutaiKakuritu(p));
    }
  }
  return 1;
}

uint16_t ReversePower(void* attacker, uint16_t waza, uint16_t power) {
  if (!FoeReverse() || attacker == nullptr || fightOutPokemonIsJoutaiDataId(attacker, kReverseMode) != 1) return power;
  const int base = power != 0 ? power : wazaDB_GetIryoku(waza);
  if (base <= 1) return power;
  static int told = 0;
  if (told++ < 8) std::fprintf(stderr, "[harder] Reverse Mode: move %u power %d -> %d\n", waza, base, base * 13 / 10);
  return static_cast<uint16_t>(std::min(65535, base * 13 / 10));
}

}

extern "C" {

int PortXD_ScaledExpOn(void) { return xd::hard::ScaledExp() ? 1 : 0; }

// Reverse Mode's own damage each turn, as a fraction of the most HP: 1/16 in XD, 1/8 in XG (and here with the foes'
// Reverse Mode on).
int PortXD_ReverseResidualDiv(void) { return xd::hard::FoeReverse() ? 8 : 16; }

}
