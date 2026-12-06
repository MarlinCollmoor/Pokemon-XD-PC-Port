// Reusable TMs (setting gameplay.reusable_tms): a TM stays in the bag after it teaches its move, as in Pokemon XG and
// the games from Black and White on. The game's own menuUseItemSkill (menuUseItem.cpp) is built as
// PortXD_RealUseItemSkill (games/xd/CMakeLists.txt); the TM case's item table points at this one, which calls it and
// then keeps the TM. HMs were never used up. Read each time a TM is used, so it works at once and on any save.
#include <settings.h>

#include <cstdint>
#include <cstdio>

extern "C" {
int32_t PortXD_RealUseItemSkill(uint32_t item, int32_t* consume);

int32_t menuUseItemSkill(uint32_t item, int32_t* consume) {
  const int32_t r = PortXD_RealUseItemSkill(item, consume);
  if (r != 0 || consume == nullptr || *consume == 0) return r;
  static engine::settings::BoolSetting setting = engine::settings::Global().Bool("gameplay.reusable_tms");
  if (setting.Valid() && setting.Get()) {
    *consume = 0;
    std::fprintf(stderr, "[tms] TM %u taught its move and stays in the bag (reusable TMs)\n", item);
  }
  return r;
}
}
