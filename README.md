# Elysium Launcher

A Minecraft launcher with a redesigned interface, built on top of
[Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) (C++ / Qt 6, GPL-3.0).
See [UPSTREAM.md](UPSTREAM.md) for exact upstream commits and credits.

**Status: early.** Elysium is a derivative of Prism Launcher. Everything Prism does,
Elysium inherits. This project does not claim to be better or more complete than upstream;
what is new is listed below and nothing else is claimed.

## What is different from upstream

- **New look.** Qt Widgets stay (no QML rewrite): a left icon rail, rounded instance cards,
  a detail panel on the right, roomier settings pages, custom style sheet.
- **Themes.** 14 built-in themes, switchable live in Settings > Appearance:
  Ember, Sea, Blossom, Forest, Dusk, Mono and Sunrise, each in a dark and a light variant.
  The old Prism themes were removed. A "System" theme remains as a fallback.
- **Sync Modpack (demo).** Copies mods, resource packs, shader packs, texture packs,
  `options.txt` and mod configs between two instances, or to and from a profile snapshot.
  Preview first, backups on every replace/remove. Limits: local folders only, whole-file copies,
  no dependency or loader checks.
- **Rename and branding.** App id `io.github.ivoryqi.ElysiumLauncher`, binary `elysiumlauncher`,
  new logo. Prism names and logos are not used as branding.

Upstream's metadata server (`meta.prismlauncher.org`) is still used for game and loader version
data because Elysium has no metadata service of its own.

## Building

Needs Qt 6.8+, CMake 3.25+, a C++23 compiler (GCC 13+ or Clang 17+), and the libraries from
`vcpkg.json` (cmark, libarchive, libqrencode, tomlplusplus, zlib) plus ECM.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/elysiumlauncher
```

Translucent window and Hyprland blur notes: `docs/HYPRLAND.md`. Clone with `--recursive` (libnbtplusplus is a submodule).

## Layout

- `launcher/`, `libraries/`, `program_info/`: the application (Prism-based)
- `launcher/sync/`: Sync Modpack engine; `launcher/ui/themes/ElysiumTheme.*`: themes
- `experimental/rust/`: an earlier, parked Rust rewrite (branch `rust-core` has its history)

## License

GPL-3.0, same as upstream. See `LICENSE` and `COPYING.md`.
