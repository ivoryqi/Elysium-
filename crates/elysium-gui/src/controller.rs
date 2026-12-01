//! UNBUILT. The one QObject QML talks to. Heavy work runs on a thread and reports back via qt_thread().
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
        #[qproperty(QString, instances_json)]
        #[qproperty(bool, busy)]
        type Launcher = super::LauncherRust;

        /// Re-read the instance list into `instancesJson` (a JSON array of {dir,name,mc,loader}).
        #[qinvokable]
        fn refresh(self: Pin<&mut Self>);

        #[qinvokable]
        #[cxx_name = "createInstance"]
        fn create_instance(self: Pin<&mut Self>, name: &QString, mc: &QString);

        /// Prepare (download/install) and run an instance with an offline session.
        #[qinvokable]
        #[cxx_name = "launchOffline"]
        fn launch_offline(self: Pin<&mut Self>, dir: &QString, player: &QString);

        #[qinvokable]
        #[cxx_name = "installMod"]
        fn install_mod(self: Pin<&mut Self>, dir: &QString, slug: &QString);
    }

    impl cxx_qt::Threading for Launcher {}
}

use core::pin::Pin;
use cxx_qt::Threading;
use cxx_qt_lib::QString;
use elysium_core::instance::Instance;
use elysium_core::launch::Session;
use elysium_core::{modrinth, mods, runner};
use std::path::PathBuf;

#[derive(Default)]
pub struct LauncherRust {
    status: QString,
    instances_json: QString,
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

impl qobject::Launcher {
    pub fn refresh(mut self: Pin<&mut Self>) {
        self.as_mut().set_instances_json(QString::from(&list_json()));
    }

    pub fn create_instance(mut self: Pin<&mut Self>, name: &QString, mc: &QString) {
        match Instance::create(&instances_dir(), &name.to_string(), &mc.to_string(), None) {
            Ok(_) => self.as_mut().set_status(QString::from("Instance created")),
            Err(e) => self.as_mut().set_status(QString::from(&format!("Create failed: {e}"))),
        }
        self.refresh();
    }

    pub fn launch_offline(mut self: Pin<&mut Self>, dir: &QString, player: &QString) {
        if *self.busy() {
            return;
        }
        self.as_mut().set_busy(true);
        self.as_mut().set_status(QString::from("Preparing (downloading as needed)..."));
        let dir = dir.to_string();
        let player = player.to_string();
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let result = (|| -> Result<String, String> {
                let root = data_root();
                let inst = Instance::load(&instances_dir().join(&dir)).map_err(|e| e.to_string())?;
                let cmd = runner::prepare_launch(&root, &inst, &Session::offline(&player), &runner::Options::default()).map_err(|e| e.to_string())?;
                let st = runner::run(&cmd).map_err(|e| e.to_string())?;
                Ok(format!("Game exited: {st}"))
            })();
            let msg = match result {
                Ok(m) => m,
                Err(e) => format!("Launch failed: {e}"),
            };
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                obj.as_mut().set_status(QString::from(&msg));
                obj.as_mut().set_busy(false);
            });
        });
    }

    pub fn install_mod(mut self: Pin<&mut Self>, dir: &QString, slug: &QString) {
        if *self.busy() {
            return;
        }
        self.as_mut().set_busy(true);
        self.as_mut().set_status(QString::from("Installing mod..."));
        let dir = dir.to_string();
        let slug = slug.to_string();
        let thread = self.qt_thread();
        std::thread::spawn(move || {
            let r = Instance::load(&instances_dir().join(&dir))
                .map_err(|e| e.to_string())
                .and_then(|inst| mods::install(modrinth::API_BASE, &inst, &slug).map_err(|e| e.to_string()));
            let msg = match r {
                Ok(files) => format!("Installed: {}", files.join(", ")),
                Err(e) => format!("Mod install failed: {e}"),
            };
            let _ = thread.queue(move |mut obj: Pin<&mut qobject::Launcher>| {
                obj.as_mut().set_status(QString::from(&msg));
                obj.as_mut().set_busy(false);
            });
        });
    }
}
