//! Compiled against Qt 6.8.3 + cxx-qt 0.10.0, but never run. The one QObject QML talks to.
//! Heavy work runs on a thread and reports back via qt_thread().
#[cxx_qt::bridge]
pub mod qobject {
    unsafe extern "C++" {
        include!("cxx-qt-lib/qstring.h");
        type QString = cxx_qt_lib::QString;
    }

    extern "RustQt" {
        #[qobject]
        #[qml_element]
        #[qproperty(QString, status)]
        #[qproperty(QString, instances_json, cxx_name = "instancesJson")]
        #[qproperty(QString, detail_json, cxx_name = "detailJson")]
        #[qproperty(QString, search_json, cxx_name = "searchJson")]
        #[qproperty(QString, log)]
        #[qproperty(QString, login_info, cxx_name = "loginInfo")]
        #[qproperty(QString, account_name, cxx_name = "accountName")]
        #[qproperty(bool, busy)]
        type Launcher = super::LauncherRust;

        /// Re-read the instance list into `instancesJson`: JSON array of {dir,name,mc,loader}.
        #[qinvokable]
        fn refresh(self: Pin<&mut Self>);

        #[qinvokable]
        #[cxx_name = "createInstance"]
        fn create_instance(self: Pin<&mut Self>, name: &QString, mc: &QString);

        /// Fill `detailJson` for one instance: {dir,name,mc,loader,loaderVersion,minMem,maxMem,jvmArgs,javaPath}.
        #[qinvokable]
        #[cxx_name = "loadInstance"]
        fn load_instance(self: Pin<&mut Self>, dir: &QString);

        #[qinvokable]
        #[cxx_name = "saveSettings"]
        fn save_settings(self: Pin<&mut Self>, dir: &QString, name: &QString, min_mem: i32, max_mem: i32, jvm_args: &QString, java_path: &QString);

        /// `loader` is "", "fabric", "quilt", "forge" or "neoforge".
        #[qinvokable]
        #[cxx_name = "setLoader"]
        fn set_loader(self: Pin<&mut Self>, dir: &QString, loader: &QString, version: &QString);

        /// Launch with the selected Microsoft account, or offline if `player` is not empty.
        #[qinvokable]
        #[cxx_name = "launchGame"]
        fn launch_game(self: Pin<&mut Self>, dir: &QString, player: &QString);

        #[qinvokable]
        #[cxx_name = "installMod"]
        fn install_mod(self: Pin<&mut Self>, dir: &QString, slug: &QString);

        /// Search Modrinth for mods matching the instance's version and loader into `searchJson`.
        #[qinvokable]
        #[cxx_name = "searchMods"]
        fn search_mods(self: Pin<&mut Self>, dir: &QString, query: &QString);

        /// Start Microsoft device-code login (needs ELYSIUM_MS_CLIENT_ID). Progress goes to `loginInfo`.
        #[qinvokable]
        #[cxx_name = "loginStart"]
        fn login_start(self: Pin<&mut Self>);

        #[qinvokable]
        #[cxx_name = "clearLog"]
        fn clear_log(self: Pin<&mut Self>);
    }

    impl cxx_qt::Threading for Launcher {}
}

use core::pin::Pin;
use cxx_qt::Threading;
use cxx_qt_lib::QString;
use elysium_core::accounts::{Account, AccountStore};
use elysium_core::auth::{self, Endpoints, Poll};
use elysium_core::instance::Instance;
use elysium_core::launch::Session;
use elysium_core::{modrinth, mods, runner};
use std::path::PathBuf;

#[derive(Default)]
pub struct LauncherRust {
    status: QString,
    instances_json: QString,
    detail_json: QString,
    search_json: QString,
    log: QString,
    login_info: QString,
    account_name: QString,
    busy: bool,
}

fn data_root() -> PathBuf {
    if let Some(d) = std::env::var_os("ELYSIUM_DATA") {
        return PathBuf::from(d);
    }
    let home = std::env::var_os("HOME").map(PathBuf::from).unwrap_or_else(|| PathBuf::from("."));
    home.join(".local/share/elysium")
}

fn instances_dir() -> PathBuf {
    data_root().join("instances")
}

fn accounts_path() -> PathBuf {
    data_root().join("accounts.json")
}

fn now() -> u64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map(|d| d.as_secs()).unwrap_or(0)
}

fn qs(s: &str) -> QString {
    QString::from(s)
}

fn list_json() -> String {
    let items: Vec<serde_json::Value> = Instance::list(&instances_dir())
        .unwrap_or_default()
        .iter()
        .map(|i| {
            serde_json::json!({
                "dir": i.dir.file_name().map(|n| n.to_string_lossy().into_owned()).unwrap_or_default(),
                "name": i.cfg.name(),
                "mc": i.mc_version().unwrap_or("?"),
                "loader": i.loader().map(|(l, v)| format!("{l} {v}")).unwrap_or_default(),
            })
        })
        .collect();
    serde_json::Value::Array(items).to_string()
}

fn detail_json(i: &Instance) -> String {
    serde_json::json!({
        "dir": i.dir.file_name().map(|n| n.to_string_lossy().into_owned()).unwrap_or_default(),
        "name": i.cfg.name(),
        "mc": i.mc_version().unwrap_or("?"),
        "loader": i.loader().map(|(l, _)| l).unwrap_or(""),
        "loaderVersion": i.loader().map(|(_, v)| v).unwrap_or(""),
        "minMem": i.cfg.min_mem_mb(),
        "maxMem": i.cfg.max_mem_mb(),
        "jvmArgs": i.cfg.get("JvmArgs").unwrap_or(""),
        "javaPath": i.cfg.get("JavaPath").unwrap_or(""),
    })
    .to_string()
}

fn load(dir: &str) -> Result<Instance, String> {
    if dir.contains('/') || dir.contains("..") || dir.is_empty() {
        return Err("bad instance name".into());
    }
    Instance::load(&instances_dir().join(dir)).map_err(|e| e.to_string())
}

/// Keep the log bounded so QML's Text stays responsive.
fn push_log(cur: &str, line: &str) -> String {
    let mut s = String::with_capacity(cur.len() + line.len() + 1);
    s.push_str(cur);
    s.push_str(line);
    s.push('\n');
    const MAX: usize = 80_000;
    if s.len() > MAX {
        let cut = s.len() - MAX;
        let cut = s.char_indices().map(|(i, _)| i).find(|i| *i >= cut).unwrap_or(0);
        s = s[cut..].to_string();
    }
    s
}

impl qobject::Launcher {
    pub fn refresh(mut self: Pin<&mut Self>) {
        self.as_mut().set_instances_json(qs(&list_json()));
        if self.account_name().to_string().is_empty() {
            if let Ok(store) = AccountStore::load(&accounts_path()) {
                if let Some(a) = store.selected() {
                    self.as_mut().set_account_name(qs(&a.name));
                }
            }
        }
    }

    pub fn create_instance(mut self: Pin<&mut Self>, name: &QString, mc: &QString) {
        match Instance::create(&instances_dir(), &name.to_string(), &mc.to_string(), None) {
            Ok(_) => self.as_mut().set_status(qs("Instance created")),
            Err(e) => self.as_mut().set_status(qs(&format!("Create failed: {e}"))),
        }
        self.refresh();
    }

    pub fn load_instance(mut self: Pin<&mut Self>, dir: &QString) {
        match load(&dir.to_string()) {
            Ok(i) => self.as_mut().set_detail_json(qs(&detail_json(&i))),
            Err(e) => self.as_mut().set_status(qs(&format!("Load failed: {e}"))),
        }
    }

    pub fn save_settings(mut self: Pin<&mut Self>, dir: &QString, name: &QString, min_mem: i32, max_mem: i32, jvm_args: &QString, java_path: &QString) {
        let r = load(&dir.to_string()).and_then(|mut i| {
            let (lo, hi) = (min_mem.max(128), max_mem.max(256));
            if lo > hi {
                return Err("minimum memory is larger than maximum".to_string());
            }
            i.cfg.set("name", name.to_string());
            i.cfg.set("MinMemAlloc", lo.to_string());
            i.cfg.set("MaxMemAlloc", hi.to_string());
            i.cfg.set("JvmArgs", jvm_args.to_string());
            i.cfg.set("JavaPath", java_path.to_string());
            i.save().map_err(|e| e.to_string())?;
            Ok(i)
        });
        match r {
            Ok(i) => {
                self.as_mut().set_detail_json(qs(&detail_json(&i)));
                self.as_mut().set_status(qs("Settings saved"));
            }
            Err(e) => self.as_mut().set_status(qs(&format!("Save failed: {e}"))),
        }
        self.refresh();
    }

    pub fn set_loader(mut self: Pin<&mut Self>, dir: &QString, loader: &QString, version: &QString) {
        let (l, v) = (loader.to_string(), version.to_string());
        let r = load(&dir.to_string()).and_then(|mut i| {
            if l.is_empty() {
                i.cfg.0.remove("Loader");
                i.cfg.0.remove("LoaderVersion");
            } else if v.trim().is_empty() {
                return Err("enter a loader version".to_string());
            } else {
                i.cfg.set("Loader", l.clone());
                i.cfg.set("LoaderVersion", v.trim());
            }
            i.save().map_err(|e| e.to_string())?;
            Ok(i)
        });
        match r {
            Ok(i) => {
                self.as_mut().set_detail_json(qs(&detail_json(&i)));
                self.as_mut().set_status(qs("Loader updated"));
            }
            Err(e) => self.as_mut().set_status(qs(&format!("Loader change failed: {e}"))),
        }
        self.refresh();
    }

    pub fn clear_log(mut self: Pin<&mut Self>) {
        self.as_mut().set_log(qs(""));
    }

    pub fn launch_game(mut self: Pin<&mut Self>, dir: &QString, player: &QString) {
        if *self.busy() {
            return;
        }
        self.as_mut().set_busy(true);
        self.as_mut().set_log(qs(""));
        self.as_mut().set_status(qs("Preparing (downloading as needed)..."));
        let dir = dir.to_string();
        let player = player.to_string();
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let result = (|| -> Result<String, String> {
                let root = data_root();
                let inst = load(&dir)?;
                let session = if player.trim().is_empty() {
                    let mut store = AccountStore::load(&accounts_path()).map_err(|e| e.to_string())?;
                    let uuid = store.selected().ok_or("no account: log in, or enter an offline player name")?.uuid.clone();
                    if store.selected().map(|a| a.is_expired(now())).unwrap_or(false) {
                        let cid = std::env::var("ELYSIUM_MS_CLIENT_ID").map_err(|_| "token expired; set ELYSIUM_MS_CLIENT_ID and log in again".to_string())?;
                        if auth::ensure_fresh(&mut store, &uuid, &Endpoints::live(), &cid, now()).map_err(|e| e.to_string())? {
                            store.save(&accounts_path()).map_err(|e| e.to_string())?;
                        }
                    }
                    let a = store.accounts.iter().find(|a| a.uuid == uuid).ok_or("account vanished")?;
                    Session { player_name: a.name.clone(), uuid: a.uuid.clone(), access_token: a.mc_access_token.clone(), user_type: "msa".into() }
                } else {
                    Session::offline(player.trim())
                };
                let cmd = runner::prepare_launch(&root, &inst, &session, &runner::Options::default()).map_err(|e| e.to_string())?;
                let t2 = thread.clone();
                let _ = t2.queue(|mut o: Pin<&mut qobject::Launcher>| o.as_mut().set_status(qs("Game running...")));
                let st = runner::run_streaming(&cmd, |line| {
                    let line = line.replace(&session.access_token, "<token>");
                    let _ = t2.queue(move |mut o: Pin<&mut qobject::Launcher>| {
                        let next = push_log(&o.log().to_string(), &line);
                        o.as_mut().set_log(qs(&next));
                    });
                })
                .map_err(|e| e.to_string())?;
                Ok(format!("Game exited: {st}"))
            })();
            let msg = match result {
                Ok(m) => m,
                Err(e) => format!("Launch failed: {e}"),
            };
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                obj.as_mut().set_status(qs(&msg));
                obj.as_mut().set_busy(false);
            });
        });
    }

    pub fn install_mod(mut self: Pin<&mut Self>, dir: &QString, slug: &QString) {
        if *self.busy() {
            return;
        }
        self.as_mut().set_busy(true);
        self.as_mut().set_status(qs("Installing mod..."));
        let dir = dir.to_string();
        let slug = slug.to_string();
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let r = load(&dir).and_then(|inst| mods::install(modrinth::API_BASE, &inst, &slug).map_err(|e| e.to_string()));
            let msg = match r {
                Ok(files) => format!("Installed: {}", files.join(", ")),
                Err(e) => format!("Mod install failed: {e}"),
            };
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                obj.as_mut().set_status(qs(&msg));
                obj.as_mut().set_busy(false);
            });
        });
    }

    pub fn search_mods(mut self: Pin<&mut Self>, dir: &QString, query: &QString) {
        let dir = dir.to_string();
        let query = query.to_string();
        self.as_mut().set_status(qs("Searching Modrinth..."));
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let r = load(&dir).and_then(|inst| {
                let mc = inst.mc_version().map(String::from);
                let loader = inst.loader().map(|(l, _)| l.to_string());
                modrinth::search(modrinth::API_BASE, &query, "mod", mc.as_deref(), loader.as_deref()).map_err(|e| e.to_string())
            });
            let (json, msg) = match r {
                Ok(hits) => {
                    let n = hits.len();
                    let v: Vec<_> = hits.iter().map(|h| serde_json::json!({"slug": h.slug, "title": h.title, "description": h.description})).collect();
                    (serde_json::Value::Array(v).to_string(), format!("{n} results"))
                }
                Err(e) => ("[]".to_string(), format!("Search failed: {e}")),
            };
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                obj.as_mut().set_search_json(qs(&json));
                obj.as_mut().set_status(qs(&msg));
            });
        });
    }

    pub fn login_start(mut self: Pin<&mut Self>) {
        if *self.busy() {
            return;
        }
        let Ok(cid) = std::env::var("ELYSIUM_MS_CLIENT_ID") else {
            self.as_mut().set_login_info(qs("Set ELYSIUM_MS_CLIENT_ID to your Azure app client id, then restart."));
            return;
        };
        self.as_mut().set_busy(true);
        self.as_mut().set_login_info(qs("Contacting Microsoft..."));
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let say = |m: String| {
                let _ = thread.queue(move |mut o: Pin<&mut qobject::Launcher>| o.as_mut().set_login_info(qs(&m)));
            };
            let result = (|| -> Result<(String, String), String> {
                let ep = Endpoints::live();
                let d = auth::start_device_flow(&ep, &cid).map_err(|e| e.to_string())?;
                say(format!("Open {} and enter code {}", d.verification_uri, d.user_code));
                let mut wait = d.interval.unwrap_or(5);
                let deadline = now() + d.expires_in;
                let tokens = loop {
                    std::thread::sleep(std::time::Duration::from_secs(wait));
                    if now() > deadline {
                        return Err("login timed out".into());
                    }
                    match auth::poll_device_flow(&ep, &cid, &d.device_code).map_err(|e| e.to_string())? {
                        Poll::Pending => {}
                        Poll::SlowDown => wait += 5,
                        Poll::Done(t) => break t,
                    }
                };
                let mc = auth::minecraft_login(&ep, &tokens.access_token).map_err(|e| e.to_string())?;
                let mut store = AccountStore::load(&accounts_path()).map_err(|e| e.to_string())?;
                let name = mc.name.clone();
                store.upsert(Account { uuid: mc.uuid, name: mc.name, mc_access_token: mc.access_token, mc_expires_at: now() + mc.expires_in, msa_refresh_token: tokens.refresh_token });
                store.save(&accounts_path()).map_err(|e| e.to_string())?;
                Ok((name, "Logged in. Tokens are stored unencrypted in accounts.json (mode 0600).".to_string()))
            })();
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                match result {
                    Ok((name, info)) => {
                        obj.as_mut().set_account_name(qs(&name));
                        obj.as_mut().set_login_info(qs(&info));
                    }
                    Err(e) => obj.as_mut().set_login_info(qs(&format!("Login failed: {e}"))),
                }
                obj.as_mut().set_busy(false);
            });
        });
    }
}
