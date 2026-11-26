# PALM parity

What RobCo PALM gives for cheating and testing, and how this mod handles it. Since PALM 2.0 the Spawner and the Console live in RPS UI Framework's settings menu (`src/settings_menu/` in `FO4VR-RPS_UI_Framework`), which PALM's Config and RPS UI's own holotape open. Read from PALM 2.1.0 and RPS UI Framework at `b98a5a7`.

PALM's wheel itself (favorite weapons, aid and grenades to the hand, gestures) is not a testing tool and is not copied. This mod uses it instead: see [PALM's wheel](#palms-wheel).

In the [Mod work plan](mod-plan.md), the Spawner is milestone 2, the base of the item browser; the Console is milestone 8 and the wheel milestone 14. The features themselves are in [Features](features.md): the Spawner in [Items](features.md#items), the Console in [Developer tools](features.md#developer-tools), the wheel in [Shared capabilities](features.md#shared-capabilities). The column headings and words are those of [Cheat Terminal parity](cheat-terminal.md).

## Spawner

| Feature | PALM (RPS UI) | This mod |
| --- | --- | --- |
| Sources | Every plugin with items, in the engine's load order, plus an "All ammo" source; with Flying BRICKS loaded, All ammo lists its rounds | As in PALM |
| Types | ALL, WEAPONS, ARMOR, AMMO, AID, BOOKS (books and notes), MISC, KEYS | As in PALM, with the groups of [Items and Equipment](cheat-terminal.md#items-and-equipment) as filters under a type |
| Search | Of the sources, and of the items of the current source and type: every word must be in the name, ignoring case | As in PALM. Also a search across every source |
| Adding | An item's menu: Add ×1, ×5, ×25, ammo ×1, ×25, ×100, ×1000; a weapon also offers ×100 of its ammo | Improved: any amount, the last one remembered; Add to the inventory, to the hand (with ROCK), to a container or follower pointed at, or into the world at the pointed spot |
| Result | A line saying what was added and how many are in the inventory | As in PALM |
| Navigation | Pointer, or triggers and grips to move, open and go back | Pointer, as the rest of the panel ([open](open-questions.md#ui-host)) |
| Index | Built once, of form IDs and names only; a form is looked up again when it is added, and a missing one fails safe | As in PALM |

## Console

| Feature | PALM (RPS UI) | This mod |
| --- | --- | --- |
| Output | Everything the game console prints, captured at a call site in the engine; scrolling up stops following new lines | As in PALM |
| Command line | Typed on the on-screen keyboard or on the real keyboard while the game window has focus. Enter runs, Up and Down recall earlier commands, Page Up and Page Down scroll, Escape clears | As in PALM. Commands run as if typed into the console, so `;` chains and commands that load or quit work |
| Status | The console's selected reference, the keyboard, window focus, and whether output is captured | As in PALM. Pointing at a thing selects it as the console's reference ([inspection](features.md#inspection-and-manipulation)) |
| Shortcut buttons | `ConsoleCommands.ini`: each `[Label]` is a button that runs its lines in order; Reload reads the file again; the defaults are God mode (`tgm`) and No clip (`tcl`) | As in PALM, in this mod's folder under `Mods_Config` |

## Developer actions

| Feature | PALM | This mod |
| --- | --- | --- |
| A shared developer wheel | Mods register actions (a mod-qualified id, a label, a callback on the game task thread) through PALM's Developer API; shown while PALM's Developer mode is on; at most 8 actions across all mods | Replaced: mods keep using PALM's Developer wheel. This mod's [extension API](features.md#integrations-and-extensibility), for actions, values, diagnostics and pages without that limit, comes in phase 4 |

## Opening

| Feature | PALM (RPS UI) | This mod |
| --- | --- | --- |
| From the wheel | Config on PALM's wheel opens Mods Config FO4 VR; RPS UI settings (legacy) opens the Spawner and the Console | A section on PALM's wheel opens the panel, while PALM is loaded |
| Holotape | The ROCK Family Configurator holotape, given when a game starts | [Open](open-questions.md#opening) |

## PALM's wheel

PALM's Menu API lets a mod add a section to the wheel: up to 8 items, each with an icon, a name and an optional quantity; a new section stays hidden until the player turns it on in PALM's settings. This mod adds one, while PALM is loaded: chosen cheats and actions as quick toggles (god mode, no clip, unlock what is pointed at), and Open. The player picks what it holds ([quick actions](features.md#shared-capabilities)).
