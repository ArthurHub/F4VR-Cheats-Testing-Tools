# Open questions

The decisions the design leaves open. A recommendation, where there is one, is a proposal to review. What is decided is in the other documents.

## DLL only

Each is answered by the mod's own DLL in the game, at the milestone named.

- **The entry-point hook.** Whether one detour on `BGSEntryPoint::HandleEntryPoint` holds in Fallout 4 VR, and where each entry point's result lives, for the cheats that are perk entry points ([How the cheats work](features.md#how-the-cheats-work)). The address and a clean prologue are checked; milestone 11 starts by trying the detour.
- **One-shot kill and perfect stealth without the hook.** Whether the outgoing damage multiplier covers explosions, and whether the detection toggle is close enough: it stops every actor detecting anyone, not only the player. If not, the cheat joins the hook. Milestone 11.
- **A keyword added at runtime.** Whether the save keeps a keyword the DLL adds to the player, as power armor never breaks does with `PowerArmorPreventArmorDamageKeyword`. If it does, the cheat removes it before a save. Milestone 11.
- **Re-enabling Survival.** How Cheat Terminal does it: its script sets a global of its own and a quest stage, and the rest is not clear without decompiling it. Checked when milestone 14 starts; a script of Cheat Terminal's own is not carried.
- **The player's height.** Setting the player's scale (`TESObjectREFR::SetScale`) holds and reads back, but in VR the headset drives the view and FRIK's body does not follow it, so milestone 4 leaves Height out. Open: whether FRIK or the engine can scale the body and the eye height together, and whether that is worth a row.
- **The item browser's checks.** The groups' keywords, the bobbleheads' (`BobbleheadKeyword`), a weapon's ammo and magazine, and the plugin of an item in a light plugin under Daytripper are checked in the game with devbench's items.
- **An actor as a companion.** `Actor::SetPlayerTeammate` (VR `0x140DF7E60`) makes any actor a teammate; a full companion goes through the vanilla Followers quest script. Which of them takes any actor without a quest of the mod's own, and what the teammate does (follows, takes commands). Milestone 18, as an action on a picked or spawned actor; milestone 6's Spawn as has no Companion.
- **A mod attached to a carried stack.** Whether `AttachModToInventoryItem` reaches a stack other than the first of its base form, with two of one weapon carried, and how it leaves a held or worn one. If it does not, a carried item's mods are disabled until it is equipped. Milestone 9, checked first.
- **Power armor sets from the data.** Whether the pieces' family keywords group them into sets, the DLC's and mods' too, and how a placed frame holds its pieces and a fusion core as the game's own placed power armor does. If the keywords do not, the sets are a data file. Milestone 9, checked first.

## Survival mode

- What Survival blocks of what the mod does, in a Survival save: console commands run by the mod and the console tab, teleporting. Save first is a console `save` with a name, disabled in a Survival save, where `Game.RequestSave` (no name) is what Cheat Terminal's save uses; the console can be allowed through the vanilla setting `bEnableConsoleMenuDuringSurvival`, as Cheat Terminal does. Milestone 2 has the console refuse in a Survival save unless `bConsoleInSurvival` is on, and then sets that setting for the session if the Survival save of the test setup shows the engine needs it. The player's cheats (milestone 4) work in Survival, as the DLL's own changes; god mode and immortality through the VR settings that force them, as the engine ignores their flags there. Go (milestone 5) works in Survival with no setting, as the DLL's move; only the console route would need it allowed.

## Game speed

- The global time multiplier works down to a freeze ([Game speed](backlog.md#world)). Still to try: whether the player moves while the world is slowed or frozen, and what it does to ROCK's hands, Heisenberg's `HavokTimingFix` and other native mods that read the multiplier.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- CommonLibF4VR's `TESDataHandler::GetRuntimeData()` returns offset `0xFF0` on VR too, inside `loadedMods`, where the VR struct has its runtime data (`blockSave`, `saveLoadGame`) at `0x17C0`. Not used by the mod yet; checked before anything reads it.
- The damage readout: whether Fallout 4 VR fills the hit data of `TESHitEvent` (`usesHitData`) for every hit, and what a beam weapon reports (a note in the reference library says 0). Milestone 12.
