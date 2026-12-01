//! Modrinth API v2 client (public, no key). Modrinth requires a descriptive User-Agent.
use crate::{Error, Result};
use serde::Deserialize;

pub const API_BASE: &str = "https://api.modrinth.com/v2";
pub const USER_AGENT: &str = concat!("elysium-launcher/", env!("CARGO_PKG_VERSION"));

#[derive(Debug, Clone, Deserialize)]
pub struct Hashes {
    pub sha1: Option<String>,
    pub sha512: Option<String>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct VersionFileInfo {
    pub url: String,
    pub filename: String,
    #[serde(default)]
    pub primary: bool,
    pub hashes: Hashes,
    pub size: Option<u64>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct Dependency {
    pub project_id: Option<String>,
    pub version_id: Option<String>,
    pub dependency_type: String,
}

#[derive(Debug, Clone, Deserialize)]
pub struct ProjectVersion {
    pub id: String,
    pub project_id: String,
    pub name: String,
    pub version_number: String,
    pub version_type: String,
    pub game_versions: Vec<String>,
    pub loaders: Vec<String>,
    pub files: Vec<VersionFileInfo>,
    #[serde(default)]
    pub dependencies: Vec<Dependency>,
    pub date_published: Option<String>,
}

impl ProjectVersion {
    pub fn primary_file(&self) -> Option<&VersionFileInfo> {
        self.files.iter().find(|f| f.primary).or(self.files.first())
    }
    pub fn required_deps(&self) -> impl Iterator<Item = &Dependency> {
        self.dependencies.iter().filter(|d| d.dependency_type == "required")
    }
}

#[derive(Debug, Clone, Deserialize)]
pub struct SearchHit {
    pub project_id: String,
    pub slug: String,
    pub title: String,
    pub description: String,
    pub project_type: String,
    pub downloads: u64,
}

#[derive(Debug, Clone, Deserialize)]
struct SearchResp {
    hits: Vec<SearchHit>,
}

fn enc(s: &str) -> String {
    let mut o = String::new();
    for b in s.bytes() {
        match b {
            b'A'..=b'Z' | b'a'..=b'z' | b'0'..=b'9' | b'-' | b'_' | b'.' | b'~' => o.push(b as char),
            _ => o.push_str(&format!("%{b:02X}")),
        }
    }
    o
}

pub fn search_url(base: &str, query: &str, project_type: &str, mc: Option<&str>, loader: Option<&str>, limit: u32) -> String {
    let mut facets = vec![format!("[\"project_type:{project_type}\"]")];
    if let Some(v) = mc {
        facets.push(format!("[\"versions:{v}\"]"));
    }
    if let Some(l) = loader {
        facets.push(format!("[\"categories:{l}\"]"));
    }
    let facets = format!("[{}]", facets.join(","));
    format!("{base}/search?query={}&facets={}&limit={limit}", enc(query), enc(&facets))
}

pub fn versions_url(base: &str, project: &str, mc: &str, loader: &str) -> String {
    format!(
        "{base}/project/{}/version?game_versions={}&loaders={}",
        enc(project),
        enc(&format!("[\"{mc}\"]")),
        enc(&format!("[\"{loader}\"]"))
    )
}

fn get(url: &str) -> Result<String> {
    ureq::get(url)
        .set("User-Agent", USER_AGENT)
        .call()
        .map_err(|e| Error::Http(format!("{url}: {e}")))?
        .into_string()
        .map_err(Error::from)
}

pub fn search(base: &str, query: &str, project_type: &str, mc: Option<&str>, loader: Option<&str>) -> Result<Vec<SearchHit>> {
    let r: SearchResp = serde_json::from_str(&get(&search_url(base, query, project_type, mc, loader, 20))?)?;
    Ok(r.hits)
}

/// Versions compatible with `mc` + `loader`, newest first as returned by Modrinth.
pub fn versions(base: &str, project: &str, mc: &str, loader: &str) -> Result<Vec<ProjectVersion>> {
    Ok(serde_json::from_str(&get(&versions_url(base, project, mc, loader))?)?)
}

/// Newest release (falls back to any type) with a file.
pub fn best_version(vs: &[ProjectVersion]) -> Option<&ProjectVersion> {
    vs.iter().find(|v| v.version_type == "release" && v.primary_file().is_some()).or_else(|| vs.iter().find(|v| v.primary_file().is_some()))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{Read, Write};

    const VERSIONS: &str = r#"[
      {"id":"v2","project_id":"P","name":"2.0 beta","version_number":"2.0b","version_type":"beta","game_versions":["1.20.1"],"loaders":["fabric"],
       "files":[{"url":"https://cdn/x-2.0b.jar","filename":"x-2.0b.jar","primary":true,"hashes":{"sha1":"aa","sha512":"bb"},"size":5}],"dependencies":[]},
      {"id":"v1","project_id":"P","name":"1.0","version_number":"1.0","version_type":"release","game_versions":["1.20.1"],"loaders":["fabric"],
       "files":[{"url":"https://cdn/x-src.jar","filename":"x-src.jar","primary":false,"hashes":{"sha1":"c1"}},{"url":"https://cdn/x-1.0.jar","filename":"x-1.0.jar","primary":true,"hashes":{"sha1":"c2"}}],
       "dependencies":[{"project_id":"FAPI","version_id":null,"dependency_type":"required"},{"project_id":"OPT","dependency_type":"optional"}]}]"#;

    #[test]
    fn urls_are_encoded() {
        assert_eq!(
            versions_url("B", "sodium", "1.20.1", "fabric"),
            "B/project/sodium/version?game_versions=%5B%221.20.1%22%5D&loaders=%5B%22fabric%22%5D"
        );
        let u = search_url("B", "a b", "mod", Some("1.20.1"), Some("fabric"), 5);
        assert!(u.starts_with("B/search?query=a%20b&facets=%5B%5B%22project_type%3Amod%22%5D"));
        assert!(u.ends_with("&limit=5"));
    }
    #[test]
    fn picks_release_primary_and_required_deps() {
        let vs: Vec<ProjectVersion> = serde_json::from_str(VERSIONS).unwrap();
        let b = best_version(&vs).unwrap();
        assert_eq!(b.id, "v1");
        assert_eq!(b.primary_file().unwrap().filename, "x-1.0.jar");
        let d: Vec<_> = b.required_deps().collect();
        assert_eq!(d.len(), 1);
        assert_eq!(d[0].project_id.as_deref(), Some("FAPI"));
    }
    #[test]
    fn fetch_sends_user_agent_and_parses() {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let base = format!("http://{}", l.local_addr().unwrap());
        let h = std::thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            let mut buf = [0u8; 4096];
            let n = s.read(&mut buf).unwrap();
            let req = String::from_utf8_lossy(&buf[..n]).to_string();
            let _ = write!(s, "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}", VERSIONS.len(), VERSIONS);
            req
        });
        let vs = versions(&base, "sodium", "1.20.1", "fabric").unwrap();
        assert_eq!(vs.len(), 2);
        let req = h.join().unwrap().to_lowercase();
        assert!(req.contains("user-agent: elysium-launcher/"));
        assert!(req.starts_with("get /project/sodium/version?"));
    }
}
