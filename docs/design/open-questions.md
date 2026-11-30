# Open questions

The decisions the design leaves open. A recommendation, where there is one, is a proposal to review. What is decided is in the other documents.

## DLL only

Each is answered by the mod's own DLL in the game, at the milestone named.

- **The entry-point hook.** Whether one detour on `BGSEntryPoint::HandleEntryPoint` holds in Fallout 4 VR, and where each entry point's result lives, for the cheats that are perk entry points ([How the cheats work](features.md#how-the-cheats-work)). The address and a clean prologue are checked; milestone 13 starts by trying the detour.
- **One-shot kill and perfect stealth without the hook.** Whether the outgoing damage multiplier covers explosions, and whether the detection toggle is close enough: it stops every actor detecting anyone, not only the player. If not, the cheat joins the hook. Milestone 13.
- **A keyword added at runtime.** Whether the save keeps a keyword the DLL adds to the player, as power armor never breaks does with `PowerArmorPreventArmorDamageKeyword`. If it does, the cheat removes it before a save. Milestone 13.
- **Re-enabling Survival.** How Cheat Terminal does it: its script sets a global of its own and a quest stage, and the rest is not clear without decompiling it. Checked when milestone 16 starts; a script of Cheat Terminal's own is not carried.
- **The player's height.** Setting the player's scale (`TESObjectREFR::SetScale`) holds and reads back, but in VR the headset drives the view and FRIK's body does not follow it, so milestone 4 leaves Height out. Open: whether FRIK or the engine can scale the body and the eye height together, and whether that is worth a row.
- **Navigation's checks.** Milestone 5, with devbench before any page: the map marker flags' bits, which CommonLibF4VR does not name; where Go to a map marker lands; whether the game saves Show and Enable's flags set by themselves, or needs the function behind `AddToMap`; which move holds on VR, the player's queued move (`queuedTargetLoc`) or `MoveRefToNewSpace` with a position, before Papyrus' `MoveTo` and the console; whether a Go works in a Survival save and to a disabled marker's reference; what a move does from furniture, a vertibird and workshop mode; the test cells' COC marker references; whether a minimized panel stays through the loading screen.
- **The item browser's checks.** The groups' keywords, the bobbleheads' (`BobbleheadKeyword`), a weapon's ammo and magazine, and the plugin of an item in a light plugin under Daytripper are checked in the game with devbench's items.
- **A spawned NPC as a companion.** `Actor::SetPlayerTeammate` (VR `0x140DF7E60`) makes any actor a teammate; a full companion goes through the vanilla Followers quest script. Which of them takes any actor without a quest of the mod's own, and what the teammate does (follows, takes commands). Milestone 6.

## Survival mode

- What Survival blocks of what the mod does, in a Survival save: console commands run by the mod and the console tab, teleporting. Save first is a console `save` with a name, disabled in a Survival save, where `Game.RequestSave` (no name) is what Cheat Terminal's save uses; the console can be allowed through the vanilla setting `bEnableConsoleMenuDuringSurvival`, as Cheat Terminal does. Milestone 2 has the console refuse in a Survival save unless `bConsoleInSurvival` is on, and then sets that setting for the session if the Survival save of the test setup shows the engine needs it. The player's cheats (milestone 4) work in Survival, as the DLL's own changes; god mode and immortality through the VR settings that force them, as the engine ignores their flags there. Go (milestone 5) works in Survival with no setting, as the DLL's move; only the console route would need it allowed.

## Game speed

- The global time multiplier works down to a freeze ([Game speed](features.md#world)). Still to try: whether the player moves while the world is slowed or frozen, and what it does to ROCK's hands, Heisenberg's `HavokTimingFix` and other native mods that read the multiplier.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- CommonLibF4VR's `TESDataHandler::GetRuntimeData()` returns offset `0xFF0` on VR too, inside `loadedMods`, where the VR struct has its runtime data (`blockSave`, `saveLoadGame`) at `0x17C0`. Not used by the mod yet; checked before anything reads it.
- The damage readout: whether Fallout 4 VR fills the hit data of `TESHitEvent` (`usesHitData`) for every hit, and what a beam weapon reports (a note in the reference library says 0). Milestone 12.
