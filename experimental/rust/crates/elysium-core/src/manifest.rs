//! `version_manifest_v2.json` from piston-meta.mojang.com.
use crate::{Error, Result};
use serde::Deserialize;

pub const MANIFEST_URL: &str = "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";

#[derive(Debug, Clone, Deserialize)]
pub struct Latest {
    pub release: String,
    pub snapshot: String,
}

#[derive(Debug, Clone, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct Entry {
    pub id: String,
    #[serde(rename = "type")]
    pub kind: String,
    pub url: String,
    pub sha1: String,
    pub release_time: String,
}

#[derive(Debug, Clone, Deserialize)]
pub struct VersionManifest {
    pub latest: Latest,
    pub versions: Vec<Entry>,
}

impl VersionManifest {
    pub fn parse(json: &str) -> Result<Self> {
        Ok(serde_json::from_str(json)?)
    }
    pub fn find(&self, id: &str) -> Result<&Entry> {
        self.versions.iter().find(|v| v.id == id).ok_or_else(|| Error::NotFound(id.into()))
    }
    pub fn releases(&self) -> impl Iterator<Item = &Entry> {
        self.versions.iter().filter(|v| v.kind == "release")
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    const J: &str = r#"{"latest":{"release":"1.21","snapshot":"24w21a"},"versions":[
     {"id":"24w21a","type":"snapshot","url":"https://x/a.json","time":"t","releaseTime":"2024-05-22T00:00:00+00:00","sha1":"aa","complianceLevel":1},
     {"id":"1.21","type":"release","url":"https://x/b.json","time":"t","releaseTime":"2024-06-13T00:00:00+00:00","sha1":"bb","complianceLevel":1}]}"#;
    #[test]
    fn parse_find() {
        let m = VersionManifest::parse(J).unwrap();
        assert_eq!(m.latest.release, "1.21");
        assert_eq!(m.find("1.21").unwrap().sha1, "bb");
        assert!(m.find("nope").is_err());
        assert_eq!(m.releases().count(), 1);
    }

    #[test]
    fn year_based_ids_and_snapshot_naming() {
        let j = r#"{"latest":{"release":"26.3","snapshot":"26.4-pre-2"},"versions":[
         {"id":"26.4-pre-2","type":"snapshot","url":"u1","sha1":"a","releaseTime":"2026-11-27T10:00:38+00:00"},
         {"id":"26.3","type":"release","url":"u2","sha1":"b","releaseTime":"2026-09-15T11:23:02+00:00"},
         {"id":"26.2","type":"release","url":"u3","sha1":"c","releaseTime":"2026-06-16T12:03:33+00:00"},
         {"id":"1.21.11","type":"release","url":"u4","sha1":"d","releaseTime":"2025-12-09T00:00:00+00:00"}]}"#;
        let m = VersionManifest::parse(j).unwrap();
        assert_eq!(m.latest.release, "26.3");
        assert_eq!(m.latest.snapshot, "26.4-pre-2");
        assert_eq!(m.find("26.2").unwrap().kind, "release");
        assert_eq!(m.releases().map(|v| v.id.as_str()).collect::<Vec<_>>(), vec!["26.3", "26.2", "1.21.11"]);
        // the latest release id must be resolvable, never hardcoded
        assert!(m.find(&m.latest.release).is_ok());
    }
}
