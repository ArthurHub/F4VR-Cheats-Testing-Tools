The area list: the search as its header (`SearchField`), then Favorites, each capability area of Features, and the selected area's pages under it. While the search has a query, it keeps only the pages with a match (`SearchPage`).

- Mods Config's tree, two levels. An area that has pages has an arrow; selecting it expands it to its pages and opens its first page. A page is a row under it, set in by `space-4`. Only the open area is expanded. Every row keeps the arrow's column, so names line up.
- The open page is the selected bar: solid `green`, `on-green` text, ending in the 10 px tip. Its area stays expanded and is not selected. An area with one page (Inspect, Quests, Favorites) has no arrow and is itself selected.
- Where the mod has something on (a cheat, an override), the row shows the amber dot after its name, as Mods Config's tree: on each page of the open area, and on a closed area for any of its pages. No count: the front page lists the changes.
- About ten rows fit; past that the list scrolls under a position bar, and the open page is scrolled into view.
- An area or page whose milestone has not shipped is left out, not disabled.

The pages, from Features:

| Area | Pages |
| --- | --- |
| Favorites | (one page: every favorite action, by kind) |
| Player | Cheats, Character (health, AP and radiation, carry weight, movement, SPECIAL, level, XP and perk points), Perks, Actor values (and later status effects, appearance, chances) |
| Items | Browser, Bulk adds, Mods (and legendary effects), Storage (personal and scratch containers) |
| Actors | Spawn, Target (the picked actor), Factions, Companions, Vendors |
| World | Time, Weather, Difficulty (difficulty and damage), Toggles (world toggles, clearing the area), Survival, Workshops |
| Navigation | Map markers, Bookmarks, Test cells, Settlements (each settlement's workbench) |
| Inspect | (one page: the picked reference) |
| Quests | (one page: the quest browser) |
| Developer | Console, Debug views, Globals, Game settings (and INI settings, events) |
| Checkpoints | (one page: the named saves) |

Milestones decide what shows: a phase 1 build has Favorites, Player (Cheats, Character, Perks), Items (Browser, Bulk adds), Actors (Spawn), World (Time, Weather, Difficulty), Navigation (Map markers, Bookmarks, Test cells), and Developer (Console); the spawns of the session are on the front page. The rest comes with its milestone in the mod work plan.
