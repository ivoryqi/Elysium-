# Elysium Launcher

A Minecraft launcher written in Rust, with a Qt/QML front end planned.
Elysium is derived from [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher)
(Copyright (C) 2022-2026 Prism Launcher Contributors) and is licensed GPL-3.0-only, like upstream.
Elysium is an independent project. It is not affiliated with or endorsed by Prism Launcher
or Mojang/Microsoft, and it does not use Prism's name or logos for its own branding.

Status: PARKED (the Rust rewrite was stopped by the owner; see the C++ base direction). Early. Only what is listed here exists. It is NOT at parity with upstream.

## elysium-core (toolkit-independent library)
Implemented (unit tested):
- `maven`: Gradle/Maven coordinate parsing and library paths
- `rules`: Mojang rule evaluation (os, arch, features)
- `version`: Mojang version JSON (modern `arguments` and legacy `minecraftArguments`), libraries, natives, classpath
- `manifest`: `version_manifest_v2.json` parsing and lookup
- `instance`: `instance.cfg` read/write
- `accounts`: JSON account store (PLAINTEXT tokens, 0600 on Unix)
- `modrinth`: search, version lookup, best-version pick, required deps
- `mrpack`: .mrpack import (files, overrides, traversal-safe)
- `runner`: manifest -> version JSON -> loader merge -> prepare -> java pick -> launch command
- `mods`: install a Modrinth mod plus required dependencies into an instance
- `forge`: Forge/NeoForge modern installer (install_profile, processors, data placeholders); legacy (pre-1.13) rejected
- `auth::ensure_fresh`: refresh expired Minecraft token via MSA refresh token

## elysium-cli
`elysium` binary: versions, create, list, login, accounts, launch, import-mrpack, modrinth-search, add-mod.
- `java`: `java -version` parsing and installation discovery
- `launch`: builds the Java command line for an instance
- `download`: blocking HTTP fetch with SHA1 verify, .part + rename, skip if valid
- `assets`: asset index parse, object paths/URLs, missing-object scan
- `natives`: extract native jars (skips META-INF, rejects path traversal)
- `auth`: Microsoft device-code login, refresh, Xbox Live, XSTS, Minecraft profile (tested against a mock server only; live endpoints unverified)
- `loaders`: Fabric/Quilt meta URLs, profile fetch, stable loader pick; `VersionFile::merged_onto` for inheritsFrom
- `install`: parallel SHA1-verified download of client jar, libraries, assets, plus native extraction, tested end to end against a local server
- `instance`: also create/load/list instance directories
- `accounts`: JSON account store (PLAINTEXT tokens, 0600 on Unix)
- `modrinth`: search, version lookup, best-version pick, required deps
- `mrpack`: .mrpack import (files, overrides, traversal-safe)
- `runner`: manifest -> version JSON -> loader merge -> prepare -> java pick -> launch command
- `mods`: install a Modrinth mod plus required dependencies into an instance
- `forge`: Forge/NeoForge modern installer (install_profile, processors, data placeholders); legacy (pre-1.13) rejected
- `auth::ensure_fresh`: refresh expired Minecraft token via MSA refresh token

## elysium-cli
`elysium` binary: versions, create, list, login, accounts, launch, import-mrpack, modrinth-search, add-mod.

Not implemented yet: legacy Forge (pre-1.13), CurseForge,
Modrinth/CurseForge, modpack import, GUI.

Run tests: `cargo test`
