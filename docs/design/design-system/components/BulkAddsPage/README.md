Items » Bulk adds (milestone 3; power armor, milestone 9): everything of a kind in one action, a power armor set placed ready to enter, and Remove every item.

- **Crafting:** every crafting component, an amount of each. **Caps and keys:** caps with an amount; every key, with DLC keys while loaded. **Magazines and bobbleheads:** every magazine; every bobblehead, which gives each its effect.
- **Ammo:** magazines of ammo for the weapon in hand, and for every weapon carried, each an amount in magazines (1, 2, 5, 10, 25, 50).
- **Power armor** (milestone 9), before the kits: a row per power armor set of the load order, named "T-45 power armor", "T-51 power armor", "T-60 power armor", "X-01 power armor", "Raider power armor", then a DLC's or a mod's sets while its plugin is loaded (Nuka-World's Overboss power armor). A set is read from the game data: a power armor family with a piece for each of the six slots. Each row is an `ActionRow` with a plain **Place** and the star.
  - **Place** puts a power armor frame in front of you, wearing the set's pieces (helmet, torso, both arms, both legs) with a fusion core in it, ready to enter.
  - The help line has the pieces' plugin and what Place does: "T-60 power armor: Places a frame in front of you wearing the six T-60 pieces, with a fusion core, ready to enter. From Fallout4.esm. It stays in the save: Reset does not take it back." The result: "Placed in front of you. The front page lists it, with Remove."
  - The placed frame is tracked as a spawn: the front page's Spawned this session lists it with Remove (`FrontPage`). Persistent: Reset does not take it back, and after a load the front page no longer lists it, so it stays in the world.
  - The star keeps Place with its set, and a Place is the front page's last action, for Rerun.
- **Kits:** a row for each kit of `ItemKits.toml`, by its name, adding every item of it. With no kits, a muted line says where they go.
- **Amounts** use the amount control (`ActionRow`), each with its own stops: components 10 to 1000 (10, 25, 50, 100, 250, 500, 1000), caps 100 to 100000 (100, 250, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000). The stops are data. A button label too wide for its box drops to `t-detail` ("Add 10000"), as Mods Config's number display does.
- A search keeps the rows whose names it finds, and their headings.
- All persistent: the result says how many were added, or where a set was placed, with the info mark on the row until it is read. What each row covers (DLC keys while loaded, each bobblehead's effect) is in the help line.
- **Remove:** every item from the player, outlined in `red`. It asks first with Save first (`ConfirmDialog`): the first destructive action, built in milestone 3.
