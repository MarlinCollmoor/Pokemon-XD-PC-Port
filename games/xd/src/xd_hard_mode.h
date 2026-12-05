#ifndef XD_HARD_MODE_H
#define XD_HARD_MODE_H

// The "Harder" gameplay settings: ideas taken from Pokemon XG (smarter trainers, foes' Shadow Pokemon going into
// Reverse Mode, experience scaled by level) and from Pokemon Grand Colosseum (base stats of weak Pokemon raised), plus
// tougher trainer teams. Plain settings, read when the game starts, so they work with any save (one made before
// them included). Off in Original, on Pokemon XG (it has its own) and in online battles.

#include <data_mods.h>
#include <mods.h>

#include <cstdint>
#include <string>
#include <vector>

namespace xd::hard {

inline constexpr const char* kTrainerAi = "gameplay.hard_trainer_ai";
inline constexpr const char* kFoeReverse = "gameplay.hard_foe_reverse_mode";
inline constexpr const char* kScaledExp = "gameplay.hard_scaled_exp";
inline constexpr const char* kBaseStats = "gameplay.hard_base_stats";
inline constexpr const char* kTrainerTeams = "gameplay.hard_trainer_teams";

// Reads the settings once at start (mods_boot.cpp); later changes wait for the next start, like the data they make.
void ReadSettings(const char* why);

bool TrainerAi();
bool FoeReverse();
bool ScaledExp();
bool BaseStats();
bool TrainerTeams();

// Any of the settings that change game data (trainer AI, base stats, trainer teams) is on.
bool WantsData();
// The data files for them, made from the disc's own tables. packs: the Gen 4-7 pack files of this start (their
// Pokemon get base stats by name); randomized: the randomizer changes the trainers' Pokemon this start.
bool Generate(const engine::mods::DataCatalog& catalog, const engine::mods::EntryReader& read,
              const std::vector<engine::mods::DataModFile>& packs, bool randomized,
              std::vector<engine::mods::DataModFile>& out, std::string& error);
// " > Harder (...)" for the log line of the built-in layers, or empty.
std::string LayerText();

// Each frame (playthrough.cpp): with the stronger base stats, the party's stats are worked out again outside battles.
void Frame();

// Battle, outside online battles: may this Pokemon go into Reverse Mode? 1 = yes (every Shadow Pokemon with the foes'
// Reverse Mode on), -1 = the game's own rule (only yours).
int ReverseModeFor(void* fightOutPokemon);

// Battle: a move's power while its user is in Reverse Mode (x1.3, as in XG).
uint16_t ReversePower(void* attacker, uint16_t waza, uint16_t power);

}

#endif
