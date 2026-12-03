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
