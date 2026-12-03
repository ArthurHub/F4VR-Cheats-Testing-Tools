Developer » Checkpoints (milestone 10): named saves made from the panel, and loaded from it. The front page's Save here and newest checkpoint are the quick way; this page has every save.

- **Save here:** a Name field on the framework keyboard and **Save**, which makes a named save of now. Leave the name empty and it is the place and the time ("Corvega Assembly Plant 09:41"), so one press saves. The name is the player's; Save first names its saves after the action and the time ("Before Remove every item 14-32-05").
- **Saves**, newest first, a row each: the name and **Load**. Where it was made, the game time and when it was saved are in the help line. Saves made by Save first have the `Save first` tag. **Load** asks first (`ConfirmDialog`), because the progress since the save is lost, and offers Save first.
- Loading from here keeps the cheats and debug views that are on: the player asked for this load. A spawn that was saved with the game is the game's own after the load: the front page no longer lists it, and its Remove no longer acts on it.
- A test is set up by hand once and saved here; loading the save starts it again, and is its cleanup.
- Only saves made from the panel are listed. The game's own saves stay in its menu.
