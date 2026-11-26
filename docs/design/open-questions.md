# Open questions

The decisions the design leaves open. A recommendation, where there is one, is a proposal to review. What is decided is in the other documents.

## Names

- The short name for the panel's title bar, the DLL and F4SE plugin name, the C++ namespace, the config folder under `Mods_Config`.

## DLL only

- **The entry-point hook.** Whether one detour on `BGSEntryPoint::HandleEntryPoint` holds in Fallout 4 VR, for the cheats that are perk entry points ([How the cheats work](features.md#how-the-cheats-work)). Milestone 13 of the [Mod work plan](mod-plan.md) starts by trying it.
- **One-shot kill and perfect stealth without the hook.** Whether the outgoing damage multiplier covers explosions, and whether the detection toggle is close enough: it stops every actor detecting anyone, not only the player. If not, the cheat joins the hook.
- **Cheats whose mechanism is not known.** How Cheat Terminal does pacify chance, Mysterious Stranger chance and power armor never breaks: they are not in its entry-point map.
- **Cheat Terminal features whose mechanism is not known.** How Cheat Terminal does the Survival rules, re-enabling Survival, companion affinity, and the workshop's happiness, repair, unlocks and build size. Each is checked when milestone 16 starts; one that is a script of Cheat Terminal's own is not carried.
- **A spawned NPC as a companion.** Whether the game's follower system takes any actor without a quest of the mod's own.

## Survival mode

- Whether Survival blocks what the mod does: console commands run by the mod, the console tab, teleporting, and the save that Save first makes. Cheat Terminal's way around it is in [How Cheat Terminal works](cheat-terminal.md#how-cheat-terminal-works).

## Editor IDs

- Which editor IDs Fallout 4 VR keeps after load. Fallout 4 is believed to drop most (weapons, armor) and keep some types (cells, quests, globals); F4Settings searches globals by editor ID on flat Fallout 4, which agrees for globals. The mod finds by editor ID only the types the game keeps; it does not read them from the plugin files.

## Game speed

- What is safe to change of the world's time multiplier, and what each change breaks: it interacts with ROCK, Heisenberg's `HavokTimingFix` and other native mods. To try before it is designed.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- The damage readout: which event gives the damage of each hit on Fallout 4 VR.
