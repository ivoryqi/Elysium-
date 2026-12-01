use elysium_core::accounts::{Account, AccountStore};
use elysium_core::auth::{self, Endpoints, Poll};
use elysium_core::instance::Instance;
use elysium_core::launch::Session;
use elysium_core::manifest::{VersionManifest, MANIFEST_URL};
use elysium_core::{modrinth, mods, mrpack, runner};
use std::path::PathBuf;

const HELP: &str = "elysium - Minecraft launcher (early, CLI only)

USAGE:
  elysium versions                         list release versions
  elysium create <name> <mc> [fabric|quilt|forge|neoforge <loader-version>]
  elysium list
  elysium login                            Microsoft login (needs ELYSIUM_MS_CLIENT_ID)
  elysium accounts
  elysium launch <instance-dir-name> [--offline <name>] [--java <path>] [--dry-run]
  elysium import-mrpack <file.mrpack>
  elysium modrinth-search <query> <mc> <loader>
  elysium add-mod <instance-dir-name> <modrinth-slug>

Data dir: $ELYSIUM_DATA or ~/.local/share/elysium";

fn data_root() -> PathBuf {
    if let Some(d) = std::env::var_os("ELYSIUM_DATA") {
        return PathBuf::from(d);
    }
    let home = std::env::var_os("HOME").map(PathBuf::from).unwrap_or_else(|| PathBuf::from("."));
    home.join(".local/share/elysium")
}

fn now() -> u64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map(|d| d.as_secs()).unwrap_or(0)
}

fn run(args: Vec<String>) -> Result<(), String> {
    let root = data_root();
    let instances = root.join("instances");
    let acc_path = root.join("accounts.json");
    let e = |x: elysium_core::Error| x.to_string();
    let a: Vec<&str> = args.iter().map(|s| s.as_str()).collect();
    match a.as_slice() {
        ["versions"] => {
            let body = ureq_get(MANIFEST_URL)?;
            let m = VersionManifest::parse(&body).map_err(e)?;
            println!("latest release: {}", m.latest.release);
            for v in m.releases().take(30) {
                println!("{}", v.id);
            }
        }
        ["create", name, mc] => {
            let i = Instance::create(&instances, name, mc, None).map_err(e)?;
            println!("created {}", i.dir.display());
        }
        ["create", name, mc, l @ ("fabric" | "quilt" | "forge" | "neoforge"), lv] => {
            let i = Instance::create(&instances, name, mc, Some((l, lv))).map_err(e)?;
            println!("created {}", i.dir.display());
        }
        ["list"] => {
            for i in Instance::list(&instances).map_err(e)? {
                let dir = i.dir.file_name().unwrap().to_string_lossy().into_owned();
                println!("{dir}\t{}\t{}", i.cfg.name(), i.mc_version().unwrap_or("?"));
            }
        }
        ["accounts"] => {
            let s = AccountStore::load(&acc_path).map_err(e)?;
            for x in &s.accounts {
                let sel = if s.selected.as_deref() == Some(&x.uuid) { "*" } else { " " };
                println!("{sel} {} ({})", x.name, x.uuid);
            }
        }
        ["login"] => {
            let cid = std::env::var("ELYSIUM_MS_CLIENT_ID").map_err(|_| "set ELYSIUM_MS_CLIENT_ID to your Azure app client id".to_string())?;
            let ep = Endpoints::live();
            let d = auth::start_device_flow(&ep, &cid).map_err(e)?;
            println!("Open {} and enter code {}", d.verification_uri, d.user_code);
            let mut wait = d.interval.unwrap_or(5);
            let deadline = now() + d.expires_in;
            let tokens = loop {
                std::thread::sleep(std::time::Duration::from_secs(wait));
                if now() > deadline {
                    return Err("login timed out".into());
                }
                match auth::poll_device_flow(&ep, &cid, &d.device_code).map_err(e)? {
                    Poll::Pending => {}
                    Poll::SlowDown => wait += 5,
                    Poll::Done(t) => break t,
                }
            };
            let mc = auth::minecraft_login(&ep, &tokens.access_token).map_err(e)?;
            let mut s = AccountStore::load(&acc_path).map_err(e)?;
            println!("logged in as {}", mc.name);
            s.upsert(Account { uuid: mc.uuid, name: mc.name, mc_access_token: mc.access_token, mc_expires_at: now() + mc.expires_in, msa_refresh_token: tokens.refresh_token });
            s.save(&acc_path).map_err(e)?;
            println!("saved to {} (tokens are stored in plaintext, mode 0600)", acc_path.display());
        }
        ["import-mrpack", file] => {
            let i = mrpack::import(std::path::Path::new(file), &instances).map_err(e)?;
            println!("imported to {}", i.dir.display());
        }
        ["modrinth-search", q, mc, loader] => {
            for h in modrinth::search(modrinth::API_BASE, q, "mod", Some(mc), Some(loader)).map_err(e)? {
                println!("{}\t{}\t{}", h.slug, h.title, h.description);
            }
        }
        ["add-mod", name, slug] => {
            let inst = Instance::load(&instances.join(name)).map_err(e)?;
            for f in mods::install(modrinth::API_BASE, &inst, slug).map_err(e)? {
                println!("installed {f}");
            }
        }
        ["launch", name, rest @ ..] => {
            let inst = Instance::load(&instances.join(name)).map_err(e)?;
            let mut offline: Option<&str> = None;
            let mut java: Option<PathBuf> = None;
            let mut dry = false;
            let mut it = rest.iter();
            while let Some(f) = it.next() {
                match *f {
                    "--offline" => offline = it.next().copied(),
                    "--java" => java = it.next().map(PathBuf::from),
                    "--dry-run" => dry = true,
                    o => return Err(format!("unknown flag {o}")),
                }
            }
            let session = match offline {
                Some(n) => Session::offline(n),
                None => {
                    let s = AccountStore::load(&acc_path).map_err(e)?;
                    let acc = s.selected().ok_or("no account: run `elysium login` or pass --offline <name>")?;
                    let mut s = s.clone();
                    let uuid = acc.uuid.clone();
                    if acc.is_expired(now()) {
                        let cid = std::env::var("ELYSIUM_MS_CLIENT_ID").map_err(|_| "token expired; set ELYSIUM_MS_CLIENT_ID to refresh, or run `elysium login`".to_string())?;
                        if auth::ensure_fresh(&mut s, &uuid, &Endpoints::live(), &cid, now()).map_err(e)? {
                            s.save(&acc_path).map_err(e)?;
                        }
                    }
                    let acc = s.accounts.iter().find(|a| a.uuid == uuid).unwrap();
                    Session { player_name: acc.name.clone(), uuid: acc.uuid.clone(), access_token: acc.mc_access_token.clone(), user_type: "msa".into() }
                }
            };
            let opts = runner::Options { java, ..Default::default() };
            let cmd = runner::prepare_launch(&root, &inst, &session, &opts).map_err(e)?;
            if dry {
                println!("{} {}", cmd.java.display(), cmd.args.iter().map(|a| if a == &session.access_token { "<token>".to_string() } else { a.clone() }).collect::<Vec<_>>().join(" "));
            } else {
                let st = runner::run(&cmd).map_err(e)?;
                println!("game exited: {st}");
            }
        }
        _ => println!("{HELP}"),
    }
    Ok(())
}

fn ureq_get(_url: &str) -> Result<String, String> {
    // elysium-core re-exports no HTTP helper yet; use its manifest fetch path via a tiny shim.
    elysium_core::runner::http_get_pub(_url).map_err(|e| e.to_string())
}

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if let Err(m) = run(args) {
        eprintln!("error: {m}");
        std::process::exit(1);
    }
}
