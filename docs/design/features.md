# Features

Every feature of the mod, by capability area. The areas work together: a weapon found in the item browser, a place, an actor pointed at and a cheat can all be favorites, parts of a scenario and things a reset puts back.

Each feature has its source and its phase in the [Mod work plan](mod-plan.md):

- **CT**: Cheat Terminal has it; how this mod handles each of its menus is in [Cheat Terminal parity](cheat-terminal.md).
- **PALM**: RobCo PALM (RPS UI Framework) has it; see [PALM parity](palm.md).
- **New**: neither has it.
- Other mods that have it, studied in November 2026 ([Other mods](#other-mods)): **FCM** Fallout 4 Cheat Menu, **F4S** F4Settings, **IDT** In-Game Dev Tools, **MX** Modex, **PR** Proteus, **GME** Give Me Everything, **SR** Sandbox Room.

## Operation classes

Not every operation has the same consequences. Each feature's operations fall into a class, which decides how the panel treats them.

| Class | Examples | How the mod treats it |
| --- | --- | --- |
| Read-only | Inspect a reference, read actor values | Nothing changes |
| Temporary | God mode, AI frozen, a debug view | Shown on the active-cheats badge while on; Reset turns it off |
| Restorable | Movement speed, timescale, weather | The value before the mod's first change is kept; Reset puts it back |
| Persistent | Add items, add a perk, change the level | Part of the save from then on; Reset does not undo it |
| Destructive | Delete a reference, set a quest stage | Asks for a confirmation that says what cannot be undone |

- Restoring is scoped to what the mod changed: it records a value the first time it changes it, and nothing else. Other mods and the game may change the same value meanwhile; Reset still puts back the recorded one.
- Cheats last for the session. Loading another save starts with none on; keeping them with a save is a setting.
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

## Items

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Item browser | Every item of the load order by plugin (in load order) and type, with search; an All ammo source | PALM | 1 |
| Browser filters | Non-playable items, equipment slot, legendary; plugins by load order or by name, either way | MX | 2 |
| Blacklist | Items or whole plugins hidden from the browser and search, kept across saves | MX | 2 |
| Item preview | A card of the chosen item's stats (damage, armor rating, weight, value, mods) before adding it; a 3D model later | FCM, MX | 2, model 4 |
| Item groups | Cheat Terminal's groups (bobbleheads, magazines, armor families, ...) as filters, or as curated lists shipped as data | CT | 2 |
| Add to inventory | Any amount, the last one remembered; a weapon with its ammo | CT, PALM | 1 |
| Bulk adds | Every crafting component, every key, caps, every magazine or bobblehead | CT | 1 |
| Mods and legendary effects | The mods that fit the held, equipped or chosen item, attached at once or added loose; legendary effects the same way | CT | 2 |
| Remove | Every item (after a confirmation), or chosen items | CT, New | 1 |
| Personal storage | Eight containers that open from the panel | CT | 2 |
| Scratch containers | Two containers to open, purge and copy; making quest items droppable | CT | 2 |
| Add and equip | Add, then equip; with ROCK, into the hand | New | 2 |
| Spawn in the world | At the pointed spot | New | 2 |
| Objects | Furniture, containers, movable objects and statics, spawned in the world | New | 2 |
| Duplicate | A copy of the held or pointed item | New | 2 |
| Kits | A named set of items (a weapon with its mods, ammo, armor, aid) added in one action | New, MX | 2 |
| Power armor, ready to wear | A frame with a full set and a fusion core, placed at the pointed spot | GME | 2 |
| Rename | One item in the inventory | PR | 3 |
| Condition | Repair the equipped items; set the health of each power armor piece | New | 2 |
| Weapon inspector | The held weapon's damage, fire rate, reload speed, recoil, spread, range, projectile, ammo and mods; edited live, which changes the base weapon ([open](open-questions.md#base-record-edits-across-sessions)) | New, PR | 4 |
| Armor inspector | The chosen armor's rating, resistances, weight and value; edited live, which changes the base armor ([open](open-questions.md#base-record-edits-across-sessions)) | PR | 4 |

## Actors

NPCs, creatures, companions and factions. An action on an actor acts on the one pointed at, or a chosen one.

### Spawning

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Spawn an NPC | Any NPC of the load order, Cheat Terminal's 47 as the first list, with a count | CT | 1 |
| Where | Beside the player | CT | 1 |
| Where, pointed | At the pointed spot, or beside the pointed actor | New | 2 |
| Disposition | Temporary ally, companion, neutral, foe | CT | 1 |
| Fighters | Allies that fight for a while (5 s to 5 min), with spawn and leave effects | CT | 2 |
| Spawn grenade | A thrown item that spawns the NPC where it lands, if it feels right ([open](open-questions.md#a-plugin-or-dll-only)) | CT | 2 |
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
| Control | Move the actor as if it were the player, for a while ([open](open-questions.md#feasibility)) | PR | 4 |
| Actor values and behavior | Actor values; aggression, confidence, assistance | New | 2 |
| Scale | Size | CT, New | 2 |
| Summon and go to | Bring the actor to the player, or the player to it | CT, New | 2 |

### Companions and vendors

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Custom companions | Add a male, female or synth companion; dismiss it | CT | 2 |
| Teleport companions | Each vanilla companion comes to the player, or the player goes to it | CT | 2 |
| Companion cheats | Infinite ammo, infinite carry weight, power armor never breaks, essential | CT | 2 |
| Companion values | Affinity (the next dialogue), SPECIAL, height, speed | CT | 2 |
| Companion fixes | Stop attacking you, change appearance, out of power armor, stuck on the floor | CT | 2 |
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
| Game speed | Slow motion down to a freeze, while the player moves ([open](open-questions.md#physics-and-game-speed)) | New | 4 |
| Gravity and physics | Havok parameters ([open](open-questions.md#physics-and-game-speed)) | New | 4 |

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
| Workshop actions | Build size ×2 or ÷2; happiness to 100, repair, every component (current workshop or all); every unlock; delete scrap or store items | CT | 2 |
| DLC actions | The DLC's own actions: robot and Nuka-World unlocks, the Vault-Tec experiment, Bradberton's door, the arcade, the tribute chests, skipping Home Sweet Home, ... ([parity](cheat-terminal.md#downloadable-content)) | CT | 2 |

## Navigation

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Map markers | Every map marker of the load order by worldspace, with search; show all, enable all for fast travel | CT | 1 |
| Test cells | Cheat Terminal's debug cells; leaving goes back | CT | 1 |
| Test range | A cell with targets at measured distances, for weapon and lighting tests ([open](open-questions.md#a-plugin-or-dll-only)) | SR | 3 |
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
| Console | Everything the console prints; a command line on the framework keyboard or the real one, with history | PALM | 2 |
| Console shortcuts | Buttons from `ConsoleCommands.ini`, each running its commands in order | PALM | 2 |
| Snapshot | A file of the state that matters for a bug report: load order (with any plugin whose masters are missing), position, the active cheats, the target | New, IDT | 3 |
| Damage readout | Damage dealt and taken, by type, as it happens | IDT | 3 |
| Debug views | Bounds, axes and names of nearby references; skeletons and bones; interaction zones; collision (CollisionVisualizerF4VR while installed), drawn with CommonFramework's debug draw | New | 4 |
| Frame time | The frame time and the headset's budget | New | 4 |
| Globals | Search by editor ID or plugin; filters for switches (0 or 1) and non-zero values; steps of 1 and 10; put one back to its value at start | F4S | 2 |
| Game settings, INI settings | Search and edit live; put one back to its value at start | New | 4 |
| Events | Watch chosen game events as they happen | New | 4 |
| Papyrus and animation | Script and animation-graph state ([open](open-questions.md#feasibility)) | New | 4 |

## Testing sessions

The mod knows what it created and what it changed, so a test can be cleaned up and repeated.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Spawn registry | Every reference the mod spawned in this session, with its base record, where it was placed and how | New | 1 |
| Registry across saves | The registry kept with the save, and checked as it loads ([open](open-questions.md#state-across-saves)) | New | 3 |
| Remove spawned | Remove all spawned actors or objects, or one | New | 1 |
| Reset | Every temporary change off and every restorable value back ([classes](#operation-classes)) | New | 1 |
| Registry actions | Respawn the dead, put actors back where they started, summon them, repeat the last group of spawns | New | 3 |
| Sessions | A named group of spawns and changes, cleaned up together | New | 3 |
| Checkpoints | Named saves, made and loaded from the panel | New | 3 |

## Scenarios

A scenario is a named list of actions that sets up a test: location, time, weather, cheats, loadout, actor and object spawns, debug views. Running it again gives the same start. Phase 3.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Scenarios | Make one from the current session or by hand; run it; edit it | New | 3 |
| Sharing | Export and import scenarios, kits and bookmarks as files | New | 3 |
| Dependencies | A scenario, kit or favorite whose plugin or record is missing says which | New | 3 |
| Provided by mods | Mods register their own scenarios ([extensibility](#integrations-and-extensibility)) | New | 4 |

Examples, from the author's own mods:

- **Weapons** (ROCK, True Scopes): equip a weapon, give ammo, god mode, spawn a target with its AI off, show damage.
- **Combat**: go to a test cell, a kit, five hostile raiders and two friendly settlers, set the difficulty, start combat.
- **Lighting** (Immersive Flashlight): go to a bookmark, midnight, clear weather, freeze the time of day, spawn objects at known distances.
- **Body and interaction** (FRIK, ROCK): equip a weapon and an outfit, spawn objects to handle, hostile AI off, skeleton and interaction zones shown.

## Shared capabilities

They apply across every area, as one system each.

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Favorites | A weapon, a weather, a place, an actor-value change, an action or a scenario, all favorites of one kind | New | 1 |
| Recents | Recently spawned items, picked actors, changed values | New | 1 |
| Repeat | Run the last action again with the same parameters | New | 1 |
| Active-cheats badge | A small badge on the wrist listing what is on, so no test runs with a cheat forgotten | New | 1 |
| Quick actions | Any action or switch on PALM's wheel, a controller binding or a wrist button, without opening the panel | New | 2 |
| Global search | One field that finds items, actions, places, NPCs and quests | New | 2 |
| History | What the mod did, with its parameters and results | New | 2 |
| Presets | Saved parameters of one action | New | 3 |
| Batch | One action on several picked references, or several items chosen in the browser | New, MX | 3 |
| Localization | Every string the panel shows in data files, translated by file ([open](open-questions.md#localization)) | FCM, MX | 1, translations later |
| Custom actions | A named sequence of actions | New | 3 |

## Integrations and extensibility

| Feature | What it does | Source | Phase |
| --- | --- | --- | --- |
| Mods Config FO4 VR | The mod's settings as a config spec page; a master switch that turns off the panel and quick actions but leaves on the cheats that are on | New, FCM | 1 |
| PALM | A section on PALM's wheel for quick actions and opening the panel | PALM | 2 |
| ROCK | Items into the hand; a spawn grenade thrown physically | New | 2 |
| Extension API | Other mods register actions, switches, values, diagnostic properties, debug views, scenarios, snapshot sections and inspector sections. Such as FRIK's skeleton, Immersive Flashlight's lights, ROCK's grabbed objects | New | 4 |
| devbench | The mod's actions as a devbench tool, so an agent or a script sets up a test in a running game | New | 4 |

## Other mods

Studied on 26 November 2026, from their Nexus pages (or search excerpts where the page did not load), for features this list lacked.

| Mod | Game | What it adds to this list | Not taken |
| --- | --- | --- | --- |
| [Fallout 4 Cheat Menu](https://www.nexusmods.com/fallout4/mods/110913) (FCM) | Fallout 4, F4SE | No radiation; no hunger, thirst or sleep; an item preview with a 3D model and stats; 11 languages; a master switch that leaves cheats on | |
| [F4Settings](https://www.nexusmods.com/fallout4/mods/105617) (F4S) | Fallout 4, F4SE, PrismaUI | Globals with filters and quick steps; weather grouped by kind; teleport to workshops | |
| [In-Game Dev Tools](https://www.nexusmods.com/fallout4/mods/105619) (IDT) | Fallout 4, F4SE, PrismaUI | The damage readout; missing masters in the snapshot | Load-order conflict scanning: previs, record overrides, leveled lists, scripts, navmesh ([not goals](README.md#not-goals)) |
| [Modex](https://www.nexusmods.com/skyrimspecialedition/mods/137877) (MX) | Skyrim SE, SKSE | Browser filters, the blacklist, the item preview, kits as files others share, multi-select | |
| [Proteus](https://www.nexusmods.com/skyrimspecialedition/mods/62934) (PR) | Skyrim SE | Outfits copied between actors, idles, control of an actor, armor and weapon edits that persist as files, renaming an item | Character save and switch, its death system, spell edits |
| Give Me Everything (GME) | Fallout 4 | Power armor ready to wear | |
| Sandbox Room (SR) | Fallout 4, plugin | A test cell with a target range | |
| [Cheat Terminal](https://www.nexusmods.com/fallout4/mods/13285) | Fallout 4, holotape | Covered in [Cheat Terminal parity](cheat-terminal.md) | |
