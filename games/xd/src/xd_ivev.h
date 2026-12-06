#ifndef XD_IVEV_H
#define XD_IVEV_H

// The IV/EV page of the summary (ivev_page.cpp) and the changes it makes that only count from the next level-up on
// (ivev_pending.cpp). Stat order everywhere: 0 HP, 1 Attack, 2 Defense, 3 Sp. Atk, 4 Sp. Def, 5 Speed.

#include <cstdint>

namespace xd::ivev {

constexpr int kStats = 6;
// The newest generation's rules (Gen 9): IVs 0-31, at most 252 EVs in one stat and 510 in all.
constexpr int kMaxIv = 31;
constexpr int kMaxEv = 252;
constexpr int kMaxEvTotal = 510;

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
// Puts back the values the stats are built on and forgets what was waiting.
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
