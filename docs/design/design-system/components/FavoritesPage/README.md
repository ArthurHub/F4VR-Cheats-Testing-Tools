The Favorites page: any action kept with its parameters, by area, to run again in one press.

- One page, the first area of the list. A favorite is one action with its parameters, made with the star in a row's slot or on the front page's last action; there are no saved lists of actions. A value has no star, so it is no favorite: favorites are buttons and switches.
- **Sections** fold, each with its count (`SectionHeader`), by the area of the action, in the area list's order: Player, Items, Actors, World, Navigation, Developer; then **On the target** last. Each row is the action's own row with its kept parameters: an item's verb with its amount ("Add 25"), a spawn's ("Spawn 5"), a place's Go, a weather's Set, a cheat's switch. In a section, in the order they were kept.
- A cheat shows its state here as on its own page: the amber dot and the On cell while it is on.
- **The star** in the slot is filled. Pressed, the favorite is removed, but its row stays, with a hollow star, until the page is left, so a press by mistake is undone by pressing it again; the help line says so.
- **On the target**, a section of its own: an action on a target (kill, freeze AI, inspect) keeps no target. It acts on what is picked now, and is disabled while nothing is; the help line says "Pick a target first."
- **A missing plugin:** a favorite whose plugin is not loaded, or whose record is gone, is disabled, and the help line says which plugin; its star still removes it.
- Kept across saves in the mod's own file, `Mods_Config\CheatsToolsFO4VR\Favorites.toml`, as the bookmarks are: each the action's id and its parameters, a form by plugin name and local form ID, so a load-order change keeps them.
- The area list's search does not look in Favorites: each favorite's row is on its own page, where the search finds it.
