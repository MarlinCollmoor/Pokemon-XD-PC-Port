// The fifth page of a Pokemon's summary: base stats, IVs, EVs, the nature and the stats they make (setting gameplay.ivev_page).
// With the cheat cheats.ivev_editor the IVs, EVs and nature can be changed on it, by the newest games' rules (IVs 0-31, at most
// 252 EVs in one stat and 510 in all); what changes counts for the stats from the next level-up on (ivev_pending.cpp).
//
// The decomp's summary (menuPokemonStatus.cpp) lets the cursor go to a fifth page when PortXD_SummaryExtraPages says so; that
// page is its state 10, and state 11 is editing on it, when the game hands its keys to PortXD_SummaryIvEvKeys. Each frame of
// the summary PortXD_SummaryIvEvFrame tells which page and Pokemon are shown: the values are read there, on the game's
// thread, and the picture drawn over the game's frame from that copy.

#include "xd_challenges.h"
#include "xd_ivev.h"
#include "xd_ui.h"

#include <i18n.h>
#include <imgui.h>
#include <port_imgui.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>

extern "C" {
void PortVideo_SetFrameDrawer(void (*draw)());
uint32_t PortVI_GetFlipCount(void);
uintptr_t pokemonGetStatus(void* pokemon, uint16_t id, uint16_t kind, uint16_t index);
uint8_t pokemonIsDarkPokemon(void* pokemon);
uint32_t pokemonAdjustValueBySeikaku(uint32_t seikaku, uint16_t kind, uint32_t value);
void GSsndPlayNow(uint32_t id);
void menuPlaySe(int32_t menuId, int32_t kind);
void* PortXD_SummaryFormPokemon(void* pokemon);
}

namespace xd::online {
bool Active();
}

namespace xd::ivev {
namespace {

using engine::i18n::Tr;

// The game's window keys (decomp menu.cpp, _menuGetGcKeyInfo).
constexpr uint32_t kUp = 0x1, kDown = 0x2, kLeft = 0x4, kRight = 0x8, kA = 0x10, kB = 0x20, kX = 0x40, kY = 0x80, kZ = 0x100,
                   kL = 0x200, kR = 0x400, kStart = 0x800;
constexpr int32_t kSummaryMenu = 0x5E;
constexpr uint8_t kFlagCanReorder = 2;  // the summary was opened from the party menu or the PC (decomp: flags 0x8E and 0xE)
constexpr int kNatureRow = kStats;      // the editing cursor's rows: the six stats, then the nature
constexpr int kRows = kStats + 1;

struct Row {
  uint16_t base = 0, stat = 0, next = 0, ev = 0;
  uint8_t iv = 0;
  int nature = 0;  // +1 raised, -1 lowered by the nature
  bool waits = false;
};

struct Shot {
  bool visible = false;
  bool editing = false;
  bool canEdit = false;
  bool pending = false;
  bool shadow = false;
  int row = 0;
  bool evColumn = false;
  int evTotal = 0;
  int nature = 0;
  bool natureWaits = false;  // the page changed the nature: the stats keep the old one until the next level-up
  Row rows[kStats];
  std::string note;
  uint8_t alpha = 255;
  uint32_t frame = 0;
};

std::mutex sLock;
Shot sShot;

struct Editing {
  bool active = false;
  bool skipFirst = false;
  int row = 0;
  bool ev = false;
  void* pokemon = nullptr;
} sEdit;

std::string sNote;
uint32_t sNoteUntil = 0;

void Note(const std::string& text) {
  sNote = text;
  sNoteUntil = PortVI_GetFlipCount() + 150;
}

bool CanEdit(void* p, uint8_t flags, std::string* why) {
  const char* no = nullptr;
  if (!EditorOn()) no = Tr("Turn on the cheat \"IV/EV editor\" to change these values.");
  else if (xd::online::Active()) no = Tr("Not while playing online.");
  else if ((flags & kFlagCanReorder) == 0) no = Tr("Change them from the party menu or the PC.");
  else if (pokemonIsDarkPokemon(p) != 0) no = Tr("A Shadow POK\xC3\xA9MON's values can be changed once it is purified.");
  else if (ExpLevel(p) >= 100) no = Tr("Level 100: there is no level-up left, so changes would never count.");
  if (no != nullptr && why != nullptr) *why = no;
  return no == nullptr;
}

// +1 when the nature raises the stat (1 Attack .. 5 Speed), -1 when it lowers it.
int NatureEffect(int nature, int stat) {
  if (stat <= 0 || nature < 0) return 0;
  const uint32_t k = pokemonAdjustValueBySeikaku(static_cast<uint32_t>(nature), static_cast<uint16_t>(0x87 + stat), 100);
  return k > 100 ? 1 : k < 100 ? -1 : 0;
}

int EvTotal(const Values& v) {
  int t = 0;
  for (int i = 0; i < kStats; i++) t += v.ev[i];
  return t;
}

// The value one press gives, by the newest games' rules.
int Target(const Values& v, int stat, bool ev, int delta, bool toMax, bool toZero) {
  if (!ev) {
    const int cur = v.iv[stat];
    if (toMax) return kMaxIv;
    if (toZero) return 0;
    return std::max(0, std::min(kMaxIv, cur + delta));
  }
  const int cur = v.ev[stat];
  const int room = std::max(0, kMaxEvTotal - (EvTotal(v) - cur));
  const int most = std::min(kMaxEv, room);
  if (toZero) return 0;
  if (toMax) return std::max(0, most);
  int next = cur + delta;
  if (delta > 0) next = std::min(next, std::max(most, std::min(cur, kMaxEv)));
  return std::max(0, std::min(next, kMaxEv));
}

void MakeShot(void* p, uint8_t flags, bool editing, uint8_t alpha) {
  Shot s;
  s.visible = true;
  s.alpha = alpha;
  const Values v = Read(p);
  // In a battle a Mega shows its own base stats and stats (forms_battle.cpp); the IVs and EVs are the record's either way.
  void* shown = PortXD_SummaryFormPokemon(p);
  uint16_t base[kStats], next[kStats];
  BaseStats(shown, base);
  s.pending = Pending(p);
  const Values was = s.pending ? Applied(p) : v;
  if (s.pending) StatsWithNewValues(shown, next);
  s.shadow = pokemonIsDarkPokemon(p) != 0;
  s.nature = Nature(p);
  const int held = HeldNature(p);
  s.natureWaits = held >= 0;
  for (int i = 0; i < kStats; i++) {
    Row& r = s.rows[i];
    r.base = base[i];
    r.iv = v.iv[i];
    r.ev = v.ev[i];
    r.stat = static_cast<uint16_t>(pokemonGetStatus(shown, 0, static_cast<uint16_t>(0x87 + i), 0));
    r.next = s.pending ? next[i] : r.stat;
    r.waits = s.pending && (was.iv[i] != v.iv[i] || was.ev[i] != v.ev[i] ||
                            (held >= 0 && NatureEffect(held, i) != NatureEffect(s.nature, i)));
    if (!s.shadow) r.nature = NatureEffect(s.nature, i);
  }
  s.evTotal = EvTotal(v);
  std::string why;
  s.canEdit = CanEdit(p, flags, &why);
  s.editing = editing && sEdit.active;
  s.row = sEdit.row;
  s.evColumn = sEdit.ev;
  if (PortVI_GetFlipCount() < sNoteUntil) s.note = sNote;
  else if (s.pending) s.note = Tr("Changed values count from the next level-up on.");
  s.frame = PortVI_GetFlipCount();
  std::lock_guard<std::mutex> l(sLock);
  sShot = std::move(s);
}

void Hide() {
  std::lock_guard<std::mutex> l(sLock);
  sShot.visible = false;
}

// ---- drawing (over the game's frame, 640x480 picture coordinates) ----

struct Layout {
  float x0 = 318.f, y0 = 98.f, x1 = 622.f, y1 = 404.f;  // the page's panel
  float labelX = 346.f;                                  // column right edges below
  float baseX = 428.f, ivX = 466.f, evX = 506.f, statX = 552.f, nextX = 600.f;
  float headY = 108.f, firstY = 134.f, pitch = 30.f;    // six stat rows, then the nature row
  float titleX = 58.f, titleY = 44.f;                   // where the game's pages have their title ("POKeMON INFO")
  float tabX = 472.f, tabY = 45.f;                      // the fifth tab, after the game's "1 2 3 4"
} kLay;

const char* StatName(int i) {
  switch (i) {
  case 0: return Tr("HP");
  case 1: return Tr("ATTACK");
  case 2: return Tr("DEFENSE");
  case 3: return Tr("SP. ATK");
  case 4: return Tr("SP. DEF");
  default: return Tr("SPEED");
  }
}

void RightText(ImDrawList* dl, float right, float y, const std::string& t, const uint8_t* col, float scale) {
  xd::ui::Text(dl, right - xd::ui::Width(t, scale), y, t, col, scale);
}

// Text with the dark rim the game's titles have.
void RimText(ImDrawList* dl, float x, float y, const std::string& t, const uint8_t* col, float scale) {
  const uint8_t rim[4] = {0x10, 0x10, 0x10, 0xFF};
  for (int dx = -1; dx <= 1; dx++) {
    for (int dy = -1; dy <= 1; dy++) {
      if (dx != 0 || dy != 0) xd::ui::Text(dl, x + 1.2f * static_cast<float>(dx), y + 1.2f * static_cast<float>(dy), t, rim, scale, 0.f, 1);
    }
  }
  xd::ui::Text(dl, x, y, t, col, scale, 0.f, 1);
}

void Draw() {
  Shot s;
  {
    std::lock_guard<std::mutex> l(sLock);
    if (!sShot.visible) return;
    s = sShot;
  }
  if (PortVI_GetFlipCount() - s.frame > 4) return;  // the summary went away without telling
  namespace ui = xd::ui;
  ImDrawList* dl = port_imgui::Foreground();
  const uint8_t kRaised[4] = {0xFF, 0x90, 0x80, 0xFF}, kLowered[4] = {0x88, 0xB8, 0xFF, 0xFF};
  const float sc = ui::Scale();

  // The page's title and its tab "5" after the game's "1 2 3 4" (those stay grey on this page).
  RimText(dl, kLay.titleX, kLay.titleY, Tr("IV/EV"), ui::kText, 1.3f);
  dl->AddRectFilled(ui::At(kLay.tabX - 8.f, kLay.tabY - 9.f), ui::At(kLay.tabX + 24.f, kLay.tabY + 31.f), IM_COL32(0x20, 0x04, 0x06, 150), 8.f * sc);
  RimText(dl, kLay.tabX, kLay.tabY - 1.f, "5", ui::kText, 1.4f);

  ui::Window(dl, kLay.x0, kLay.y0, kLay.x1, kLay.y1);
  const float hs = 0.62f, vs = 0.8f;
  RightText(dl, kLay.baseX, kLay.headY, Tr("BASE"), ui::kDim, hs);
  RightText(dl, kLay.ivX, kLay.headY, Tr("IV"), ui::kDim, hs);
  RightText(dl, kLay.evX, kLay.headY, Tr("EV"), ui::kDim, hs);
  RightText(dl, kLay.statX, kLay.headY, Tr("STAT"), ui::kDim, hs);
  if (s.pending) RightText(dl, kLay.nextX, kLay.headY, Tr("NEW"), ui::kGold, hs);
  for (int i = 0; i < kStats; i++) {
    const Row& r = s.rows[i];
    const float y = kLay.firstY + kLay.pitch * static_cast<float>(i);
    if (s.editing && s.row == i) {
      const float cx = s.evColumn ? kLay.evX : kLay.ivX;
      dl->AddRectFilled(ui::At(cx - 34.f, y - 4.f), ui::At(cx + 4.f, y + 22.f), IM_COL32(0xC0, 0x18, 0x20, 200), 4.f * sc);
      dl->AddRect(ui::At(cx - 34.f, y - 4.f), ui::At(cx + 4.f, y + 22.f), IM_COL32(0xFF, 0xD8, 0x68, ui::Pulse()), 4.f * sc, 0, 1.5f * sc);
    }
    ui::Text(dl, kLay.labelX, y, StatName(i), r.nature > 0 ? kRaised : r.nature < 0 ? kLowered : ui::kSoft, vs, kLay.baseX - kLay.labelX - 36.f);
    RightText(dl, kLay.baseX, y, std::to_string(r.base), ui::kText, vs);
    RightText(dl, kLay.ivX, y, std::to_string(r.iv), r.iv == kMaxIv ? ui::kGood : ui::kText, vs);
    RightText(dl, kLay.evX, y, std::to_string(r.ev), r.ev > kMaxEv ? ui::kBad : r.ev == kMaxEv ? ui::kGood : ui::kText, vs);
    RightText(dl, kLay.statX, y, std::to_string(r.stat), ui::kText, vs);
    if (r.waits) RightText(dl, kLay.nextX, y, std::to_string(r.next), r.next > r.stat ? ui::kGood : r.next < r.stat ? ui::kBad : ui::kGold, vs);
  }
  {
    // The nature: its name under the IV, EV and STAT columns, gold while the stats still wait for it.
    const float y = kLay.firstY + kLay.pitch * static_cast<float>(kNatureRow);
    const std::string name = s.shadow ? std::string("?????") : NatureName(s.nature);
    const float w = xd::ui::Width(name, vs);
    if (s.editing && s.row == kNatureRow) {
      dl->AddRectFilled(ui::At(kLay.statX - w - 10.f, y - 4.f), ui::At(kLay.statX + 4.f, y + 22.f), IM_COL32(0xC0, 0x18, 0x20, 200), 4.f * sc);
      dl->AddRect(ui::At(kLay.statX - w - 10.f, y - 4.f), ui::At(kLay.statX + 4.f, y + 22.f), IM_COL32(0xFF, 0xD8, 0x68, ui::Pulse()), 4.f * sc, 0, 1.5f * sc);
    }
    ui::Text(dl, kLay.labelX, y, Tr("NATURE"), s.natureWaits ? ui::kGold : ui::kSoft, vs, kLay.baseX - kLay.labelX - 36.f);
    RightText(dl, kLay.statX, y, name, s.natureWaits ? ui::kGold : ui::kText, vs);
  }
  const float footY = kLay.firstY + kLay.pitch * static_cast<float>(kRows) + 4.f;
  dl->AddLine(ui::At(kLay.labelX, footY - 6.f), ui::At(kLay.x1 - 22.f, footY - 6.f), IM_COL32(0x70, 0x70, 0x74, 255), 1.f * sc);
  ui::Text(dl, kLay.labelX, footY, Tr("EV TOTAL"), ui::kDim, hs);
  RightText(dl, kLay.evX, footY, std::to_string(s.evTotal) + "/" + std::to_string(kMaxEvTotal),
            s.evTotal > kMaxEvTotal ? ui::kBad : s.evTotal == kMaxEvTotal ? ui::kGood : ui::kText, hs);
  if (!s.note.empty()) ui::Para(dl, kLay.labelX, footY + 22.f, kLay.x1 - kLay.labelX - 22.f, s.note, s.pending ? ui::kGold : ui::kSoft, 0.58f, 15.f, 2);
  std::string hints;
  if (s.editing && s.row == kNatureRow) hints = Tr("Left/Right: nature   START: undo   B: done");
  else if (s.editing) hints = Tr("A: IV/EV   L/R: -10/+10   X: most   Z: 0   START: undo   B: done");
  else if (s.canEdit) hints = Tr("A: change values");
  if (!hints.empty()) ui::HintBar(dl, hints);
}

struct Register {
  Register() { PortVideo_SetFrameDrawer(&Draw); }
} sRegister;

}

std::string NatureName(int n) {
  switch (n) {
  case 0: return Tr("Hardy");
  case 1: return Tr("Lonely");
  case 2: return Tr("Brave");
  case 3: return Tr("Adamant");
  case 4: return Tr("Naughty");
  case 5: return Tr("Bold");
  case 6: return Tr("Docile");
  case 7: return Tr("Relaxed");
  case 8: return Tr("Impish");
  case 9: return Tr("Lax");
  case 10: return Tr("Timid");
  case 11: return Tr("Hasty");
  case 12: return Tr("Serious");
  case 13: return Tr("Jolly");
  case 14: return Tr("Naive");
  case 15: return Tr("Modest");
  case 16: return Tr("Mild");
  case 17: return Tr("Quiet");
  case 18: return Tr("Bashful");
  case 19: return Tr("Rash");
  case 20: return Tr("Calm");
  case 21: return Tr("Gentle");
  case 22: return Tr("Sassy");
  case 23: return Tr("Careful");
  case 24: return Tr("Quirky");
  default: return std::string();
  }
}

}

extern "C" {

// Decomp menuPokemonStatus.cpp: how many pages past the game's four the summary has.
int PortXD_SummaryExtraPages(void) { return xd::ivev::PageOn() ? 1 : 0; }

// Decomp menuPokemonStatus.cpp, A on the fifth page: 1 starts editing (the game's state 11).
int PortXD_SummaryIvEvEdit(void* pokemon, uint8_t flags) {
  using namespace xd::ivev;
  std::string why;
  if (pokemon == nullptr || !CanEdit(pokemon, flags, &why)) {
    if (!why.empty()) Note(why);
    return 0;
  }
  sEdit.active = true;
  sEdit.skipFirst = true;  // the game hands this frame's A on to the keys below as well
  sEdit.pokemon = pokemon;
  std::fprintf(stderr, "[ivev] editing the IVs and EVs of species %u (at %p)\n", static_cast<unsigned>(pokemonGetStatus(pokemon, 0, 0x6E, 0)), pokemon);
  return 1;
}

// Decomp menuPokemonStatus.cpp, state 11: the keys while editing. 0 ends editing (back to state 10).
int PortXD_SummaryIvEvKeys(void* pokemon, uint32_t repeat, uint32_t trg) {
  using namespace xd::ivev;
  if (!sEdit.active || pokemon == nullptr || pokemon != sEdit.pokemon) {
    sEdit.active = false;
    return 0;
  }
  if (sEdit.skipFirst) {
    sEdit.skipFirst = false;
    return 1;
  }
  if (trg & kB) {
    sEdit.active = false;
    GSsndPlayNow(0x12);
    return 0;
  }
  if (repeat & kUp) {
    sEdit.row = (sEdit.row + kRows - 1) % kRows;
    menuPlaySe(kSummaryMenu, 1);
  } else if (repeat & kDown) {
    sEdit.row = (sEdit.row + 1) % kRows;
    menuPlaySe(kSummaryMenu, 1);
  }
  if (trg & kStart) {
    if (Pending(pokemon)) {
      Revert(pokemon);
      GSsndPlayNow(0x11);
    } else {
      GSsndPlayNow(0x13);
    }
    return 1;
  }
  if (sEdit.row == kNatureRow) {
    // Left/right: the next nature (in the game's order, round). A Pokemon a challenge counts as lost keeps its personality
    // value: the lost list knows it by that value.
    const int dir = (repeat & kLeft) ? -1 : (repeat & kRight) ? 1 : 0;
    if (dir == 0) return 1;
    if (xd::challenges::LostPokemon(pokemon)) {
      Note(Tr("A lost POK\xC3\xA9MON's nature can't be changed."));
      GSsndPlayNow(0x13);
      return 1;
    }
    const int now = Nature(pokemon);
    for (int k = 1; k < kNatures; k++) {
      if (SetNature(pokemon, (now + dir * k + kNatures * 2) % kNatures)) {
        menuPlaySe(kSummaryMenu, 1);
        return 1;
      }
    }
    GSsndPlayNow(0x13);
    return 1;
  }
  if (trg & (kA | kY)) {
    sEdit.ev = !sEdit.ev;
    menuPlaySe(kSummaryMenu, 1);
  }
  int delta = 0;
  if (repeat & kLeft) delta -= 1;
  if (repeat & kRight) delta += 1;
  if (repeat & kL) delta -= 10;
  if (repeat & kR) delta += 10;
  const bool toMax = (trg & kX) != 0, toZero = (trg & kZ) != 0;
  if (delta == 0 && !toMax && !toZero) return 1;
  const Values v = Read(pokemon);
  const int cur = sEdit.ev ? v.ev[sEdit.row] : v.iv[sEdit.row];
  const int want = Target(v, sEdit.row, sEdit.ev, delta, toMax, toZero);
  if (want == cur) {
    if (toMax || toZero || delta != 0) GSsndPlayNow(0x13);
    return 1;
  }
  Set(pokemon, sEdit.row, sEdit.ev, want);
  menuPlaySe(kSummaryMenu, 1);
  return 1;
}

// Decomp menuPokemonStatus.cpp, every frame of the summary (and page -1 when it closes).
void PortXD_SummaryIvEvFrame(void* pokemon, uint8_t flags, int32_t page, int32_t editing, uint8_t alpha) {
  using namespace xd::ivev;
  if (pokemon == nullptr || page != 4 || !PageOn()) {
    sEdit.active = false;
    Hide();
    return;
  }
  if (!editing) sEdit.active = false;
  MakeShot(pokemon, flags, editing != 0, alpha);
}

}
