## Edit Instance sweep: settings captions and tabs
- Settings page: the always-on mnemonic underline under a group caption ("Game Window" had a rule
  under one word) is gone. HintOverrideProxyStyle now answers SH_UnderlineShortcut with 0 unless
  Alt is held, the way macOS reveals accelerators, so a caption is plain text again.
- The settings tab row (General / Java / Tweaks / Custom Commands / Environment Variables) no longer
  outlines the active tab: it is a soft rounded fill like the segmented control, at the same radius
  family as the other inner elements.

## Source rows are never the dialog's default button
- The New Instance source rows went opaque white the moment they were clicked. It was not the
  :focus fill removed last round: Qt promotes a focused QPushButton inside a QDialog to the
  dialog's default button, and the theme's QPushButton:default rule is the white primary fill,
  so the row inherited the primary action's look. The source rows (and the segmented buttons in
  CustomPage, PageDialog and AppearanceWidget) now call setAutoDefault(false), the pattern the
  rest of the codebase already uses for buttons that are not a dialog's default action. Enter
  still goes to Next. QSS :default rules for #srcRow and #segBtn stay as a backstop.
- The source rows now paint themselves (SourceRowButton). A QSS fill on these rows was not
  reliable: the sheet renderer painted the state backgrounds for the row, and :checked came back
  as an opaque slab, so selection either vanished or shouted. The row draws its own hover wash,
  its selected fill (neutral translucent white plus a hairline) and the row separators, and sets
  the label to DemiBold when selected, so the choice reads at a glance without the primary white.
  It asks the application palette for dark/light: the sheet's own palette Window is not the
  theme's, which first made the dark theme pick the light-theme wash.

## Keyboard-only focus rings; wizard Page Up/Down fix
- Focus rings no longer appear after a mouse click. Every painted ring (EdgeFilter edge
  rings on pills, rows and fields; the toggle-switch ring) and the removed QSS :focus
  fills now key off how focus arrived: Tab, Shift+Tab and shortcuts show the ring, a mouse
  click does not. A KbFocusFilter installed from ITheme::apply tags widgets with a dynamic
  "kbFocus" property, EdgeFilter reads the QFocusEvent reason directly, and SheetOverlay's
  Tab containment now forwards the real Tab/Backtab reason instead of an anonymous
  setFocus() so keyboard focus inside sheets keeps its ring.
- Removed the QSS :focus background fills on #srcRow / #segBtn / #wizStep: on this Qt the
  rule's state fell back to the native Fusion button face (an opaque white row) on ANY
  focus, mouse included - that was the white-row-after-click bug. Keyboard focus on these
  rows now shows the thin EdgeFilter ring instead (wizard rail rows got one too).
- New Instance wizard: Page Up / Page Down between steps worked only while no child had
  focus - the version list ate the key once focused. The handler moved from the dialog's
  keyPressEvent override to a qApp event filter guarded by isActiveWindow(), so PgUp/PgDn
  switch steps from anywhere inside the wizard.

## Edit Instance shell (mockup B)
- The instance window's sidebar now leads with the instance's identity: its icon, the
  serif name, loader + game version ("Fabric 1.20.1", "Vanilla 1.20.1"), and a full-width
  Play primary pill, above the page list - the window reads as "this instance" first and a
  page stack second. Built as an optional PageContainer sidebar header, so the other page
  containers (Settings, dialogs) are untouched.

## Platform icons for installed content
- Installed mods (and other content) whose files carry no bundled icon used to fall back
  to a gradient tile with the first letter, even when the launcher knew the project on
  Modrinth or CurseForge. A PlatformIconCache in ExternalResourcesPage now fills that gap:
  for a resource with platform metadata but no local icon it fetches the project's logo
  once per provider:projectId (getProjectTask, then the logo through the meta cache under
  the new "platform-icons" base), keeps it in QPixmapCache and repaints the list when it
  lands. Failures are remembered so a missing logo is not refetched on every repaint.
- Note: Modrinth serves logos as webp, so the platform icon only appears where Qt's webp
  image plugin is available (it ships with standard Qt imageformats deployments). Without
  it the graceful letter tile stays, same as before.

## Pill label clipping fix
- A stylesheet button's sizeHint can be computed from a narrower font than the one
  painted, which sliced the last glyph of longer pill labels ("Sync and remove" lost half
  its final e). A PillFitFilter (installed once from ITheme::apply) floors every
  #primaryPill / #pillLaunch / #ghostPill button's minimum width from its painted weight's
  metrics plus the QSS padding. The padding itself also went up (primary 22px, ghost 18px).

## Dialogs B: the confirmation card
- ConfirmDialog (ui/widgets) is rebuilt to the Dialogs B layout: a tinted badge (! for
  destructive, ? otherwise) beside a bold question and a quiet consequence line; Cancel is
  a ghost pill, the action is the light primary pill — the badge carries the danger cue.
  The old PLEASE CONFIRM kicker and the red dangerPill are gone.
- ask() now presents the card as a sheet over the caller's window (SheetOverlay::run)
  instead of a separate modal window.
- Wired to the two remaining QMessageBox confirms in the main window: Remove instance
  ("Remove <name>?", honest about trash-if-possible) and Delete group. SyncModpackDialog,
  TemplatesDialog and the instance-file removal flow already used ConfirmDialog and pick
  up the new look.

## About dialog rebuilt to the About B layout
- The .ui tab dialog is gone. The sheet is now two columns: left has the icon, the serif
  launcher name, the version and a Check for updates ghost pill (disabled with a tooltip
  on builds without an updater), with the copyright block quiet at the bottom; right has a
  Credits / Licence / Changes segmented control (sliding pill included) over one panel.
- Credits is the upstream attribution as rows: Prism Launcher GPLv3, PolyMC GPLv3,
  MultiMC Apache 2.0 origin, Qt LGPLv3. Licence renders COPYING.md (its indented licence
  prose is dedented first, so it wraps as paragraphs instead of clipped code blocks).
  Changes renders the changelog; CHANGES.md now ships as a :/documents resource.
- Segment switches crossfade through PageFx::animateStackSwitch.

## Motion step 6: menu fade
- PageFx::fadeMenus() (installed once from ITheme::apply): every QMenu fades in over
  120ms through windowOpacity (enter easing). The out-fade is a grab ghost: a QMenu's
  hide cannot be deferred (the exec loop unwinds on it), so the menu hides as usual while
  a frameless window showing its last grab fades out over 100ms where it stood (exit
  easing). The ghost needs global window placement, so it runs on xcb only; on Wayland
  menus still fade in, and dismiss stays instant. Reduce Motion keeps menus instant.
- Menu panels themselves are still painted by ElysiumMarkStyle (PE_PanelMenu); this only
  adds the motion.

## Motion step 5: page transitions + smooth wheel
- New PageTransition.{h,cpp} (namespace PageFx): animateStackSwitch() crossfades stack page
  changes — the outgoing page's grab fades in place (exit easing) while the incoming grab
  fades in and drifts up 12px (enter easing), motionBase = 200ms; the real page is revealed
  when the group finishes. Hooked to the main window's instance-content stack (sidebar
  Mods/Resource Packs/Shaders/Worlds/Downloads) and PageContainer's stack (Edit Instance
  and other page dialogs). Reduce Motion and hidden stacks fall back to instant switches.
- PageFx::smoothWheelScroll(): wheel notches ease the scrollbar over motionFast = 120ms
  toward an accumulating target (rapid wheels extend, never restart); sub-notch remainders
  accumulate, per-pixel touchpad deltas pass through, grabbing the scrollbar stops the
  glide. Installed on the sheet scroll (SheetOverlay) and the flattened settings scroll
  (PageDialog).

## Motion step 4: sliding selection highlights
- New SlideIndicator widget (ui/widgets/SlideIndicator.{h,cpp}): a low, rounded pill
  inserted behind the buttons of a segmented control or sidebar. It tracks the checked
  button and animates its geometry with easeSpring when the selection changes, so the
  highlight visibly slides instead of jumping between cells. It hooks buttons lazily on
  first snap, re-snaps on ChildAdded/Resize/LayoutRequest, and maps nested-child
  coordinates through mapTo, so layout changes and sidebar collapse/expand stay aligned.
- Segmented controls (#segBtn:checked) and sidebar items (#sidebarItem:checked) now paint
  transparent and let the indicator draw the fill; focus rings and hover states are
  unchanged. Attached to: mod loader segmented (CustomPage), Appearance Density,
  Settings General Instance Sorting (PageDialog), and the main sidebar (220ms spring,
  others 200ms).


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

## Motion step 2: knob / focus / hover lerp
- Settings switches (SwitchStyle checkboxes): the knob now travels and the track tint and
  knob colour crossfade on toggle, 160ms easeSpring, driven by an elysiumSwitchPos
  QVariantAnimation per checkbox. Settles instantly when the property is absent and under
  Reduce Motion.
- EdgeFilter: hover and focus are now animated intensities (0..1, 120ms easeStandard)
  instead of on/off multipliers. Hover brightens the edge gently; the focus ring fades in
  and out (primaryPill still blends to its dark ring). Press and checked stay instant.
- All of it goes through Motion::dur(), so Reduce Motion makes every one instant.

## Motion step 3: sheet present/dismiss
- Sheets now fade in and settle from 0.96 scale over 200ms (easeEnter) while the backdrop
  dim rises to its target; dismiss reverses at 140ms (easeExit, exits faster than entries).
- Implementation: one grab of the card (the sheetScroll widget) at present/dismiss time,
  painted by the overlay with animated opacity/scale while the real widget is hidden; the
  live widget returns when the animation finishes, so the sheet is never a static bitmap
  for longer than the animation itself. No event-loop turn passes between show and hide,
  so there is no one-frame flash of the settled state.
- Reduce Motion keeps the old instant path. Escape mid-present takes the instant path too.
