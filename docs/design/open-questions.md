# Open questions

The decisions the design leaves open. A recommendation, where there is one, is a proposal to review. What is decided is in the other documents.

## Names

- The short name for the panel's title bar, the DLL and F4SE plugin name, the C++ namespace, the config folder under `Mods_Config`.

## DLL only

Each is answered by the mod's own DLL in the game, at the milestone named.

- **The entry-point hook.** Whether one detour on `BGSEntryPoint::HandleEntryPoint` holds in Fallout 4 VR, and where each entry point's result lives, for the cheats that are perk entry points ([How the cheats work](features.md#how-the-cheats-work)). The address and a clean prologue are checked; milestone 13 starts by trying the detour.
- **One-shot kill and perfect stealth without the hook.** Whether the outgoing damage multiplier covers explosions, and whether the detection toggle is close enough: it stops every actor detecting anyone, not only the player. If not, the cheat joins the hook. Milestone 13.
- **A keyword added at runtime.** Whether the save keeps a keyword the DLL adds to the player, as power armor never breaks does with `PowerArmorPreventArmorDamageKeyword`. If it does, the cheat removes it before a save. Milestone 13.
- **Re-enabling Survival.** How Cheat Terminal does it: its script sets a global of its own and a quest stage, and the rest is not clear without decompiling it. Checked when milestone 16 starts; a script of Cheat Terminal's own is not carried.
- **A spawned NPC as a companion.** `Actor::SetPlayerTeammate` (VR `0x140DF7E60`) makes any actor a teammate; a full companion goes through the vanilla Followers quest script. Which of them takes any actor without a quest of the mod's own, and what the teammate does (follows, takes commands). Milestone 6.

## Survival mode

- What Survival blocks of what the mod does, in a Survival save: console commands run by the mod and the console tab, teleporting. Save first uses `Game.RequestSave`, as Cheat Terminal's save does in Survival, and the console can be allowed through the vanilla setting `bEnableConsoleMenuDuringSurvival`, as Cheat Terminal does. Milestone 2, with the Survival save of the test setup.

## Game speed

- The global time multiplier works down to a freeze ([Game speed](features.md#world)). Still to try: whether the player moves while the world is slowed or frozen, and what it does to ROCK's hands, Heisenberg's `HavokTimingFix` and other native mods that read the multiplier.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- The shared panel shell: this mod's title bar has no Help (`?`) button, while Mods Config FO4 VR's has one. The shell in CommonFramework must let a mod leave Help out. Milestone 1.
- The damage readout: whether Fallout 4 VR fills the hit data of `TESHitEvent` (`usesHitData`) for every hit, and what a beam weapon reports (a note in the reference library says 0). Milestone 12.
