Developer » Console (milestone 2): the game console's output, a command line, and shortcuts from `ConsoleShortcuts.toml`, as PALM's Console.

- **Status** (40 px, on `plate`, `t-detail`): the console's selected reference, the keyboard in use, and whether output is captured.
- **Output:** everything the console prints, in `t-detail` on `track`. A command echoes in `green` after `>`, its output in `green-muted`, an error in `red`. Scrolling up stops following new lines: a popup at the foot says how many arrived, with **Follow**.
- **Command line:** a text field on the framework keyboard (or the real one while the game window has focus), Earlier and Later to recall commands, and **Run**. Commands run as if typed into the console, so `;` chains and commands that load or quit work.
- **Shortcuts:** an `ActionRow` per `[[shortcut]]` of `ConsoleShortcuts.toml`, its `name` and **Run**, which runs its `commands` in order; **Reload** reads the file again. The defaults are God mode and No clip.
- A command is an action like any other: the help line says it ran, and the front page's Run again runs it again.
