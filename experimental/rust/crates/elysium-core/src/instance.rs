//! `instance.cfg`: flat `key=value` file, same shape as Prism's.
use crate::Result;
use std::collections::BTreeMap;
use std::path::Path;

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct InstanceConfig(pub BTreeMap<String, String>);

impl InstanceConfig {
    pub fn parse(text: &str) -> Self {
        let mut m = BTreeMap::new();
        for line in text.lines() {
            let line = line.trim();
            if line.is_empty() || line.starts_with('#') || line.starts_with('[') || line.starts_with(';') {
                continue;
            }
            if let Some((k, v)) = line.split_once('=') {
                m.insert(k.trim().to_string(), v.trim().to_string());
            }
        }
        InstanceConfig(m)
    }
    pub fn serialize(&self) -> String {
        let mut s = String::from("[General]\n");
        for (k, v) in &self.0 {
            s.push_str(&format!("{k}={v}\n"));
        }
        s
    }
    pub fn load(path: &Path) -> Result<Self> {
        Ok(Self::parse(&std::fs::read_to_string(path)?))
    }
    pub fn save(&self, path: &Path) -> Result<()> {
        Ok(std::fs::write(path, self.serialize())?)
    }
    pub fn get(&self, k: &str) -> Option<&str> {
        self.0.get(k).map(|s| s.as_str())
    }
    pub fn set(&mut self, k: &str, v: impl Into<String>) {
        self.0.insert(k.into(), v.into());
    }
    pub fn get_u32(&self, k: &str) -> Option<u32> {
        self.get(k)?.parse().ok()
    }
    pub fn get_bool(&self, k: &str) -> bool {
        self.get(k) == Some("true")
    }
    pub fn name(&self) -> &str {
        self.get("name").unwrap_or("Unnamed instance")
    }
    pub fn min_mem_mb(&self) -> u32 {
        self.get_u32("MinMemAlloc").unwrap_or(512)
    }
    pub fn max_mem_mb(&self) -> u32 {
        self.get_u32("MaxMemAlloc").unwrap_or(2048)
    }
    pub fn java_args(&self) -> Vec<String> {
        self.get("JvmArgs").map(|s| s.split_whitespace().map(String::from).collect()).unwrap_or_default()
    }
}

/// An instance directory: `<dir>/instance.cfg` plus `<dir>/minecraft/` as the game dir.
#[derive(Debug, Clone)]
pub struct Instance {
    pub dir: std::path::PathBuf,
    pub cfg: InstanceConfig,
}

fn slug(name: &str) -> String {
    let s: String = name
        .chars()
        .map(|c| if c.is_alphanumeric() || c == '-' || c == '_' { c } else { '-' })
        .collect();
    let s = s.trim_matches('-').to_string();
    if s.is_empty() { "instance".into() } else { s }
}

impl Instance {
    pub fn game_dir(&self) -> std::path::PathBuf {
        self.dir.join("minecraft")
    }
    pub fn mc_version(&self) -> Option<&str> {
        self.cfg.get("McVersion")
    }
    pub fn loader(&self) -> Option<(&str, &str)> {
        Some((self.cfg.get("Loader")?, self.cfg.get("LoaderVersion")?))
    }

    /// Create a new instance under `root`. Picks a unique directory name from `name`.
    pub fn create(root: &Path, name: &str, mc_version: &str, loader: Option<(&str, &str)>) -> Result<Instance> {
        std::fs::create_dir_all(root)?;
        let base = slug(name);
        let mut dir = root.join(&base);
        let mut n = 2;
        while dir.exists() {
            dir = root.join(format!("{base}-{n}"));
            n += 1;
        }
        std::fs::create_dir_all(dir.join("minecraft"))?;
        let mut cfg = InstanceConfig::default();
        cfg.set("name", name);
        cfg.set("McVersion", mc_version);
        if let Some((l, v)) = loader {
            cfg.set("Loader", l);
            cfg.set("LoaderVersion", v);
        }
        cfg.save(&dir.join("instance.cfg"))?;
        Ok(Instance { dir, cfg })
    }

    pub fn load(dir: &Path) -> Result<Instance> {
        Ok(Instance { dir: dir.to_path_buf(), cfg: InstanceConfig::load(&dir.join("instance.cfg"))? })
    }

    pub fn save(&self) -> Result<()> {
        self.cfg.save(&self.dir.join("instance.cfg"))
    }

    /// All instances under `root`, sorted by name. Directories without instance.cfg are ignored.
    pub fn list(root: &Path) -> Result<Vec<Instance>> {
        let mut v = Vec::new();
        if let Ok(rd) = std::fs::read_dir(root) {
            for e in rd.flatten() {
                if e.path().join("instance.cfg").is_file() {
                    if let Ok(i) = Instance::load(&e.path()) {
                        v.push(i);
                    }
                }
            }
        }
        v.sort_by(|a, b| a.cfg.name().to_lowercase().cmp(&b.cfg.name().to_lowercase()));
        Ok(v)
    }
}

#[cfg(test)]
mod tests {
    #[test]
    fn create_with_year_based_version_and_loader() {
        let root = std::env::temp_dir().join(format!("elysium-insts26-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let i = Instance::create(&root, "New 26.3", "26.3", Some(("fabric", "0.18.0"))).unwrap();
        assert_eq!(Instance::load(&i.dir).unwrap().mc_version(), Some("26.3"));
        assert_eq!(i.loader(), Some(("fabric", "0.18.0")));
    }
    #[test]
    fn create_list_load() {
        let root = std::env::temp_dir().join(format!("elysium-insts-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        std::fs::create_dir_all(root.join("junk")).unwrap();
        let a = Instance::create(&root, "My Pack!", "1.20.1", Some(("fabric", "0.15.0"))).unwrap();
        let b = Instance::create(&root, "My Pack!", "1.21", None).unwrap();
        assert_ne!(a.dir, b.dir);
        assert!(a.game_dir().is_dir());
        assert_eq!(a.loader(), Some(("fabric", "0.15.0")));
        assert_eq!(b.loader(), None);
        let l = Instance::list(&root).unwrap();
        assert_eq!(l.len(), 2);
        assert_eq!(Instance::load(&a.dir).unwrap().mc_version(), Some("1.20.1"));
        let mut c = Instance::load(&b.dir).unwrap();
        c.cfg.set("name", "Zed");
        c.save().unwrap();
        assert_eq!(Instance::list(&root).unwrap().last().unwrap().cfg.name(), "Zed");
    }

    use super::*;
    #[test]
    fn roundtrip_and_defaults() {
        let c = InstanceConfig::parse("[General]\nname=My Pack\nMaxMemAlloc=4096\nJvmArgs=-Dfoo=bar -XX:+UseG1GC\n# c\n");
        assert_eq!(c.name(), "My Pack");
        assert_eq!(c.max_mem_mb(), 4096);
        assert_eq!(c.min_mem_mb(), 512);
        assert_eq!(c.java_args(), vec!["-Dfoo=bar", "-XX:+UseG1GC"]);
        assert_eq!(InstanceConfig::parse(&c.serialize()), c);
    }
    #[test]
    fn file_io() {
        let p = std::env::temp_dir().join(format!("elysium-core-test-{}.cfg", std::process::id()));
        let mut c = InstanceConfig::default();
        c.set("name", "X");
        c.save(&p).unwrap();
        assert_eq!(InstanceConfig::load(&p).unwrap().name(), "X");
        let _ = std::fs::remove_file(p);
    }
}
