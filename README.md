# Elysium Launcher

A Minecraft launcher written in Rust, with a Qt/QML front end planned.
Elysium is derived from [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher)
(Copyright (C) 2022-2026 Prism Launcher Contributors) and is licensed GPL-3.0-only, like upstream.
Elysium is an independent project. It is not affiliated with or endorsed by Prism Launcher
or Mojang/Microsoft, and it does not use Prism's name or logos for its own branding.

Status: early. Only what is listed here exists. It is NOT at parity with upstream.

## elysium-core (toolkit-independent library)
Implemented (unit tested):
- `maven`: Gradle/Maven coordinate parsing and library paths
- `rules`: Mojang rule evaluation (os, arch, features)
- `version`: Mojang version JSON (modern `arguments` and legacy `minecraftArguments`), libraries, natives, classpath
- `manifest`: `version_manifest_v2.json` parsing and lookup
- `instance`: `instance.cfg` read/write
- `java`: `java -version` parsing and installation discovery
- `launch`: builds the Java command line for an instance
- `download`: blocking HTTP fetch with SHA1 verify, .part + rename, skip if valid
- `assets`: asset index parse, object paths/URLs, missing-object scan
- `natives`: extract native jars (skips META-INF, rejects path traversal)
- `auth`: Microsoft device-code login, refresh, Xbox Live, XSTS, Minecraft profile (tested against a mock server only; live endpoints unverified)

Not implemented yet: parallel downloads, mod loaders (Fabric/Quilt/Forge/NeoForge),
Modrinth/CurseForge, modpack import, GUI.

Run tests: `cargo test`
