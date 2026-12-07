#include "xd_settings.h"

#include <controls.h>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <string_view>

namespace xd_settings {

namespace es = engine::settings;

static void RegisterCheats(es::Registry& registry);
static void RegisterOrreMaster(es::Registry& registry);

// The Harder settings (games/xd/src/hard_mode.cpp). Plain settings rather than New Game rules, so they can be turned on
// for a save that already exists; read when the game starts.
static void RegisterHarder(es::Registry& registry) {
  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Bool("gameplay.hard_trainer_ai", C::Gameplay, "Harder: smarter trainers",
                       "The story trainers battle with the trainer AI that Pokemon XG gives them (the Orre Colosseum's): they work out "
                       "the damage of their moves, look at types and abilities, choose their target and switch out of a bad match-up. "
                       "In the original most of them choose without working out damage and none of them ever switches. Works with a "
                       "save you already have. Takes effect the next time the game starts. Never on Pokemon XG or in Original.",
                       false, false)
                   .OriginalNote("the trainers battle as the GameCube game has them.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.hard_foe_reverse_mode", C::Gameplay, "Harder: foes' Shadow Pokemon go into Reverse Mode",
                       "As in Pokemon XG: the other trainers' Shadow Pokemon can go into Reverse Mode too, not only yours. A Pokemon in "
                       "Reverse Mode hits 30% harder and loses 1/8 of its HP at the end of each turn (1/16 in the original). This counts "
                       "for your own Shadow Pokemon as well. Not in online battles. Takes effect the next time the game starts.",
                       false, false)
                   .OriginalNote("only your own Shadow Pokemon go into Reverse Mode.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.hard_scaled_exp", C::Gameplay, "Harder: experience scaled by level",
                       "Pokemon XG's experience: beating a Pokemon of a lower level than yours gives much less experience, a higher one "
                       "more, so your team can't easily grow far past the story's levels. Not in online battles. Takes effect the next "
                       "time the game starts.",
                       false, false)
                   .OriginalNote("the same experience whatever the levels.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.hard_base_stats", C::Gameplay, "Harder: stronger weak Pokemon (base stats)",
                       "Weak Pokemon get better base stats: 154 of the game's own (the list of the Pokemon Grand Colosseum romhack: "
                       "Delibird, Pikachu, Corsola, Sableye, Farfetch'd, Ledian and many more) and 24 of the Gen 4-7 Pokemon "
                       "(Kricketune, Bibarel, Chatot, Watchog, Liepard...). Trainers' and wild Pokemon have them at once; the Pokemon in "
                       "your party get them outside a battle (a Pokemon in the PC when it joins the party; a Shadow Pokemon once it is "
                       "purified). Turned off again, your Pokemon keep them until they grow a level. Online battles need the same "
                       "choice on both sides. Takes effect the next time the game starts.",
                       false, false)
                   .OriginalNote("the GameCube game's base stats.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.hard_trainer_teams", C::Gameplay, "Harder: tougher trainer teams",
                       "The story trainers' Pokemon get individual values that rise with their level (all 31 from level 50), effort "
                       "values in their best stats, a nature that suits them and an item when they hold none (a berry, Leftovers or "
                       "the item of their type). In the original they have none of these. Their species, levels and moves stay; "
                       "Shadow Pokemon stay as they are. Takes effect the next time the game starts.",
                       false, false)
                   .OriginalNote("the trainers' Pokemon as the GameCube game has them.")
                   .ForGames({kGameId})
                   .Implemented());
}

// The IV/EV page of the summary (games/xd/src/ivev_page.cpp). Editing on it is the cheat cheats.ivev_editor.
static void RegisterIvEvPage(es::Registry& registry) {
  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Bool("gameplay.ivev_page", C::Gameplay, "Summary: IV/EV page",
                       "A fifth page in a Pokemon's summary (party, PC box and battle) shows its base stats, IVs and EVs. "
                       "Effort values from battles then stop at 252 in one stat, as in the newest games (at most 510 in all, as "
                       "always); the stats are the same. Changing the values on the page is the cheat \"IV/EV editor\".",
                       false, true)
                   .OriginalNote("the summary has four pages and shows no IVs or EVs.")
                   .ForGames({kGameId})
                   .Implemented());
}

// Reusable TMs (games/xd/src/reusable_tms.cpp).
static void RegisterReusableTms(es::Registry& registry) {
  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Bool("gameplay.reusable_tms", C::Gameplay, "Reusable TMs",
                       "A TM stays in your BAG after it teaches its move, so you can teach it to as many Pokemon as you like, as "
                       "in Pokemon XG and in the games from Black and White on. HMs were never used up. Works at once and with a "
                       "save you already have; TMs used up before stay gone.",
                       false, false)
                   .OriginalNote("a TM is gone once it has taught its move.")
                   .ForGames({kGameId})
                   .Implemented());
}

void Register(es::Registry& registry) {
  es::RegisterStandardSettings(registry);
  engine::controls::RegisterSettings(registry);

  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Int("gameplay.purification_speed", C::Gameplay, "Purification speed",
                      "How many times faster a Shadow Pokemon's heart opens (walking, battling, the Purify "
                      "Chamber). 1 is the original.",
                      1, 10, 1, 1)
                   .ForGames({kGameId}));
  RegisterHarder(registry);
  RegisterIvEvPage(registry);
  RegisterReusableTms(registry);
  RegisterOrreMaster(registry);
  registry.Add(D::Enum("system.language", C::System, "Language",
                       "The language of the game's texts, menus and pictures. English (US) is the USA game as it is. The "
                       "others come from the European (PAL) copy of the game, added on the launcher's Extra assets page "
                       "(\"Languages (from the European disc)\"), and Japanese from the Japanese copy (\"Japanese (from the Japanese disc)\"); a language the pack doesn't have falls back to English. "
                       "Applies the next time the game starts. It changes only text and pictures, not how the game plays.",
                       {{"us", "English (US)"}, {"ge", "German"}, {"fr", "French"}, {"it", "Italian"}, {"sp", "Spanish"}, {"jp", "Japanese"}}, "us", "us")
                   .Preference()
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Enum("playthrough.new_rule_set", C::System, "New playthroughs: rule set",
                       "The rule set the New Game screen starts with: XD original (the GameCube game's battle rules) or Gen 4 (needs the Gen 4 pack). Each playthrough keeps its own.",
                       {{"xd", "XD original (Gen 3)"}, {"gen4", "Gen 4"}}, "xd", "xd")
                   .Preference().ForGames({kGameId}).Implemented());
  registry.Add(D::Enum("playthrough.new_pokemon", C::System, "New playthroughs: Pokemon",
                       "Which Pokemon the New Game screen starts with: Gen 1-3 (XD's own) or Gen 1-4 (needs the Gen 4 pack). Each playthrough keeps its own.",
                       {{"3", "Gen 1-3"}, {"4", "Gen 1-4"}}, "3", "3")
                   .Preference().ForGames({kGameId}).Implemented());
  registry.Add(D::Enum("playthrough.new_looks", C::System, "New playthroughs: looks",
                       "Whose models the New Game screen starts with: the original XD look, the most modern models you have, or Battle Revolution first. Only pictures change. Each playthrough keeps its own.",
                       {{"original_xd", "Original XD look"}, {"most_modern", "Most modern"}, {"br_first", "Battle Revolution first"}}, "original_xd", "original_xd")
                   .Preference().ForGames({kGameId}).Implemented());
  registry.Add(D::Text("system.extra_disc.languages", C::System, "European disc image (for languages)",
                       "The European (PAL) Pokemon XD disc image the launcher's Extra assets page makes the language "
                       "pack from (empty: none chosen yet).",
                       "", "")
                   .Preference()
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Text("system.extra_disc.languages_jp", C::System, "Japanese disc image (for Japanese)",
                       "The Japanese Pokemon XD disc image the launcher's Extra assets page makes the Japanese "
                       "pack from (empty: none chosen yet).",
                       "", "")
                   .Preference()
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Text("system.extra_disc.usum", C::System, "Ultra Sun / Ultra Moon dump file (for models)",
                       "The decrypted Pokemon Ultra Sun or Ultra Moon dump (.3ds / .cci / .cia) the launcher's Extra assets page makes the "
                       "Ultra Sun / Ultra Moon models from (empty: none chosen yet).",
                       "", "")
                   .Preference()
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("system.mods_hot_reload", C::System, "Reload mods while playing (developers)",
                       "For people who make mods. A changed script mod or texture pack is picked up while the game runs: F6, "
                       "\"Reload mods\" on the in-game MODS page, or by itself a moment after a mod file changed. Data values, "
                       "text and replaced files still need a restart (the game says so). Only at a quiet moment (not in a "
                       "battle or while a map loads); never in Original, in replays or in test runs. Runs that reloaded are "
                       "marked in their recording.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.replay_bar", C::Gameplay, "Replay bar",
                       "While you watch a battle replay: the bar with the turn slider, the speed and the pause state, at the battle menu's place. "
                       "On: shown (the Replay bar button, H or Y by default, hides it and shows it again). Off: only a small tab with the turn "
                       "number at the top. It only exists while a replay is watched.",
                       true, true)
                   .Preference()
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("system.dev_menu", C::System, "Developer menu (cheats)",
                       "For mod makers and testing only. F9 opens a menu of the developers' own debug tools left in the game: go to any place, any "
                       "point of the story, set story flags, start battles, get items and Pokemon. A cheat: runs that used it are marked as "
                       "cheats used in their recording and bug reports. It can only be turned on here in the launcher, never in the game's own "
                       "SETTINGS page. Takes effect the next time the game starts. Never in Original.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  RegisterCheats(registry);
}

// The Orre Colosseum's Master rank (games/xd/src/orre_master.cpp).
static void RegisterOrreMaster(es::Registry& registry) {
  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Bool("gameplay.orre_master", C::Gameplay, "Orre Colosseum: Master rank",
                       "Once all seven challenges of the Orre Colosseum are won, each challenge has four new trainers whose "
                       "teams are about as strong as they get: level 80 or your highest level, perfect individual values, "
                       "Mega Evolution, legendary Pokemon, and Primal Groudon, Primal Kyogre, Mega Mewtwo and Mega Rayquaza "
                       "in the last challenge. Their Megas happen as they come in, so a trainer can have several. Works "
                       "with a save you already have; needs the Gen 5-7 Pokemon, not on Pokemon XG. Off: the Colosseum's "
                       "own trainers.",
                       false, false)
                   .OriginalNote("the Orre Colosseum's own trainers.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.orre_master_two_megas", C::Gameplay, "Master rank: two Megas for you",
                       "In the Orre Colosseum's Master battles you may Mega Evolve two of your Pokemon instead of one.",
                       false, false)
                   .OriginalNote("one Mega Evolution a battle.")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("gameplay.orre_legendaries", C::Gameplay, "Orre Colosseum: legendaries allowed",
                       "You may enter the Orre Colosseum with legendary Pokemon in your party. Mt. Battle keeps its rule.",
                       false, true)
                   .OriginalNote("no legendary Pokemon in the Orre Colosseum.")
                   .ForGames({kGameId})
                   .Implemented());
}

static void RegisterCheats(es::Registry& registry) {
  using D = es::Definition;
  using C = es::Category;
  registry.Add(D::Bool("system.save_states", C::System, "Save states",
                       "Experimental (tested on Windows and Linux; not yet tested on the Mac). Lets you save the whole game at any moment and put it back: in the field menu a SAVE STATES entry under SETTINGS opens a small menu with four slots, each showing a picture, when and where, with Save here and Load. The key F1 (changeable on the Controls page) opens it too; in a battle it is the only way for now. The states are files in the save states folder of the data folder, kept for each playthrough. Using it marks the playthrough as one that used a cheat does (it can't join competitive online rooms, and a speedrun with it is invalid). It is refused with mods, while a speedrun timer runs or online. Takes effect the next time the game starts. Never in Original.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.enabled", C::System, "Enable cheats",
                       "Turns the cheat menu on: a hot key (F5, or hold L + R and press Start on the controller; both can be changed in the controls) opens "
                       "a menu of cheats over the game. Off: no cheat does anything. A playthrough that used a cheat is marked as such "
                       "for good (it can't join competitive online rooms, and a speedrun with it is invalid). Never in Original.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.catch_always", C::System, "Cheat: every Poke Ball catches",
                       "A ball thrown at a wild Pokemon always catches it (Shadow Pokemon still need the Snag Ball).",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.catch_trainers", C::System, "Cheat: catch other trainers' Pokemon",
                       "Poke Balls can be thrown at another trainer's Pokemon (not Shadow ones: those are always snagged). It is caught when the ball works, "
                       "and that Pokemon is out of the battle, as a snagged Shadow Pokemon is.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.balls_infinite", C::System, "Cheat: Poke Balls are never used up",
                       "A ball thrown in battle stays in the bag.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Enum("cheats.exp", C::System, "Cheat: experience multiplier",
                       "Experience Pokemon earn in battle is multiplied (x2, x5 or x10).",
                       {{"off", "Off"}, {"x2", "x2"}, {"x5", "x5"}, {"x10", "x10"}}, "off", "off")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.level_cap_off", C::System, "Cheat: ignore the level cap",
                       "The level-cap challenge rule does not hold Pokemon back (they level up to 100 as in the plain game).",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.money_infinite", C::System, "Cheat: infinite money",
                       "Money is topped up and buying or paying never takes any.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.coupons_infinite", C::System, "Cheat: infinite Poke Coupons",
                       "Poke Coupons are topped up and spending them never takes any.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Enum("cheats.shiny", C::System, "Cheat: shiny odds",
                       "How often a Pokemon you receive from now on is shiny (caught, gifts, Shadow Pokemon, Poke Spot Pokemon).",
                       {{"off", "Off"}, {"1_in_512", "1 in 512"}, {"1_in_64", "1 in 64"}, {"1_in_8", "1 in 8"}, {"always", "Always"}}, "off", "off")
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.perfect_ivs", C::System, "Cheat: perfect IVs",
                       "Pokemon you receive from now on have all IVs at 31.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.max_evs", C::System, "Cheat: maxed EVs",
                       "Pokemon you receive from now on have every effort value at the game's maximum (100).",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.ivev_editor", C::System, "Cheat: IV/EV editor",
                       "The IV/EV page of a Pokemon's summary can change its IVs, EVs and nature (from the party menu or the PC; "
                       "not in battle, not for Shadow Pokemon or at level 100). The rules of the newest games hold: IVs 0-31, at "
                       "most 252 EVs in one stat and 510 in all. A new nature keeps the Pokemon's gender and shininess. Changed "
                       "values count for the stats from the Pokemon's next level-up on.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.no_damage", C::System, "Cheat: no damage taken",
                       "Your Pokemon take no damage in battle.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
  registry.Add(D::Bool("cheats.win_battles", C::System, "Cheat: win every battle",
                       "The first hit on a foe's Pokemon makes it faint (a Shadow Pokemon is left with 1 HP so it can still be snagged). "
                       "Nothing is forfeited: the battle goes on as a won one.",
                       false, false)
                   .ForGames({kGameId})
                   .Implemented());
}

std::vector<std::string> ApplyEnvironment(es::Registry& registry,
                                          const std::function<const char*(const char*)>& getenv) {
  std::vector<std::string> used;
  const auto get = [&](const char* name) -> std::string_view {
    const char* v = getenv(name);
    return v != nullptr ? std::string_view(v) : std::string_view();
  };

  if (const std::string_view preset = get("XD_PRESET"); !preset.empty()) {
    if (registry.ApplyOverrides("preset=" + std::string(preset)) == 0) {
      used.push_back("XD_PRESET=" + std::string(preset) + " -> the " + std::string(preset) + " preset for this run");
    }
  }
  if (const std::string_view disc = get("XD_DISC_TIMING"); !disc.empty()) {
    if (registry.Override("system.disc_timing", disc)) {
      used.push_back("XD_DISC_TIMING=" + std::string(disc) + " -> system.disc_timing=" + std::string(disc));
    }
  }
  if (const std::string_view card = get("XD_CARD_TIMING"); !card.empty()) {
    if (registry.Override("system.card_timing", card)) {
      used.push_back("XD_CARD_TIMING=" + std::string(card) + " -> system.card_timing=" + std::string(card));
    }
  }
  if (const std::string_view clock = get("XD_GAME_CLOCK"); !clock.empty()) {
    if (registry.Override("system.game_clock", clock)) {
      used.push_back("XD_GAME_CLOCK=" + std::string(clock) + " -> system.game_clock=" + std::string(clock));
    }
  }
  if (const std::string_view cpu = get("XD_CPU_TIMING"); !cpu.empty()) {
    if (registry.Override("system.cpu_timing", cpu)) {
      used.push_back("XD_CPU_TIMING=" + std::string(cpu) + " -> system.cpu_timing=" + std::string(cpu));
    }
  }
  if (const std::string_view turbo = get("XD_TURBO"); !turbo.empty()) {
    float speed = static_cast<float>(std::atof(std::string(turbo).c_str()));
    speed = speed < 1.0f ? 1.0f : speed > 16.0f ? 16.0f : speed;
    const size_t index = registry.Find("system.game_speed");
    es::Value v;
    v.f = speed;
    if (index != es::kNoSetting && registry.Override("system.game_speed", registry.TextOf(index, v))) {
      used.push_back("XD_TURBO=" + std::string(turbo) + " -> system.game_speed=" + registry.ValueText(index));
    }
  }
  if (const std::string_view dev = get("XD_DEV_MENU"); !dev.empty() && dev != "0") {
    if (get("XD_PRESET") == "original") {
      used.push_back("XD_DEV_MENU=" + std::string(dev) + " ignored: XD_PRESET=original runs the pure game");
    } else if (registry.Override("system.dev_menu", "on")) {
      used.push_back("XD_DEV_MENU=" + std::string(dev) + " -> system.dev_menu=on");
    }
  }
  if (const std::string_view cheats = get("XD_CHEATS"); !cheats.empty() && cheats != "0") {
    if (get("XD_PRESET") == "original" || get("XD_REQUIRE_ORIGINAL") == "1") {
      used.push_back("XD_CHEATS=" + std::string(cheats) + " ignored: Original runs the pure game");
    } else if (registry.Override("cheats.enabled", "on")) {
      std::string note = "XD_CHEATS=" + std::string(cheats) + " -> cheats.enabled=on";
      for (size_t at = 0; at <= cheats.size();) {
        const size_t end = std::min(cheats.find(';', at), cheats.size());
        std::string part(cheats.substr(at, end - at));
        at = end + 1;
        if (part.empty() || part == "1" || part == "all" || part == "on") continue;
        const size_t eq = part.find('=');
        const std::string key = "cheats." + part.substr(0, eq);
        const std::string value = eq == std::string::npos ? "on" : part.substr(eq + 1);
        if (registry.Override(key, value)) note += ", " + key + "=" + value;
      }
      used.push_back(note);
    }
  }
  if (const std::string_view photo = get("XD_PHOTO_SCRIPT"); !photo.empty()) {
    if (get("XD_PRESET") == "original") {
      used.push_back("XD_PHOTO_SCRIPT ignored: XD_PRESET=original runs the pure game");
    } else if (registry.Override("video.photo_mode", "on")) {
      used.push_back("XD_PHOTO_SCRIPT -> video.photo_mode=on");
    }
  }
  if (const std::string_view list = get("XD_SETTINGS"); !list.empty()) {
    const int refused = registry.ApplyOverrides(list);
    used.push_back("XD_SETTINGS=" + std::string(list) +
                   (refused ? " (" + std::to_string(refused) + " refused, see above)" : std::string()));
  }
  return used;
}

std::string DocsIntro() {
  return "Every setting the port has, generated from the list in the code (engine/settings/standard_settings.cpp,\n"
         "engine/controls, games/xd/src/xd_settings.cpp) by `build\\release\\bin\\xd_settings.exe docs docs/SETTINGS.md`.\n"
         "Don't edit this file by hand: change the code and run that again.\n"
         "\n"
         "- **Original** is exactly the GameCube game. Every improvement is off there.\n"
         "- **Enhanced** is the recommended set: better pictures and less waiting, but the game's own rules\n"
         "  (bug fixes, battle speed, purification) stay as they were.\n"
         "- **Custom** is whatever the player changed, starting from one of the two.\n"
         "- **Preferences** (\"same\" in the Enhanced column: volumes, window, controls) don't change the game, so\n"
         "  they are the player's in every preset and never make a run \"not Original\". Discord presence is one: on by\n"
         "  default for everyone (Original too), a preference and not part of the presets; it only shows a line in\n"
         "  the Discord app on the same PC and never touches the game (docs/PRESENCE.md).\n"
         "- **Works yet**: \"not yet\" means the setting is planned and listed, but changing it does nothing so far.\n"
         "\n"
         "The settings live in `%APPDATA%\\Pokemon XD\\settings.ini` (Notepad works). `xd_settings show` prints what a\n"
         "settings.ini means, `xd_settings check` checks one (F10 bug reports include the player's file).\n"
         "\n"
         "For one run only (testing; never saved): `XD_PRESET=original` (pure GameCube whatever settings.ini says),\n"
         "`XD_DISC_TIMING=fast`, `XD_TURBO=<speed>`, `XD_SETTINGS=id=value;id=value`. `XD_REQUIRE_ORIGINAL=1` makes\n"
         "xd.exe refuse to start unless the run is pure Original (for check runs against Dolphin).\n";
}

}
