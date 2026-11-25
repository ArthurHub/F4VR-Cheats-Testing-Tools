# Extensions

What neither Cheat Terminal nor PALM has, for cheating and for testing mods in the headset. Priority 3: designed after [Cheat Terminal parity](cheat-terminal.md) and [PALM parity](palm.md).

The last column is a suggestion for the order, to be reviewed:

- **Early**: small, or what parity already builds most of; with the first release where it fits.
- **Later**: worth it, after the first release.
- **Maybe**: an idea to weigh.

## Inspect and target

The controller ray picks a thing in the world; everything here acts on it. Where Cheat Terminal acts on "the nearest" or "the current companion", this mod also acts on what is pointed at.

| Feature | What it does | |
| --- | --- | --- |
| Inspect | The name, base and reference form IDs, the plugin that defines it and the last that changes it, its type, position, cell, owner, lock and whether it is enabled. Better Console and More Informative Console in the headset | Early |
| Act on it | Kill, resurrect, heal, disable or enable, delete (after a confirmation), unlock, open its inventory, bring it to the player or move the player to it | Early |
| Select it for the console | Makes it the console's selected reference, so a typed command acts on it | Early |
| Actor details | Level, health and AP, actor values, factions, keywords, AI package, combat target, equipped items, essential and protected | Later |
| Nearby list | The references within a radius, filtered by type, for what the ray cannot hit (behind a wall, under the floor) | Later |

## Teleport and movement

| Feature | What it does | |
| --- | --- | --- |
| Teleport to the pointed spot | A blink to where the ray hits, at any distance in view | Early |
| Back | Undo the last teleport, from a history of places | Early |
| Any cell | Interior cells by name, exteriors by worldspace and cell grid, with search | Later |
| Fly | No clip that moves where the controller points | Later |

## World and time

| Feature | What it does | |
| --- | --- | --- |
| World toggles | Switches for AI, combat AI, detection, grass and the like, the console's toggles with a state shown | Early |
| Slow motion and freeze | The world's time multiplier as a slider, down to a freeze while the player still moves. ROCK's RE reference maps the engine's multiplier | Later |
| Clear the area | Kill, pacify or resurrect every actor near the player | Later |
| Reset a cell | Respawn its actors and items | Later |

## NPCs and combat

| Feature | What it does | |
| --- | --- | --- |
| Arena | Two groups of chosen NPCs and counts, hostile to each other, at two pointed spots: for testing AI, weapons and ragdolls (SCISSORS) | Later |
| Any faction | The player's or the target's relation to any faction of the load order | Later |
| Change an actor | Level, essential, aggression and confidence, scale; make it a follower or dismiss it | Later |
| Test dummy | An actor that takes hits without dying and shows the damage of each hit, the limb and the damage per second | Maybe |

## Items and equipment

| Feature | What it does | |
| --- | --- | --- |
| Favourites and recents | In the item browser | Early |
| Kits | A named set of items (a weapon with its mods, ammo, armor, aid) added with one action. Kept as data files players can share | Early |
| Weapon inspector | The held weapon's damage, fire rate, reload speed, recoil, spread, range, projectile, ammo and mods; edited live. An edit changes the base weapon, so every copy | Later |
| Condition | Repair the equipped items; set the health of each power armor piece | Later |

## Quests and progression

| Feature | What it does | |
| --- | --- | --- |
| XP and level | Add any amount of XP; set the level | Early |
| Quest browser | Running and completed quests with their stage and objectives; set a stage from the quest's own stages, complete or fail an objective, start, stop or reset a quest, move to its target. Replaces Cheat Terminal's [quest fixes](cheat-terminal.md#quests) | Early |

## Game data

| Feature | What it does | |
| --- | --- | --- |
| Actor values | Every actor value of the player or the target, with a slider each | Later |
| Globals | Every global variable of the load order: search and edit | Later |
| Game settings and INI settings | Search and edit game settings and INI settings live; put one back to its value at start | Later |

## Debug views

| Feature | What it does | |
| --- | --- | --- |
| Show references | The bounds, axes and names of the references nearby, drawn with CommonFramework's debug draw | Later |
| Collision view | Turns on CollisionVisualizerF4VR's overlay while it is installed | Maybe |
| Frame time | A small readout of the frame time and the headset's budget | Maybe |

## Saves and state

| Feature | What it does | |
| --- | --- | --- |
| Active cheats | A small badge on the wrist that lists the cheats that are on, so no test runs with one forgotten | Early |
| Reset all | Every cheat off and every changed value back, in one action | Early |
| Checkpoints | Named saves made and loaded from the panel | Later |
| Profiles | Sets of cheats and values switched on together ("testing", "story") | Later |

## Workflow

| Feature | What it does | |
| --- | --- | --- |
| Quick actions | Any action or switch put on PALM's wheel section, on a controller binding, or on a wrist button, without opening the panel. Replaces Cheat Terminal's "unlock nearest" potions | Early |
| One search | A single field that finds items, actions, places and NPCs | Later |
| Session history | What the mod did in this session, with undo where an action can be undone (teleport, a changed value) | Later |

## Integrations

| Feature | What it does | |
| --- | --- | --- |
| Mods Config FO4 VR | The mod's settings as a config spec page | Early |
| PALM | A section on PALM's wheel ([PALM parity](palm.md#palms-wheel)) | Early |
| ROCK | Items added to the hand; a spawn grenade thrown physically, if the thrown grenade is kept | Early |
| API for other mods | Other mods add their test actions and pages to the panel | Later |
| devbench | The mod's actions as a devbench tool, so an agent or a script sets up a test (add items, teleport, set the time, spawn NPCs) in a running game | Later |
