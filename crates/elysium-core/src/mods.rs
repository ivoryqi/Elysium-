//! Install mods from Modrinth into an instance, with required dependencies.
use crate::download;
use crate::instance::Instance;
use crate::modrinth;
use crate::{Error, Result};
use std::collections::HashSet;

/// Install `project` (slug or id) for the instance's Minecraft version and loader, plus required
/// dependencies. Returns installed file names. `base` is the Modrinth API base.
pub fn install(base: &str, inst: &Instance, project: &str) -> Result<Vec<String>> {
    let mc = inst.mc_version().ok_or_else(|| Error::NotFound("McVersion".into()))?;
    let (loader, _) = inst.loader().ok_or_else(|| Error::NotFound("instance has no mod loader".into()))?;
    let mods_dir = inst.game_dir().join("mods");
    let mut seen = HashSet::new();
    let mut out = Vec::new();
    let mut queue = vec![project.to_string()];
    while let Some(p) = queue.pop() {
        if !seen.insert(p.clone()) {
            continue;
        }
        let vs = modrinth::versions(base, &p, mc, loader)?;
        let v = modrinth::best_version(&vs).ok_or_else(|| Error::NotFound(format!("no {loader} {mc} version of {p}")))?;
        let f = v.primary_file().ok_or_else(|| Error::NotFound(format!("file for {p}")))?;
        let name = std::path::Path::new(&f.filename).file_name().ok_or_else(|| Error::Zip(format!("bad filename {}", f.filename)))?;
        download::fetch(&f.url, &mods_dir.join(name), f.hashes.sha1.as_deref())?;
        out.push(f.filename.clone());
        for d in v.required_deps() {
            if let Some(id) = &d.project_id {
                queue.push(id.clone());
            }
        }
    }
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::download::sha1_hex;
    use std::collections::HashMap;
    use std::io::{Read, Write};

    #[test]
    fn installs_with_required_dependency() {
        let a = b"mod-a".to_vec();
        let d = b"dep-b".to_vec();
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let b = format!("http://{addr}");
        let ver = |id: &str, file: &str, body: &[u8], deps: &str| {
            format!(r#"[{{"id":"v","project_id":"{id}","name":"n","version_number":"1","version_type":"release","game_versions":["1.20.1"],"loaders":["fabric"],
              "files":[{{"url":"{b}/f/{file}","filename":"{file}","primary":true,"hashes":{{"sha1":"{}"}}}}],"dependencies":[{deps}]}}]"#, sha1_hex(body))
        };
        let mut files: HashMap<String, Vec<u8>> = HashMap::new();
        files.insert(modrinth::versions_url("", "moda", "1.20.1", "fabric"), ver("moda", "a.jar", &a, r#"{"project_id":"depb","dependency_type":"required"}"#).into_bytes());
        files.insert(modrinth::versions_url("", "depb", "1.20.1", "fabric"), ver("depb", "b.jar", &d, "").into_bytes());
        files.insert("/f/a.jar".into(), a.clone());
        files.insert("/f/b.jar".into(), d.clone());
        std::thread::spawn(move || {
            while let Ok((mut s, _)) = l.accept() {
                let files = files.clone();
                std::thread::spawn(move || {
                    let mut buf = [0u8; 4096];
                    let n = s.read(&mut buf).unwrap_or(0);
                    let req = String::from_utf8_lossy(&buf[..n]).to_string();
                    let path = req.split_whitespace().nth(1).unwrap_or("").to_string();
                    match files.get(&path) {
                        Some(body) => {
                            let _ = write!(s, "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n", body.len());
                            let _ = s.write_all(body);
                        }
                        None => {
                            let _ = write!(s, "HTTP/1.1 404 NF\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                        }
                    }
                });
            }
        });
        let root = std::env::temp_dir().join(format!("elysium-mods-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let inst = Instance::create(&root, "p", "1.20.1", Some(("fabric", "0.15.0"))).unwrap();
        let mut got = install(&b, &inst, "moda").unwrap();
        got.sort();
        assert_eq!(got, vec!["a.jar", "b.jar"]);
        assert_eq!(std::fs::read(inst.game_dir().join("mods/b.jar")).unwrap(), d);
        let vanilla = Instance::create(&root, "v", "1.20.1", None).unwrap();
        assert!(install(&b, &vanilla, "moda").is_err());
    }
}
