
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

## Motion step 1: tokens + Reduce Motion gate
- New ElysiumMotion.h: the single source for easing (easeStandard OutCubic, easeEnter
  OutQuart, easeExit InQuad, easeSpring = OutBack with a gentle 0.45 overshoot standing
  in for a critically-damped spring) and the Reduce Motion gate (reduceMotion(), dur()).
- Tokens gain motionSpring = 260 and motionKnob = 160.
- The gate is now applied at startup: qApp "elysiumReduceMotion" is set from the
  ReduceMotion setting, and ELYSIUM_PERF=1 forces it on. Before this, the property was
  only set when the Appearance switch was toggled, so property-reading widgets
  (ToggleSwitch, AnimatedHero, SettingsTabs) missed the setting after a restart.
- ToggleSwitch knob slides with motionKnob + easeSpring instead of a hardcoded 140/OutCubic.
- The Reduce motion switch sublabel now says what the gate actually does:
  "Instant changes, no animation".
