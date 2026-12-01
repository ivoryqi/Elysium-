//! Prepare a version for launch: client jar, libraries, asset index, assets, natives.
use crate::assets::{self, AssetIndex};
use crate::download;
use crate::rules::Environment;
use crate::version::VersionFile;
use crate::{Error, Result};
use std::path::PathBuf;

#[derive(Debug, Clone)]
pub struct Dirs {
    pub libraries: PathBuf,
    pub assets: PathBuf,
    pub versions: PathBuf,
    pub natives: PathBuf,
}

#[derive(Debug, Default, PartialEq, Eq)]
pub struct Report {
    pub downloaded: usize,
    pub skipped: usize,
}

fn run_parallel(jobs: Vec<(String, PathBuf, Option<String>)>, threads: usize) -> Result<Report> {
    let queue = std::sync::Mutex::new(jobs);
    let report = std::sync::Mutex::new(Report::default());
    let err: std::sync::Mutex<Option<Error>> = std::sync::Mutex::new(None);
    std::thread::scope(|s| {
        for _ in 0..threads.max(1) {
            s.spawn(|| loop {
                if err.lock().unwrap().is_some() {
                    return;
                }
                let Some((url, dest, sha1)) = queue.lock().unwrap().pop() else { return };
                match download::fetch(&url, &dest, sha1.as_deref()) {
                    Ok(true) => report.lock().unwrap().downloaded += 1,
                    Ok(false) => report.lock().unwrap().skipped += 1,
                    Err(e) => {
                        *err.lock().unwrap() = Some(e);
                        return;
                    }
                }
            });
        }
    });
    if let Some(e) = err.into_inner().unwrap() {
        return Err(e);
    }
    Ok(report.into_inner().unwrap())
}

/// Download everything the version needs and extract natives. `asset_index_json` is fetched from the
/// version's assetIndex url into `assets/indexes/<id>.json` first.
pub fn prepare(v: &VersionFile, env: &Environment, dirs: &Dirs, threads: usize) -> Result<Report> {
    prepare_with(v, env, dirs, threads, assets::RESOURCES_URL)
}

pub fn prepare_with(v: &VersionFile, env: &Environment, dirs: &Dirs, threads: usize, resources_base: &str) -> Result<Report> {
    let mut jobs = Vec::new();
    let mut natives = Vec::new();
    for l in v.libraries.iter().filter(|l| l.applies(env)) {
        for f in l.files(env)? {
            let dest = dirs.libraries.join(&f.rel_path);
            if f.is_native {
                natives.push(dest.clone());
            }
            if f.url.is_empty() {
                // Shipped inside a loader installer; must already be on disk.
                if !dest.is_file() {
                    return Err(Error::NotFound(format!("library file {} has no download url and is not on disk", f.rel_path)));
                }
                continue;
            }
            jobs.push((f.url, dest, f.sha1));
        }
    }
    if let Some(c) = v.downloads.as_ref().and_then(|d| d.client.as_ref()) {
        let url = c.url.clone().ok_or_else(|| Error::NotFound("client jar url".into()))?;
        jobs.push((url, client_jar(dirs, v), c.sha1.clone()));
    }
    let mut total = run_parallel(jobs, threads)?;

    if let Some(ai) = &v.asset_index {
        let url = ai.url.clone().ok_or_else(|| Error::NotFound("asset index url".into()))?;
        let idx_path = dirs.assets.join("indexes").join(format!("{}.json", ai.id));
        download::fetch(&url, &idx_path, ai.sha1.as_deref())?;
        let idx = AssetIndex::parse(&std::fs::read_to_string(&idx_path)?)?;
        let jobs = assets::missing(&idx, &dirs.assets)
            .into_iter()
            .map(|(_, o)| (o.url_with(resources_base), o.dest(&dirs.assets), Some(o.hash.clone())))
            .collect();
        let r = run_parallel(jobs, threads)?;
        total.downloaded += r.downloaded;
        total.skipped += r.skipped;
    }
    let _ = std::fs::remove_dir_all(&dirs.natives);
    for n in natives {
        crate::natives::extract(&n, &dirs.natives)?;
    }
    Ok(total)
}

pub fn client_jar(dirs: &Dirs, v: &VersionFile) -> PathBuf {
    let id = v.id.as_str();
    dirs.versions.join(id).join(format!("{id}.jar"))
}


#[cfg(test)]
mod tests {
    use super::*;
    use crate::download::sha1_hex;
    use std::collections::HashMap;
    use std::io::{Read, Write};

    fn serve(files: HashMap<String, Vec<u8>>) -> String {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let base = format!("http://{}", l.local_addr().unwrap());
        std::thread::spawn(move || {
            while let Ok((mut s, _)) = l.accept() {
                let files = files.clone();
                std::thread::spawn(move || {
                    let mut buf = [0u8; 4096];
                    let n = s.read(&mut buf).unwrap_or(0);
                    let req = String::from_utf8_lossy(&buf[..n]).to_string();
                    let path = req.split_whitespace().nth(1).unwrap_or("").to_string();
                    match files.get(&path) {
                        Some(b) => {
                            let _ = write!(s, "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n", b.len());
                            let _ = s.write_all(b);
                        }
                        None => {
                            let _ = write!(s, "HTTP/1.1 404 NF\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                        }
                    }
                });
            }
        });
        base
    }

    fn native_zip() -> Vec<u8> {
        let mut c = std::io::Cursor::new(Vec::new());
        {
            let mut w = zip::ZipWriter::new(&mut c);
            w.start_file("libx.so", zip::write::SimpleFileOptions::default()).unwrap();
            w.write_all(b"ELF").unwrap();
            w.finish().unwrap();
        }
        c.into_inner()
    }

    #[test]
    fn prepare_end_to_end_against_local_server() {
        let lib = b"libjar".to_vec();
        let nat = native_zip();
        let client = b"clientjar".to_vec();
        let asset = b"hello-asset".to_vec();
        let ah = sha1_hex(&asset);
        let idx = format!(r#"{{"objects":{{"sounds/a.ogg":{{"hash":"{ah}","size":{}}}}}}}"#, asset.len());
        let mut files = HashMap::new();
        files.insert("/libs/a/b/1/b-1.jar".to_string(), lib.clone());
        files.insert("/libs/n/n/1/n-1-natives-linux.jar".to_string(), nat.clone());
        files.insert("/client.jar".to_string(), client.clone());
        files.insert("/idx/5.json".to_string(), idx.clone().into_bytes());
        files.insert(format!("/res/{}/{}", &ah[..2], ah), asset.clone());
        let base = serve(files);
        let vjson = format!(r#"{{"id":"t1","mainClass":"M","assetIndex":{{"id":"5","sha1":"{}","url":"{base}/idx/5.json"}},
          "downloads":{{"client":{{"sha1":"{}","url":"{base}/client.jar"}}}},
          "libraries":[
           {{"name":"a:b:1","downloads":{{"artifact":{{"path":"a/b/1/b-1.jar","sha1":"{}","url":"{base}/libs/a/b/1/b-1.jar"}}}}}},
           {{"name":"n:n:1","natives":{{"linux":"natives-linux"}},"downloads":{{"classifiers":{{"natives-linux":{{"path":"n/n/1/n-1-natives-linux.jar","sha1":"{}","url":"{base}/libs/n/n/1/n-1-natives-linux.jar"}}}}}}}}]}}"#,
            sha1_hex(idx.as_bytes()), sha1_hex(&client), sha1_hex(&lib), sha1_hex(&nat));
        let v = VersionFile::parse(&vjson).unwrap();
        let root = std::env::temp_dir().join(format!("elysium-inst-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let dirs = Dirs { libraries: root.join("libs"), assets: root.join("assets"), versions: root.join("versions"), natives: root.join("natives") };
        let env = Environment { os_name: "linux".into(), os_arch: "x86_64".into(), features: HashMap::new() };
        let r = prepare_with(&v, &env, &dirs, 4, &format!("{base}/res")).unwrap();
        assert_eq!(r, Report { downloaded: 4, skipped: 0 }); // lib, native jar, client, 1 asset
        assert_eq!(std::fs::read(client_jar(&dirs, &v)).unwrap(), client);
        assert_eq!(std::fs::read(dirs.natives.join("libx.so")).unwrap(), b"ELF");
        // second run downloads nothing
        let r2 = prepare_with(&v, &env, &dirs, 4, &format!("{base}/res")).unwrap();
        assert_eq!(r2.downloaded, 0);
    }
}
