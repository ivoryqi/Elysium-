# Translucency and Hyprland blur

Elysium draws a translucent window and lets the compositor blur what is behind it.
Settings > Customize > Translucency has: translucent window (on/off), window opacity,
panel opacity and in-app glass blur. All apply live and are saved.

- Turn "Translucent window" off for an opaque window (also forced by `ELYSIUM_OPAQUE=1`).
- With translucency on, the default backdrop is "None" so the desktop shows through.
  Photo or generated backdrops still work and are drawn over the clear window.
- In-app glass blur only softens Elysium's own backdrops. The blur of the desktop
  behind the window is done by the compositor, not by Elysium.

## Hyprland

Hyprland blurs behind any translucent window by default: `decoration:blur:enabled`
defaults to true. Check the blur variables on the wiki page for your Hyprland version
(https://wiki.hypr.land/Configuring/Variables/). Popups and menus are not blurred
unless `decoration:blur:popups` is enabled.

If the window is not blurred, check that blur is enabled and that no window rule
turns it off for this app. The window class is the app id set by the launcher
(see `Launcher_AppID` in CMakeLists.txt; `hyprctl clients` shows the real value).
Window rule syntax differs between Hyprland versions (older: `windowrule = noblur, class:<regex>`;
newer: `no_blur`, `opaque`, `opacity`, `xray` keys). Use your version's window rules page:
https://wiki.hypr.land/Configuring/Window-Rules/

## Tested vs not tested

Only the alpha path was checked, in a virtual X display without a compositor: the
window grabs with partial alpha and composites correctly over a test gradient.
Real Hyprland blur has not been tested.
