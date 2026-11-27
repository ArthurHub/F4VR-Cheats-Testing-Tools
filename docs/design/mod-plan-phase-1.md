# Phase 1 commits

The commits of [phase 1](mod-plan.md#phase-1-core), planned milestone by milestone as each starts. Numbering and status are the [work plan's](mod-plan.md#how-the-work-is-done): mod commits `M`, framework commits `F`, each `todo`, `in review` or `done`.

## Milestone 1: Foundation

Done when: the panel opens from Mods Config FO4 VR's quick launch, shows the area pages and a help line; an action runs from a row and from devbench, and says what it did; the mod's settings are edited in Mods Config FO4 VR.

### How it is built

- **The shell starts in this mod.** The framework has the panel's controls (title bar with breadcrumbs, the navigation and content panes, tree rows, search field, footer, Back, targets, the keyboard), `UIImGuiPanel` and the wrist preset. What it lacks is copied from Mods Config FO4 VR and adapted, with names and structure kept close: the help line, the search matcher and search session, the string lookup, the area and page tree, and the panel's host (open, minimize, move, recenter, the wrist's Restore and Exit). It moves to the framework later, when Mods Config moves onto it, so milestone 1 has no framework commit and the submodule stays at Mods Config's version.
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
| M5 | The panel in the world: the quick launch entry, the host, Minimize and Restore with the wrist buttons, the bindings, the config values and the spec page | in review |
| M6 | Search: the matcher and the search session, filtering the area list and the open page | todo |
| M7 | Developer » Session: Where am I, and the test switch behind its `[Debug]` flag, as the panel's first area | todo |
| M8 | The devbench tool: `actions`, `run` with its parameters, `reset`, `panel` (open, close, the page and the search), its state with what is on and the last result, and the rows as targets | todo |
