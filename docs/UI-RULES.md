# UI rules

Rules that have to hold across the whole launcher. They are recorded here because they were decided
once and were not written down anywhere a later change would find them.

## Keyboard focus ring

A focus ring is a **stroke on a path outside the shape it marks**, never a change to the shape itself
and never a fill behind it.

- **Weight and colour:** 1px at white 200 alpha in dark mode, black 150 in light mode. One weight
  everywhere: text fields, spin boxes, combo boxes, segmented buttons, switches.
- **Outside the shape:** the ring follows the control's own corner radius. A capsule gets a capsule
  ring; a rounded field gets a rounded ring with the same radius.
- **Keyboard only:** the ring appears when focus arrived by keyboard (Tab, Backtab, an arrow, a
  shortcut) and not after a mouse click. The `kbFocus` dynamic property carries that state;
  `KbFocusFilter` in `launcher/ui/themes/ITheme.cpp` sets it from the focus reason.
- **Nothing moves:** the control's geometry, text position and layout must be identical with and
  without the ring. A ring that changes padding to make room for a border has already broken this.

### Deviation: the settings sheet

The switches in the settings sheet (`SwitchStyle` in `launcher/ui/pagedialog/PageDialog.cpp`) draw
the ring at **1.5px, white 205**, in the 6px band the indicator reserves around its 40x24 track.
That extra half pixel over the 1px rule is deliberate: at the switch's small radius a 1px stroke
reads as a second rim rather than as a ring. Do not "correct" it back to 1px.

The ring lives inside the indicator's own rect, which is 6px wider and taller than the track, so the
switch itself does not grow and nothing in the row moves when focus arrives.
