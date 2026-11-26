One control per value: it shows the game's current value, and changing it changes the game.

- **Restorable** (movement speed, carry weight, timescale): the first time the mod changes it, the game's value is recorded. While it differs from that value, the name has the amber dot, the value, fill and grab are `amber`, and the slot holds Reset in `amber`, which puts back the recorded value. Reset all on the front page puts back all of them.
- **The game's default** is in the help line, after the help, as Mods Config has it: "(Default: 20)". The game saves a restorable value, so it outlives the session: after a load or a restart the mod no longer tracks it, the row has no amber and no Reset, and the help line's default is the cue that it was left changed.
- **An override** (holding the weather, freezing the time of day) is not a value row: it is a switch, a `CheatRow`, amber On while it holds. Reset turns it off, which releases it: the game chooses its own again. The front page lists it with **Release**.
- **Persistent** (SPECIAL, level, XP): part of the save from then on. No amber and an empty slot; the help line says it stays in the save. A limit (the SPECIAL cap, a maximum health) is in the help line: "185 of 245".
- Every number is Mods Config's slider: the track for big moves, the arrows at its ends for one step, the value box for the exact value. A list (weather, difficulty) is the choice stepper. There is no separate − value + control for a value.
- Focused (a 2 px `green` ring round the row) is Mods Config's, for the thumbstick moving between rows; the ray needs no focus.
- The row reads the game each frame it is drawn: if the game or another mod changes the value, the control shows it.
- Only marks go after the name: the amber dot. A change of value has no result in the help line: the row shows it.
