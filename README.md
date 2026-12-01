# prism-rs

A Rust rewrite of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher),
forked from it. Licensed GPL-3.0, like upstream. Original work
Copyright (C) 2022-2026 Prism Launcher Contributors; this project is derived from it.

Status: early. Only what is listed here exists. It is NOT at parity with upstream.

## prism-core (toolkit-independent library)
Implemented (unit tested):
- `download`: blocking HTTP fetch with SHA1 verify, .part + rename, skip if valid
- `assets`: asset index parse, object paths/URLs, missing-object scan
- `natives`: extract native jars (skips META-INF, rejects path traversal)
- `maven`: Gradle/Maven coordinate parsing and library paths
- `rules`: Mojang rule evaluation (os, arch, features)
- `version`: Mojang version JSON (modern `arguments` and legacy `minecraftArguments`), libraries, natives, classpath
- `manifest`: `version_manifest_v2.json` parsing and lookup
- `instance`: `instance.cfg` read/write
- `java`: `java -version` parsing and installation discovery
- `launch`: builds the Java command line for an instance

Not implemented yet: Microsoft/Mojang auth, asset index handling,
mod loaders (Fabric/Quilt/Forge/NeoForge), Modrinth/CurseForge, modpack import, GUI.

Run tests: `cargo test`
