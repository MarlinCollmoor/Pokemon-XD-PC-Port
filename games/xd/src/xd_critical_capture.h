#ifndef XD_CRITICAL_CAPTURE_H
#define XD_CRITICAL_CAPTURE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace xd::catching {

bool RulesHave();
void OnBattleStart();
int BattleCount();
void SetReplayCount(int count);
int CaughtSpeciesNow();

void ThrowBegin(bool shadow);
// WS_BALL_THROW's final ball multiplier (tenths) and catch rate, for the catch chance log.
void OnBallRate(void* target, uint16_t ball, uint8_t catchRate, uint8_t rate);
uint32_t ShakeRand();
uint8_t ShakesShown(uint8_t mode, uint8_t shakes);
void AfterShakes(uint8_t mode);
void BeforeShakes(uint8_t mode);

void AppendTexts(std::vector<std::pair<uint32_t, std::string>>& texts);

}

#endif
