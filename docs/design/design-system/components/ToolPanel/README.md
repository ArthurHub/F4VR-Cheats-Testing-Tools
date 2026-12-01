The panel: the title bar, the area list, the content pane and the help line on one curved 1152 x 720 px panel in front of the player. The preview is Player » Character.

- **Title bar** (`titlebar-height`): the breadcrumbs in `t-title`, then Minimize and Close as 48 px icon buttons. No `?`: there is no Help page; the help line and each page's help say what a row does. No search here: it is the area list's header (`SearchField`).
- **Area list** (`AreaNav`, `nav-width`) and the **content pane** side by side with a `space-4` gap. The area list keeps its place and width on every page; the open area is expanded to its pages.
- **Content pane**: sections of rows (`SectionHeader`, `CheatRow`, `ValueRow`, `ActionRow`), the page's help in the help line as the ray is on its name in the area list, not above its rows, which scroll with the thumbstick behind the position bar. A page that acts on a picked thing pins the `TargetBar` above its rows; the item browser fills the pane with its own columns (`ItemBrowser`).
- **Help line** (`HelpLine`, `footer-height`): help for the row under the ray, an action's result first; the last result when the ray is off the rows. Mods Config's footer without Discard and Save. The panel opens on the front page (`FrontPage`); Minimize keeps the open page.

The consumer provides the area's rows, which areas and pages have something on, the help of each row, and the last result. The shell is CommonFramework's, shared with Mods Config FO4 VR, at the same size. The panel opens from the mod's quick launch entry in Mods Config.
