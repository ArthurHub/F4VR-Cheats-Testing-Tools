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
| M13 | Shortcuts: `ConsoleShortcuts.toml` with its embedded defaults, the list at the top of the Console page that runs one as it is picked | in review |
