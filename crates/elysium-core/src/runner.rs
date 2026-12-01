//! Glue: turn an instance + session into a ready-to-spawn launch command.
use crate::install::{self, Dirs};
use crate::instance::Instance;
use crate::launch::{self, Paths, Session};
use crate::forge::{self, Flavor};
use crate::loaders::{self, Loader};
use crate::manifest::VersionManifest;
use crate::rules::Environment;
use crate::version::VersionFile;
use crate::{download, java, Error, Result};
use std::path::{Path, PathBuf};

pub struct Options {
    pub manifest_url: String,
    /// Base URL for Fabric/Quilt meta, per loader. `None` uses the live endpoints.
    pub loader_meta_base: Option<String>,
    /// Explicit java executable; otherwise detect and pick by the version's required major.
    pub java: Option<PathBuf>,
    pub threads: usize,
}

impl Default for Options {
    fn default() -> Self {
        Options { manifest_url: crate::manifest::MANIFEST_URL.into(), loader_meta_base: None, java: None, threads: 8 }
    }
}

pub fn dirs(data_root: &Path, inst: &Instance) -> Dirs {
    Dirs {
        libraries: data_root.join("libraries"),
        assets: data_root.join("assets"),
        versions: data_root.join("versions"),
        natives: inst.dir.join("natives"),
    }
}

fn http_get(url: &str) -> Result<String> {
    ureq::get(url).set("User-Agent", crate::modrinth::USER_AGENT).call().map_err(|e| Error::Http(format!("{url}: {e}")))?.into_string().map_err(Error::from)
}

/// Plain GET returning the body (sends the Elysium User-Agent).
pub fn http_get_pub(url: &str) -> Result<String> {
    http_get(url)
}

/// Download everything and return the command to run. Does not spawn the game.
pub fn prepare_launch(data_root: &Path, inst: &Instance, session: &Session, opts: &Options) -> Result<launch::Command> {
    let mc = inst.mc_version().ok_or_else(|| Error::NotFound("McVersion in instance.cfg".into()))?;
    let manifest = VersionManifest::parse(&http_get(&opts.manifest_url)?)?;
    let entry = manifest.find(mc)?;
    let vjson = data_root.join("versions").join(mc).join(format!("{mc}.json"));
    download::fetch(&entry.url, &vjson, Some(&entry.sha1))?;
    let vanilla = VersionFile::parse(&std::fs::read_to_string(&vjson)?)?;

    let version = match inst.loader() {
        None => vanilla,
        Some((name, lv)) => {
            match name {
                "fabric" | "quilt" => {
                    let l = if name == "fabric" { Loader::Fabric } else { Loader::Quilt };
                    let base = opts.loader_meta_base.clone().unwrap_or_else(|| l.meta_base().to_string());
                    loaders::fetch_profile(l, &base, mc, lv)?.merged_onto(&vanilla)
                }
                "forge" | "neoforge" => {
                    let flavor = Flavor::from_name(name).unwrap();
                    let cache = data_root.join("loaders").join(format!("{name}-{mc}-{lv}.json"));
                    if !cache.is_file() {
                        // The installer needs the vanilla client jar and a Java that can run its tools.
                        let env = Environment::current();
                        install::prepare(&vanilla, &env, &dirs(data_root, inst), opts.threads)?;
                        let java_path = pick_java(opts, &vanilla)?;
                        let installer = data_root.join("installers").join(format!("{name}-{mc}-{lv}-installer.jar"));
                        let url = flavor.installer_url(mc, lv);
                        download::fetch(&url, &installer, None)?;
                        let vjar = install::client_jar(&dirs(data_root, inst), &vanilla);
                        let (_, raw) = forge::install(data_root, mc, &installer, &vjar, &java_path)?;
                        if let Some(p) = cache.parent() {
                            std::fs::create_dir_all(p)?;
                        }
                        std::fs::write(&cache, raw)?;
                    }
                    VersionFile::parse(&std::fs::read_to_string(&cache)?)?.merged_onto(&vanilla)
                }
                other => return Err(Error::NotFound(format!("loader '{other}' is not supported"))),
            }
        }
    };

    let env = Environment::current();
    let d = dirs(data_root, inst);
    install::prepare(&version, &env, &d, opts.threads)?;

    let java_path = pick_java_for(opts, Some(inst), &version)?;
    let paths = Paths {
        libraries: d.libraries.clone(),
        assets: d.assets.clone(),
        natives: d.natives.clone(),
        game_dir: inst.game_dir(),
        client_jar: install::client_jar(&d, &version),
    };
    launch::build(&version, &inst.cfg, &env, session, &paths, &java_path)
}

fn pick_java(opts: &Options, v: &VersionFile) -> Result<PathBuf> {
    pick_java_for(opts, None, v)
}

/// Java choice order: explicit option, then the instance's `JavaPath` setting, then detection.
fn pick_java_for(opts: &Options, inst: Option<&Instance>, v: &VersionFile) -> Result<PathBuf> {
    if let Some(j) = &opts.java {
        return Ok(j.clone());
    }
    if let Some(j) = inst.and_then(|i| i.cfg.get("JavaPath")).filter(|j| !j.is_empty()) {
        return Ok(PathBuf::from(j));
    }
    let found = java::detect();
    let need = v.required_java_major();
    java::pick(&found, need).map(|(p, _)| p.clone()).ok_or_else(|| Error::NotFound(format!("a Java {need}+ installation")))
}

/// Run the game, calling `on_line` for every stdout/stderr line as it arrives. Returns the exit status.
pub fn run_streaming(cmd: &launch::Command, mut on_line: impl FnMut(&str)) -> Result<std::process::ExitStatus> {
    use std::io::{BufRead, BufReader};
    use std::process::Stdio;
    let mut child = std::process::Command::new(&cmd.java)
        .args(&cmd.args)
        .current_dir(&cmd.cwd)
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()?;
    let (tx, rx) = std::sync::mpsc::channel::<String>();
    let mut handles = Vec::new();
    if let Some(o) = child.stdout.take() {
        let tx = tx.clone();
        handles.push(std::thread::spawn(move || {
            for l in BufReader::new(o).lines().map_while(|l| l.ok()) {
                let _ = tx.send(l);
            }
        }));
    }
    if let Some(e) = child.stderr.take() {
        let tx = tx.clone();
        handles.push(std::thread::spawn(move || {
            for l in BufReader::new(e).lines().map_while(|l| l.ok()) {
                let _ = tx.send(l);
            }
        }));
    }
    drop(tx);
    for l in rx {
        on_line(&l);
    }
    for h in handles {
        let _ = h.join();
    }
    Ok(child.wait()?)
}

/// Spawn the game and wait for it to exit.
pub fn run(cmd: &launch::Command) -> Result<std::process::ExitStatus> {
    Ok(std::process::Command::new(&cmd.java).args(&cmd.args).current_dir(&cmd.cwd).status()?)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::download::sha1_hex;
    use std::collections::HashMap;
    use std::io::{Read, Write};

    #[test]
    fn vanilla_and_fabric_end_to_end_local() {
        let lib = b"libjar".to_vec();
        let fab = b"fabricjar".to_vec();
        let client = b"clientjar".to_vec();
        let idx = br#"{"objects":{}}"#.to_vec();
        let mut files: HashMap<String, Vec<u8>> = HashMap::new();
        files.insert("/libs/a.jar".into(), lib.clone());
        files.insert("/libs/fab.jar".into(), fab.clone());
        files.insert("/client.jar".into(), client.clone());
        files.insert("/idx.json".into(), idx.clone());
        // JSON bodies embed the server URL, so reserve the address first and serve on it later.
        let l2 = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l2.local_addr().unwrap();
        drop(l2);
        let b = format!("http://{addr}");
        let vjson = format!(r#"{{"id":"1.20.1","type":"release","mainClass":"Vanilla","javaVersion":{{"majorVersion":17}},
          "assetIndex":{{"id":"5","sha1":"{}","url":"{b}/idx.json"}},
          "downloads":{{"client":{{"sha1":"{}","url":"{b}/client.jar"}}}},
          "arguments":{{"game":["--username","${{auth_player_name}}"],"jvm":["-cp","${{classpath}}"]}},
          "libraries":[{{"name":"a:a:1","downloads":{{"artifact":{{"path":"a/a/1/a-1.jar","sha1":"{}","url":"{b}/libs/a.jar"}}}}}}]}}"#,
            sha1_hex(&idx), sha1_hex(&client), sha1_hex(&lib));
        let manifest = format!(r#"{{"latest":{{"release":"1.20.1","snapshot":"1.20.1"}},"versions":[{{"id":"1.20.1","type":"release","url":"{b}/v.json","sha1":"{}","releaseTime":"t"}}]}}"#, sha1_hex(vjson.as_bytes()));
        files.insert("/manifest.json".into(), manifest.into_bytes());
        files.insert("/v.json".into(), vjson.into_bytes());
        let prof = format!(r#"{{"id":"fabric-loader-0.15.0-1.20.1","inheritsFrom":"1.20.1","type":"release","mainClass":"KnotClient",
          "libraries":[{{"name":"net.fabricmc:fabric-loader:0.15.0","url":"{b}/maven/"}}]}}"#);
        files.insert("/versions/loader/1.20.1/0.15.0/profile/json".into(), prof.into_bytes());
        files.insert("/maven/net/fabricmc/fabric-loader/0.15.0/fabric-loader-0.15.0.jar".into(), fab.clone());
        // serve on the pre-chosen address
        let listener = std::net::TcpListener::bind(addr).unwrap();
        let files2 = files.clone();
        std::thread::spawn(move || {
            while let Ok((mut s, _)) = listener.accept() {
                let files = files2.clone();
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

        let root = std::env::temp_dir().join(format!("elysium-run-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let opts = Options { manifest_url: format!("{b}/manifest.json"), loader_meta_base: Some(b.clone()), java: Some("java17".into()), threads: 2 };

        let van = Instance::create(&root.join("instances"), "van", "1.20.1", None).unwrap();
        let c = prepare_launch(&root, &van, &Session::offline("Steve"), &opts).unwrap();
        assert_eq!(c.java, PathBuf::from("java17"));
        let main = c.args.iter().position(|a| a == "Vanilla").unwrap();
        assert_eq!(&c.args[main + 1..], ["--username", "Steve"]);
        assert!(c.args.iter().any(|a| a.contains("a/a/1/a-1.jar")));

        let fb = Instance::create(&root.join("instances"), "fab", "1.20.1", Some(("fabric", "0.15.0"))).unwrap();
        let c = prepare_launch(&root, &fb, &Session::offline("Steve"), &opts).unwrap();
        assert!(c.args.contains(&"KnotClient".to_string()));
        assert!(c.args.iter().any(|a| a.contains("fabric-loader-0.15.0.jar") && a.contains("a-1.jar")));
        assert!(root.join("libraries/net/fabricmc/fabric-loader/0.15.0/fabric-loader-0.15.0.jar").is_file());

        let fg = Instance::create(&root.join("instances"), "forge", "1.20.1", Some(("liteloader", "1"))).unwrap();
        assert!(prepare_launch(&root, &fg, &Session::offline("S"), &opts).is_err());
    }

    #[test]
    fn run_streaming_captures_both_streams_and_status() {
        let cmd = launch::Command { java: "/bin/sh".into(), args: vec!["-c".into(), "echo out1; echo err1 1>&2; exit 3".into()], cwd: std::env::temp_dir() };
        let mut lines = Vec::new();
        let st = run_streaming(&cmd, |l| lines.push(l.to_string())).unwrap();
        lines.sort();
        assert_eq!(lines, vec!["err1", "out1"]);
        assert_eq!(st.code(), Some(3));
    }

    #[test]
    fn instance_java_path_setting_is_used() {
        let root = std::env::temp_dir().join(format!("elysium-jp-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let mut inst = Instance::create(&root, "j", "1.20.1", None).unwrap();
        inst.cfg.set("JavaPath", "/opt/my/java");
        let v = VersionFile::parse(r#"{"id":"x","mainClass":"M","libraries":[]}"#).unwrap();
        let o = Options { manifest_url: String::new(), loader_meta_base: None, java: None, threads: 1 };
        assert_eq!(pick_java_for(&o, Some(&inst), &v).unwrap(), PathBuf::from("/opt/my/java"));
        let o2 = Options { java: Some("/explicit".into()), ..o };
        assert_eq!(pick_java_for(&o2, Some(&inst), &v).unwrap(), PathBuf::from("/explicit"));
    }
}
