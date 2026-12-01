Actors » Spawn (milestone 6): any NPC of the load order, the mod's own curated list first, with a count and a disposition.

- **Pinned** above the list, under the folding filters heading (`SectionHeader`) that sums them up ("Common NPCs · as foes"):
  - **From** (`SourcePicker`), a dropdown row: Common NPCs, then All plugins, then each plugin with NPCs in load order, each with its count.
  - **Type**, a dropdown row: All, Humans, Ghouls, Super mutants, Synths, Robots, Creatures, by the actor type keyword of the NPC's race, so a mod's race joins its kind, and Other for a race with none of them; each with its count of From's NPCs.
  - **Spawn as**, Mods Config's choice stepper (Ally, Neutral, Foe), for every row of the page: an option of the action, not a filter. Companion is open (Open questions: DLL only).
- **Common NPCs** are the mod's own data, `CommonNpcs.toml` in the mod's folder, as the item kits are: groups (Raiders, Gunners, Super mutants, Creatures...), each a name and its NPCs by plugin and local form ID, the defaults embedded and written on the first run, so the player can extend them. An NPC whose plugin is not loaded is left out. Cheat Terminal's list is not copied.
- **Sections** fold, as on every list page, each with its count: Common NPCs by their groups; a plugin or All plugins by type with Type All. Type narrows Common NPCs inside their groups.
- **Rows** are `ActionRow`s: the name, the amount slider for the count (1 to 25 over round stops, a long press for an exact one) and its button "Spawn n", and the star. A unique NPC (the record's Unique flag: Piper, Preston) has the `Unique` tag and its amount starts at 1; the help line says a spawn is a copy, the real one stays where it is, and a quest may not know the copy. The help line says whether the NPC is leveled (the game picks the variant for your level), and its plugin. The area list's search finds an NPC by its name: Fallout 4 VR keeps no editor IDs for NPCs.
- At the pointed spot comes with pointing (milestone 9).
- Each spawn goes into the spawn registry, on the front page (`FrontPage`), and its result says Remove spawned takes it away.
