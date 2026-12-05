Items » Bulk adds (milestone 3; kits with mods, milestone 9): everything of a kind in one action, the kits, and Remove every item. Power armor is a page of its own (`PowerArmorPage`).

- **Crafting:** every crafting component, an amount of each. **Caps and keys:** caps with an amount; every key, with DLC keys while loaded. **Magazines and bobbleheads:** every magazine; every bobblehead, which gives each its effect.
- **Ammo:** magazines of ammo for the weapon in hand, and for every weapon carried, each an amount in magazines (1, 2, 5, 10, 25, 50).
- **Kits:** a row for each kit of `ItemKits.toml`, by its name, adding every item of it. With no kits, a muted line says where they go.
- **Amounts** use the amount control (`ActionRow`), each with its own stops: components 10 to 1000 (10, 25, 50, 100, 250, 500, 1000), caps 100 to 100000 (100, 250, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000). The stops are data. A button label too wide for its box drops to `t-detail` ("Add 10000"), as Mods Config's number display does.
- A search keeps the rows whose names it finds, and their headings.
- All persistent: the result says how many were added, with the info mark on the row until it is read. What each row covers (DLC keys while loaded, each bobblehead's effect) is in the help line.
- **Remove:** every item from the player, outlined in `red`. It asks first with Save first (`ConfirmDialog`): the first destructive action, built in milestone 3.
