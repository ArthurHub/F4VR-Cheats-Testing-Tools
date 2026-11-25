# Open questions

The decisions the feature list leaves open. A recommendation, where there is one, is a proposal to review.

## Names

- The player-facing title, the short name for the panel's title bar, the DLL and F4SE plugin name, the C++ namespace, the config folder under `Mods_Config`.

## UI host

- **CommonFramework's panel**, as Mods Config FO4 VR: vrui and ImGui with the framework's `imgui::controls`, controller-ray pointing, the framework keyboard, and Mods Config's design system for the look. No dependency on ROCK.
- **RPS UI Framework's panels**, as PALM: world-space panels with scene-depth occlusion and RPS UI's input API, the Spawner and Console code next to it. RPS UI requires ROCK.
- Recommendation: CommonFramework, so the mod runs without ROCK and looks like Mods Config. ROCK, PALM and RPS UI are used when they are loaded ([Integrations](extensions.md#integrations)).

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

- A plugin is decided when the Cheats section is designed. Perks are where it pays: Cheat Terminal proved them in VR, and they need no RE per cheat.
- A plugin would be an ESP: Fallout 4 VR loads `.esl` files only with Daytripper's ESL support.
- How Cheat Terminal's "remove quest status" works, which needs decompiling its scripts.

## Cheat Terminal's data

- The merchants' list, the item groups and the places are Cheat Terminal's work. Reusing them as data needs gir489's permission or the mod page's permissions to allow it; otherwise this mod builds its own lists from the game data.

## Survival mode

- Whether Survival blocks what the mod does: console commands run by the mod, the console tab, teleporting. Cheat Terminal sets `bEnableConsoleMenuDuringSurvival`.
- Where the state of cheats is kept across loads: the F4SE co-save (per save game) or perks and globals in the save, as Cheat Terminal.

## Coexistence

- With Cheat Terminal installed: two god modes, two carry weights. Whether this mod notices Cheat Terminal's perks and shows them.
- With RPS UI Framework's Spawner and Console: whether this mod replaces them for its players or sits beside them.

## Scope

- Flat Fallout 4: out, as Mods Config FO4 VR, unless decided otherwise.
- Next Gen Update and Fallout London content: whether these run on Fallout 4 VR at all, which decides whether their sections are built.
