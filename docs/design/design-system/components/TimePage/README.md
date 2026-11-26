World » Time (milestone 7): the game's date and time, freezing the time of day, and timescale, all as standard `ValueRow`s.

- **Date and time** (persistent): **Time of day** as a slider whose track is the whole day, its arrows a step of 15 minutes, its value box the exact time ("21:14"); **Day** as a slider from 1 to the month's length; **Month** as Mods Config's choice stepper; **Year** as a slider (2287 to 2300). The help line writes the date out in full: "Saturday, 23 October 2287, 21:14". Each change takes effect at once; there is no Set.
- **Time flow** (restorable, and an override): **Freeze the time of day**, an override that Reset releases; **Timescale** as a slider over round stops (1, 2, 5, 10, 20, 30, 60, 120, 200), as the amount slider has them. No preset buttons: the stops are the presets. The help line says that 1 is real time and has the default, 20.
- The rest of milestone 7 is World » Difficulty (`DifficultyPage`).
