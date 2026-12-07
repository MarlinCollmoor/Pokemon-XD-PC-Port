// The Orre Colosseum's Master rank: see xd_orre_master.h.
//
// How it fits into the game:
// - At start a built-in data file adds 168 Pokemon rows and 28 trainers to the Colosseum deck (each trainer a copy of
//   the Orre Colosseum trainer of the same place: name, look, words) and 28 battles (copies of battles 87 to 114 that
//   name the new trainers). Trainer decks and battles are not numbers a save keeps, so this works with any save.
// - The Colosseum's script opens each round with menuOrreColosseum(battle) (the team preview, then the fight). The
//   port's menuOrreColosseum passes the Master battle of the same place on while gameplay.orre_master is on and the
//   seven challenges are won; the script never knows, and its own prizes and flags work as before.
// - The game builds a trainer's team twice (preview and battle), both times through fightTrainerCreateFightTrainer-
//   DataIdToHero (script_teams.cpp), which calls AfterTrainerBuilt: the Master team is set to level 80, or to your
//   highest level when that is higher (the game's own rule for these battles only goes up to your highest level).
// - forms_battle.cpp asks PlayerMegas and FoeMegaOnEntry: in Master battles a foe holding its Mega Stone (or Rayquaza
//   knowing Dragon Ascent) Mega Evolves as it comes in, like a Primal, and your side may Mega Evolve twice with
//   gameplay.orre_master_two_megas.

#include "xd_orre_master.h"

#include "online_battle.h"
#include "xd_added_rows.h"
#include "xd_battles_won.h"
#include "xd_gen57.h"
#include "xd_xg.h"

#include <settings.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

extern "C" {
uint32_t GSflagGet(uint32_t id);
void* savedataGetStatus(int32_t, int32_t);
void* heroBiosGetPokemonPtr(void* hero, uint16_t index);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
uint8_t pokemon_GetLevel(void* pokemon);
void pokemon_SetLevel(void* pokemon, uint8_t level);
uint32_t pokemonGetLevelToExp(void* pokemon, uint8_t level);
void pokemon_SetExp(void* pokemon, uint32_t exp);
void pokemonResetBasisStatus(void* pokemon);
uint16_t fightGetFightEncountDataId(void);
uint8_t fightIsFight(void);
void* fightEncountDataBiosGetPtr(uint16_t id);
uint16_t fightEncountDataBiosGetFightTrainerDataId(void* data, uint8_t index);
void PortXD_RealMenuOrreColosseum(uint16_t battle);
}

namespace em = engine::mods;
namespace es = engine::settings;

namespace {

// The Orre Colosseum on the US disc: battles 87 to 114 (challenge c, round r = 87 + 4c + r), trainers 41 to 68 of
// the Colosseum deck (69 trainers), the round-4 battles 90, 94 ... 114.
constexpr uint16_t kFirstBattle = 87, kLastBattle = 114, kFirstTrainer = 41;
constexpr uint32_t kDiscTrainers = 69;
// The row the Master Pokemon copy (O74's Latios: a level 60 attacker with a full friendship) and the AI they get (O74's).
constexpr uint32_t kCopyPokemon = 313, kMasterAi = 24;
constexpr int kMinLevel = 80;
// Flag set by the Colosseum's script once the Orre Colosseum is won (speedrun.cpp's checklist uses it).
constexpr uint32_t kOrreWonFlag = 1858;

enum Evs : uint8_t { kAtk, kSpa, kBulkAtk, kBulkSpa, kPhysWall, kSpecWall, kMixed };
// HP, Attack, Defense, Sp. Atk, Sp. Def, Speed.
constexpr uint8_t kEvSets[][6] = {
    {4, 252, 0, 0, 0, 252}, {4, 0, 0, 252, 0, 252}, {252, 252, 4, 0, 0, 0}, {252, 0, 4, 252, 0, 0},
    {252, 0, 252, 0, 4, 0}, {252, 0, 4, 0, 252, 0}, {4, 128, 0, 128, 0, 248},
};
enum Flags : uint8_t { kKey = 1, kSlow = 2 };

struct MasterMon {
  const char* species;
  const char* item;
  const char* nature;
  uint8_t ability;
  const char* moves[4];
  uint8_t evs;
  uint8_t flags;
};
struct MasterTrainer {
  const char* name;
  MasterMon mons[6];
};

#include "orre_master_teams.inc"

constexpr size_t kTrainers = sizeof(kMasterTrainers) / sizeof(kMasterTrainers[0]);
static_assert(kTrainers == kLastBattle - kFirstBattle + 1, "one Master trainer for each battle of the Orre Colosseum");

bool sWanted = false;

bool SettingOn(const char* id) {
  const es::BoolSetting s = es::Global().Bool(id);
  return s.Valid() && s.Get();
}

std::string BattleKey(size_t i) { return "orre_master_battle_" + std::to_string(kFirstBattle + i); }
std::string TrainerKey(size_t i) { return std::string("orre_master_") + kMasterTrainers[i].name; }
std::string MonKey(size_t i, size_t j) { return TrainerKey(i) + "_" + std::to_string(j + 1); }

std::string Quoted(const char* s) { return std::string("\"") + s + "\""; }

std::string List(const uint8_t* v, size_t n) {
  std::string s = "[";
  for (size_t i = 0; i < n; i++) s += (i ? ", " : "") + std::to_string(v[i]);
  return s + "]";
}

// The ids the added rows got this start (0 = not there), from the rows the mods loader added.
struct Ids {
  const void* rowsSeen = nullptr;
  size_t countSeen = 0;
  uint32_t battle[kTrainers] = {};
  uint32_t trainer[kTrainers] = {};
  std::set<uint32_t> battles;
};
Ids sIds;

const Ids& CurrentIds() {
  const auto& rows = xd::added::Rows();
  if (sIds.rowsSeen == rows.data() && sIds.countSeen == rows.size()) return sIds;
  sIds = Ids{};
  sIds.rowsSeen = rows.data(), sIds.countSeen = rows.size();
  for (size_t i = 0; i < kTrainers; i++) {
    const std::string bk = BattleKey(i), tk = TrainerKey(i);
    for (const em::AddedRow& r : rows) {
      if (r.table == "fight_encount_data" && r.key == bk) sIds.battle[i] = r.id;
      if (r.table == "colosseum_trainers" && r.key == tk) sIds.trainer[i] = r.id;
    }
    if (sIds.battle[i] != 0) sIds.battles.insert(sIds.battle[i]);
  }
  if (!sIds.battles.empty()) {
    std::fprintf(stderr, "[orre master] Master battles %u to %u (trainers %u to %u of the Colosseum deck)\n", sIds.battle[0],
                 sIds.battle[kTrainers - 1], sIds.trainer[0], sIds.trainer[kTrainers - 1]);
  }
  return sIds;
}

bool Unlocked() {
  if (const char* e = std::getenv("XD_ORRE_MASTER_UNLOCK"); e != nullptr && e[0] == '1') return true;
  if (GSflagGet(kOrreWonFlag) != 0) return true;
  for (unsigned b = kFirstBattle + 3; b <= kLastBattle; b += 4) {
    if (!xd::battles::Won(b)) return false;
  }
  return true;
}

uint8_t HighestPartyLevel() {
  void* player = savedataGetStatus(0, 2);
  uint8_t top = 0;
  if (player == nullptr) return 0;
  for (uint16_t i = 0; i < 6; i++) {
    void* p = heroBiosGetPokemonPtr(player, i);
    if (p != nullptr && pokemonBiosGetPokemonDataId(p) != 0) top = std::max(top, pokemon_GetLevel(p));
  }
  return top;
}

}  // namespace

namespace xd::orre {

void Prepare() {
  sWanted = false;
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return;
  if (es::Global().IsOriginal()) return;
  if (const char* why = xd::xg::Off(xd::xg::Feature::DataAddRows)) {
    std::fprintf(stderr, "[orre master] not on Pokemon XG: %s\n", why);
    return;
  }
  if (!xd::gen57::Loaded()) {
    std::fprintf(stderr, "[orre master] the Master rank needs the Gen 5-7 pack (its Pokemon, Mega Stones and Orbs): not made this start\n");
    return;
  }
  sWanted = true;
}

bool WantsData() { return sWanted; }

bool Generate(const em::DataCatalog& catalog, std::vector<em::DataModFile>& out, std::string& error) {
  (void)error;
  if (!sWanted) return true;
  const em::DataTable* trainers = catalog.FindTable("colosseum_trainers");
  const em::DataTable* mons = catalog.FindTable("colosseum_pokemon");
  const em::DataTable* battles = catalog.FindTable("fight_encount_data");
  if (trainers == nullptr || mons == nullptr || battles == nullptr || trainers->count != kDiscTrainers || mons->count <= kCopyPokemon ||
      battles->count <= kLastBattle) {
    std::fprintf(stderr, "[orre master] this disc's Colosseum deck or battle table is not the US game's: no Master rank this start\n");
    return true;
  }
  std::string monRows, trainerRows, battleRows;
  for (size_t i = 0; i < kTrainers; i++) {
    const MasterTrainer& t = kMasterTrainers[i];
    std::string team;
    for (size_t j = 0; j < 6; j++) {
      const MasterMon& m = t.mons[j];
      uint8_t ivs[6] = {31, 31, 31, 31, 31, 31};
      if (m.flags & kSlow) ivs[5] = 0;
      std::string moves;
      for (int k = 0; k < 4; k++) moves += (k ? ", " : "") + Quoted(m.moves[k]);
      monRows += std::string(monRows.empty() ? "" : ",\n") + "   " + Quoted(MonKey(i, j).c_str()) + ": {\"copy\": " +
                 std::to_string(kCopyPokemon) + ", \"pokemonID\": " + Quoted(m.species) + ", \"level\": " + std::to_string(kMinLevel) +
                 ", \"holdItem\": " + Quoted(m.item) + ", \"seikakuID\": " + Quoted(m.nature) +
                 ", \"tokuseiFlag\": " + std::to_string(m.ability) + ", \"keyPlayer\": " + ((m.flags & kKey) ? "1" : "0") +
                 ", \"comboPartnerAll\": 0, \"randomSetting\": 0, \"friendLevel\": 255, \"statusRnd\": " + List(ivs, 6) +
                 ", \"statusEffort\": " + List(kEvSets[m.evs], 6) + ", \"wazaID\": [" + moves + "]}";
      team += (j ? ", " : "") + Quoted(MonKey(i, j).c_str());
    }
    trainerRows += std::string(trainerRows.empty() ? "" : ",\n") + "   " + Quoted(TrainerKey(i).c_str()) + ": {\"copy\": " +
                   std::to_string(kFirstTrainer + i) + ", \"pokemonDataID\": [" + team + "], \"aiID\": " + std::to_string(kMasterAi) +
                   ", \"comboID\": [0, 0, 0, 0], \"comboActive\": [0, 0, 0, 0]}";
    // The battle names its trainer by number: the deck's trainers come first, then the added ones in this order.
    battleRows += std::string(battleRows.empty() ? "" : ",\n") + "   " + Quoted(BattleKey(i).c_str()) + ": {\"copy\": " +
                  std::to_string(kFirstBattle + i) + ", \"trainerId\": [null, " + std::to_string(kDiscTrainers + i) + "]}";
  }
  em::DataModFile f;
  f.mod = "orre-master";
  f.modName = "Orre Colosseum Master rank";
  f.builtIn = true;
  f.label = "orre_master/master_rank.json";
  f.text = "{\n \"_note\": \"made by the port (games/xd/src/orre_master.cpp): the Orre Colosseum's Master rank, 28 trainers and their "
           "battles\",\n \"add\": {\n  \"colosseum_pokemon\": {\n" +
           monRows + "\n  },\n  \"colosseum_trainers\": {\n" + trainerRows + "\n  },\n  \"battles\": {\n" + battleRows + "\n  }\n }\n}\n";
  // XD_ORRE_MASTER_DUMP=<file>: the made file is written there too (to look at it, or to try it with xd_data_mods).
  if (const char* dump = std::getenv("XD_ORRE_MASTER_DUMP"); dump != nullptr && dump[0] != '\0') {
    if (std::FILE* d = std::fopen(dump, "wb")) {
      std::fwrite(f.text.data(), 1, f.text.size(), d);
      std::fclose(d);
    }
  }
  out.push_back(std::move(f));
  std::fprintf(stderr, "[orre master] the Master rank's %zu trainers, %zu Pokemon and %zu battles are added this start\n", kTrainers,
               kTrainers * 6, kTrainers);
  return true;
}

bool MasterBattle(unsigned battle) { return battle != 0 && CurrentIds().battles.count(battle) != 0; }

uint16_t Remap(uint16_t battle) {
  if (battle < kFirstBattle || battle > kLastBattle || !SettingOn(kMaster) || xd::online::Active()) return battle;
  if (!Unlocked()) {
    std::fprintf(stderr, "[orre master] battle %u: the Master rank opens once all seven challenges of the Orre Colosseum are won\n", battle);
    return battle;
  }
  const size_t i = battle - kFirstBattle;
  const Ids& ids = CurrentIds();
  if (ids.battle[i] == 0 || ids.trainer[i] == 0) {
    std::fprintf(stderr, "[orre master] battle %u: no Master rows this start (Pokemon XG, no Gen 5-7 pack, or Original): the Colosseum's own battle\n",
                 battle);
    return battle;
  }
  void* row = fightEncountDataBiosGetPtr(static_cast<uint16_t>(ids.battle[i]));
  const uint16_t named = row != nullptr ? fightEncountDataBiosGetFightTrainerDataId(row, 1) : 0;
  if (named != ids.trainer[i]) {
    // Another mod added Colosseum trainers before these, so the numbers moved: the battle would field the wrong one.
    std::fprintf(stderr, "[orre master] battle %u: the Master battle %u names trainer %u, not the Master trainer %u: the Colosseum's own battle\n",
                 battle, ids.battle[i], named, ids.trainer[i]);
    return battle;
  }
  std::fprintf(stderr, "[orre master] battle %u (challenge %zu, round %zu) -> Master battle %u (trainer %u, %s)\n", battle, i / 4 + 1, i % 4 + 1,
               ids.battle[i], ids.trainer[i], kMasterTrainers[i].name);
  return static_cast<uint16_t>(ids.battle[i]);
}

void AfterTrainerBuilt(uint16_t trainer, void* hero, uint16_t encountId) {
  if (hero == nullptr || !MasterBattle(encountId)) return;
  const uint8_t top = HighestPartyLevel();
  const uint8_t level = static_cast<uint8_t>(std::min(100, std::max<int>(kMinLevel, top)));
  int n = 0;
  for (uint16_t i = 0; i < 6; i++) {
    void* p = heroBiosGetPokemonPtr(hero, i);
    if (p == nullptr || pokemonBiosGetPokemonDataId(p) == 0) continue;
    if (pokemon_GetLevel(p) != level) {
      pokemon_SetLevel(p, level);
      pokemon_SetExp(p, pokemonGetLevelToExp(p, level));
      pokemonResetBasisStatus(p);
    }
    n++;
  }
  std::fprintf(stderr, "[orre master] Master battle %u, trainer %u: %d Pokemon at level %u (your highest: %u)\n", encountId, trainer, n, level, top);
}

int PlayerMegas() {
  if (fightIsFight() == 0 || !SettingOn(kTwoMegas)) return 1;
  return MasterBattle(fightGetFightEncountDataId()) ? 2 : 1;
}

bool FoeMegaOnEntry() { return fightIsFight() != 0 && !xd::online::Active() && MasterBattle(fightGetFightEncountDataId()); }

}  // namespace xd::orre

// The Colosseum's script opens a round (objMenu case 0x48). menuOrreColosseum.cpp's own function is
// PortXD_RealMenuOrreColosseum (games/xd/CMakeLists.txt).
extern "C" void menuOrreColosseum(uint16_t battle) { PortXD_RealMenuOrreColosseum(xd::orre::Remap(battle)); }
