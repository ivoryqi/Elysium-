# Elysium Launcher — change log

A running list of what changed, newest last, so the work can be summarised without reading every commit.
Each entry names the commit it landed in. Built = compiles and runs under xvfb; tested on Hyprland is noted
where it applies, and nothing here has been verified on a real compositor yet (xvfb has no blur).

## Appearance and chrome

- `7aa06e6` Menus: rows painted by the Elysium style — dimmed shortcut column, 4px inset selection, no mnemonic
  underlines, panel #2D2D2D with a #5A5A5A edge, radius 13, 24px row pitch, separators inset 12px.
- `5c1b601` Alerts: full-width stacked 34px pills, light primary pill, #2C2C2E for the rest; sheet card
  #1A1A1B with a 1px rim and 18px radius.
- `ae9cf21` Top bar capsules #191919, 34px tall, radius 17.
- `1018c27` Sidebar: 24px rows, 7px radius, selection at 12% white, headers #8A8A8E.
- `187145a` A fresh profile always starts on the dark theme; the old icon rail is hidden from the first paint;
  sidebar plane at rgba(18,18,20,0.62).
- `1de8e7a` Top bar: 13px bottom padding.
- `87a9db4` Settings opens as an in-window sheet instead of a separate window.
- `8d8997c` Top bar: the page label is gone, capsules aligned to the wordmark's cap-height centre.
- `b314383` Top bar: exactly 6px between neighbouring capsules.
- `ec0a377` Top row 2px lower; buttons fully rounded (@pill@ 999px); command bar scrollbar hidden and the bar
  made genuinely translucent (WA_TranslucentBackground, default opacity 58).
- `89cac99` Command bar has its own opacity setting (35-100, default 78 at the time, 58 after ec0a377) with a
  slider in Appearance > Translucency.

## Home

- `c77c762` Home A: continue-playing hero, three stat tiles (instances, last played, selected) and a four-across
  library shelf. Cards select on click, launch on double click.
- `d8849de` Covers: three seeded structures (gradient mesh, contour lines, faceted shards) with loader-family
  tinting, stable per instance name.
- `cc9df4a` Custom cover per instance: right-click a card, choose an image; stored at
  `<instance>/.elysium/cover.<ext>`, centre-cropped for both card and hero.

## Settings

- Appearance rebuilt as panels of control rows (label, description, control at the trailing edge): Window
  (opacity, panel opacity, glass blur, reduce transparency), Command bar (opacity, shortcut), Appearance
  (accent swatches with neutral first, segmented density), Motion (reduce motion). The theme, icons, backdrop
  and font pickers stay below.

- `3849c11` Appearance leads with panels of control rows (Window, Command bar, Appearance, Motion).
- Next commit: real 38x22 switches with a sliding knob (new ToggleSwitch widget, animation honours Reduce
  motion), round accent dots with the neutral chip first, sliders with the value at the trailing edge, panels
  sized to their content, accent moved onto its own line so the column never overflows.

## Window base (translucency fix)

- The window's own fill was never painted once the window was translucent: Qt skips the style-sheet
  background for a translucent top level window, so the page was fully see-through and the light text sat
  straight on whatever was behind the launcher. `MainWindow::paintEvent` now paints the base gradient at
  `windowAlpha()`, clipped to the 16px window radius, so the desktop shows through by exactly the amount
  the user picked.
- Proof on a light backdrop at window opacity 100 / 72 / 45 (page pixel goes 28,28,27 -> 74,80,85 ->
  120,130,139; sidebar 23,24,24 -> 53,58,62 -> 82,89,97). Cards stay opaque, which is the next thing to
  soften.

## Settings sheet: Backdrop and Fonts

- Backdrop and Fonts are panels of control rows like Window, Command bar, Appearance and Motion: a preview
  with a dashed "No backdrop" placeholder when no art is chosen, Style and Custom image rows, opacity and
  blur as slider rows, and the two font pickers as rows with their OFL note underneath.
- Scrolling the settings page no longer changes a setting: a combo box under the pointer used to swallow the
  wheel and step through its items (scrolling the Appearance page switched the whole theme). Wheel events on
  an unfocused combo now go to the scroll area.
- Panel tint, edge, row divider, row label and row value colours come from the palette instead of hardcoded
  dark greys, so the sheet reads correctly in light themes too.

## Settings sheet: pages across the top

- The settings pages moved out of a left rail and into a segmented tab strip under the sheet title, the way
  the approved settings mockup lays them out: one rounded track that hugs its tabs, a pill that slides to the
  selected page (180 ms, skipped when Reduce motion is on), the page title on the strip instead of repeated in
  the body, content using the full width of the card, and the footer at the trailing edge with Done as the
  primary button.
- Nine pages fit on one row at this width; when they do not, the strip scrolls itself to keep the selection
  in view rather than clipping labels, and the wheel scrolls it sideways.
- Keyboard navigation stays: arrow keys, Home and End move between pages, and the page list underneath is
  still the source of truth for selection.
- New widget `ui/widgets/SettingsTabs.{h,cpp}`; `PageContainer::setTopTabs(true)` is used by the settings
  sheet only, so the instance window and the other paged dialogs keep their side rail.

## Settings: Theme panel

- Theme, Icons, Cat Pack and the folder/reload buttons moved out of the old form grid into a Theme panel of
  control rows. The widgets are the same objects the page already drove, so selection behaviour is unchanged;
  the old group box is hidden.

## Settings: painted radios and checkboxes everywhere

- Radios and checkboxes are painted by `ElysiumMarkStyle`, which draws the box, the tick and the radio dot in
  a colour that contrasts with the fill. No QSS indicator rules are allowed near them: a stylesheet rule hands
  the indicator to QStyleSheetStyle, which painted a flat block with no tick.

## Known gaps

- Blur has not been verified on a compositor (xvfb has none). Translucency now is: window opacity 100 / 72 /
  45 differ measurably over a light backdrop under xfwm4's compositor.
- The two-button alert still has no screenshot (needs a dialog that is safe to trigger).
- Settings still lands on the General page; the Appearance rework is one click away.
- The console block on Appearance (console font, cat settings, preview) still uses the old form layout.
- No motion work has landed yet beyond the switch knob; page transitions and sheet motion are next.

## Perf baseline (ELYSIUM_BENCH)
`ELYSIUM_BENCH=<n>` renders the main window n times and prints mean/worst ms to stderr. Software render in Xvfb, 1440x900, Home page, 40 frames, two runs each:
- drop-shadow effects on: mean 9.29 / 8.26 ms, worst 14.4 / 13.5 ms
- ELYSIUM_NOFX=1 (no shadows): mean 8.59 / 8.22 ms, worst 13.7 / 13.7 ms
Static-frame cost of the shadows is inside the noise (under 0.7 ms). Their real cost is during animation, when a child repaint re-renders the whole effect source. Motion work will paint shadows in the card itself (as GlassPane already does) instead of using graphics effects on animated widgets. This is a baseline, not an optimisation.

## Lag fixes (measured, Xvfb software render, 1440x900; ELYSIUM_PERF=1 prints the probes)
- Idle repaints: the AnimatedHero backdrop drift ran at about 60 fps forever. Each tick repainted the full 974x682 window region (2152 paints in a 35 s session with a few clicks, about 60/s even with nothing happening). It now ticks at about 12 fps, and not at all while the window is inactive or when `elysiumReduceMotion` is set: 380 paints in the same session. Per-paint cost of MainWindow::paintEvent is 0.8 ms, so the cost on a real machine was mostly the compositor re-blending a translucent window 60 times a second.
- MainWindow::paintEvent looked the theme up on every paint (dynamic_cast over every installed theme). Cached per theme id.
- Settings open: the Language page spent 100 ms in `setCurrentIndex` (non-uniform row heights sized every translation). Uniform row heights, fixed secondary columns. PageDialog construct 323 -> 125 ms, total to sheet shown 460 -> 271 ms.
- Page build costs (ms): launcher 9.5, language 104 (now ~2), appearance 14.5, minecraft 19.9, java 9.8, accounts 2.9, apis 4.1, tools 4.0, proxy 0.5. showPage per tab switch: 0.3 to 3.7 ms.
- Still open: the remaining ~145 ms between PageDialog constructed and sheet shown is sizeHint/polish across the nine page stack. Next step is lazy page widgets.

## Quick fixes from vern's 6:19 screenshots
- Top capsules (Add instance, Sync modpack) and the search button use the translucent pill fill always; hover only lightens. Search is a rounded square (radius 11), not a circle.
- With no sidebar rail the search button is inset 18px from the window edge (6px from the rail when the rail shows).
- All QPushButtons are pills by default; hero Play is a 34px pill.
- Sidebar account chip shows the account's player head (skin face, rounded square) with the profile name; a drawn 8x8 default head when there is no skin. The default head is drawn in code, not a Mojang asset.
- Progress bars in the launch dialog no longer draw the percentage through the 6px track.

## Pills, toolbar slab, wheel guard
- Pill radius was `999px`, which Qt's stylesheet does not clamp to half the height: 28px buttons rendered as near-squares. It is now 14px, and 17px on the 34px capsules. This is why Refresh, Open folder, Edit instance, Open and the Mods side buttons looked sharp.
- GlassPane wash lowered (dark 168 -> 112, bright-backdrop guard 205 -> 140, scaled by the panel opacity setting) so the blurred backdrop reads through. Not verifiable in Xvfb (no wallpaper behind the window).
- The tall dark slab (Add Instance / Sync / Folders / Settings / Help / Meow / Accounts) is the legacy icon toolbar (`mainToolBar`). It was hidden at start, but `MainWindow::updateMainToolBar()` runs after every Settings apply and set it visible again. It now always hides, and any `visibilityChanged(true)` is undone on the next event loop turn.
- The toolbar's Help entry is hidden.
- App-wide wheel guard: combo boxes, spin boxes and sliders ignore the wheel unless they have focus (clicked or tabbed to); the wheel scrolls the page behind them.

## Alt key, top-left nudge
- Tapping Alt no longer toggles the legacy menu bar (that was the stray strip). The menu bar is forced hidden.
- Top-left search button inset: 14px from the rail (was 6), 26px with no rail (was 18).
- Not done: top bar lower (a QSS padding change and a layout margin change both left it at the same y in the shot, so both were reverted). Done/Cancel pinning: a work-in-progress patch (FooterPin in SheetOverlay) is saved outside the repo and was not pushed, because the Settings sheet did not open in the test run so it is untested.

## Done/Cancel pinned
The sheet scrolls the whole dialog, so the button row used to sit below the fold on a small window. SheetOverlay now takes the dialog's button box out of its layout, reserves room for it at the bottom, and keeps it at the bottom of the visible area while the content scrolls underneath (FooterPin). Checked in a 1180x720 window with the Settings sheet: Done, Cancel and Help are visible at the bottom edge while the page content is clipped above. Other dialogs that go through SheetOverlay use the same path and are untested individually.

## Resource pack / mod list Name column floor
The Name column is the Stretch column; on a narrow window the ResizeToContents columns squeezed it to the icon, so the name read as blank and the Version column's "Unknown" looked like the name. A 240px floor now applies (ExternalResourcesPage, any list whose column 1 is Stretch: mods, resource packs, shaders, worlds if they share the page); the list scrolls sideways when it does not fit. Checked at 1180px with three test packs (names show). The narrow case that vern hit is not reproduced in the harness.

- Top bar sits 8px lower (the content column top margin, which is what positions it; QSS padding on the toolbar does not move items).

- Edit Instance window is translucent and painted with the same frosted base as the main window (shared ElysiumTheme::paintWindowBase). Help button removed from the Settings sheet and the instance window.
- Instance window: denser wash (never lets text behind read through), nav rail is a glass panel with compact sidebar-sized rows, and every action-column button (Version, Mods, Resource Packs, ...) is a pill. WideBar now tags its real buttons so the theme rule matches.
- Sheets (Settings and every dialog) blur the window content behind them in-app (snapshot, downscale, box blur), no compositor needed. Set the qApp property elysiumNoBlur to turn it off.
- Downloads: the request timeout is an inactivity timeout floored at 30 s (default 60, was 15), the retry limit is at least 4 with 1.5 s, 3 s, 4.5 s pauses between rounds, parallelism halves each retry round (default 4 downloads, was 6).
- Settings tab strip is volumetric: a recessed well with a bright lower lip, and a raised glass pill with a soft shadow, a top-lit gradient and a specular top edge.
- Settings tab strip redone the modern macOS way: flat translucent track with a hairline, selected segment a clean rounded pill with a very soft shadow. No bevel, no gradient, no specular line.
- Legibility pass ("clearer"): Frost secondary text lifted (dark #98958f to #aaa7a1, light #6e6b66 to #5c5954), sidebar section headers #8A8A8E to #A0A0A5, unselected settings tab labels alpha 150 to 190 (hover 220 to 245).

- ActivityTracker: one place that follows every running task (install, update, library download). ProgressDialog registers its task with it. Feeds the dot-to-ring, Downloads step list and Home bar next. No visible change yet.

- Status dot morphs into a plain progress ring (arc sweep, spins when the total is unknown) while an instance task runs, and back when done. OutBack/OutCubic, instant under reduce-motion. Driven by ActivityTracker. Built and launched under xvfb idle; the ring itself not yet seen with a live task.

- Downloads: live task cards above the file list (step list with the active step filled, slim straight bar, percent, detail line, Abort, Clear finished). Fed by ActivityTracker, which now records steps. ELYSIUM_DEMO_ACTIVITY=1 injects a fake entry for screenshots only.

- Home hero: straight slim progress bar with the current step above the Play row while the selected instance is busy. No wave, no percent. Fed by ActivityTracker.

- Mods and Shaders: concept B Inspector (slim list with toggles, detail pane with Turn on/off, Website, Show in folder, Remove). Same model, selection and actions as before. Not built: Needs / Needed by (no dependency data in the pane yet), real mod icons (letter tiles for now). Right pill column of actions kept.

- Removed the old right-hand action pill column on Mods/Shaders/Resource Packs. Download/Add file/More menu in the list header (Inspector), Browse/Add/Open folder/More on the Groups card, per-item actions (Turn on/off, Website, Show in folder, Remove, Change version, Lock updates) in the detail pane. Resource Packs: concept C Groups (On/Off sections, summary card). Home bar: 12 px clear air above the buttons.

- Glass translucency in one place (ElysiumTokens.h): glassWashDark/Light 78/88, glassBaseAlpha 56, glassBlurOpacity 0.5, glassNestedScale 0.45. Fixes opaque slabs: pages without a blurred hero fell back to a 220-alpha base; the blurred hero was drawn fully opaque inside panes; nested panes stacked. Search field uses the field fill.

- Worlds: Inspector layout (concept B). Left list with Add world and More; right detail pane with name, game mode, last played, size, seed, and Play/Rename/Copy/Delete/Data packs/Tools/Copy seed/Reset icon. Old right-hand toolbar hidden; every action kept once.

- Mods, Shaders, Resource Packs: real icons in the Inspector/Groups lists, drawn in rounded tiles. Uses the existing async icon cache (jar fabric.mod.json / mods.toml / quilt icon, pack.png); letter tile stays as the fallback. Not yet: Modrinth/CurseForge icon fallback, rounded world icons.

- Worlds list: rows with rounded world icon (icon.png, letter tile fallback), name and game mode.

- Content pages: one frame. The outer page card is now a transparent holder (property flat) and the list/detail panes carry the glass, with radiusLg from ElysiumTokens.h. Worlds detail refreshes when model data arrives, and hides unknown fields (game mode, last played, size, seed) instead of showing Undefined/0.

- Content lists: "Unknown" version/provider text is hidden; rows with no version centre the name.

- Downloads: a failed request now reports the Qt error, seconds elapsed and the full URL, and logs the error code and HTTP status. HTTP/2 is off for launcher downloads so one stalled multiplexed connection cannot time out every library at once (hypothesis for the library timeouts, unconfirmed on the reporting network).

- Settings: one scrolling sheet (concept C). All pages stacked under their own headings, one scrollbar, "On this page" index at the right that scrolls to a section and follows the scroll. Pages keep their existing forms for now; the grouped-row-panel rebuild is still to do.

- Settings sheet: inner scroll areas flattened so the sheet scrolls once; Java page extra frame removed (single-tab tab widgets lose their pane border).
- Settings: Accounts uses a header row (Add Microsoft, Add offline) and a bottom action row.
- Settings: removed the blank band above pages with a hidden tab strip (Java).
- Mods, Resource Packs, Shaders: count label and Search share one soft card above the list.
- Settings (mockup A): sections are now small-caps labels above soft glass panels on every page.
- Settings: check boxes drawn as switches.
- Settings: radio lists become pop-up menus that drive the same buttons.
- Settings: no card behind the sheet; sections float on a dimmed blurred window.
- Settings: wheel over a combo, spin box or slider now scrolls the sheet instead of changing the value (fixes Instance Sorting flipping while scrolling).
- Settings: Appearance page Density row now stacks its label above the segmented control so Roomy is no longer clipped; Custom accent button fits.
- Settings: Minecraft page merges its General/Tweaks/Custom Commands/Environment Variables tabs into one stacked sheet of captioned panels (no tab strip).
- Settings: Instance Sorting is a segmented control (By name / By last launched / By total time played), per mockup A.
- Settings: spin boxes get macOS-style stacked stepper buttons with hairline separators.
- Settings: every panel rebuilt as mockup-A rows (label left, control right, hairline splits); handles grid, form and horizontal layouts; checkboxes become label-plus-switch rows.
- Settings: removed the square backing on Minecraft (auto-fill palette on unwrapped scroll contents) and Accounts (embedded QMainWindow painting the window gradient).
- Settings: Accounts loses the table header, gains an ACCOUNTS caption and keeps the empty state inside the rounded list panel.
- Settings: nested group boxes render as sub-sections without a second frame; row labels drop mnemonics and trailing colons.
- Settings: overlay dim raised so the window behind the sheet reads as plain material, not a visible ghost.
- Settings polish: Java Detect/Browse keep natural width; pinned Java installations moved out of the Java Installation panel into their own rounded panel.
- Settings polish: Proxy address field expands with a compact port stepper; username/password fields expand full width like General's folder fields.
- Add Instance rebuilt as the mockup-B wizard: one floating glass card with a numbered Source / Name / Version / Review rail, a big glass name field, the provider pages embedded on the Version step, and a review sheet with group, location, icon and template options. Back/Next walk the steps; the last step creates.
- Sheet overlay takes a per-dialog dim override, so the new-instance sheet sits on the lighter, blurred-window dim the mockup shows.
- Settings: a lone label row merges with the control row under it, so Instance Sorting (segmented) and Instance Renaming (pop-up) sit right-aligned beside their labels like the mockup.
- Add Instance: Source step is one rounded panel of hairline-split provider rows (Settings-section shape) with a soft selected state.
- Add Instance: Version step restyled - filters as pills, version list in a rounded panel with hairline rows and no table header, mod loader as a segmented control, Refresh as a quiet ghost button.
- Add Instance polish nits: kill stray check mark beside the Releases filter pill (skip mark painting for empty indicator rects); taller version list, smaller mod-loader empty state; Source panel hairlines straight and full width, selected row fills the panel inner width with matching radius; Version list rows are one continuous highlight across all columns (per-cell radius reset), plain text columns, scrollbar inset.
- Sharp-corner sweep in Add Instance: stylesheet borders on pills, panels and fields rendered square stubs at rounded corners (the sheet border joints), so those widgets now carry border: none and get one stroked rounded edge from a shared EdgeFilter overlay (also strengthens on hover/checked/focus). Version step fits the sheet without a page scrollbar. Version rows paint as one continuous inset rounded highlight via RowFillDelegate; hairlines inset from the edges, no trailing line. Refresh buttons keep their ghost-pill outline.
- EdgeFilter sweep app-wide: every standard rounded surface (line edits, spin boxes, combos, key-sequence fields, text edits, list/tree/table views, page sidebars, ghost pills, page-card buttons) now gets its 1px rounded edge from the shared stroked overlay instead of a stylesheet border, so no surface can grow square corner stubs. QSS keeps only fills and radii. Combo/spin inner line edits and already-edged widgets are skipped; focus strengthens the edge (visible focus ring).
- Edge sweep extension: tab panes (edge painted over the pane region only), the dashed drop card (dashed stroked edge, same radius), and instance-toolbar buttons now use the stroked overlay too; combo popup lists already got it via the view auto-attach. No stylesheet borders remain on rounded surfaces.
