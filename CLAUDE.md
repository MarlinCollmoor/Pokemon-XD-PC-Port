# Pokemon XD PC port: notes for Claude

## Build

- `build.bat release` builds into `build\release\bin` (`xd.exe` plus the test tools such as `xd_settings_test.exe`).
- Run it from PowerShell with the full path: `cmd /c "E:\Pokemon-XD-PC-Port\build.bat release"`. Git Bash's `cmd //c "build.bat ..."` cannot find the file.
- The game code comes from a decomp snapshot (`snapshot/<id>`, the active one is named in `snapshot/CURRENT.txt`). The snapshot is not in git and is synced from the decomp repo (`E:\Pokemon-XD-Decomp`, `tools/sync_decomp.py`).
- Don't edit the snapshot to hook into a decomp function. Instead:
  - Rename the function for that one source file in `games/xd/CMakeLists.txt`, for example `list(APPEND _defs "menuUseItemSkill=PortXD_RealUseItemSkill")` inside `if (_src MATCHES "/game/menuUseItem[.]cpp$")`.
  - Define the original name in a port file that calls `PortXD_Real...`.
  - Functions that the game's tables point to are listed in `games/xd/src/data/main_program_functions.inc` (`CODEREF`).
- New port `.cpp` files must be added to the long source list in `games/xd/CMakeLists.txt`.

## Settings

- Register settings in `games/xd/src/xd_settings.cpp`: `D::Bool(id, C::Gameplay, name, description, originalValue, enhancedValue)` with `.OriginalNote(...)`, `.ForGames({kGameId})` and `.Implemented()`.
- Read a setting at runtime with `engine::settings::Global().Bool("id")`. `.Get()` is live, so a change takes effect immediately.
- To show a setting on the in-game SETTINGS page, add a row to `kRows` in `games/xd/src/settings_menu.cpp`. `gameplay.*` rows land in the SPEED section.
- Translations go in `locale/de.txt` as pairs: `= English` on one line, `> German` on the next.
- `xd_settings_test.exe` has one failure that was there before: "the shared settings apply to every game".

## Testing in the game (scripted, without touching the player's files)

1. **Copy the player's data** to the scratchpad, leaving out the big or private folders:
   `robocopy "$env:APPDATA\Pokemon XD" "<scratch>\data" /E /XD recordings logs savestates save_backups`
   robocopy's exit code 1 means files were copied, which is success.
2. **Environment variables:**
   - `XD_DATA_FOLDER=<scratch>\data`
   - `XD_WINDOW_OFFSCREEN=1`. A hidden window gives black screenshots.
   - `XD_DETERMINISTIC=1`
   - `XD_INPUT_CLOCK=frames`
   - `XD_SETTINGS="cheats.enabled=on;gameplay.some_setting=on"` overrides settings for this run only.
   - Set `XD_SETTINGS_DIR` only when the run must write settings or the card.
3. **Start the game** with `Start-Process "...\build\release\bin\xd.exe" -ArgumentList "\"<disc.rvz>\"" -RedirectStandardError run.err -WorkingDirectory ...\build\release\bin`, then `WaitForExit`.
   The disc is `E:\PokemonXD-PC\Pokemon XD - Gale of Darkness (USA)\Pokemon XD - Gale of Darkness (USA).rvz`.
4. **`XD_INPUT_SCRIPT`** is a list of `frame:button` presses. This one continues the save and reaches the field by about frame 2700:
   `300:start,420:a,480:a,540:a,600:a,660:a,720:a,780:a,840:a,900:a,960:a,1020:a,1080:a,1140:a,1200:a,1300:a,1450:a,1680:up,1720:a`
   End the list with `N:exit` to quit.
5. **Game screenshots:** `XD_SHOT_DIR=<dir>` and `XD_SHOT_FRAMES="3150,3250"` write `f<frame>.png` files.

### Paths from the field (party: Guzzlord first, Monferno second)

| Goal | Inputs |
|---|---|
| Pause menu | `start`. Order: POKéMON, P★DA, ITEMS, SAVE, EXIT |
| Summary | `start`, `a`, `a`, `a` |
| P★DA (shows money and POKé COUPONS) | `start`, `down`, `a` |
| Bag | `start`, `down`, `down`, `a`. It opens on ITEMS. TMs is the third pocket (`right` twice) and BERRIES the fourth |
| Teach a TM to Monferno | Bag → TM pocket, then `a` (USE), and keep pressing `a` through the messages. At "Teach which POKéMON?" press `down` to pick Monferno, then `a` |

Leave about 150 frames between presses in menus.

### Port menus: SETTINGS page, cheat menu and others

- These are not opened with game input. Use `XD_MENU_SCRIPT` and pick the page with `XD_MENU_SCRIPT_PAGE`:
  - `cheats`: the cheat menu.
  - `online`, `battle`, `mods`, `refusal`, `note`: other pages.
  - Unset: the SETTINGS page. Without `XD_MENU_SCRIPT_PAGE`, `frame@cheats:` does **not** open the cheat menu.
- Script format: `frame:step;step;...`. The steps are:
  - `wait N`
  - `press a|b|x|y|z|start|up|down|left|right|l|r`
  - `window name`: a screenshot to `XD_MENU_SHOT_DIR\name.png`
  - `close`
- In the cheat menu, `l` and `r` change the group (CATCHING, EXP, ITEMS, BATTLE). Each group starts on its first row.
- Example: open the cheat menu's ITEMS page and add 50,000 coupons:
  `XD_MENU_SCRIPT_PAGE=cheats`
  `XD_MENU_SCRIPT="2800:wait 30;press r;wait 10;press r;wait 10;press down;wait 10;press down;wait 20;window before;press right;wait 10;press a;wait 40;window after;close"`
- Cheat actions without the menu: `XD_CHEAT_ACTIONS="2600:give_item 289 1,2610:coupons 50000"` (frame:action). It needs `cheats.enabled=on`. Item 289 is TM01. To get item numbers, run `xd_data_mods.exe <disc> --labels item`.
- Check `run.err` for log lines such as `[cheats]`, `[port menu] script:` and `[dev menu] give_item`.

### Save states

- `XD_SAVESTATE_FILE=<file>` and `XD_SAVESTATE_SCRIPT="3900:savefile,4200:loadfile"`.
- A state only loads with the same exe, and only after CONTINUE.

## Working rules

- Ask before committing or pushing.
- Cheats mark a playthrough as "cheats used" for good, so test with a copied data folder.
