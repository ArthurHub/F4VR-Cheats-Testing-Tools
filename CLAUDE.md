# CLAUDE.md

Cheats and Tools FO4 VR (code name `CheatsToolsFO4VR`) is a C++23 F4SE plugin for Fallout 4 VR, built on the [F4VR Common Framework](external/F4VR-CommonFramework/README.md). It is one panel in the world, operated with a controller ray, for cheating, experimenting and testing mods in the running game, without leaving the headset or typing console commands. It is a DLL only, with no game plugin, and Fallout 4 VR only.

Milestones 1 to 3 are built. Foundation: the panel opens from Mods Config FO4 VR's quick launch, with the area list, search, the help line and Developer » Session, and the devbench tool runs any action and drives the panel. Console: Developer » Console runs commands typed on the framework keyboard, with their output, history and shortcuts. Item browser: Items » Browser finds and adds any item of the load order, Items » Bulk adds adds many at once, and Remove every item asks first and offers Save first. Their commits are in [mod-plan-phase-1.md](docs/design/mod-plan-phase-1.md).

## Design

The design is in [docs/design/](docs/design/README.md), and it decides what gets built:

- [README.md](docs/design/README.md): the purpose, the phases, the design principles, the names, how the mod sits beside Mods Config FO4 VR.
- [features.md](docs/design/features.md): every feature by area, with its source and milestone; the action model and the operation classes; how the cheats work without a plugin.
- [mod-plan.md](docs/design/mod-plan.md): the milestones, each with its "done when", and how the work is done. A milestone's commits are planned when it starts, in `mod-plan-phase-<n>.md`.
- [open-questions.md](docs/design/open-questions.md): what is still open. A change that settles one updates the design docs.
- [cheat-terminal.md](docs/design/cheat-terminal.md) and [palm.md](docs/design/palm.md): what Cheat Terminal and RobCo PALM have, and how this mod handles each. References, not gates.
- [design-system/](docs/design/design-system/README.md): the panel's look (tokens, components, previews), shared with Mods Config FO4 VR's, for the C++ that draws it with Dear ImGui.

Rules from the design that shape the code:

- **One action model.** Every operation is a registered action with an id, parameters, a class and a result. The panel's rows, favorites, Run again, devbench and other mods' tools all run the same action.
- **Non-intrusive.** Nothing changes until the player acts, and the mod writes nothing of its own to the save. Cheats do not come back after a load unless the player asks.
- **Tracked and reversible.** The mod tracks what it spawned and changed in the session, and Reset puts it back. A named save is the full rollback.
- **From the load order.** Lists come from the game data, so DLC and mods show. A curated list ships as data only where the data lacks it.
- **DLL only.** A cheat is not a perk: it is built the way the game allows without a plugin, and one that needs a hook gets its VR address verified in the game first.
- **Opened from Mods Config FO4 VR.** The panel opens only from the mod's quick-launch entry in Mods Config FO4 VR, and the mod's settings are edited there, not in a menu of its own.

## Build and test

Needs `VCPKG_ROOT` set, Visual Studio 2022 or 2026 (x64), CMake 4.2+, and `git submodule update --init --recursive`.

```bash
cmake --preset custom                                     # the local preset, copies the DLL to the game; or default
cmake --build --preset custom-debug                       # or custom-release / custom-tracy / custom-package
ctest --test-dir build -C Debug --output-on-failure       # the unit tests
```

- **Presets:** `default` is `cmake-dev + vcpkg + windows + vs2026`, with `release` / `debug` / `tracy` / `package` build presets into `build/`. `tracy` is Release with the Tracy profiler client. In-source builds are blocked.
- **Copy to the game:** `CMakeUserPresets.json` (git-ignored, from `CMakeUserPresets.json.template` in the framework's `mod-template/`) defines the `custom` preset, whose `POST_BUILD_COPY_PLUGIN` and `COPY_PLUGIN_BASE_PATH` copy the DLL and PDB to `<path>/F4SE/Plugins/` on each build. `COPY_PLUGIN_CONFIGURATIONS` limits it to some configurations: `all` (default) or a list such as `Release;Tracy`.
- **Packaging** is the `package_mod` target (the `package` presets): a versioned `.7z` of the DLL and `data/mod/` in `build/package/`, named from `FRIENDLY_NAME` and `VERSION` in `CMakeLists.txt`.
- **CI:** `.github/workflows/build.yml` builds Release and runs the unit tests on each push and pull request to `main`; `maintenance.yml` runs pre-commit there and commits its fixes back.

### Unit tests

Game-free code (the action registry, the item index, search, the spawn registry, favorites, value rules) is unit tested. Catch2, in two executables set up in [tests/CMakeLists.txt](tests/CMakeLists.txt), where a new test file and the sources it covers are listed ([the framework's guide](external/F4VR-CommonFramework/docs/mod-tests.md)). `MOD_BUILD_TESTS` (ON) builds them.

- `tests/<area>/*Tests.cpp`: **plain std** logic, compiled with the sources it covers and no PCH, F4SE or CommonLibF4. The first choice: keep game-independent logic in a plain-std file of its own and test it here.
- `tests/linked/<area>/*Tests.cpp`: code that needs the framework and CommonLibF4, linked with them and the mod's embedded resources. There is no game in the process (`REL::NO_GAME`): a test that calls the game crashes with an access violation, so nodes, forms, the player and OpenVR stay out of reach.
- The mod's name and the folder start each test's CTest name (`CheatsToolsFO4VR: linked: Config: ...`), which the VS Code Testing panel shows as a tree. A test file's name is unique across the folders.

Behavior in the game is checked from a script through the mod's devbench tool, then tried in the headset.

## Code style

- After editing code, run `pre-commit run --files <changed files>`: clang-format for `src/` and `tests/`, Prettier for JSON outside `data/config/`, and the repo's other checks (`.pre-commit-config.yaml`). After cloning, `pre-commit install` once.
- clang-format (`.clang-format`): 180 columns, 4-space indent, CRLF, `T* p`, indented namespaces, braces on their own line for classes, functions and namespaces.
- camelCase variables and functions, PascalCase types; all project code in `namespace cheats_tools`.
- Log with the framework's `logger::trace/debug/info/warn/error`.
- Widely used includes go in the precompiled header [src/PCH.h](src/PCH.h), which does `using namespace f4cf;`.

## Architecture

[src/CheatsToolsFO4.cpp](src/CheatsToolsFO4.cpp) holds the F4SE exports, which forward to the mod class: a `ModBase` subclass (global `g_cheatsToolsFO4`) implementing the framework's lifecycle hooks:

- `onModLoaded()`: F4SE load; the texts, the actions and areas, the quick launch entry, and the devbench tool.
- `onGameLoaded()`: once, when the game finishes loading.
- `onGameSessionLoaded()`: on a new game and on every save load.
- `onFrameUpdate()`: every frame while the player is loaded.

| Component        | Files                                                                    | Responsibility                                                           |
| ---------------- | ------------------------------------------------------------------------ | ------------------------------------------------------------------------ |
| **CheatsToolsFO4** | [src/CheatsToolsFO4.h](src/CheatsToolsFO4.h) / [.cpp](src/CheatsToolsFO4.cpp) | The mod class, the F4SE entry points, the devbench tool's description     |
| **Config**       | [src/Config.h](src/Config.h) / [.cpp](src/Config.cpp)                    | The mod's TOML config through `ConfigBase` (global `g_config`), reloaded live |
| **Actions**      | [src/actions/](src/actions/)                                             | Plain std. `ActionRegistry`: every action by id, its parameters checked and defaults filled, run on the game thread, with run listeners. A destructive action gets `confirm` and `saveFirst`, runs only with `confirm`, and with `saveFirst` runs the save action (`setSaveFirst`) first. A run that saves answers `Pending` and waits, one at a time, for `onGameSaved` with its save's name (then the action that waited runs), failing after `SAVE_TIMEOUT` (`update`) or dropped on a session load (`dropPending`); each gives the final results for the panel to show. `SessionTracker`: the temporary actions the mod turned on and Reset all, cleared on a session load. Both are members of the mod class |
| **Strings**      | [src/strings/](src/strings/)                                             | Every text the panel shows, by key, through `g_strings` (`get`, `format`): Mods Config's `Translations`, filled at load from the embedded [data/strings/CheatsToolsFO4_en.txt](data/strings/CheatsToolsFO4_en.txt) (`$key<TAB>text` per line, UTF-8; a game translation file in UTF-16 LE reads the same). A new text is a line there |
| **GamePanel**    | [src/game/GamePanel.h](src/game/GamePanel.h) / [.cpp](src/game/GamePanel.cpp) | The panel in the world: the quick launch entry (`openPanel`, which closes Mods Config, API 2), the `UIImGuiPanel` in front of the player, Minimize to the wrist's Restore and Exit, Back, move and recenter. A press is acted on in `onFrameUpdate`. Closed by a loading screen, the main menu and a session load |
| **Areas**        | [src/areas/](src/areas/)                                                 | The shipped areas: `registerActions` registers every area's actions at load, `panelAreas` lists the areas, pages and rows, built again as the config changes. An area's actions live under `src/areas/<area>/`. Developer » Session: Where am I; Save (`session.save`, the console's `save "<name>"`, pending until F4SE's post-save message, which the mod class queues from `onF4SEMessage` to the next frame; refused in Survival; `SaveNames` is plain std), also the save Save first makes, "Before <action> HH-MM-SS"; and the test switch while `bShowTestSwitch` in `[Debug]` is on. `developer/console/`: `developer.console` gives a command, a line at a time, to the game through the framework's `f4vr::console`; the game runs it on a later frame, and its output comes into the console's lines after the result's `fromLine`; refused in a Survival save unless `bConsoleInSurvival` in `[Console]` is on. `CommandHistory` and `ConsoleCommands` are plain std. `items/`: `ItemScan` reads the load order's items into the index once the game's data is loaded (the plugin from the form ID, the playable and model rules, which leave out mods' data records: a weapon flagged can't drop, non-combat and non-hostile, armor with no armor addon, a model that is an editor marker; the groups from a table of keyword editor IDs and rules, checked in the game with devbench's `items`, `misc.data` for Sim Settlements 2's and Workshop Framework's tagged records and misc items with no keyword, value or weight); `ItemActions` holds the index, read on first use (the panel's first open asks for it), `items.add`, which adds through `AddInventoryItem` with `iMagazinesWithWeapon` magazines of a weapon's ammo, and `items.addEach`, an amount of every item a source, a type and a query list, up to 1000. Items » Browser is `ItemBrowserView`, a page view over an `ItemBrowserHost` (a test gives it without the game): under a folding heading From and Type (the framework's `labelledDropdown` with counts, From's load-order indexes and a rule; plugins and types with no items left out) and Each of the n listed, then the items in folding sections (by type, or by group with a type chosen) in a list of their own that draws only the lines in sight, each a slider over `AMOUNT_STOPS` with Add, a long press on Add typing an exact amount, and the favorite star in the slot; it counts its matches for the panel's search, a search opens the folded sections it finds items in, and a search that opens it sets From to All plugins. `Inventory`: the adds the item actions share (`addItem` with a weapon's ammo, `weaponAmmo` as the game built the weapon, `itemName` without its sorting tag). Items » Bulk adds is `BulkAddsView`, a page view over a `BulkAddsHost` (a test gives it without the game), its rows by section, each run through the host: `BulkActions` holds `items.addComponents`, `items.addCaps`, `items.addKeys` and `items.addMagazines` (every item of a group through `ItemIndex::everyItem`, keys and magazines skipped where had; a magazine gives its perk as added), `items.addBobbleheads` (the 20 placed vanilla bobbleheads picked up by the player with `ActivateRef`, as Cheat Terminal does, since an added one has no effect: the vanilla pickup script gives it; a taken one is deleted and skipped), `items.addAmmo` (magazines for the weapon in hand or each ammo of the weapons carried) and `items.addKit`; its last section is Remove every item, a destructive row. `RemoveAll`: `items.removeAll`, destructive, each stack of the player's inventory removed with `RemoveItem` by its place in its item's chain, but what the plain-std keep rule (`items/KeepRule`) keeps: the Pip-Boy, quest items (`IsQuestObject`), items not playable (the record's flag, `flaggedNotPlayable`, or no name), holotapes and worn power armor; the inventory read again after, a stack still there failing the result; `playerStacks` for devbench's `inventory`. `ItemKits`: `ItemKits.toml`, each `[[kit]]` a `name` and its `items` (`plugin`, `form` within it, `count`), read as the page opens and at each `items.addKit`, the defaults embedded as `IDR_KITS` and written on the first run; an item not in the load order is skipped and counted. Developer » Console is `ConsoleView`, a page view over a `ConsoleViewHost` (a test gives it without the game): top to bottom the output from the framework's capture with its position bar, the shortcuts under a folding heading (folded at first, kept while the game runs), each a row with Run and the favorite star in a pane of three that scrolls (`ConsoleShortcuts`: `ConsoleShortcuts.toml`, each `[[shortcut]]` a `name` and its `commands`, read as the page is first drawn and again as they open, the defaults embedded as `IDR_SHORTCUTS` and written on the first run), and the command line with the selected reference inside its field, Earlier, Later and Run; the history in `ConsoleHistory.txt` |
| **Items**        | [src/items/](src/items/)                                                 | Plain std. `KeepRule`: why Remove every item keeps a stack. `ItemIndex`: every item of the load order as the game's scan gives it (plugin, form ID, type, groups, name, data), kept in name order without the "[...]" sorting tags (`withoutTag`), the same name in load order and then by form ID; its options from `[Items]`, set at each ask in `itemIndex()` and counted by `revision()` so a list takes itself again: one item of each name in a pair (`sameNameCount` for the help line), data items hidden, names shown and searched without their tags (`name(place)`); the browser's sources (All plugins, each plugin with items) and Type list (All, each type and its groups), the count of each pair, the items of a pair that match a query, every item of a type or group whatever the options (`everyItem`, for a bulk add), and an item by plugin and local form ID; sources and filters by id (`all` or a plugin; a type's or a group's, `weapons.energy`). Names are folded once (`search::FoldedName`). `GameText`: a game text as UTF-8 |
| **Search**       | [src/search/](src/search/)                                               | Plain std. Mods Config's matcher (each word starts a word of a name, case and accents ignored), and `searchAreas`: the pages and rows of the area list that a query finds, with their area's and page's names as context, and a page or area found by its name with all of it. A list of a later milestone joins it |
| **Tool**         | [src/tool/](src/tool/)                                                   | The mod's devbench tool, its actions run on the game thread: `actions` (each action's id, class, params, page, on), `run` (an action by id with its params, through the registry as a row runs it, its result told by the help line too; a destructive one with `confirm`, and `saveFirst` answers `pending`), `reset` (the front page's Reset all), `panel` (open, close, a page by `<area>.<page>`, a search), `console` (the lines the game console printed after a number, starting the framework's capture), `items` (the load order's items of a source and a type that match a query, with each one's form, groups and count, and its keywords on request), `inventory` (the player's stacks, each with why Remove every item keeps it), and `state` (the panel, what is on, the last result, the run waiting for a save, the confirmation that is open, the console). `ActionJson`: values, params, actions and results as JSON. The panel's target kinds: `area`, `page`, `row` (by action id), and the framework's `button`, the confirmation's buttons by their labels. A new action needs nothing here |
| **UI**           | [src/ui/](src/ui/)                                                       | The panel, game-free, drawn with the framework's controls; its shell copied from Mods Config's where the framework lacks it. `ToolPanel`: title bar, area list, content pane (front page or a page), help line, Back, and the confirmation (the design's ConfirmDialog, one at a time): a destructive row, the panel's or a view's through `runRow`, opens it instead of running; the verb runs with `confirm`, Save first with `saveFirst` too (disabled while the host's `saveBlocked`, the dialog saying why), Cancel, Back, Minimize and Close drop it; a row gets each result through its `RowResultHandler`, and a pending run's last one once the game has saved. `Pages.h`: areas and pages, each row an action id as a switch or an action row, and a page's own `PageView` above its rows where rows do not do (a view that lists things keeps the panel's query through `search`, and its count joins the area list's), its texts by key (`area.<id>`, `page.<area>.<page>`, `action.<id>`, each with `.help`). `Navigation`: the selection and Back, plain std. `ActionRows`: every action row, the panel's and the views', as the design's ActionRow (`drawActionRow`): the framework's `labelledAction` (the amount control or a plain button in the value box's place, a long press typing an exact amount where asked, the amber dot) with the favorite star in its slot, or the slot empty; a row's last result (`RowResult`), its mark the framework's `ResultMark`; a search's underlined ranges (`foundIn`) and muted text (`drawMutedText`). `Rows`: a row's slot with the favorite star, which only draws until Favorites (milestone 8); a switch row is the framework's `labelledSwitcher`, with `Labelled`'s dot, slot and key (the action id). `Theme.h`: the design tokens by hand |

Add a row for each component as the mod grows.

### Config

[data/config/CheatsToolsFO4VR.toml](data/config/CheatsToolsFO4VR.toml) is the shipped config. It is embedded in the DLL (resource `IDR_CONFIG`) and written on first run to `%USERPROFILE%\Documents\My Games\Fallout4VR\Mods_Config\CheatsToolsFO4VR\CheatsToolsFO4VR.toml`. Its own values are in `[Panel]`: the panel's size and distance, and its Back, move and recenter bindings, Mods Config's defaults; in `[Console]`: whether the console runs in a Survival save; and in `[Items]`: how many magazines of its ammo an added weapon comes with, and the item browser's options (one item of each name, data items hidden, sorting tags hidden). The mod's favorites, bookmarks and other kept data go in files of their own under the same folder, not in the config: `ConsoleShortcuts.toml`, `ConsoleHistory.txt`, `ItemKits.toml`.

- The main section is `[CheatsToolsFO4VR]`: it must match `NAME` in `CMakeLists.txt`, which the config reads as both the file name and the default section.
- `[Debug]` holds the framework's keys (log level and pattern, flow flags, data dumps, debug draw): [debug-config.md](external/F4VR-CommonFramework/docs/debug-config.md).
- To add a value: a member in `Config.h`, a read in `Config::loadConfigInternal()` (`config[SECTION]["key"].value_or(default)`, the default for a key that is missing or of another type), the key in the shipped file, and its row in the Mods Config spec. Write a float with a decimal point (`1.0`), a string in quotes, and a Windows path in single quotes (`'Textures\CheatsToolsFO4VR\icon.dds'`), where a backslash is not an escape.
- The file is watched and reloaded on change, on the watcher's thread, so `loadConfigInternal()` only reads values. Anything that calls into the engine goes in a `subscribeForConfigChangedEvent` callback, which runs on the game thread before the next frame, or in `onFrameUpdate()`.
- Bump `iVersion` in `[Debug]` when the shipped file changes after a release, so existing users' files are migrated. Saves go through `saveConfigValue(s)`, which change only the values and keep the file's comments and layout.

### Mod data

`data/mod/` is the mod's game `Data` tree, packaged beside the DLL. `Meshes\CheatsToolsFO4VR\f4cf\` and `Textures\CheatsToolsFO4VR\f4cf\` hold only the framework assets the mod uses: the sphere mesh and texture, which the fingertip marker at the wrist buttons draws, and `vrui\exit.DDS`, the wrist Exit. A feature that uses another framework asset (a binding prompt's icons, the wand activation sphere's) copies it from `external/F4VR-CommonFramework/mod-template/`, and a framework update copies again the ones shipped. The mod's own assets go beside them.

`data/mod/ModsConfigFO4/Config/CheatsToolsFO4VR/spec.json` is the mod's page in Mods Config FO4 VR, a config spec of the settings in the TOML. A key added to, renamed in or removed from the TOML changes its row there, with the same default ([the config spec guide](https://github.com/ArthurHub/F4VR-Mods-Config/blob/main/docs/for-mod-authors/README.md)).

## Framework

The framework is the submodule `external/F4VR-CommonFramework`, at or ahead of the version Mods Config FO4 VR builds on, since the two mods share the panel's controls; Mods Config catches up on its own schedule. The panel shell (help line, search, string lookup, area tree, the panel's host) starts in this mod, copied from Mods Config FO4 VR's where the framework lacks it, with names and structure kept close; it moves to the framework when Mods Config moves onto it. A change to the framework is a framework commit (`F` in the plan's numbering).

The framework's [CLAUDE.md](external/F4VR-CommonFramework/CLAUDE.md) maps its subsystems and lists its traps: most bugs come from running code on the wrong thread (the render, config load, OpenVR and devbench threads) or from a lifetime that ends too soon. Read the matching README, under `external/F4VR-CommonFramework/`, before using a subsystem:

| Need                                                         | Read                                                  |
| ------------------------------------------------------------ | ----------------------------------------------------- |
| Config values, live reload, overrides, migration             | `src/config/README.md`                                |
| Controller input, input suppression, haptics                 | `src/vrcf/README.md`                                  |
| In-world VR UI: panels and buttons from text and images      | `src/vrui/README.md`                                  |
| Dear ImGui content on world-space quads, its themed controls, the VR keyboard | `src/imgui/README.md`, `src/imgui/controls/README.md` |
| Lines, images and text drawn over the VR view                | `src/render/README.md`                                |
| Game state: nodes, skeleton, weapon and menu state, HUD      | `src/f4vr/README.md`                                  |
| Papyrus: native functions, calling scripts                   | `src/f4vr/README.md` (Papyrus)                        |
| Debug draw overlay, the `[Debug]` config keys                | `src/debug/README.md`, `docs/debug-config.md`         |
| Timing a hot path (`F4CF_PERF_SCOPE`), Tracy                 | `src/perf/README.md`                                  |
| The mod's devbench tool: keep its description and `state` current as actions land | `src/devbench/README.md`         |
| The mod's page and quick-launch entry in Mods Config FO4 VR  | `src/modsconfig/README.md`                            |

## Game addresses

The framework has no addresses of its own: they are CommonLibF4VR's, tagged `// VR: tested`, `checked` or `broken (why)`. Before using an RVA, struct offset or hook target, read the F4VR reference library's guide, `C:\Stuff\GitHub\Mine\Modding-Reference\F4VR\CLAUDE.md`, and cite the source of each address in a code comment. An address from flat Fallout 4 is not valid on VR without a mapping.

## Dependencies

`vcpkg.json` lists them. Its `builtin-baseline` is the framework's, `5cd4931b18d49c77074703cf293a7837ac7506fa`, which CommonLibF4 builds with: keep it, unless CommonLibF4 is verified to build with the new one.
