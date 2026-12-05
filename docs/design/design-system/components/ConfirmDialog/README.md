The modal that asks before a destructive action, saying what cannot be undone.

- Mods Config's dialog on `popup` over the `scrim`, outlined in `red`. The title asks the question with the verb and the thing: "Delete Combat Rifle?"
- The text says what happens and what cannot be put back: "Reset does not bring it back."
- Three buttons: Cancel (quiet), **Save first** (outlined), and the verb (solid `red`, `on-red` text). Never "OK" or "Yes".
- **Save first** makes a named save, then runs the action: the way back from what Reset does not undo. The save is named after the action and the time ("Before Delete Combat Rifle 14-32-05"), so one does not overwrite another, listed in Checkpoints with the `Save first` tag, and the action's result names it.
- Used for the destructive class: deleting a reference, setting a quest stage, killing every actor near the player. Removing every item is destructive too but does not ask: its red row runs it at once (`BulkAddsPage`). Loading a checkpoint asks the same way, because it loses the progress since that save.
- Where Survival blocks saving, Save first is disabled and says so (Open questions: Survival mode).
