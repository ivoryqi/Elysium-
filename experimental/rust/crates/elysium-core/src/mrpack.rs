//! Modrinth modpack (.mrpack) import.
use crate::download;
use crate::instance::Instance;
use crate::{Error, Result};
use serde::Deserialize;
use std::collections::HashMap;
use std::io::Read;
use std::path::{Component, Path, PathBuf};

#[derive(Debug, Clone, Deserialize)]
pub struct PackHashes {
    pub sha1: Option<String>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct PackEnv {
    pub client: Option<String>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct PackFile {
    pub path: String,
    pub hashes: PackHashes,
    pub downloads: Vec<String>,
    pub env: Option<PackEnv>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct PackIndex {
    pub name: String,
    #[serde(rename = "versionId")]
    pub version_id: Option<String>,
    pub files: Vec<PackFile>,
    pub dependencies: HashMap<String, String>,
}

impl PackIndex {
    pub fn mc_version(&self) -> Option<&str> {
        self.dependencies.get("minecraft").map(|s| s.as_str())
    }
    /// (loader name as used by elysium, version) for the supported loaders.
    pub fn loader(&self) -> Option<(&'static str, &str)> {
        for (k, name) in [("fabric-loader", "fabric"), ("quilt-loader", "quilt"), ("forge", "forge"), ("neoforge", "neoforge")] {
            if let Some(v) = self.dependencies.get(k) {
                return Some((name, v.as_str()));
            }
        }
        None
    }
}

/// Reject absolute paths and `..` so a pack can't write outside the game dir.
pub fn safe_rel(p: &str) -> Option<PathBuf> {
    let path = Path::new(p);
    if p.is_empty() || path.is_absolute() {
        return None;
    }
    let mut out = PathBuf::new();
    for c in path.components() {
        match c {
            Component::Normal(x) => out.push(x),
            Component::CurDir => {}
            _ => return None,
        }
    }
    (!out.as_os_str().is_empty()).then_some(out)
}

pub fn read_index(pack: &Path) -> Result<PackIndex> {
    let mut z = zip::ZipArchive::new(std::fs::File::open(pack)?).map_err(|e| Error::Zip(e.to_string()))?;
    let mut f = z.by_name("modrinth.index.json").map_err(|e| Error::Zip(e.to_string()))?;
    let mut s = String::new();
    f.read_to_string(&mut s)?;
    Ok(serde_json::from_str(&s)?)
}

/// Import a pack: create an instance, download the files, apply overrides.
/// Server-only files (`env.client == "unsupported"`) are skipped. Loader versions are recorded in the
/// instance config; Forge/NeoForge packs are created but cannot be launched yet.
pub fn import(pack: &Path, instances_root: &Path) -> Result<Instance> {
    let idx = read_index(pack)?;
    let mc = idx.mc_version().ok_or_else(|| Error::NotFound("minecraft dependency in pack".into()))?.to_string();
    let inst = Instance::create(instances_root, &idx.name, &mc, idx.loader())?;
    let game = inst.game_dir();
    for f in &idx.files {
        if f.env.as_ref().and_then(|e| e.client.as_deref()) == Some("unsupported") {
            continue;
        }
        let rel = safe_rel(&f.path).ok_or_else(|| Error::Zip(format!("unsafe pack path: {}", f.path)))?;
        let url = f.downloads.first().ok_or_else(|| Error::NotFound(format!("download url for {}", f.path)))?;
        download::fetch(url, &game.join(rel), f.hashes.sha1.as_deref())?;
    }
    let mut z = zip::ZipArchive::new(std::fs::File::open(pack)?).map_err(|e| Error::Zip(e.to_string()))?;
    for i in 0..z.len() {
        let mut e = z.by_index(i).map_err(|e| Error::Zip(e.to_string()))?;
        if e.is_dir() {
            continue;
        }
        let name = e.name().to_string();
        let rest = name.strip_prefix("client-overrides/").or_else(|| name.strip_prefix("overrides/"));
        let Some(rest) = rest else { continue };
        let rel = safe_rel(rest).ok_or_else(|| Error::Zip(format!("unsafe override path: {name}")))?;
        let dest = game.join(rel);
        if let Some(p) = dest.parent() {
            std::fs::create_dir_all(p)?;
        }
        let mut buf = Vec::new();
        e.read_to_end(&mut buf)?;
        std::fs::write(dest, buf)?;
    }
    Ok(inst)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::download::sha1_hex;
    use std::io::Write;

    fn tmp(n: &str) -> PathBuf {
        let d = std::env::temp_dir().join(format!("elysium-mrp-{}-{n}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        std::fs::create_dir_all(&d).unwrap();
        d
    }
    fn make_pack(path: &Path, index: &str, extra: &[(&str, &[u8])]) {
        let mut w = zip::ZipWriter::new(std::fs::File::create(path).unwrap());
        let o = zip::write::SimpleFileOptions::default();
        w.start_file("modrinth.index.json", o).unwrap();
        w.write_all(index.as_bytes()).unwrap();
        for (n, b) in extra {
            w.start_file(*n, o).unwrap();
            w.write_all(b).unwrap();
        }
        w.finish().unwrap();
    }

    #[test]
    fn safe_paths() {
        assert_eq!(safe_rel("mods/a.jar"), Some(PathBuf::from("mods/a.jar")));
        assert!(safe_rel("../x").is_none());
        assert!(safe_rel("/etc/passwd").is_none());
        assert!(safe_rel("mods/../../x").is_none());
        assert!(safe_rel("").is_none());
    }

    #[test]
    fn imports_files_and_overrides() {
        let d = tmp("ok");
        let body = b"modbytes".to_vec();
        let url = crate::download::testserver::serve(body.clone(), 1);
        let index = format!(r#"{{"formatVersion":1,"game":"minecraft","versionId":"1","name":"Cool Pack",
          "dependencies":{{"minecraft":"1.20.1","fabric-loader":"0.15.0"}},
          "files":[{{"path":"mods/a.jar","hashes":{{"sha1":"{}"}},"downloads":["{url}/a.jar"],"env":{{"client":"required","server":"required"}}}},
                   {{"path":"mods/serveronly.jar","hashes":{{"sha1":"00"}},"downloads":["http://127.0.0.1:1/x"],"env":{{"client":"unsupported"}}}}]}}"#, sha1_hex(&body));
        let pack = d.join("p.mrpack");
        make_pack(&pack, &index, &[("overrides/config/c.toml", b"x=1"), ("client-overrides/options.txt", b"o")]);
        let inst = import(&pack, &d.join("instances")).unwrap();
        assert_eq!(inst.mc_version(), Some("1.20.1"));
        assert_eq!(inst.loader(), Some(("fabric", "0.15.0")));
        assert_eq!(std::fs::read(inst.game_dir().join("mods/a.jar")).unwrap(), body);
        assert!(!inst.game_dir().join("mods/serveronly.jar").exists());
        assert_eq!(std::fs::read(inst.game_dir().join("config/c.toml")).unwrap(), b"x=1");
        assert!(inst.game_dir().join("options.txt").is_file());
    }

    #[test]
    fn rejects_traversal_in_index() {
        let d = tmp("evil");
        let index = r#"{"name":"E","dependencies":{"minecraft":"1.20.1"},
          "files":[{"path":"../../evil.jar","hashes":{},"downloads":["http://127.0.0.1:1/x"]}]}"#;
        let pack = d.join("e.mrpack");
        make_pack(&pack, index, &[]);
        assert!(import(&pack, &d.join("instances")).is_err());
        assert!(!d.join("evil.jar").exists());
    }
}
