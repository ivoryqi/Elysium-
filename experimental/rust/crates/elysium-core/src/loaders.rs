//! Mod loader metadata endpoints. Fabric and Quilt serve a ready-made version profile.
//! Forge/NeoForge need installer processing and are not implemented.
use crate::version::VersionFile;
use crate::Result;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Loader {
    Fabric,
    Quilt,
}

impl Loader {
    pub fn meta_base(self) -> &'static str {
        match self {
            Loader::Fabric => "https://meta.fabricmc.net/v2",
            Loader::Quilt => "https://meta.quiltmc.org/v3",
        }
    }
    pub fn profile_url(self, base: &str, mc: &str, loader_version: &str) -> String {
        format!("{base}/versions/loader/{mc}/{loader_version}/profile/json")
    }
    pub fn versions_url(self, base: &str, mc: &str) -> String {
        format!("{base}/versions/loader/{mc}")
    }
}

/// Fetch and parse a loader's profile JSON from `base` (use `Loader::meta_base()` for live).
pub fn fetch_profile(l: Loader, base: &str, mc: &str, loader_version: &str) -> Result<VersionFile> {
    let url = l.profile_url(base, mc, loader_version);
    let body = ureq::get(&url).call().map_err(|e| crate::Error::Http(format!("{url}: {e}")))?.into_string()?;
    VersionFile::parse(&body)
}

/// Pick the first stable loader version from the `versions_url` response.
pub fn first_stable_loader(json: &str) -> Option<String> {
    let v: serde_json::Value = serde_json::from_str(json).ok()?;
    v.as_array()?.iter().find_map(|e| {
        let l = &e["loader"];
        (l["stable"].as_bool().unwrap_or(false)).then(|| l["version"].as_str().map(String::from))?
    })
}


#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn urls() {
        assert_eq!(
            Loader::Fabric.profile_url(Loader::Fabric.meta_base(), "1.20.1", "0.15.0"),
            "https://meta.fabricmc.net/v2/versions/loader/1.20.1/0.15.0/profile/json"
        );
        assert!(Loader::Quilt.versions_url(Loader::Quilt.meta_base(), "1.20.1").starts_with("https://meta.quiltmc.org/v3/"));
    }
    #[test]
    fn stable_pick() {
        let j = r#"[{"loader":{"version":"0.16.0-beta","stable":false}},{"loader":{"version":"0.15.11","stable":true}}]"#;
        assert_eq!(first_stable_loader(j).as_deref(), Some("0.15.11"));
        assert_eq!(first_stable_loader("[]"), None);
    }
}
