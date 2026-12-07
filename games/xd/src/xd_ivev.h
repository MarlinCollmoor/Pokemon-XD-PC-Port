#ifndef XD_IVEV_H
#define XD_IVEV_H

// The IV/EV page of the summary (ivev_page.cpp) and the changes it makes that only count from the next level-up on
// (ivev_pending.cpp). Stat order everywhere: 0 HP, 1 Attack, 2 Defense, 3 Sp. Atk, 4 Sp. Def, 5 Speed.

#include <cstdint>
#include <string>

namespace xd::ivev {

constexpr int kStats = 6;
// The newest generation's rules (Gen 9): IVs 0-31, at most 252 EVs in one stat and 510 in all.
constexpr int kMaxIv = 31;
constexpr int kMaxEv = 252;
constexpr int kMaxEvTotal = 510;
constexpr int kNatures = 25;  // the nature is the personality value mod 25

struct Values {
  uint8_t iv[kStats] = {};
  uint16_t ev[kStats] = {};
};

// The Pokemon's IVs and EVs as they are now.
Values Read(void* pokemon);
// The IVs and EVs its stats are still built on: what the page changed is taken off again until the next level-up.
Values Applied(void* pokemon);
// The page changed something that waits for the next level-up.
bool Pending(void* pokemon);
// Sets one IV (ev false) or EV (ev true); what the page changes waits for the next level-up.
void Set(void* pokemon, int stat, bool ev, int value);
// Its nature now (what the summary shows).
int Nature(void* pokemon);
// The nature its stats are still built on when the page changed it and that waits for the next level-up, else -1.
int HeldNature(void* pokemon);
// Gives it this nature: a new personality value with the same gender, shininess and Wurmple branch. The stats keep the old
// nature until the next level-up. False when it has that nature already or no such value exists.
bool SetNature(void* pokemon, int nature);
// A nature's name (0 Hardy .. 24 Quirky), translated.
std::string NatureName(int nature);
// Puts back the values (and the nature) the stats are built on and forgets what was waiting.
void Revert(void* pokemon);
// The level the Pokemon's experience points make (what a level-up is measured against).
int ExpLevel(void* pokemon);
// Its stats worked out at its level with the IVs and EVs it has now (what the next level-up builds on).
bool StatsWithNewValues(void* pokemon, uint16_t out[kStats]);
// The species' base stats (with the Harder base stats or a pack's rows where those are on).
void BaseStats(void* pokemon, uint16_t out[kStats]);

// The page is on (setting or editor cheat), not in the Original preset.
bool PageOn();
// Editing is allowed by the cheat.
bool EditorOn();
// Gen 9 limits for EVs gained in battle (page or editor on).
bool GenRulesOn();

void RegisterSaveExt();
void NewPlaythrough();

}

#endif
