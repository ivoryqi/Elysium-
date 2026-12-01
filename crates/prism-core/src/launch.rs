//! Builds the Java command line for an instance.
use crate::instance::InstanceConfig;
use crate::rules::Environment;
use crate::version::VersionFile;
use crate::Result;
use std::collections::HashMap;
use std::path::{Path, PathBuf};

#[derive(Debug, Clone)]
pub struct Session {
    pub player_name: String,
    pub uuid: String,
    pub access_token: String,
    pub user_type: String, // "msa" | "legacy" | "offline"
}

impl Session {
    pub fn offline(name: &str) -> Self {
        Session { player_name: name.into(), uuid: "00000000000000000000000000000000".into(), access_token: "0".into(), user_type: "legacy".into() }
    }
}

#[derive(Debug, Clone)]
pub struct Paths {
    pub libraries: PathBuf,
    pub assets: PathBuf,
    pub natives: PathBuf,
    pub game_dir: PathBuf,
    pub client_jar: PathBuf,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Command {
    pub java: PathBuf,
    pub args: Vec<String>,
    pub cwd: PathBuf,
}

fn substitute(s: &str, vars: &HashMap<&str, String>) -> String {
    let mut out = s.to_string();
    for (k, v) in vars {
        out = out.replace(&format!("${{{k}}}"), v);
    }
    out
}

pub fn build(
    version: &VersionFile,
    cfg: &InstanceConfig,
    env: &Environment,
    session: &Session,
    paths: &Paths,
    java: &Path,
) -> Result<Command> {
    let classpath = version.classpath(env, &paths.libraries, &paths.client_jar)?;
    let mut vars: HashMap<&str, String> = HashMap::new();
    vars.insert("auth_player_name", session.player_name.clone());
    vars.insert("auth_uuid", session.uuid.clone());
    vars.insert("auth_access_token", session.access_token.clone());
    vars.insert("auth_session", format!("token:{}:{}", session.access_token, session.uuid));
    vars.insert("user_type", session.user_type.clone());
    vars.insert("user_properties", "{}".into());
    vars.insert("version_name", version.id.clone());
    vars.insert("version_type", version.kind.clone().unwrap_or_else(|| "release".into()));
    vars.insert("game_directory", paths.game_dir.to_string_lossy().into());
    vars.insert("assets_root", paths.assets.to_string_lossy().into());
    vars.insert("game_assets", paths.assets.join("virtual").join("legacy").to_string_lossy().into());
    vars.insert("assets_index_name", version.asset_index_id());
    vars.insert("natives_directory", paths.natives.to_string_lossy().into());
    vars.insert("classpath", classpath.clone());
    vars.insert("classpath_separator", if env.os_name == "windows" { ";".into() } else { ":".into() });
    vars.insert("library_directory", paths.libraries.to_string_lossy().into());
    vars.insert("launcher_name", "prism-rs".into());
    vars.insert("launcher_version", env!("CARGO_PKG_VERSION").into());

    let mut args = vec![format!("-Xms{}m", cfg.min_mem_mb()), format!("-Xmx{}m", cfg.max_mem_mb())];
    args.extend(cfg.java_args());

    let mut jvm_from_version = false;
    let mut game: Vec<String> = Vec::new();
    if let Some(a) = &version.arguments {
        for x in a.jvm.iter().flat_map(|x| x.resolve(env)) {
            args.push(substitute(&x, &vars));
            jvm_from_version = true;
        }
        game.extend(a.game.iter().flat_map(|x| x.resolve(env)).map(|x| substitute(&x, &vars)));
    }
    if !jvm_from_version {
        args.push(format!("-Djava.library.path={}", paths.natives.display()));
        args.push("-cp".into());
        args.push(classpath);
    }
    if let Some(m) = &version.minecraft_arguments {
        game.extend(m.split_whitespace().map(|x| substitute(x, &vars)));
    }
    args.push(version.main_class.clone());
    args.extend(game);
    Ok(Command { java: java.to_path_buf(), args, cwd: paths.game_dir.clone() })
}

#[cfg(test)]
mod tests {
    use super::*;
    fn env() -> Environment {
        Environment { os_name: "linux".into(), os_arch: "x86_64".into(), features: HashMap::new() }
    }
    fn paths() -> Paths {
        Paths {
            libraries: "/l".into(), assets: "/a".into(), natives: "/n".into(),
            game_dir: "/g".into(), client_jar: "/c.jar".into(),
        }
    }
    #[test]
    fn modern_command() {
        let v = VersionFile::parse(r#"{"id":"1.20.1","type":"release","mainClass":"M",
          "assetIndex":{"id":"5"},
          "arguments":{"jvm":["-Djava.library.path=${natives_directory}","-cp","${classpath}"],
                       "game":["--username","${auth_player_name}","--assetsDir","${assets_root}","--assetIndex","${assets_index_name}"]},
          "libraries":[{"name":"a:b:1","downloads":{"artifact":{"path":"a/b/1/b-1.jar","url":"u"}}}]}"#).unwrap();
        let mut cfg = InstanceConfig::default();
        cfg.set("MaxMemAlloc", "3000");
        let c = build(&v, &cfg, &env(), &Session::offline("Steve"), &paths(), Path::new("/usr/bin/java")).unwrap();
        assert_eq!(c.args[0], "-Xms512m");
        assert_eq!(c.args[1], "-Xmx3000m");
        assert!(c.args.contains(&"-Djava.library.path=/n".to_string()));
        assert!(c.args.contains(&"/l/a/b/1/b-1.jar:/c.jar".to_string()));
        let m = c.args.iter().position(|a| a == "M").unwrap();
        assert_eq!(&c.args[m + 1..], ["--username", "Steve", "--assetsDir", "/a", "--assetIndex", "5"]);
        assert_eq!(c.cwd, PathBuf::from("/g"));
    }
    #[test]
    fn legacy_command_adds_cp_and_game_args() {
        let v = VersionFile::parse(r#"{"id":"1.7.10","mainClass":"M","assets":"1.7.10",
          "minecraftArguments":"--username ${auth_player_name} --version ${version_name}","libraries":[]}"#).unwrap();
        let c = build(&v, &InstanceConfig::default(), &env(), &Session::offline("Alex"), &paths(), Path::new("java")).unwrap();
        assert!(c.args.contains(&"-Djava.library.path=/n".to_string()));
        assert!(c.args.windows(2).any(|w| w[0] == "-cp" && w[1] == "/c.jar"));
        assert_eq!(&c.args[c.args.len() - 4..], ["--username", "Alex", "--version", "1.7.10"]);
    }
}
