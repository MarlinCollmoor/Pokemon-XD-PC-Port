#ifndef XD_HELD_ITEMS_H
#define XD_HELD_ITEMS_H

// Modern held items (held_items.cpp): Life Orb, Choice Specs, Choice Scarf, Focus Sash, Expert Belt, Muscle Band, Wise
// Glasses, Weakness Policy, Rocky Helmet, Black Sludge and Air Balloon. Item rows added at start (a built-in layer, after
// every other item so no item number moves), their battle effects as a "held_items" definition (mod_battle.cpp reads
// it like a battle file of a mod), and the prize desk's HELD ITEMS page (forms_shop.cpp). They come with the Gen 5-7 pack
// (its battle effects run them); not on Pokemon XG or in Original.

#include <data_mods.h>
#include <mods.h>

#include <cstdint>
#include <string>
#include <vector>

namespace xd::helditems {

// At start (mods_boot.cpp), after the Gen 5-7 pack is known.
void Prepare();
bool WantsData();
// The data file that adds the item rows.
bool Generate(const engine::mods::DataCatalog& catalog, std::vector<engine::mods::DataModFile>& out, std::string& error);
// The rows were added this start, so BattleJson's names are items.
bool Made();
// The items' battle effects, in the battle file format ("held_items").
const char* BattleJson();
// The item numbers for the prize desk, in the order of the page.
std::vector<uint16_t> ShopItems();

}

#endif
