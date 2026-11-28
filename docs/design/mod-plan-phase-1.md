# Phase 1 commits

The commits of [phase 1](mod-plan.md#phase-1-core), planned milestone by milestone as each starts. Numbering and status are the [work plan's](mod-plan.md#how-the-work-is-done): mod commits `M`, framework commits `F`, each `todo`, `in review` or `done`.

## Milestone 1: Foundation

Done when: the panel opens from Mods Config FO4 VR's quick launch, shows the area pages and a help line; an action runs from a row and from devbench, and says what it did; the mod's settings are edited in Mods Config FO4 VR.

### How it is built

- **The shell starts in this mod.** The framework has the panel's controls (title bar with breadcrumbs, the navigation and content panes, tree rows, search field, footer, Back, targets, the keyboard), `UIImGuiPanel` and the wrist preset. What it lacks is copied from Mods Config FO4 VR and adapted, with names and structure kept close: the help line, the search matcher and search session, the string lookup, the area and page tree, and the panel's host (open, minimize, move, recenter, the wrist's Restore and Exit). It moves to the framework later, when Mods Config moves onto it, so milestone 1 has no framework commit and the submodule stays at Mods Config's version. Milestone 2 moves it ahead.
- **Layers.** `src/actions/`: the registry, the result and the session tracker, plain std, unit tested in `tests/actions/`. `src/ui/`: the panel, which knows nothing of the game, so a linked test draws it. The host attaches the panel to the world. The actions that reach the game live by area and register at load.
- **Opening.** The mod's quick launch entry calls `closeMenu()`, which closes Mods Config as the player's Exit does (asking first about unsaved changes), and opens the panel on the front page. It needs Mods Config's API 2 (`modsConfigMinVersion = 2`). Without Mods Config FO4 VR the panel cannot be opened: the mod logs one warning, and Mods Config FO4 VR is a requirement.
- **In the world, as Mods Config's.** The panel opens in front of the head at the panel distance and stays in the world. A hold of the pointing hand's grip moves it, a tap is Back, and Restore puts it in front of the player again. A loading screen and the main menu close it without asking, and so do a new game and a save load, which empty the tracker. While a game menu has the controllers, the panel takes no input.
- **Actions.** An action has a dotted id (`player.godMode`, `items.add`), its parameters as typed definitions (int, float, bool, string, a form by plugin and local form ID), its class and a result: done, failed or refused, a message, and data for devbench. The session tracker reads the class. In this milestone it tracks temporary actions, with Reset all; restorable values join with the first one, in milestone 4. devbench's calls are queued to the game thread and answered on the next frame.
- **The front page** has what is on, with Reset all. The last action (8), what was spawned (6) and the named saves (11) are left out until their milestones.
- **The pages.** One area with one page, Developer » Session: **Where am I**, read-only (the cell, worldspace, position and game time), and a temporary test switch that only logs, shown while a `[Debug]` flag is on.
- **Search** uses Mods Config's matcher over the names of areas, pages and rows, not their help.
- **Strings** go through Mods Config's lookup, with the English strings in its file format, embedded in the DLL.
- **Settings:** the panel's distance and scale (a multiple of the design's 24 × 15), and the move, Back and recenter bindings with Mods Config's defaults, each live; and the `[Debug]` page.

### Commits

| # | Commit | Status |
| --- | --- | --- |
| M1 | This plan, and the decisions it makes in the design docs: the shell starts in the mod, the short name, the opening | done |
| M2 | The action registry: an action's id, parameters, class and result; the session tracker, with what is on and Reset all; unit tests | done |
| M3 | The string lookup, Mods Config's, with the English strings embedded; tests | done |
| M4 | The panel, game-free: the title bar with its breadcrumbs, the area list, the content pane, the help line, the front page with what is on and Reset all, the empty states, Back; a page's rows from its actions, a switch or an action row; drawn by a linked test | done |
| M5 | The panel in the world: the quick launch entry, the host, Minimize and Restore with the wrist buttons, the bindings, the config values and the spec page | done |
| M6 | Search: the matcher and the search session, filtering the area list and the open page | done |
| M7 | Developer » Session: Where am I, and the test switch behind its `[Debug]` flag, as the panel's first area | done |
| M8 | The devbench tool: `actions`, `run` with its parameters, `reset`, `panel` (open, close, the page and the search), its state with what is on and the last result, and the rows as targets | done |

## Milestone 2: Console

Done when: a command typed on the framework keyboard runs and its output shows; a shortcut from `ConsoleShortcuts.toml` runs its commands.

### How it is built

- **Capture is the framework's.** The console's lines are copied at the call to `ConsoleLog::AddString` in the console's print function, its only caller (`0x12E3EDF`, the site RPS UI Framework hooks). The call site and the `ConsoleLog` layout go in CommonLibF4VR, tagged after `VRAddressCheck` and devbench run against the game. The hook is a service of the framework's `f4vr/`: installed on first use, it chains onto another plugin's hook of the same call, fills itself from the `ConsoleLog` buffer of what was printed before, and keeps a ring of 4000 lines numbered in order, behind a mutex, as a print can come from any thread. `executeCommand` gives a command to `RE::Console::ExecuteCommand`, which prints it at once and queues it: the game runs it on a later frame, so its output comes then, after the line number `executeCommand` returns. devbench's own `console` tool, which compiles and runs a command in place, is the way to get a command's output at once. The mod's 64 bytes of trampoline, reserved at load, hold it beside the framework's three other hooks, 14 bytes each; the call is written only when Developer » Console first opens, or devbench first asks for the console.
- **The framework moves ahead of Mods Config.** Milestone 2 has framework commits: the submodule is at or ahead of the version Mods Config FO4 VR builds on, which catches up on its own schedule.
- **A command is an action.** `developer.console` takes `command`, one or more lines run in order, each echoed. Its class is persistent: nothing tracked, no Reset, no confirmation. As the game queues every command, one that loads a save, changes cell or quits is safe from a press or from devbench. Its result is "Ran …", with `fromLine` in its data, the line its output comes after.
- **History:** the last 100 commands, a repeat folded into its latest, in `ConsoleHistory.txt` in the mod's folder under `Mods_Config`, so it outlives the session. Earlier and Later recall them; the keyboard's Enter or Run runs one. Up and Down on a physical keyboard need a history callback in the framework's text input, and are left for later.
- **Pages with a view.** A page has a view, rows, or both. The view is a plain-std interface in `Pages.h` that draws the content pane and says what the ray is on, for the help line; the panel keeps the title bar, the area list, the help line, Back, the search and the targets. The search finds a view page by its name; a view that lists things adds its own entries in its milestone. `PageRow` gains fixed parameters, so a row runs its action with them.
- **Developer » Console**, the second page of Developer: the output (following new lines until scrolled up, then a button at its foot with how many new lines came, or Latest; the command in green after `>`, its output in muted green, the mod's own errors in red: the game's text is not parsed for errors), the command line on the framework's text input, the console's selected reference at its left, with Earlier and Later (up and down) and Run; a capture that could not be set up is a line in red; and the shortcuts' list at its top.
- **Shortcuts** are `ConsoleShortcuts.toml` in the mod's folder under `Mods_Config`: each `[[shortcut]]` has a `name` and its `commands`, an array, in the order the file has them. They are a list at the top of the Console page, read from the file again each time it opens: picking one runs its commands at once through `developer.console`, and the list shows none picked again. The defaults, common commands (god mode, immortal, no clip, AI, combat AI, caps, kill, resurrect and unlock the selected reference, the test cell), are embedded and written on first run.
- **Survival:** `bConsoleInSurvival` in `[Console]`, off by default, a switch on the mod's Mods Config page. Off, the Console page refuses commands in a Survival save and says why. On, they run, and the mod sets `bEnableConsoleMenuDuringSurvival` for the session, as Cheat Terminal does. Whether the engine needs it is tried with the Survival save, which settles the open question.
- **devbench:** `run developer.console` answers with `fromLine`; a `console` action gives the lines after a number (`since`); `state` gains `console`: whether output is captured, the line count and the selected reference.
- **Layers.** `src/areas/developer/console/`: history and the shortcut file are plain std, unit tested; the console calls go through the framework.

### Commits

| # | Commit | Status |
| --- | --- | --- |
| M9 | This plan, and its decisions in the design docs and CLAUDE.md | done |
| F1 | CommonLibF4VR: the `ConsoleLog::AddString` call site and the `ConsoleLog` layout, tested on VR | done |
| F2 | Framework: the console service, installed on demand and chaining, its ring of lines and `executeCommand`; tests, README, CHANGELOG, version | done |
| M10 | The submodule at F2; capture started on demand; devbench's `console` action and the console part of `state` | done |
| M11 | `developer.console`: a line at a time, the line its output comes after in the result; history and its file; the Survival rule and flag | done |
| M12 | Pages with a view; the Console page: the output with Latest, the command line with Earlier, Later and Run | done |
| M13 | Shortcuts: `ConsoleShortcuts.toml` with its embedded defaults, the list at the top of the Console page that runs one as it is picked | done |

## Milestone 3: Item browser

Done when: an item of a mod's plugin is found by plugin, type and search, and added in any amount; a weapon comes with its ammo; Remove every item asks first and offers Save first.

### How it is built

- **The index is plain std.** An entry is an item's plugin, local form ID, type, groups and name; the index holds the sources in load order (All plugins, then each plugin with items), the counts by source and type, and the query, unit tested in `tests/items/`. A thin game scan fills it. It is read in one go, on the game thread, the first time the panel opens in a game start: RPS UI Framework's Spawner reads the same arrays in about 6 ms (19 586 items from 33 plugins on the test load order), so there is no progress row and no slicing, and the search counts items from the panel's first open.
- **The scan, as the Spawner's.** It walks the data handler's form arrays for WEAP, ARMO, AMMO, ALCH, BOOK and NOTE, MISC and KEYM, and leaves out runtime forms (`0xFF`), forms with no name or no file, non-playable ones by their record flags (weapon `0x100000`, armor `0x4`, ammo `0x2`), forms with no model where their record has one (Survival's effects are aid records with a name), armor only creatures wear (`playerCannotEquip`), and names with no letter or digit. A form's plugin comes from its form ID (the high byte, or `FE` and the light plugin's index), ranked by the data handler's own file list, not CommonLibF4VR's compiled collection, which does not read Daytripper's: checked with a light plugin's weapon on a list of 323 plugins. Names in Windows-1252 are converted to UTF-8.
- **Types and groups.** The types are All, Weapons, Armor, Ammo, Aid, Books (books and holotapes), Misc and Keys. A group is an entry under its type in the Type dropdown, from the game's keywords where it has them, so a mod's items join: weapons (ballistic, energy, explosives, heavy, melee, unarmed), armor (apparel, the armor families of the game and its DLC, power armor), aid (chems, with the medicines; food; drinks), and misc (components, the scrap item of each `BGSComponent`; bobbleheads, by `BobbleheadKeyword`). Legendary, under weapons and under armor, is an item whose default template, the one it is added with, has a mod on the `ap_Legendary` attach point, as a unique's: the template's mods read from `TESBoundObject::objectTemplate`, the attach point's index from the game's table of typed keywords. Magazines are a group of Books: the books that teach a perk. An item keeps only the groups of its own type. The keywords were checked in the game with devbench's `items`, and every group has one or a rule, so no curated list is needed. Cheat Terminal's curated misc groups (toys, vases, cookware, ...) are left out.
- **Adding** is `TESObjectREFR::AddInventoryItem`, the count after it `GetInventoryObjectCount`, as RobCo PALM does on VR. A form is looked up again by its form ID when the action runs, and a missing one fails. A weapon brings `iMagazinesWithWeapon` in `[Items]` (5 by default; 0 turns it off) magazines of its base weapon's ammo, once per Add whatever the count, at most 500 rounds: the caliber and magazine size (`ammoCapacity`, 1 where it is 0) of the weapon as the game built it, read from the instance data of the stack the add made, so the mods of its default template count (Combined Arms' rifles get their caliber from a receiver), and a weapon with no ammo brings none. Ammo that holds charges (its health, as a fusion core's) is one a magazine.
- **Items » Browser:** From, Type and Each of the n listed pinned above the list under a folding heading that sums them up ("Fallout4.esm · Weapons" and how many), then the items in sections that fold, each with its count: by type with Type All, by group with a type chosen (Other for the items in none), an item in two groups in both, drawn with the framework's `clippedRows`, sorted by name. Each row is the amount control: a slider over round stops (1 to 1000) and the button "Add n" in the value box, starting at 1. A long press on the button opens the framework keyboard for an exact amount, the button's box a whole-number `textEdit`: Done runs the action with it, Back gives the button back. The press is timed with ImGui's hold time, in the mod, as the framework has no long press for its controls yet; the help line says it is there. The help line has the plugin and how many are in the inventory. Items join the panel's search: the area list counts them, and a search that opens the Browser sets From to All plugins. From and Type are the framework's list with each option's count, From's load-order indexes and a rule after All plugins (F3). Each of the n listed (`items.addEach`, persistent) adds an amount (1 to 100) of every item the list shows, up to 1000. Checked against the design's previews with the `[.render]` tests, which draw the panel without the game as Mods Config's do.
- **Items » Bulk adds:** every crafting component, every key (DLC keys while loaded), caps, every magazine and every bobblehead, each with its own amount stops where it has an amount; then Remove every item. Whether adding a bobblehead gives its effect, and how a bobblehead is found, are checked in the game first; where adding does not give the effect, the action gives the bobblehead's perk too.
- **Actions.** `items.add` (`item`, `count`), `items.addComponents` (`count`), `items.addCaps` (`count`), `items.addKeys`, `items.addMagazines` and `items.addBobbleheads` are persistent. `items.removeAll` is destructive. `session.save` (`name`, by default the time) is persistent, a row of Developer » Session.
- **Destructive actions** are the registry's: one runs only with `confirm` set, and `saveFirst` makes a save before it. The panel's confirmation dialog (Cancel, Save first, the verb) and devbench's `run` set the same values, so both take one path. Save first runs `session.save` with "Before <action> HH-MM-SS", so a second one does not overwrite the first, and the action runs once F4SE says the save is done. The save is the console's `save "<name>"` through `f4vr::console`, which the game runs on a later frame; f4sevr's own `SaveGame` is not used, as its VR address and signature are not verified. Save first is disabled in a Survival save, and says so.
- **Remove every item** keeps the Pip-Boy and quest items and removes every other stack, the equipped ones too, one stack at a time. The console's `removeallitems` is not used, as it takes the Pip-Boy; the removal function is verified in the game before it is used.
- **devbench:** an `items` action finds items by a query, a source and a type, with each one's name, plugin, local form ID, type and inventory count, so a script finds a form before `run items.add`. `run` of a destructive action needs `confirm`.
- **Measured** on the Mad God Overhaul list: the scan, and a search under 5 ms a query.
- **Layers.** `src/items/`: the index and its query, plain std. `src/areas/items/`: the scan, the actions and the pages. No framework commit.

### Commits

| # | Commit | Status |
| --- | --- | --- |
| M14 | This plan, and its decisions in the design docs | done |
| M15 | The item index, plain std: sources in load order, types, groups, the query; unit tests | done |
| M16 | The game side: the scan, the plugin of a form, the playable flags, the groups' keywords; `items.add` with its ammo; devbench's `items`. Checked from devbench before any page | done |
| M17 | Items » Browser: From and Type, the item rows, the amount control with its long press, the inventory count in the help line; items in the search | in review |
| M18 | Items » Bulk adds: components, keys, caps, magazines, bobbleheads | todo |
| M19 | Destructive actions: `confirm` and `saveFirst` in the registry, `session.save` waiting for the save, the confirmation dialog, `items.removeAll` | todo |
