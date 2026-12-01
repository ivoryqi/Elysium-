//! Asset index parsing and object layout.
use crate::Result;
use serde::Deserialize;
use std::collections::BTreeMap;
use std::path::{Path, PathBuf};

pub const RESOURCES_URL: &str = "https://resources.download.minecraft.net";

#[derive(Debug, Clone, Deserialize)]
pub struct AssetObject {
    pub hash: String,
    pub size: u64,
}

#[derive(Debug, Clone, Deserialize)]
pub struct AssetIndex {
    pub objects: BTreeMap<String, AssetObject>,
    #[serde(default)]
    pub map_to_resources: bool,
    #[serde(default, rename = "virtual")]
    pub is_virtual: bool,
}

impl AssetIndex {
    pub fn parse(json: &str) -> Result<Self> {
        Ok(serde_json::from_str(json)?)
    }
}

impl AssetObject {
    pub fn rel_path(&self) -> String {
        format!("{}/{}", &self.hash[..2], self.hash)
    }
    pub fn url(&self) -> String {
        self.url_with(RESOURCES_URL)
    }
    pub fn url_with(&self, base: &str) -> String {
        format!("{base}/{}", self.rel_path())
    }
    pub fn dest(&self, assets_dir: &Path) -> PathBuf {
        assets_dir.join("objects").join(self.rel_path())
    }
}

/// Objects missing or corrupt on disk.
pub fn missing<'a>(idx: &'a AssetIndex, assets_dir: &Path) -> Vec<(&'a str, &'a AssetObject)> {
    idx.objects
        .iter()
        .filter(|(_, o)| !crate::download::is_valid(&o.dest(assets_dir), Some(&o.hash)))
        .map(|(k, o)| (k.as_str(), o))
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    const J: &str = r#"{"objects":{"icons/icon_16x16.png":{"hash":"bdf48ef6b5d0d23bbb02e17d04865216179f510a","size":3665},
        "minecraft/lang/en_us.json":{"hash":"aa11bb22cc33dd44ee55ff66aa11bb22cc33dd44","size":10}}}"#;
    #[test]
    fn layout() {
        let i = AssetIndex::parse(J).unwrap();
        let o = &i.objects["icons/icon_16x16.png"];
        assert_eq!(o.rel_path(), "bd/bdf48ef6b5d0d23bbb02e17d04865216179f510a");
        assert_eq!(o.url(), "https://resources.download.minecraft.net/bd/bdf48ef6b5d0d23bbb02e17d04865216179f510a");
        assert_eq!(o.dest(Path::new("/a")), PathBuf::from("/a/objects/bd/bdf48ef6b5d0d23bbb02e17d04865216179f510a"));
        assert!(!i.is_virtual);
    }
    #[test]
    fn missing_detects_valid_and_absent() {
        let i = AssetIndex::parse(J).unwrap();
        let dir = std::env::temp_dir().join(format!("elysium-assets-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&dir);
        // put a correct object for "abc" under its real hash, index references a different one
        let idx = AssetIndex::parse(r#"{"objects":{"a":{"hash":"a9993e364706816aba3e25717850c26c9cd0d89d","size":3},"b":{"hash":"0000000000000000000000000000000000000000","size":1}}}"#).unwrap();
        let o = &idx.objects["a"];
        std::fs::create_dir_all(o.dest(&dir).parent().unwrap()).unwrap();
        std::fs::write(o.dest(&dir), b"abc").unwrap();
        let m = missing(&idx, &dir);
        assert_eq!(m.len(), 1);
        assert_eq!(m[0].0, "b");
        assert_eq!(missing(&i, &dir).len(), 2);
    }
}
