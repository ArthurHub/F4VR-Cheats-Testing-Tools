# Open questions

The decisions the design leaves open. A recommendation, where there is one, is a proposal to review. What is decided is in the other documents.

## Names

- Whether the player-facing title stays **Cheats and Testing Tools VR**, as proposed.
- The short name for the panel's title bar, the DLL and F4SE plugin name, the C++ namespace, the config folder under `Mods_Config`.

## UI host

Which panel the mod is drawn on:

- **CommonFramework's panel**, as Mods Config FO4 VR: vrui and ImGui with the framework's `imgui::controls`, controller-ray pointing, the framework keyboard, and Mods Config's design system for the look. No dependency on ROCK.
- **RPS UI Framework's panels**, as PALM: world-space panels with scene-depth occlusion and RPS UI's input API, the Spawner and Console code next to it. RPS UI requires ROCK.
- Recommendation: CommonFramework, so the mod runs without ROCK and looks like Mods Config. ROCK, PALM and RPS UI are used when they are loaded ([Integrations](features.md#integrations-and-extensibility)).
- With CommonFramework: whether the mod reuses Mods Config's panel shell as it is, or the shell moves into the framework first.

## Opening

- A controller binding, a holotape, Mods Config FO4 VR's quick launch, a section on PALM's wheel. Which of them, and which one a new player gets without setting anything up.
- Whether the panel can be pinned in the world or to the wrist while the player plays (a test with the panel beside the target), as Mods Config's Minimized state.

## DLL only

- **The entry-point hook.** Whether one detour on `BGSEntryPoint::HandleEntryPoint` holds in Fallout 4 VR, for the cheats that are perk entry points ([How the cheats work](features.md#how-the-cheats-work)). Milestone 13 of the [Mod work plan](mod-plan.md) starts by trying it.
- **One-shot kill and perfect stealth without the hook.** Whether the outgoing damage multiplier covers explosions, and whether the detection toggle is close enough: it stops every actor detecting anyone, not only the player. If not, the cheat joins the hook.
- **Cheats whose mechanism is not known.** How Cheat Terminal does pacify chance, Mysterious Stranger chance and power armor never breaks: they are not in its entry-point map.
- **Cheat Terminal features whose mechanism is not known.** How Cheat Terminal does the Survival rules, re-enabling Survival, companion affinity, and the workshop's happiness, repair, unlocks and build size. Each is checked when milestone 16 starts; one that is a script of Cheat Terminal's own is not carried.
- **The storage containers.** Which containers Personal Storage and the scratch containers use, and how the mod finds them again after a load, with nothing kept in the save. Proposed: containers that already exist in a vanilla cell the player never visits, known by their form IDs.
- **A spawned NPC as a companion.** Whether the game's follower system takes any actor without a quest of the mod's own.

## Cheat Terminal's data

- Whether Cheat Terminal's merchant list, item groups and places can be reused as data: it needs gir489's permission, or the mod page's permissions to allow it. Without it, this mod builds its own lists from the game data.

## Survival mode

- Whether Survival blocks what the mod does: console commands run by the mod, the console tab, teleporting, and the save that Save first makes. Cheat Terminal's way around it is in [How Cheat Terminal works](cheat-terminal.md#how-cheat-terminal-works).

## Editor IDs

- Which editor IDs Fallout 4 VR keeps after load. Fallout 4 is believed to drop most (weapons, armor) and keep some types (cells, quests, globals); F4Settings searches globals by editor ID on flat Fallout 4, which agrees for globals.
- If it drops them: whether finding by editor ID is worth reading them from the plugin files at start, at a cost in load time and memory.

## Moving references

- ROCK's held placement already moves objects with the hand. Whether moving a reference uses ROCK while it is loaded, and what the mod does without it.

## Game speed

- What is safe to change of the world's time multiplier, and what each change breaks: it interacts with ROCK, Heisenberg's `HavokTimingFix` and other native mods. To try before it is designed.

## Feasibility

- Inspecting Papyrus state, animation-graph variables and game events on Fallout 4 VR: what the engine exposes and at what cost.
- The file format for favorites and bookmarks, which must survive load-order changes. Proposed: plugin name and local form ID, as PALM's co-save does.
- The damage readout: which event gives the damage of each hit on Fallout 4 VR.
- The extension API: how another mod reaches the action registry, by F4SE messaging or by exported functions. Not needed until phase 3.

## Localization

Neither is needed until translation files are built:

- The translation file format.
- Fonts for Chinese, Japanese and Korean. Roboto, the font the framework embeds, covers Latin, Greek and Cyrillic only; the others would need a second font and ImGui glyph ranges, at a cost in memory.

## Base-record edits

- How the panel shows that a base record differs from its plugin.

## Coexistence

- With Cheat Terminal installed: two god modes, two carry weights. Whether this mod notices Cheat Terminal's perks and shows them.
- With RPS UI Framework's Spawner and Console: whether this mod replaces them for its players or sits beside them.
