# Cheats and Testing Tools design

A VR-native cheat and testing menu for Fallout 4 VR: one panel in the world, operated with a controller ray, that does what Cheat Terminal and RobCo PALM's Spawner and Console do, then goes further. The feature list is written first; architecture and a work plan follow once it is reviewed.

## Documents

- [Cheat Terminal parity](cheat-terminal.md): every menu of Cheat Terminal and how this mod handles it. Priority 1.
- [PALM parity](palm.md): RobCo PALM's Spawner, Console and Developer actions, which now live in RPS UI Framework, and how this mod handles them. Priority 2.
- [Extensions](extensions.md): what neither has, for cheating and for testing mods. Priority 3.
- [Open questions](open-questions.md): decisions the feature list leaves open.

## Priorities

1. **Everything Cheat Terminal has.** A player who uses Cheat Terminal in VR loses nothing by switching. Two exceptions, each replaced: the quest fixes (by the quest browser) and the portable Merchant (by bringing a real vendor). Sources: the menu tree of `CheatTerminal.esp` (gir489 build, 1653 terminal pages, 13 218 menu entries), read from the copy in Modding-Reference (`F4VR/manual-repos/silver/Cheat Terminal`), and the analysis in `F4VR/Analysis/silver/Cheat-Terminal_*`.
2. **Everything PALM has for testing.** The Spawner, the Console with its shortcut buttons, and a place for other mods' developer actions. Source: `FO4VR-RobCo_PALM` 2.1.0 and `FO4VR-RPS_UI_Framework` (`src/settings_menu/`).
3. **Extensions**: the things a DLL and a VR controller make possible, which a terminal menu could not do.

A feature of a later priority does not start before the earlier priority's features are designed, but can be built earlier where it is the same work (the Spawner's load-order index serves Cheat Terminal's item menus).

## Design principles

- Fallout 4 VR only.
- A DLL only, with no plugin, unless a feature proves it needs one ([open](open-questions.md#a-plugin-or-dll-only)).
- VR-native: pointing, grabbing and the world around the player are the input, not a terminal's list of lines. Point at a thing to act on it where Cheat Terminal acts on "the nearest" one.
- A value is one control that shows the current value, not a list of "Set to" entries followed by a list of "Current value" entries.
- Lists come from the load order where the game data has them (items, perks, weather, map markers, factions, NPCs), so DLC and mods show without patches. A curated list ships as data the player can extend, where Cheat Terminal's curation adds something the data lacks (merchants, item groups such as bobbleheads).
- Every change says what it did in a result line. A toggle shows whether it is on.
- The game keeps running while the panel is open.
- A cheat that stays on (god mode, infinite ammo) is visible somewhere outside the panel, so a test run does not happen with a cheat forgotten on.
- The mod's own settings are edited in Mods Config FO4 VR, not in a Configuration menu of its own.

## Names

To be decided ([Open questions](open-questions.md#names)).

| What | Name |
| --- | --- |
| Repository | `F4VR-Cheats-Testing-Tools` |
