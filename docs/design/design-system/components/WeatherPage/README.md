World » Weather (milestone 7): the weather now and how a set weather is held, then every weather of the load order, each with Set.

- **Weather** (an override), three rows:
  - **Now:** the weather the game shows, read-only; its plugin is in the help line.
  - **Hold the weather:** a switch, an override. While it is on, the weather set last stays: the game does not change it. Amber while on; Reset turns it off and releases the weather to the game.
  - **Blend in:** a switch for how Set changes the weather: on, a transition, as the game changes weather; off, at once.
- **Every weather**, a folding section with its count (`SectionHeader`): first a **Type** row, Mods Config's dropdown row (All, Clear, Cloudy, Rain, Fog, Storm, Other), which filters this section; then a row per weather with **Set** and the star. The area list's search finds a weather by its editor ID. One button per row: holding and blending are the switches above, not more buttons.
- Weathers have no names in the game data, so rows show their editor IDs, which Fallout 4 VR keeps (checked in the game).
