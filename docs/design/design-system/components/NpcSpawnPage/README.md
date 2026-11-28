Actors » Spawn (milestone 6): any NPC of the load order, the mod's own curated list first, with a count and a disposition.

- **From** (`SourcePicker`), a dropdown row pinned above the list: Common NPCs (the mod's own curated list, as data the player can extend; Cheat Terminal's list is not copied), All plugins, then each plugin with NPCs in load order. The curated list is grouped under headings (Raiders, Gunners, Synths, ...). The area list's search finds an NPC by its name: Fallout 4 VR keeps no editor IDs for NPCs.
- **Spawn beside you, as**: the second pinned row, Mods Config's choice stepper (Ally, Neutral, Foe), for every row of the page. Companion is open (Open questions: DLL only).
- **Filters and sections** fold, as on every list page (`SectionHeader`): the filters under "Common NPCs · as foes", the list by kind (Raiders, Gunners, Super mutants), each with its count.
- **Rows** are `ActionRow`s: the name, the amount slider for the count and its button "Spawn n", and the star. The help line says whether the base record is leveled, and its plugin. At the pointed spot comes with pointing (milestone 9), on the button's dropdown.
- Each spawn goes into the spawn registry (`SpawnedPage`), and its result names how to take it away.
