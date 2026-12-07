// Modern held items: see xd_held_items.h.
//
// - The rows: each item copies an item of the game with a matching bag look (Choice Specs and Choice Scarf copy Choice
//   Band, which keeps the game's own move lock; Focus Sash copies Focus Band, whose "endured thanks to its item" the
//   battle code turns on at full HP). The others get no effect of the game's own (itemSoubiDataId 0); everything they do
//   is in BattleJson.
// - The battle effects are the same building blocks the Gen 5-7 abilities use (damage_dealt, stat_mods, contact, hit,
//   hit_dealt, end_of_turn, switch_in), read for the Pokemon holding the item (mod_battle.cpp ItemOf). Three need code
//   of their own and are flags: "choice" (Specs and Scarf are not Choice Band's Attack x1.5), "focus_sash" and
//   "air_balloon" (Ground moves miss the holder, gen4_moves.cpp PortXD_Gen4TypeJoutai).

#include "xd_held_items.h"

#include "xd_added_rows.h"
#include "xd_gen57.h"
#include "xd_xg.h"

#include <settings.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace em = engine::mods;
namespace es = engine::settings;

namespace {

struct NewItem {
  const char* key;      // the row's name (the battle file and the Master teams name it)
  const char* copy;     // the game's item it starts from (bag pocket, look, sale price)
  int soubi;            // the game's own held effect: -1 keeps the copy's, 0 none
  const char* name;     // bag text
  const char* doc;
  int coupons;          // prize desk price
};

constexpr NewItem kItems[] = {
    {"Life Orb", "Shell Bell", 0, "LIFE ORB", "Moves hit 30%{00}harder, but each{00}hit costs HP.", 12000},
    {"Choice Specs", "Choice Band", -1, "CHOICE SPECS", "Boosts SP. ATK, but{00}only one move{00}can be used.", 12000},
    {"Choice Scarf", "Choice Band", -1, "CHOICE SCARF", "Boosts SPEED, but{00}only one move{00}can be used.", 12000},
    {"Focus Sash", "Focus Band", -1, "FOCUS SASH", "At full HP, the{00}holder survives a{00}KO hit. Used up.", 8000},
    {"Expert Belt", "Black Belt", 0, "EXPERT BELT", "Super effective{00}moves hit 20%{00}harder.", 8000},
    {"Muscle Band", "Black Belt", 0, "MUSCLE BAND", "Physical moves{00}hit 10% harder.", 6000},
    {"Wise Glasses", "TwistedSpoon", 0, "WISE GLASSES", "Special moves{00}hit 10% harder.", 6000},
    {"Weakness Policy", "White Herb", 0, "WEAKNESS POLICY", "A super effective{00}hit sharply raises{00}ATTACK and SP. ATK.", 8000},
    {"Rocky Helmet", "Hard Stone", 0, "ROCKY HELMET", "Hurts an attacker{00}that touches the{00}holder with a move.", 8000},
    {"Black Sludge", "Leftovers", 0, "BLACK SLUDGE", "Heals POISON types{00}each turn, hurts{00}any other holder.", 6000},
    {"Air Balloon", "Smoke Ball", 0, "AIR BALLOON", "The holder floats:{00}GROUND moves miss.{00}Pops when hit.", 6000},
};

constexpr const char* kBattleJson = R"json({
 "_note": "the port's modern held items (games/xd/src/held_items.cpp)",
 "held_items": {
  "Life Orb": {
   "damage_dealt": [{"when": "damaging_move", "mult": 1.3}],
   "hit_dealt": [{"hurt": 10, "target": "user", "message": "{name} lost some of its HP!"}]
  },
  "Choice Specs": {"choice": "spa", "stat_mods": [{"stat": "spa", "mult": 1.5}]},
  "Choice Scarf": {"choice": "spe", "stat_mods": [{"stat": "spe", "mult": 1.5}]},
  "Focus Sash": {"focus_sash": true},
  "Expert Belt": {"damage_dealt": [{"when": "super_effective", "mult": 1.2}]},
  "Muscle Band": {"damage_dealt": [{"when": "physical", "mult": 1.1}]},
  "Wise Glasses": {"damage_dealt": [{"when": "special", "mult": 1.1}]},
  "Weakness Policy": {
   "hit": [
    {"message": "{name}'s WEAKNESS POLICY activated!", "when": "super_effective_on_user"},
    {"stat": "atk", "stages": 2, "target": "user", "when": "super_effective_on_user"},
    {"stat": "spa", "stages": 2, "target": "user", "when": "super_effective_on_user"},
    {"remove_item": true, "target": "user", "when": "super_effective_on_user"}
   ]
  },
  "Rocky Helmet": {"contact": [{"hurt": 16.67, "target": "target", "message": "{name} was hurt by the ROCKY HELMET!"}]},
  "Black Sludge": {
   "end_of_turn": [
    {"heal": 6.25, "target": "user", "when": "user_type:poison", "message": "{name} restored a little HP using its BLACK SLUDGE!"},
    {"hurt": 12.5, "target": "user", "when": "!user_type:poison", "message": "{name} was hurt by its BLACK SLUDGE!"}
   ]
  },
  "Air Balloon": {
   "air_balloon": true,
   "switch_in": [{"message": "{name} floats in the air with its AIR BALLOON!"}],
   "hit": [{"remove_item": true, "target": "user", "when": "damaging_move", "message": "{name}'s AIR BALLOON popped!"}]
  }
 }
}
)json";

bool sWanted = false;
bool sMade = false;

std::string Quoted(const char* s) { return std::string("\"") + s + "\""; }

}  // namespace

namespace xd::helditems {

void Prepare() {
  sWanted = false;
  if (const char* o = std::getenv("XD_REQUIRE_ORIGINAL"); o != nullptr && std::strcmp(o, "1") == 0) return;
  if (es::Global().IsOriginal() || xd::xg::On()) return;
  if (!xd::gen57::Loaded()) return;
  sWanted = true;
}

bool WantsData() { return sWanted; }

bool Generate(const em::DataCatalog& catalog, std::vector<em::DataModFile>& out, std::string& error) {
  (void)catalog;
  (void)error;
  sMade = false;
  if (!sWanted) return true;
  std::string rows;
  for (const NewItem& it : kItems) {
    std::string row = "   " + Quoted(it.key) + ": {\"copy\": " + Quoted(it.copy) + ", \"text\": {\"name\": " + Quoted(it.name) + ", \"doc\": " +
                      Quoted(it.doc) + "}, \"coupon\": " + std::to_string(it.coupons);
    if (it.soubi >= 0) row += ", \"itemSoubiDataId\": " + std::to_string(it.soubi) + ", \"buff\": 0";
    if (std::strcmp(it.key, "Focus Sash") == 0) row += ", \"buff\": 0";
    rows += std::string(rows.empty() ? "" : ",\n") + row + "}";
  }
  em::DataModFile f;
  f.mod = "held-items";
  f.modName = "Modern held items";
  f.builtIn = true;
  f.label = "held_items/items.json";
  f.text = "{\n \"_note\": \"made by the port (games/xd/src/held_items.cpp): modern held items, added after every other item\",\n \"add\": {\n  \"items\": {\n" +
           rows + "\n  }\n }\n}\n";
  out.push_back(std::move(f));
  sMade = true;
  std::fprintf(stderr, "[held items] %zu items are added this start\n", sizeof(kItems) / sizeof(kItems[0]));
  return true;
}

bool Made() { return sMade; }

const char* BattleJson() { return kBattleJson; }

std::vector<uint16_t> ShopItems() {
  std::vector<uint16_t> ids;
  if (!sMade) return ids;
  for (const NewItem& it : kItems) {
    for (const em::AddedRow& r : xd::added::Rows()) {
      if (r.table == "item_data_prime" && r.key == it.key && r.mod == "held-items") {
        ids.push_back(static_cast<uint16_t>(r.id));
        break;
      }
    }
  }
  return ids;
}

}  // namespace xd::helditems
