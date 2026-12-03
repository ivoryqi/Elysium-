
## Keyboard: focus traversal + visible focus (fixes 1-4)
- Sheets now contain Tab/Backtab: an application-level filter in SheetOverlay walks the
  focus chain to the next control inside the dialog and wraps at the edges; focus can no
  longer leak into the covered main window behind a sheet. The sheet's own scroll area is
  out of the tab chain.
- Visible focus everywhere: source rows and segmented buttons get a rounded EdgeFilter
  ring (alpha-0 edge at rest, strengthens on focus); the primary pill gets a dark ring
  (light ring is invisible on white); the settings switch (SwitchStyle) draws a ring
  hugging the track; ToggleSwitch is StrongFocus with Space/Enter toggling and a painted ring.
- Wizard: PgUp/PgDn move between steps, rail rows are keyboard-focusable (Enter/Space
  navigates back), Next carries a stronger edge.
- Instance view: Left/Right collapse/expand groups; Tab order view -> sidebar; sidebar
  Up/Down moves between items.
