# Blur on Hyprland (and other compositors)

Elysium Launcher does not blur its own window. It asks the window system for a
translucent window and paints a tint over it; the frosting is the compositor's
blur of whatever is behind that window. That is the same deal native macOS apps
get from the window server, and it is why the look only appears on a desktop
that actually composites and blurs.

Two things have to be true:

1. The launcher is in translucent mode. `Settings -> Appearance -> Translucent
   window` on, and the window opacity slider above 0.
2. The compositor blurs the window. On Hyprland that means blur enabled globally
   and a rule that includes this window.

## Hyprland

Enable blur if it is not already on:

```ini
decoration {
    blur {
        enabled = true
        size = 8
        passes = 3
        new_optimizations = true
        ignore_opacity = false
    }
}
```

Then let the launcher float and be blurred. The window class is
`ElysiumLauncher` (instance `elysiumlauncher`); check yours with
`hyprctl clients | grep -A2 class`.

Current rule syntax (Hyprland 0.40 and later):

```ini
windowrule = float on, match:class ^(ElysiumLauncher)$
windowrule = size 1180 760, match:class ^(ElysiumLauncher)$
windowrule = center on, match:class ^(ElysiumLauncher)$
windowrule = blur on, match:class ^(ElysiumLauncher)$
windowrule = ignorealpha 0.05, match:class ^(ElysiumLauncher)$
windowrule = opacity 1.0 0.92, match:class ^(ElysiumLauncher)$
```

Older syntax, for configs that have not been migrated:

```ini
windowrulev2 = float,class:^(ElysiumLauncher)$
windowrulev2 = size 1180 760,class:^(ElysiumLauncher)$
windowrulev2 = center,class:^(ElysiumLauncher)$
windowrulev2 = blur,class:^(ElysiumLauncher)$
windowrulev2 = ignorealpha 0.05,class:^(ElysiumLauncher)$
```

`ignorealpha` keeps Hyprland from skipping the blur on pixels that are almost
transparent; without it the corners and the gaps between cards can come out
sharp.

Menus, tooltips and combo popups belong to the same application class, so the
`blur on` rule covers them too. They are separate override-redirect windows and
only get their alpha when the launcher is in translucent mode - if they show as
a hard dark rectangle, the launcher is opaque (`Settings -> Appearance`, or
`ELYSIUM_OPAQUE` in the environment) or the desktop is not compositing.

`layerrule` is not needed: the launcher creates no layer-shell surfaces. Only add
one if you run it behind a wrapper that does.

## Other compositors

- KDE Plasma: `System Settings -> Desktop Effects -> Blur`, and the window rule
  to force blur on the launcher's window class.
- Sway: `for_window [class="ElysiumLauncher"] floating enable`, plus `blur on`
  in the `swayfx` build (plain sway has no blur).

## When there is no blur

Without a compositor that blurs, a translucent window just shows a flat tint.
Two ways out:

- Turn translucency off in `Settings -> Appearance` and use a higher panel
  opacity, which gives the solid frosted-card look without needing the desktop.
- Or set `ELYSIUM_OPAQUE=1` in the environment, which forces the opaque window
  regardless of the setting.

The reverse switch exists too: `ELYSIUM_BLUR=1` asks for the translucent window
even when the setting is off, and `ELYSIUM_BLUR=0` forces it off. These are for
scripts, screenshots and bug reports, not for everyday use.

## What has been verified

- With `ELYSIUM_BLUR=1` the launcher's X11 window is created with a 32-bit ARGB
  visual (`xwininfo` reports `Depth: 32`); with `ELYSIUM_OPAQUE=1` it is a plain
  24-bit window. So the translucent path really does hand the compositor an
  alpha channel.
- The window class is `ElysiumLauncher` / instance `elysiumlauncher`.
- The rules above follow Hyprland's documented `windowrule` and `windowrulev2`
  syntax, but they have not been run on a live Hyprland session here. If a rule
  is rejected, check `hyprctl configerrors` after a reload.
