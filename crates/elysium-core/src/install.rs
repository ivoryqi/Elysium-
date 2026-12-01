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
    let mut jobs = Vec::new();
    let mut natives = Vec::new();
    for l in v.libraries.iter().filter(|l| l.applies(env)) {
        for f in l.files(env)? {
            let dest = dirs.libraries.join(&f.rel_path);
            if f.is_native {
                natives.push(dest.clone());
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
            .map(|(_, o)| (o.url(), o.dest(&dirs.assets), Some(o.hash.clone())))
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

