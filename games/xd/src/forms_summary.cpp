#include "xd_forms.h"

#include <imgui.h>
#include <port_imgui.h>
#include <i18n.h>
#include "ui_kit2.h"

#include <algorithm>
#include <atomic>
#include <cstdint>

extern "C" {
void menuModelLoadPokemon(void* model, void* pokemon);
void menuModelTerm(void* model);
uint16_t pokemonBiosGetPokemonDataId(void* pokemon);
void PortVideo_SetFrameDrawer(void (*draw)());
void PortMenu_PictureRect(float* x, float* y, float* scale);
float PortXD_GameTextWidth(const char* text, float scale);
void PortXD_GameText(float x, float y, const char* text, uint8_t r, uint8_t g, uint8_t b, uint8_t a, float scale);
}

namespace {
std::atomic<bool> sAlolan{false};

void Draw() {
  if (!sAlolan) return;
  float x0, y0, s;
  PortMenu_PictureRect(&x0, &y0, &s);
  ImDrawList* dl = port_imgui::Foreground();
  auto P = [&](float x, float y) { return ImVec2(x0 + x * s, y0 + y * s); };
  const char* text = engine::i18n::Tr("ALOLAN");
  const float scale = 0.62f;
  const float tw = PortXD_GameTextWidth(text, scale);
  const float x = 44.f, y = 282.f, w = tw + 26.f, h = std::max(18.f, w / 4.5f);
  xd::kit2::DrawPiece(dl, P(x, y), P(x + w, y + h), xd::kit2::Piece{0x17BF, 2, 41, 144, 32});
  PortXD_GameText(x + 13.f, y + 1.f, text, 255, 255, 255, 255, scale);
}
struct Register {
  Register() { PortVideo_SetFrameDrawer(&Draw); }
} sRegister;
}

extern "C" {
void* PortXD_SummaryFormPokemon(void* pokemon);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
uint32_t pokemonGetTokuseiDataId(void* pokemon);
}

namespace {
uint32_t sFormRow = 0, sBaseRow = 0;  // the form the summary shows right now, and the party's species
}

// Decomp menuPokemonStatus.cpp reads the Pokemon through these two (renamed in CMakeLists.txt). In a battle, a Mega or other
// battle form takes its species (types), stats and HP from the battler's copy (PortXD_SummaryFormPokemon); the rest
// (nickname, level, moves, memo, ribbons) stays the party's.
extern "C" uintptr_t PortXD_SummaryGetStatus(void* pokemon, int32_t id, int32_t kind, uint16_t index) {
  const bool formValue = kind == 0x6E || kind == 0x83 || (kind >= 0x87 && kind <= 0x8C);
  if (formValue) {
    void* shown = PortXD_SummaryFormPokemon(pokemon);
    if (kind == 0x6E) {
      sFormRow = shown != pokemon ? pokemonBiosGetPokemonDataId(shown) : 0;
      sBaseRow = pokemonBiosGetPokemonDataId(pokemon);
    }
    pokemon = shown;
  }
  // The species name on page 1 stays the party's, as in the newer games: "MEGA MANECTRIC" would also run into the gender sign.
  if (kind == 1 && pokemon == nullptr && sFormRow != 0 && static_cast<uint32_t>(id) == sFormRow) id = static_cast<int32_t>(sBaseRow);
  return pokemonGetStatus(pokemon, static_cast<uint16_t>(id), static_cast<uint16_t>(kind), index);
}

// The ability: a Mega's or Primal's own. A battle form (Zen Mode, Blade Forme...) keeps the ability it had.
extern "C" uint32_t PortXD_SummaryGetTokusei(void* pokemon) {
  void* shown = PortXD_SummaryFormPokemon(pokemon);
  if (shown != pokemon) {
    const uint32_t row = pokemonBiosGetPokemonDataId(shown);
    for (const auto& f : xd::forms::All()) {
      if (f.row == row && f.kind != xd::forms::Kind::Battle) return pokemonGetTokuseiDataId(shown);
    }
  }
  return pokemonGetTokuseiDataId(pokemon);
}

// The model stays the party's species: the menu's model loader shows nothing for a Mega row while it is out in battle.
extern "C" void PortXD_SummaryModelLoad(void* model, void* pokemon) {
  bool alolan = false;
  if (xd::forms::Loaded() && pokemon != nullptr) {
    const uint32_t row = pokemonBiosGetPokemonDataId(pokemon);
    for (const auto& f : xd::forms::All()) {
      if (f.kind == xd::forms::Kind::Alola && f.row == row) alolan = true;
    }
  }
  sAlolan = alolan;
  menuModelLoadPokemon(model, pokemon);
}

extern "C" void PortXD_SummaryModelTerm(void* model) {
  sAlolan = false;
  menuModelTerm(model);
}
