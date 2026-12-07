// gameplay.orre_legendaries: legendary Pokemon may enter the Orre Colosseum.
//
// The game has no rule table for this: the map scripts ask Hero::getLegendPokemonSize (script command: hero class
// 0x2B, function 0x35) and refuse a party that has any. On the US disc two places ask (xd_disc_list --find 092B0035):
// Mt. Battle's maps (D2_*) and D7_out, the Citadark Isle map with the Orre Colosseum (floor 0x59). The snapshot's
// Hero::getLegendPokemonSize is renamed in games/xd/CMakeLists.txt; this one counts the same way, but on the Orre
// Colosseum's floor with the setting on it answers 0. Mt. Battle keeps its rule.

#include <dolphin/types.h>
#include <game/pxdvs/app/hero/hero.hpp>
#include <game/pxdvs/app/pokemon/pokemon.hpp>

#include <settings.h>

#include <cstdio>

extern "C" s32 GSfloorGetCurrent(void);

namespace {
constexpr s32 kOrreColosseumFloor = 0x59;
}

u32 Hero::getLegendPokemonSize() const {
  u32 count = 0;
  for (s32 slot = 0; slot < 6; slot++) {
    const Pokemon* p = getPokemon(slot);
    if (p != nullptr && p->checkValid() && p->isLegend()) count++;
  }
  std::fprintf(stderr, "[DBG legend] count %u floor 0x%X\n", count, GSfloorGetCurrent());
  static engine::settings::BoolSetting allowed = engine::settings::Global().Bool("gameplay.orre_legendaries");
  if (count != 0 && GSfloorGetCurrent() == kOrreColosseumFloor && allowed.Get()) {
    std::fprintf(stderr, "[orre master] %u legendary Pokemon in the party: allowed in the Orre Colosseum (gameplay.orre_legendaries)\n", count);
    return 0;
  }
  return count;
}
