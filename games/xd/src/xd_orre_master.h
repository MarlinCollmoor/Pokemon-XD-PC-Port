#ifndef XD_ORRE_MASTER_H
#define XD_ORRE_MASTER_H

// The Orre Colosseum's Master rank (orre_master.cpp): once all seven challenges of the Orre Colosseum are won, the
// setting gameplay.orre_master gives each challenge four new trainers with near-strongest teams (Mega Evolution as
// they come in, Primal Groudon and Kyogre, Mega Mewtwo and Mega Rayquaza in the last battle). The trainers, their
// Pokemon and the battles are rows added to the game's data at start (a built-in layer, so it works with a save made
// before it); the Colosseum's script still asks for its own battles (87 to 114) and the port hands it the Master
// battle of the same place while the setting is on. Not on Pokemon XG (it takes no new battles) and not online.

#include <data_mods.h>
#include <mods.h>

#include <cstdint>
#include <string>
#include <vector>

namespace xd::orre {

inline constexpr const char* kMaster = "gameplay.orre_master";
inline constexpr const char* kTwoMegas = "gameplay.orre_master_two_megas";

// At start (mods_boot.cpp), after the Gen 5-7 pack is known: can the Master rows be made this start?
void Prepare();
bool WantsData();
// The data file with the Master trainers, their Pokemon and the 28 battles.
bool Generate(const engine::mods::DataCatalog& catalog, std::vector<engine::mods::DataModFile>& out, std::string& error);

// The battle row is one of the Master battles.
bool MasterBattle(unsigned battle);
// The Colosseum's script asks for battle `battle`: the battle that is fought (the Master one while it is on).
uint16_t Remap(uint16_t battle);
// The game has built a trainer's team (for the Colosseum's preview or for the battle): in a Master battle every foe
// Pokemon is set to level 80, or to your highest level when that is higher.
void AfterTrainerBuilt(uint16_t trainer, void* hero, uint16_t encountId);

// In the battle now: how many Mega Evolutions your side may use (2 in Master battles with the setting
// gameplay.orre_master_two_megas, else 1), and whether a foe holding its Mega Stone Mega Evolves as it comes in
// (Master battles; those don't count against the foe's one Mega).
int PlayerMegas();
bool FoeMegaOnEntry();

}

#endif
