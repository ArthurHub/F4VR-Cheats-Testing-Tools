World » Weather (milestone 7): the weather now and how a set weather is held, then every weather of the load order by kind, each with Set.

- **Weather**, a plain section of three rows:
  - **Now:** the weather the game shows, read-only; its plugin is in the help line.
  - **Hold the weather:** a switch, an override. While it is on, the weather set last stays: the game does not change it. Amber while on and listed on the front page; turning it off releases the weather to the game.
  - **Blend in:** a switch for how Set changes the weather: on, a transition, as the game changes weather; off, at once.
- **The weathers** fold by kind, each with its count (`SectionHeader`): Clear, Rain, Fog, Storm, Cloudy, Other. No filter: the kinds are the sections, as the perks fold by SPECIAL. A row per weather with **Set** and the star. The area list's search finds a weather by its editor ID. One button per row: holding and blending are the switches above, not more buttons.
- A weather's kind is the game's classification (pleasant as Clear, cloudy, rainy as Rain); fog and storms (the radstorms) are told apart from devbench (Open questions: DLL only), and Other is a weather of none.
- Weathers have no names in the game data, so rows show their editor IDs, which Fallout 4 VR keeps (checked in the game).
