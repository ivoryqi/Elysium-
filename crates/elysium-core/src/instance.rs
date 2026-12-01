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

#[cfg(test)]
mod tests {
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
