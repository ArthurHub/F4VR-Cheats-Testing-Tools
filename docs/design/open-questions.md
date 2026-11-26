# Open questions

The decisions the feature list leaves open. A recommendation, where there is one, is a proposal to review.

## Names

- The player-facing title is proposed as **Cheats and Testing Tools VR**. Open: the short name for the panel's title bar, the DLL and F4SE plugin name, the C++ namespace, the config folder under `Mods_Config`.

## UI host

- **CommonFramework's panel**, as Mods Config FO4 VR: vrui and ImGui with the framework's `imgui::controls`, controller-ray pointing, the framework keyboard, and Mods Config's design system for the look. No dependency on ROCK.
- **RPS UI Framework's panels**, as PALM: world-space panels with scene-depth occlusion and RPS UI's input API, the Spawner and Console code next to it. RPS UI requires ROCK.
- Recommendation: CommonFramework, so the mod runs without ROCK and looks like Mods Config. ROCK, PALM and RPS UI are used when they are loaded ([Integrations](features.md#integrations-and-extensibility)).

## Opening

- A controller binding, a holotape, Mods Config FO4 VR's quick launch, a section on PALM's wheel. Which of them, and which one a new player gets without setting anything up.
- Whether the panel can be pinned in the world or to the wrist while the player plays (a test with the panel beside the target), as Mods Config's Minimized state.

## A plugin or DLL only

The mod starts as a DLL only. Some of Cheat Terminal's features rest on forms in its ESP; each has a way without one:

| Feature | Cheat Terminal's form | Without a plugin | Cost |
| --- | --- | --- | --- |
| Cheats that are perk entry points: no spread, no sway, perfect VATS, perfect stealth, chem strength, always critical, one-shot kill, VATS criticals, easy lockpicking | 22 perks; the engine evaluates the entry points | A flag or actor value where the game has one (god mode, carry weight, AP); otherwise a hook on the calculation | A hook each, with its VR 1.2.72 address to find: about 10 |
| Personal Storage, Item manipulation's two containers | Containers in a holding cell | Vanilla containers the mod places in a cell, their references kept in the co-save | Choosing a cell the player never loads |
| The Merchant | An NPC, a vendor faction, a container | Dropped: Teleport merchants brings a real vendor to the player | No portable vendor with chosen goods |
| Spawn and fighter grenades | A projectile and an explosion per NPC | Spawning at the pointed spot; a thrown vanilla item whose landing spot the mod watches | The thrown version takes work to feel right |
| No Recoil, Rapid Fire, Automatic | Object mods | Cheats that change the held weapon's data, applied again on each equip and load | |

- A plugin is decided when the Cheats section is designed. Perks are where it pays: Cheat Terminal proved them in VR, and they need no RE per cheat. Against them: a perk stays in the save, while cheats are meant to last for the session ([operation classes](features.md#operation-classes)), so the mod would remove them as a save loads.
- A plugin would be an ESP: Fallout 4 VR loads `.esl` files only with Daytripper's ESL support.
- How Cheat Terminal's "remove quest status" works, which needs decompiling its scripts.

## Cheat Terminal's data

- The merchants' list, the item groups and the places are Cheat Terminal's work. Reusing them as data needs gir489's permission or the mod page's permissions to allow it; otherwise this mod builds its own lists from the game data.

## Survival mode

- Whether Survival blocks what the mod does: console commands run by the mod, the console tab, teleporting. Cheat Terminal sets `bEnableConsoleMenuDuringSurvival`.

## State across saves

Decided: cheats last for the session; keeping them with a save is a setting. Reset restores only what the mod changed ([operation classes](features.md#operation-classes)). Open:

- Where kept cheats, recorded values and the spawn registry live: the F4SE co-save, per save game, is the likely place.
- What the spawn registry does with a reference the game deleted or a save that no longer has it.

## Editor IDs

- Fallout 4 is believed to drop most editor IDs at load (weapons, armor), keeping them for some types (cells, quests, globals). F4Settings searches globals by editor ID on flat Fallout 4, which agrees for globals. To verify on VR. Finding by editor ID would then need them read from the plugin files at start, at a cost in load time and memory.

## Moving references

- ROCK's held placement already moves objects with the hand. Whether moving a reference uses ROCK while it is loaded, and what the mod does without it.

## Physics and game speed

- The world's time multiplier, gravity and Havok parameters interact with ROCK, Heisenberg's `HavokTimingFix` and other native mods. What is safe to change, and what each change breaks, is to try before it is designed.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- A file format for scenarios, kits and bookmarks that survives load-order changes: plugin name and local form ID, as PALM's co-save does.
- Controlling an actor as if it were the player, as Proteus does in Skyrim: what moving the player's controls to another actor takes in Fallout 4 VR, with the player's body and hands tracked.

## Localization

- Every string the panel shows lives in data files from phase 1, so translations need no new build. Fallout 4 Cheat Menu ships 11 languages and Modex loads translation files, so players expect it.
- Open: the file format, and fonts. Roboto, the font the framework embeds, covers Latin, Greek and Cyrillic, not Chinese, Japanese or Korean; those would need a second font and ImGui glyph ranges, at a cost in memory.
- Names from the game data (items, NPCs, places) come from the game in its own language.

## Base-record edits across sessions

- The weapon and armor inspectors change the base record, which lasts until the game quits. Proteus keeps such edits temporary unless saved, and saves them as text files the player can edit or delete, applied again at load.
- Open: whether edits are kept, per save or for every save, in a file of plugin name, local form ID and field; and how the panel shows that a base record differs from its plugin.

## Coexistence

- With Cheat Terminal installed: two god modes, two carry weights. Whether this mod notices Cheat Terminal's perks and shows them.
- With RPS UI Framework's Spawner and Console: whether this mod replaces them for its players or sits beside them.

## Scope

- Flat Fallout 4: out, as Mods Config FO4 VR, unless decided otherwise.
- Next Gen Update and Fallout London content: whether these run on Fallout 4 VR at all, which decides whether their sections are built.
