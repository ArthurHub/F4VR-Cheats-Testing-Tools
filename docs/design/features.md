# Features

Every feature of the mod, by capability area. The areas work together: a weapon found in the item browser, a place, an actor pointed at and a cheat can all be favorites, parts of a scenario and things a reset puts back.

Each feature has its source and its phase in the [Mod work plan](mod-plan.md):

- **CT**: Cheat Terminal has it; how this mod handles each of its menus is in [Cheat Terminal parity](cheat-terminal.md).
- **PALM**: RobCo PALM (RPS UI Framework) has it; see [PALM parity](palm.md).
- **New**: neither has it.
- Other mods that have it, studied in November 2026 ([Other mods](#other-mods)): **FCM** Fallout 4 Cheat Menu, **F4S** F4Settings, **IDT** In-Game Dev Tools, **MX** Modex, **PR** Proteus, **GME** Give Me Everything, **SR** Sandbox Room.

## Actions

Every operation of the mod is an action: registered once, with an id, its parameters, its [class](#operation-classes) and a result that says what it did. A row of the panel runs an action, and so does everything else:

- Favorites, Recents, Repeat and History keep actions with their parameters, and run them again.
- Quick actions run them without the panel.
- A [scenario](#scenarios) is a named list of them.
- devbench and other mods' tools run them, and register their own, in the same registry.

Two things save actions: a favorite, which is one action, and a scenario, which is a list. A kit is a scenario that only adds items.

## Operation classes

Not every operation has the same consequences. Each action has a class, which decides how the panel treats it.

| Class | Examples | How the mod treats it |
| --- | --- | --- |
| Read-only | Inspect a reference, read actor values | Nothing changes |
| Temporary | God mode, AI frozen, a debug view | Shown on the active-cheats badge while on; Reset turns it off |
| Restorable | Movement speed, timescale, weather | The value before the mod's first change is kept; Reset puts it back |
| Persistent | Add items, add a perk, change the level | Part of the save from then on; Reset does not undo it |
| Destructive | Delete a reference, set a quest stage | Asks for a confirmation that says what cannot be undone, and offers Save first, which makes a save before the action |

- Restoring is scoped to what the mod changed: it records a value the first time it changes it, and nothing else. Other mods and the game may change the same value meanwhile; Reset still puts back the recorded one.
- A temporary cheat lasts for the session. Loading a save starts with none on; keeping them with a save is a setting.
- A restorable value the game keeps in the save (the timescale, an actor value) is still changed when that save loads. Its recorded value is kept in the F4SE co-save, per save game, so the row still shows as changed and Reset still puts it back.
- Extra care, and a refusal where it is unsafe: references the mod did not create, quest-critical actors, persistent references, unloaded objects, and edits to a base record, which change every copy.

## Player

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| God mode | No damage, infinite AP and ammo, as the console's god mode | CT | 1 |
| Immortality | Takes damage, never dies | CT | 1 |
| Health, AP, radiation | Restore, damage or set | CT, New | 1 |
| No radiation | Radiation never builds up | FCM | 1 |
| No survival needs | No hunger, thirst or sleep in Survival | FCM | 2 |
| Ammo | Infinite ammo, grenades and mines; refill; no reload | CT, New | 1 |
| Carry weight | Infinite, or more by an amount | CT | 1 |
| Combat cheats | One-shot kill, always critical, no spread, no sway, perfect VATS, more stored VATS criticals, infinite AP, chem strength, infinite power armor battery, power armor never breaks | CT | 2 |
| Weapon cheats | No recoil, rapid fire, automatic, on the held weapon | CT | 2 |
| Stealth and locks | Perfect stealth, easy lockpicking, instantly unlocked terminals | CT | 2 |
| Item cheats | Infinite items, always legendary drops | CT | 2 |
| Travel | No time passes on fast travel | CT | 2 |
| Movement | Movement speed, animation speed, jump height, height | CT | 1 |
| SPECIAL | A stepper per stat, to 99 or capped at 11 by a setting | CT | 1 |
| XP and level | Add levels, perk points or XP; set the level | CT, New | 1 |
| Perks | The perk chart from the game data with a rank stepper per perk; companion perks | CT | 1 |
| Appearance and name | The looks menu; rename | CT | 2 |
| Chances | Pacify chance, Mysterious Stranger chance | CT | 2 |
| No clip | Walk through everything | PALM | 1 |
| Fly | No clip that moves where the controller points | New | 3 |
| Status effects | Cure or give diseases, addictions and other effects | New | 2 |
| Actor values | Every actor value, a slider each | New | 2 |

### How the cheats work

The mod is a DLL with no plugin, so no cheat is a perk. A cheat is on while the DLL holds it on: nothing is added to the save, and a load starts with it off.

| Route | Cheats |
| --- | --- |
| A flag or an actor value the game has | God mode, immortality, infinite AP, carry weight, no clip, movement |
| One hook on the function that evaluates every perk entry point, `BGSEntryPoint::HandleEntryPoint`: while a cheat is on, the hook overwrites the result of its entry points ([open](open-questions.md#dll-only)) | Always critical, chem strength, easy lockpicking, no sway, no spread, perfect VATS, more stored VATS criticals, the limit on placed mines |
| The outgoing damage multiplier | One-shot kill |
| The detection toggle of the [world toggles](#world) | Perfect stealth |
| The held weapon's data, changed again on each equip and load | No recoil, rapid fire, automatic |
| Logic of the DLL's own, where Cheat Terminal runs a quest script | Infinite ammo, grenades and items; infinite power armor battery; always legendary drops; no time on fast travel; instantly unlocked terminals |
| To find ([open](open-questions.md#dll-only)) | Pacify chance, Mysterious Stranger chance, power armor never breaks |

The hook is one detour on `BGSEntryPoint::HandleEntryPoint` (address library ID 714336, VR `0x14054b7e0`, status 4), with each cheat's entry points taken from Cheat Terminal's perks. The function is variadic and called very often: the detour forwards arguments it cannot count, and must cost nothing while no cheat is on. Each entry point has its own arguments, so where its result lives is checked per cheat, in the game with devbench.

## Items

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Item browser | Every item of the load order by plugin (in load order) and type, with search; an All ammo source | PALM | 1 |
| Browser filters | Non-playable items, equipment slot, legendary; plugins by load order or by name, either way | MX | 2 |
| Blacklist | Items or whole plugins hidden from the browser and search, kept across saves | MX | 2 |
| Item preview | A card of the chosen item's stats (damage, armor rating, weight, value, mods) before adding it. No 3D model: the item spawned at the pointed spot or into the hand is the preview | FCM, MX | 2 |
| Item groups | Cheat Terminal's groups (bobbleheads, magazines, armor families, ...) as filters, or as curated lists shipped as data | CT | 2 |
| Add to inventory | Any amount, the last one remembered; a weapon with its ammo | CT, PALM | 1 |
| Bulk adds | Every crafting component, every key, caps, every magazine or bobblehead | CT | 1 |
| Mods and legendary effects | The mods that fit the held, equipped or chosen item, attached at once or added loose; legendary effects the same way | CT | 2 |
| Remove | Every item (after a confirmation), or chosen items | CT, New | 1 |
| Personal storage | Eight containers that open from the panel: vanilla containers the mod places in a cell, their references kept in the co-save ([open](open-questions.md#dll-only)) | CT | 2 |
| Scratch containers | Two containers to open, purge and copy | CT | 2 |
| Add and equip | Add, then equip; with ROCK, into the hand | New | 2 |
| Spawn in the world | At the pointed spot | New | 2 |
| Objects | Furniture, containers, movable objects and statics, spawned in the world | New | 2 |
| Duplicate | A copy of the held or pointed item | New | 2 |
| Kits | A [scenario](#scenarios) that only adds items (a weapon with its mods, ammo, armor, aid), listed with the items | New, MX | 2 |
| Power armor, ready to wear | A frame with a full set and a fusion core, placed at the pointed spot | GME | 2 |
| Rename | One item in the inventory | PR | 3 |
| Condition | Repair the equipped items; set the health of each power armor piece | New | 2 |
| Weapon inspector | The held weapon's damage, fire rate, reload speed, recoil, spread, range, projectile, ammo and mods; edited live, which changes the base weapon until the game quits ([open](open-questions.md#base-record-edits)) | New, PR | 4 |
| Armor inspector | The chosen armor's rating, resistances, weight and value; edited live, which changes the base armor until the game quits ([open](open-questions.md#base-record-edits)) | PR | 4 |

## Actors

NPCs, creatures, companions and factions. An action on an actor acts on the one pointed at, or a chosen one.

### Spawning

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Spawn an NPC | Any NPC of the load order, Cheat Terminal's 47 as the first list, with a count | CT | 1 |
| Where | Beside the player | CT | 1 |
| Where, pointed | At the pointed spot, or beside the pointed actor | New | 2 |
| Disposition | Temporary ally, neutral, foe; companion if the game allows it without a quest of the mod ([open](open-questions.md#dll-only)) | CT | 1 |
| Leveled actors | Through leveled lists | New | 2 |
| State | Normal, frozen, passive, invulnerable | New | 2 |
| Equipment | Its own, or a kit | New | 3 |

### Changing actors

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Reputation | The player's standing with Cheat Terminal's 22 factions | CT | 2 |
| Health and mortality | Heal, damage, kill, resurrect, essential, invulnerable | New | 2 |
| AI and combat | Enable, disable or freeze AI; start or stop combat; pacify | New | 2 |
| Any faction | Relations and membership for any faction of the load order | New | 2 |
| Equipment | Inspect, add, remove, equip | New | 2 |
| Outfit | Change it, or copy it between the actor and the player | PR | 2 |
| Idles and animations | Play an idle or an animation on the actor, to pose a target | PR | 3 |
| Actor values and behavior | Actor values; aggression, confidence, assistance | New | 2 |
| Scale | Size | CT, New | 2 |
| Summon and go to | Bring the actor to the player, or the player to it | CT, New | 2 |

### Companions and vendors

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Teleport companions | Each vanilla and DLC companion comes to the player, or the player goes to it; the list as data | CT | 2 |
| Companion cheats | Infinite ammo, infinite carry weight, power armor never breaks, essential | CT | 2 |
| Companion values | Affinity (the next dialogue), SPECIAL, height, speed | CT | 2 |
| Teleport vendors | 67 named vendors, the list as data | CT | 2 |

## World

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Date and time | Date and time pickers; freeze the time of day | CT, New | 1 |
| Timescale | A slider with presets | CT | 1 |
| Weather | Every weather of the load order, grouped by kind (clear, rain, fog, storm), the current one shown: set, force, or transition | CT, F4S | 1 |
| Difficulty and damage | The difficulty; incoming and outgoing damage multipliers | CT, New | 1 |
| World toggles | AI, combat AI, detection, grass and the like, with their state shown | New | 2 |
| Clear the area | Kill, pacify or resurrect every actor near the player | New | 2 |
| Reset a cell | Respawn its actors and items | New | 3 |
| Game speed | Slow motion down to a freeze, while the player moves ([open](open-questions.md#game-speed)) | New | 4 |

### Survival

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Saving | Request a save or an autosave; automatic saving on or off | CT | 2 |
| Survival rules | Fast travel, stimpaks heal limbs, companions heal, encumbrance effects | CT | 2 |
| Cell respawn | Hours to respawn a cell, and a cleared cell | CT | 2 |
| Re-enable Survival mode | | CT | 2 |

### Workshops

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Spawn settlers and workbenches | Cheat Terminal's 10 settler types, 5 workbenches and the trade caravan post, at the pointed spot | CT | 2 |
| Workshop actions | Build size ×2 or ÷2; happiness to 100, repair, every component (current workshop or all); every unlock | CT | 2 |

## Navigation

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Map markers | Every map marker of the load order by worldspace, with search; show all, enable all for fast travel | CT | 1 |
| Test cells | Cheat Terminal's debug cells; leaving goes back | CT | 1 |
| Test range | Targets spawned at measured distances, in a test cell or in front of the player, for weapon and lighting tests. A scenario, not a cell of the mod's own | SR | 3 |
| Workshops | Go to any settlement's workbench, from a list | F4S | 2 |
| Bookmarks | Named places with their cell or worldspace, position and facing, kept across saves | CT | 1 |
| Back | Undo the last teleport, from a history of places | New | 1 |
| Nudge | Move the player along X, Y or Z by a step, in units, feet or metres | CT | 2 |
| Teleport to the pointed spot | A blink to where the ray hits | New | 2 |
| Cell browser | Every interior, and exteriors by worldspace and grid | New | 2 |
| Go to an actor or reference | Move the player to it | New | 2 |
| Unstuck | Out of a wall or under the floor, to the nearest valid spot | New | 2 |

## Inspection and manipulation

A **base record** is the definition of a thing (the Combat Rifle), used to find, spawn and read a definition. A **reference** is one instance in the world (that Combat Rifle on that table), used to read and change its state.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Pick | The ray picks a reference; a nearby list, filtered by type, for what the ray cannot hit | New | 2 |
| Inspect a reference | Name, reference and base form IDs, the plugin that defines it and those that change it, cell, position, rotation, type, keywords, flags, enabled, destroyed, locked, owner | New | 2 |
| Inspect a base record | Form ID, plugin, name, type, key stats, keywords, model | New | 2 |
| Inspect an actor | Actor values, factions, perks, inventory, equipment, AI package, combat target | New | 2 |
| Form browser | Every record by type, plugin and form ID; by editor ID too, if the game keeps them ([open](open-questions.md#editor-ids)) | New | 2 |
| Console selection | Make it the console's selected reference | New | 2 |
| Move, rotate, scale | Grab and move it with the hand, or nudge; its size ([open](open-questions.md#moving-references)) | New | 2 |
| Duplicate | Spawn another of its base record | New | 2 |
| Enable, disable, lock, unlock, activate, owner | | CT, New | 2 |
| Unlock | What is pointed at, or the nearest door, terminal or container | CT | 2 |
| Delete | After a confirmation; refused for quest and persistent references | New | 2 |
| Freeze | Stop its movement and physics | New | 3 |
| Physics and 3D | Collision, rigid bodies, velocity, mass; loaded 3D, model path, scene graph | New | 4 |
| Relationships | Linked references, enable parent | New | 4 |

## Quests

Setting a stage runs the quest's scripts; their side effects cannot be undone by setting the stage back.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Quest browser | Find quests by name, plugin or form ID; their stage, status and objectives; set a stage from the quest's own stages; move to its target. Replaces Cheat Terminal's quest fixes | New | 2 |
| Quest lifecycle | Start, stop, complete or reset a quest; complete or fail an objective | New | 2 |
| Aliases | The references the quest's aliases hold | New | 4 |

## Developer tools

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Console | Everything the console prints; a command line on the framework keyboard or the real one, with history | PALM | 1 |
| Console shortcuts | Buttons from `ConsoleCommands.ini`, each running its commands in order | PALM | 1 |
| Snapshot | A file of the state that matters for a bug report: load order (with any plugin whose masters are missing), position, the active cheats, the target | New, IDT | 3 |
| Damage readout | Damage dealt and taken, by type, as it happens | IDT | 3 |
| Debug views | Bounds, axes and names of nearby references; skeletons and bones; interaction zones; collision (CollisionVisualizerF4VR while installed), drawn with CommonFramework's debug draw | New | 2 |
| Globals | Search by editor ID or plugin; filters for switches (0 or 1) and non-zero values; steps of 1 and 10; put one back to its value at start | F4S | 2 |
| Game settings, INI settings | Search and edit live; put one back to its value at start | New | 4 |
| Events | Watch chosen game events as they happen | New | 4 |
| Papyrus and animation | Script and animation-graph state ([open](open-questions.md#feasibility)) | New | 4 |

## Testing sessions

The mod knows what it created and what it changed, so a test can be cleaned up and repeated.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Spawn registry | Every reference the mod spawned, with its base record, where it was placed and how. Kept with the save, in the co-save, and checked as the save loads ([open](open-questions.md#state-across-saves)) | New | 1 |
| Remove spawned | Remove all spawned actors or objects, or one | New | 1 |
| Reset | Every temporary change off and every restorable value back ([classes](#operation-classes)) | New | 1 |
| Registry actions | Respawn the dead, put actors back where they started, summon them, repeat the last group of spawns | New | 3 |
| Save first | A named save made from the panel, and offered in the confirmation of a destructive action: the way back from what Reset does not undo | New | 1 |
| Checkpoints | The named saves, listed and loaded from the panel | New | 3 |

## Scenarios

A scenario is a named list of actions that sets up a test: location, time, weather, cheats, loadout, actor and object spawns, debug views. Running it again gives the same start. It is the mod's one kind of saved list: a kit is a scenario that only adds items.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Scenarios | Make one from what the session did so far; run it | New | 2 |
| Editing | Make one by hand; add, remove, reorder and change its actions | New | 3 |
| Sharing | Export and import scenarios and bookmarks as files | New | 3 |
| Dependencies | A scenario or favorite whose plugin or record is missing says which | New | 3 |
| Provided by mods | Mods register their own scenarios ([extensibility](#integrations-and-extensibility)) | New | 4 |

Examples, from the author's own mods:

- **Weapons** (ROCK, True Scopes): equip a weapon, give ammo, god mode, spawn a target with its AI off, show damage.
- **Combat**: go to a test cell, a kit, five hostile raiders and two friendly settlers, set the difficulty, start combat.
- **Lighting** (Immersive Flashlight): go to a bookmark, midnight, clear weather, freeze the time of day, spawn objects at known distances.
- **Body and interaction** (FRIK, ROCK): equip a weapon and an outfit, spawn objects to handle, hostile AI off, skeleton and interaction zones shown.

## Shared capabilities

They apply across every area, as one system each, and each runs the [actions](#actions) of the registry.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Favorites | Any action with its parameters, kept to run again: a weapon to add, a weather, a place, an actor-value change, a scenario. All favorites of one kind | New | 1 |
| Recents | Recently spawned items, picked actors, changed values | New | 1 |
| Repeat | Run the last action again with the same parameters | New | 1 |
| Active-cheats badge | A small badge on the wrist listing what is on, so no test runs with a cheat forgotten | New | 1 |
| Quick actions | Any action or switch on PALM's wheel, a controller binding or a wrist button, without opening the panel | New | 2 |
| Global search | One field that finds items, actions, places, NPCs and quests | New | 2 |
| History | What the mod did, with its parameters and results | New | 2 |
| Localization | Every string the panel shows goes through one lookup, so translation files can be added without touching the pages ([open](open-questions.md#localization)). Names from the game data come from the game, in its own language | FCM, MX | 1, the files when asked for |

## Integrations and extensibility

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Mods Config FO4 VR | The mod's settings as a config spec page; a master switch that turns off the panel and quick actions but leaves on the cheats that are on | New, FCM | 1 |
| PALM | A section on PALM's wheel for quick actions and opening the panel | PALM | 2 |
| ROCK | Items into the hand | New | 2 |
| Extension API | Other mods register actions, switches, values, diagnostic properties, debug views, scenarios, snapshot sections and inspector sections, in the [registry](#actions) the mod's own features use. Such as FRIK's skeleton, Immersive Flashlight's lights, ROCK's grabbed objects | New | 4 |
| devbench | The mod's actions as a devbench tool, so an agent or a script sets up a test in a running game | New | 4 |

## Other mods

Studied on 26 November 2026, from their Nexus pages (or search excerpts where the page did not load), for features this list lacked.

| Mod | Game | What it adds to this list | Not taken |
| --- | --- | --- | --- |
| [Fallout 4 Cheat Menu](https://www.nexusmods.com/fallout4/mods/110913) (FCM) | Fallout 4, F4SE | No radiation; no hunger, thirst or sleep; an item preview with stats; 11 languages; a master switch that leaves cheats on | The preview's 3D model |
| [F4Settings](https://www.nexusmods.com/fallout4/mods/105617) (F4S) | Fallout 4, F4SE, PrismaUI | Globals with filters and quick steps; weather grouped by kind; teleport to workshops | |
| [In-Game Dev Tools](https://www.nexusmods.com/fallout4/mods/105619) (IDT) | Fallout 4, F4SE, PrismaUI | The damage readout; missing masters in the snapshot | Load-order conflict scanning: previs, record overrides, leveled lists, scripts, navmesh ([not goals](README.md#not-goals)) |
| [Modex](https://www.nexusmods.com/skyrimspecialedition/mods/137877) (MX) | Skyrim SE, SKSE | Browser filters, the blacklist, the item preview, kits as files others share | Multi-select |
| [Proteus](https://www.nexusmods.com/skyrimspecialedition/mods/62934) (PR) | Skyrim SE | Outfits copied between actors, idles, armor and weapon edits, renaming an item | Control of an actor; edits kept as files; character save and switch, its death system, spell edits |
| Give Me Everything (GME) | Fallout 4 | Power armor ready to wear | |
| Sandbox Room (SR) | Fallout 4, plugin | A target range | A cell of its own, which needs a plugin |
| [Cheat Terminal](https://www.nexusmods.com/fallout4/mods/13285) | Fallout 4, holotape | Covered in [Cheat Terminal parity](cheat-terminal.md) | |
