# Mod work plan

The milestones that build the mod, in order. When to release is decided separately, not by this plan.

- **Phase 1, core:** the item browser, the main cheats, teleporting, NPCs, time and weather, and the workflow that makes a test repeatable.
- **Phase 2, sandbox:** the console, pointing at the world, mods and legendary effects, the combat cheats, the quest browser and the rest of Cheat Terminal.
- **Phases 3 and 4:** [Features](features.md)'s testing and developer-platform features; their milestones are planned when phase 2 ends.

[Cheat Terminal parity](cheat-terminal.md) is a reference of what Cheat Terminal has, not a gate: a feature of it comes when its milestone does.

## How the work is done

- One commit at a time, reviewed and tried in the game before it is committed. Each milestone ends with its "done when", tried in the headset.
- A milestone's commits are planned when it starts, in `mod-plan-phase-<n>.md`. Numbering: mod commits `M`, framework commits `F`. A new commit takes the next free number; a commit keeps its number when it moves to another milestone.
- Game-free code (the item index, search, the spawn registry, favorites, value rules) is unit tested, linking the framework and CommonLibF4 with `REL::NO_GAME`.
- A commit that settles an [open question](open-questions.md) updates the design docs.
- A cheat is built the way the game allows without a plugin. One that needs a hook gets its VR address verified in the game, with devbench, before it is used.
- Status is `todo`, `in review` or `done`.

## The test set

- Vanilla Fallout 4 VR with the DLC, for every list Cheat Terminal has (items, NPCs, map markers, test cells).
- The author's Mad God Overhaul list, for what mods add: items, NPCs, weather, map markers, perks, and a load order long enough to measure the item index and search.
- A save in Survival mode, a save in an interior and one in the open, for the cheats and teleports that depend on them.

## Milestones

### Phase 1: Core

| # | Milestone | Done when | Status |
| --- | --- | --- | --- |
| 1 | Foundation | The panel opens from a binding, shows the area pages and a result line, and the mod's settings are edited in Mods Config FO4 VR | todo |
| 2 | Item browser | An item of a mod's plugin is found by plugin, type and search, and added in any amount; a weapon comes with its ammo | todo |
| 3 | Player | God mode, immortality, infinite ammo, AP and carry weight, no clip, movement, SPECIAL, XP, level and perks are changed from the panel, and each shows the game's value | todo |
| 4 | Teleport | The player moves to a map marker found by search, to a test cell, and to a bookmark made in another cell, and Back returns | todo |
| 5 | NPCs | A group of a mod's NPCs is spawned beside the player as allies or foes, and Remove spawned removes them and nothing else | todo |
| 6 | World | The date, time, timescale, weather and difficulty are set and shown | todo |
| 7 | Workflow | A favorite item, place and cheat each run from Favorites; the last spawn repeats; the badge lists the cheats that are on; Reset turns them off and puts changed values back | todo |

What each milestone holds:

1. **Foundation.** The F4SE plugin on CommonFramework. The panel, its pages, navigation and the result line, on the panel shell that Mods Config FO4 VR uses ([open](open-questions.md#ui-host): reuse it, or move it into the framework first). Opening from a binding. The mod's config file and its config spec page in Mods Config. The panel's look comes from the design system, designed before this milestone.
2. **Item browser.** The Spawner's index (plugins in load order, the All ammo source, types), search, Add with an amount, a weapon with its ammo, every component, every key, caps, Remove. The index and search measured on the long load order.
3. **Player.** The cheats the game has a flag or an actor value for: god mode, immortality, health, AP and radiation, infinite ammo (refilled), infinite AP, carry weight, no clip, movement speed and jump height. SPECIAL, XP and level, the perk chart with rank steppers.
4. **Teleport.** Map markers of the load order by worldspace with search, show and enable all; Cheat Terminal's test cells; bookmarks kept across saves; Back.
5. **NPCs.** Every NPC of the load order with search, Cheat Terminal's 47 first; a count and a disposition; spawned beside the player. The spawn registry for the session, and Remove spawned.
6. **World.** Date and time pickers, freezing the time of day, the timescale, every weather of the load order (set, force, release), the difficulty.
7. **Workflow.** Favorites of every kind, recents, Repeat, the active-cheats badge, Reset, with the [operation classes](features.md#operation-classes) deciding what Reset does and what asks for a confirmation.

### Phase 2: Sandbox

| # | Milestone | Done when | Status |
| --- | --- | --- | --- |
| 8 | Console | A command typed on the framework keyboard runs and its output shows; a shortcut button from `ConsoleCommands.ini` runs its commands | todo |
| 9 | Pointing | A pointed reference is inspected, killed, resurrected, unlocked, disabled and selected for the console; an item and an NPC spawn at the pointed spot; the player teleports there | todo |
| 10 | Mods and legendary | A mod of the load order is attached to the held weapon, a legendary effect added; a weapon is added and equipped | todo |
| 11 | Combat cheats | One-shot kill, no spread, no sway, perfect VATS, perfect stealth, easy locks, chem strength, always critical and infinite items work, each shown on the badge ([open](open-questions.md#a-plugin-or-dll-only): hooks or a plugin's perks) | todo |
| 12 | Quest browser | A quest found by name shows its stage and objectives, a stage is set from its own stages, and the player moves to its target | todo |
| 13 | Cheat Terminal's world | Workshops, companions, Survival, reputation, vendors, personal storage and the DLC actions, as [Cheat Terminal parity](cheat-terminal.md) has them | todo |
| 14 | Quick actions | A cheat toggles from PALM's wheel and from a binding without opening the panel | todo |
| 15 | Changing actors | A pointed actor's AI is frozen, its faction changed, its equipment and actor values edited | todo |

The other phase 2 features of [Features](features.md) (status effects, kits, duplicates, objects in the world, the form browser, the cell browser, the globals browser, browser filters and the blacklist, ...) join these milestones when their commits are planned.

### Phases 3 and 4

Planned when phase 2 ends, from [Features](features.md): sessions, the spawn registry across saves, scenarios and sharing (phase 3); the extension API, debug views, game and INI settings, events and devbench (phase 4).
