# Mod work plan

The milestones that build the mod, in order. When to release is decided separately, not by this plan.

- **Phase 1, core:** the action model, the console, the item browser, the main cheats, teleporting, NPCs, time and weather, and the workflow that makes a test repeatable.
- **Phase 2, sandbox:** first what Cheat Terminal does not have: pointing at the world, changing actors, scenarios and debug views. Then the entry-point cheats, mods and legendary effects, the quest browser, quick actions and what is carried of the rest of Cheat Terminal.
- **Phases 3 and 4:** [Features](features.md)'s testing and developer-platform features; their milestones are planned when phase 2 ends.

[Cheat Terminal parity](cheat-terminal.md) is a reference of what Cheat Terminal has, not a gate: a feature of it comes when its milestone does.

## How the work is done

- One commit at a time, reviewed and tried in the game before it is committed. Each milestone ends with its "done when", tried in the headset.
- A milestone's commits are planned when it starts, in `mod-plan-phase-<n>.md`. Numbering: mod commits `M`, framework commits `F`. A new commit takes the next free number; a commit keeps its number when it moves to another milestone.
- Every feature is built as [actions](features.md#actions) of the registry, from the first one: the panel's rows, favorites, Repeat, quick actions and scenarios run the same action.
- Game-free code (the action registry, the item index, search, the spawn registry, favorites, value rules) is unit tested, linking the framework and CommonLibF4 with `REL::NO_GAME`.
- A commit that settles an [open question](open-questions.md) updates the design docs.
- A cheat is built the way the game allows without a plugin ([How the cheats work](features.md#how-the-cheats-work)). One that needs a hook gets its VR address verified in the game, with devbench, before it is used.
- Status is `todo`, `in review` or `done`.

## The test set

- Vanilla Fallout 4 VR with the DLC, for every list Cheat Terminal has (items, NPCs, map markers, test cells).
- The author's Mad God Overhaul list, for what mods add: items, NPCs, weather, map markers, perks, and a load order long enough to measure the item index and search.
- A save in Survival mode, a save in an interior and one in the open, for the cheats and teleports that depend on them.
- A save made with a changed value and spawned NPCs, loaded after the game was quit, for Reset and Remove spawned.

## Milestones

### Phase 1: Core

| # | Milestone | Done when | Status |
| --- | --- | --- | --- |
| 1 | Foundation | The panel opens from a binding, shows the area pages and a result line; an action runs from a row and says what it did; a destructive one asks first and offers Save first; the mod's settings are edited in Mods Config FO4 VR | todo |
| 2 | Console | A command typed on the framework keyboard runs and its output shows; a shortcut button from `ConsoleCommands.ini` runs its commands | todo |
| 3 | Item browser | An item of a mod's plugin is found by plugin, type and search, and added in any amount; a weapon comes with its ammo | todo |
| 4 | Player | God mode, immortality, infinite ammo, AP and carry weight, no clip, movement, SPECIAL, XP, level and perks are changed from the panel, and each shows the game's value | todo |
| 5 | Teleport | The player moves to a map marker found by search, to a test cell, and to a bookmark made in another cell, and Back returns | todo |
| 6 | NPCs | A group of a mod's NPCs is spawned beside the player as allies or foes, and Remove spawned removes them and nothing else, also after the save is loaded again | todo |
| 7 | World | The date, time, timescale, weather and difficulty are set and shown | todo |
| 8 | Workflow | A favorite item, place and cheat each run from Favorites; the last spawn repeats; the badge lists the cheats that are on; Reset turns them off and puts changed values back, also after the save is loaded again | todo |

What each milestone holds:

1. **Foundation.** The F4SE plugin on CommonFramework. The panel, its pages, navigation and the result line, on the panel shell that Mods Config FO4 VR uses ([open](open-questions.md#ui-host): reuse it, or move it into the framework first). Opening from a binding. The [action registry](features.md#actions): an action's id, parameters, class and result, with the [class](features.md#operation-classes) deciding the badge, Reset and the confirmation, which offers Save first. The co-save store that recorded values and the spawn registry use. One lookup for every string the panel shows. The mod's config file and its config spec page in Mods Config. The panel's look comes from the design system, designed before this milestone.
2. **Console.** The console's output, the command line on the framework keyboard or the real one, its history, the status line and the shortcut buttons of `ConsoleCommands.ini`, as [PALM's Console](palm.md#console). It comes second because it reaches what the later milestones have not built yet.
3. **Item browser.** The Spawner's index (plugins in load order, the All ammo source, types), search, Add with an amount, a weapon with its ammo, every component, every key, caps, Remove. The index and search measured on the long load order.
4. **Player.** The cheats the game has a flag or an actor value for: god mode, immortality, health, AP and radiation, infinite ammo (refilled), infinite AP, carry weight, no clip, movement speed and jump height. SPECIAL, XP and level, the perk chart with rank steppers.
5. **Teleport.** Map markers of the load order by worldspace with search, show and enable all; Cheat Terminal's test cells; bookmarks kept across saves; Back.
6. **NPCs.** Every NPC of the load order with search, Cheat Terminal's 47 first; a count and a disposition; spawned beside the player. The spawn registry, kept in the co-save, and Remove spawned.
7. **World.** Date and time pickers, freezing the time of day, the timescale, every weather of the load order (set, force, release), the difficulty.
8. **Workflow.** Favorites of every kind, recents, Repeat, the active-cheats badge and Reset. Each is a view of the action registry, so none needs a change to the features built before it.

### Phase 2: Sandbox

| # | Milestone | Done when | Status |
| --- | --- | --- | --- |
| 9 | Pointing | A pointed reference is inspected, killed, resurrected, unlocked, disabled and selected for the console; an item and an NPC spawn at the pointed spot; the player teleports there | todo |
| 10 | Changing actors | A pointed actor's AI is frozen, its faction changed, its equipment and actor values edited | todo |
| 11 | Scenarios | A setup made in the panel (a place, the time and weather, cheats, items, spawns) is saved as a scenario, and running it from another place gives the same start | todo |
| 12 | Debug views | The bounds, axes and names of nearby references and an actor's skeleton are drawn in the world, each a switch that shows on the badge | todo |
| 13 | Entry-point cheats | No spread, no sway, perfect VATS, easy locks, chem strength, always critical and stored VATS criticals work through one hook; one-shot kill, perfect stealth and infinite items work their own way; each shows on the badge ([open](open-questions.md#dll-only)) | todo |
| 14 | Mods and legendary | A mod of the load order is attached to the held weapon, a legendary effect added; a weapon is added and equipped | todo |
| 15 | Quest browser | A quest found by name shows its stage and objectives, a stage is set from its own stages, and the player moves to its target | todo |
| 16 | Quick actions | A cheat toggles from PALM's wheel and from a binding without opening the panel | todo |
| 17 | Cheat Terminal's remainder | Reputation, the vendor and companion teleport lists, the Survival settings, workshop spawns and actions, and personal storage work, as [Cheat Terminal parity](cheat-terminal.md) has them | todo |

- Milestones 9 to 12 are what sets the mod apart, and what the author's own mods need for their tests, so they come before the rest of Cheat Terminal.
- Milestone 13 starts with the hook and no spread alone, tried in the headset. If the hook does not hold, the cheats that need it are not carried, and the milestone keeps the others.
- Milestone 17 holds only what general features carry. What Cheat Terminal does with one script per action (the DLC's own actions, the quest and companion fixes, custom companions, workshop clean-up) is not built.

The other phase 2 features of [Features](features.md) (status effects, kits, duplicates, objects in the world, the form browser, the cell browser, the globals browser, browser filters and the blacklist, ...) join these milestones when their commits are planned.

### Phases 3 and 4

Planned when phase 2 ends, from [Features](features.md): editing and sharing scenarios, registry actions, checkpoints, the snapshot and the damage readout (phase 3); the extension API, game and INI settings, events and devbench (phase 4).
