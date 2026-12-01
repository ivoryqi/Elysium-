//! Forge / NeoForge installer support for the modern installer format (Minecraft 1.13+, `spec` 1).
//! Legacy installers (no `processors`) are rejected.
use crate::download;
use crate::maven::Coordinate;
use crate::version::{Library, VersionFile};
use crate::{Error, Result};
use serde::Deserialize;
use std::collections::HashMap;
use std::io::Read;
use std::path::{Path, PathBuf};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Flavor {
    Forge,
    NeoForge,
}

impl Flavor {
    pub fn installer_url(self, mc: &str, version: &str) -> String {
        match self {
            Flavor::Forge => format!("https://maven.minecraftforge.net/net/minecraftforge/forge/{mc}-{version}/forge-{mc}-{version}-installer.jar"),
            // NeoForge used the `forge` artifact for 1.20.1 only.
            Flavor::NeoForge if mc == "1.20.1" => format!("https://maven.neoforged.net/releases/net/neoforged/forge/{mc}-{version}/forge-{mc}-{version}-installer.jar"),
            Flavor::NeoForge => format!("https://maven.neoforged.net/releases/net/neoforged/neoforge/{version}/neoforge-{version}-installer.jar"),
        }
    }
    pub fn from_name(n: &str) -> Option<Flavor> {
        match n {
            "forge" => Some(Flavor::Forge),
            "neoforge" => Some(Flavor::NeoForge),
            _ => None,
        }
    }
}

#[derive(Debug, Clone, Deserialize)]
pub struct DataEntry {
    pub client: String,
    pub server: Option<String>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct Processor {
    pub sides: Option<Vec<String>>,
    pub jar: String,
    #[serde(default)]
    pub classpath: Vec<String>,
    #[serde(default)]
    pub args: Vec<String>,
    #[serde(default)]
    pub outputs: HashMap<String, String>,
}

impl Processor {
    pub fn runs_on_client(&self) -> bool {
        self.sides.as_ref().map_or(true, |s| s.iter().any(|x| x == "client"))
    }
}

#[derive(Debug, Clone, Deserialize)]
pub struct InstallProfile {
    pub spec: Option<u32>,
    pub version: Option<String>,
    #[serde(default)]
    pub data: HashMap<String, DataEntry>,
    #[serde(default)]
    pub processors: Vec<Processor>,
    #[serde(default)]
    pub libraries: Vec<Library>,
    pub json: Option<String>,
    pub minecraft: Option<String>,
}

impl InstallProfile {
    pub fn parse(json: &str) -> Result<Self> {
        let p: InstallProfile = serde_json::from_str(json)?;
        if p.processors.is_empty() && p.json.is_none() {
            return Err(Error::NotFound("this is a legacy Forge installer (pre-1.13), which is not supported".into()));
        }
        Ok(p)
    }
}

pub struct Ctx<'a> {
    pub root: &'a Path,
    pub libraries: &'a Path,
    pub installer: &'a Path,
    pub minecraft_jar: &'a Path,
    pub mc_version: &'a str,
    pub data: &'a HashMap<String, DataEntry>,
    /// Where `/data/...` files from the installer get extracted.
    pub tmp: &'a Path,
}

fn lib_path(ctx: &Ctx, coord: &str) -> Result<PathBuf> {
    Ok(ctx.libraries.join(Coordinate::parse(coord)?.path()))
}

fn extract_from_installer(ctx: &Ctx, inner: &str) -> Result<PathBuf> {
    let rel = inner.trim_start_matches('/');
    let dest = ctx.tmp.join(rel);
    if let Some(p) = dest.parent() {
        std::fs::create_dir_all(p)?;
    }
    let mut z = zip::ZipArchive::new(std::fs::File::open(ctx.installer)?).map_err(|e| Error::Zip(e.to_string()))?;
    let mut f = z.by_name(rel).map_err(|e| Error::Zip(format!("{rel}: {e}")))?;
    let mut buf = Vec::new();
    f.read_to_end(&mut buf)?;
    std::fs::write(&dest, buf)?;
    Ok(dest)
}

/// Resolve one processor argument/value to its final string (client side).
pub fn resolve(ctx: &Ctx, arg: &str) -> Result<String> {
    // 1) substitute {NAME} occurrences
    let mut s = String::new();
    let mut rest = arg;
    while let Some(i) = rest.find('{') {
        s.push_str(&rest[..i]);
        let after = &rest[i + 1..];
        let Some(j) = after.find('}') else {
            s.push_str(&rest[i..]);
            rest = "";
            break;
        };
        let key = &after[..j];
        let val = match key {
            "SIDE" => "client".to_string(),
            "MINECRAFT_JAR" => ctx.minecraft_jar.to_string_lossy().into_owned(),
            "MINECRAFT_VERSION" => ctx.mc_version.to_string(),
            "INSTALLER" => ctx.installer.to_string_lossy().into_owned(),
            "ROOT" => ctx.root.to_string_lossy().into_owned(),
            "LIBRARY_DIR" => ctx.libraries.to_string_lossy().into_owned(),
            k => {
                let d = ctx.data.get(k).ok_or_else(|| Error::NotFound(format!("installer data key {k}")))?;
                resolve(ctx, &d.client)?
            }
        };
        s.push_str(&val);
        rest = &after[j + 1..];
    }
    s.push_str(rest);
    // 2) whole-string forms
    if s.starts_with('[') && s.ends_with(']') {
        return Ok(lib_path(ctx, &s[1..s.len() - 1])?.to_string_lossy().into_owned());
    }
    if s.len() >= 2 && s.starts_with('\'') && s.ends_with('\'') {
        return Ok(s[1..s.len() - 1].to_string());
    }
    if s.starts_with("/data/") {
        return Ok(extract_from_installer(ctx, &s)?.to_string_lossy().into_owned());
    }
    Ok(s)
}

pub fn main_class_of(jar: &Path) -> Result<String> {
    let mut z = zip::ZipArchive::new(std::fs::File::open(jar)?).map_err(|e| Error::Zip(e.to_string()))?;
    let mut f = z.by_name("META-INF/MANIFEST.MF").map_err(|e| Error::Zip(e.to_string()))?;
    let mut s = String::new();
    f.read_to_string(&mut s)?;
    s.lines()
        .find_map(|l| l.strip_prefix("Main-Class:").map(|v| v.trim().to_string()))
        .ok_or_else(|| Error::NotFound(format!("Main-Class in {}", jar.display())))
}

fn outputs_ok(ctx: &Ctx, p: &Processor) -> bool {
    if p.outputs.is_empty() {
        return false;
    }
    p.outputs.iter().all(|(k, v)| {
        let (Ok(path), Ok(sha)) = (resolve(ctx, k), resolve(ctx, v)) else { return false };
        download::is_valid(Path::new(&path), Some(&sha))
    })
}

/// Build the java argument list (without the `java` executable) for a processor.
pub fn processor_command(ctx: &Ctx, p: &Processor) -> Result<Vec<String>> {
    let jar = lib_path(ctx, &p.jar)?;
    let mut cp: Vec<String> = Vec::new();
    for c in &p.classpath {
        cp.push(lib_path(ctx, c)?.to_string_lossy().into_owned());
    }
    cp.push(jar.to_string_lossy().into_owned());
    let sep = if cfg!(windows) { ";" } else { ":" };
    let mut v = vec!["-cp".to_string(), cp.join(sep), main_class_of(&jar)?];
    for a in &p.args {
        v.push(resolve(ctx, a)?);
    }
    Ok(v)
}

/// Run the client-side processors. Skips ones whose outputs already verify.
pub fn run_processors(ctx: &Ctx, profile: &InstallProfile, java: &Path) -> Result<usize> {
    let mut ran = 0;
    for p in profile.processors.iter().filter(|p| p.runs_on_client()) {
        if outputs_ok(ctx, p) {
            continue;
        }
        let args = processor_command(ctx, p)?;
        let out = std::process::Command::new(java).args(&args).current_dir(ctx.root).output()?;
        if !out.status.success() {
            return Err(Error::Http(format!(
                "forge processor {} failed ({}): {}",
                p.jar,
                out.status,
                String::from_utf8_lossy(&out.stderr).lines().rev().take(8).collect::<Vec<_>>().into_iter().rev().collect::<Vec<_>>().join(" | ")
            )));
        }
        ran += 1;
    }
    Ok(ran)
}

/// Full install into `data_root`. `vanilla_jar` must already exist. Returns the loader's version JSON
/// (to be merged onto the vanilla version) and its raw JSON for caching.
pub fn install(data_root: &Path, mc: &str, installer: &Path, vanilla_jar: &Path, java: &Path) -> Result<(VersionFile, String)> {
    let libs = data_root.join("libraries");
    let mut z = zip::ZipArchive::new(std::fs::File::open(installer)?).map_err(|e| Error::Zip(e.to_string()))?;
    let read = |z: &mut zip::ZipArchive<std::fs::File>, name: &str| -> Result<String> {
        let mut f = z.by_name(name).map_err(|e| Error::Zip(format!("{name}: {e}")))?;
        let mut s = String::new();
        f.read_to_string(&mut s)?;
        Ok(s)
    };
    let profile = InstallProfile::parse(&read(&mut z, "install_profile.json")?)?;
    let vj = profile.json.clone().unwrap_or_else(|| "/version.json".into());
    let raw_version = read(&mut z, vj.trim_start_matches('/'))?;
    let version = VersionFile::parse(&raw_version)?;

    // Embedded maven repo -> libraries dir (never overwrite outside it).
    for i in 0..z.len() {
        let mut e = z.by_index(i).map_err(|e| Error::Zip(e.to_string()))?;
        if e.is_dir() {
            continue;
        }
        let Some(rel) = e.enclosed_name() else { continue };
        if let Ok(sub) = rel.strip_prefix("maven") {
            let dest = libs.join(sub);
            if let Some(p) = dest.parent() {
                std::fs::create_dir_all(p)?;
            }
            let mut buf = Vec::new();
            e.read_to_end(&mut buf)?;
            std::fs::write(dest, buf)?;
        }
    }
    drop(z);

    // Libraries the processors need.
    let env = crate::rules::Environment::current();
    for l in &profile.libraries {
        for f in l.files(&env)? {
            let dest = libs.join(&f.rel_path);
            if f.url.is_empty() {
                if dest.is_file() {
                    continue;
                }
                return Err(Error::NotFound(format!("library {} (not in installer and no url)", l.name)));
            }
            download::fetch(&f.url, &dest, f.sha1.as_deref())?;
        }
    }

    let tmp = data_root.join("loaders").join(".tmp");
    let ctx = Ctx { root: data_root, libraries: &libs, installer, minecraft_jar: vanilla_jar, mc_version: mc, data: &profile.data, tmp: &tmp };
    run_processors(&ctx, &profile, java)?;
    let _ = std::fs::remove_dir_all(&tmp);

    Ok((version, raw_version))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;

    fn ctx<'a>(data: &'a HashMap<String, DataEntry>, root: &'a Path, tmp: &'a Path, inst: &'a Path) -> Ctx<'a> {
        Ctx { root, libraries: Path::new("/L"), installer: inst, minecraft_jar: Path::new("/V/1.20.4.jar"), mc_version: "1.20.4", data, tmp }
    }

    #[test]
    fn urls() {
        assert_eq!(Flavor::Forge.installer_url("1.20.1", "47.2.0"), "https://maven.minecraftforge.net/net/minecraftforge/forge/1.20.1-47.2.0/forge-1.20.1-47.2.0-installer.jar");
        assert_eq!(Flavor::NeoForge.installer_url("1.20.4", "20.4.253"), "https://maven.neoforged.net/releases/net/neoforged/neoforge/20.4.253/neoforge-20.4.253-installer.jar");
        assert!(Flavor::NeoForge.installer_url("1.20.1", "47.1.106").contains("/net/neoforged/forge/1.20.1-47.1.106/"));
    }

    #[test]
    fn legacy_rejected() {
        assert!(InstallProfile::parse(r#"{"install":{},"versionInfo":{}}"#).is_err());
    }

    #[test]
    fn resolves_arg_forms() {
        let d = std::env::temp_dir().join(format!("elysium-forge-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        std::fs::create_dir_all(&d).unwrap();
        let inst = d.join("i.jar");
        {
            let mut w = zip::ZipWriter::new(std::fs::File::create(&inst).unwrap());
            w.start_file("data/client.lzma", zip::write::SimpleFileOptions::default()).unwrap();
            w.write_all(b"BIN").unwrap();
            w.finish().unwrap();
        }
        let data: HashMap<String, DataEntry> = serde_json::from_str(r#"{
          "MC_SLIM":{"client":"[net.minecraft:client:1.20.4-1:slim]","server":"x"},
          "BINPATCH":{"client":"/data/client.lzma"},
          "MCP":{"client":"'1.20.4-1'"}}"#).unwrap();
        let tmp = d.join("tmp");
        let c = ctx(&data, &d, &tmp, &inst);
        assert_eq!(resolve(&c, "{MC_SLIM}").unwrap(), "/L/net/minecraft/client/1.20.4-1/client-1.20.4-1-slim.jar");
        assert_eq!(resolve(&c, "{MCP}").unwrap(), "1.20.4-1");
        assert_eq!(resolve(&c, "{SIDE}").unwrap(), "client");
        assert_eq!(resolve(&c, "{MINECRAFT_JAR}").unwrap(), "/V/1.20.4.jar");
        assert_eq!(resolve(&c, "plain").unwrap(), "plain");
        assert_eq!(resolve(&c, "[a:b:1@txt]").unwrap(), "/L/a/b/1/b-1.txt");
        let bp = resolve(&c, "{BINPATCH}").unwrap();
        assert_eq!(std::fs::read(&bp).unwrap(), b"BIN");
        assert!(resolve(&c, "{NOPE}").is_err());
        assert_eq!(resolve(&c, "{ROOT}/run.sh").unwrap(), format!("{}/run.sh", d.display()));
    }

    #[test]
    fn sides_and_main_class() {
        let p: Processor = serde_json::from_str(r#"{"sides":["server"],"jar":"a:b:1","args":[]}"#).unwrap();
        assert!(!p.runs_on_client());
        let p: Processor = serde_json::from_str(r#"{"jar":"a:b:1"}"#).unwrap();
        assert!(p.runs_on_client());

        let d = std::env::temp_dir().join(format!("elysium-forge-mc-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        std::fs::create_dir_all(&d).unwrap();
        let jar = d.join("p.jar");
        {
            let mut w = zip::ZipWriter::new(std::fs::File::create(&jar).unwrap());
            w.start_file("META-INF/MANIFEST.MF", zip::write::SimpleFileOptions::default()).unwrap();
            w.write_all(b"Manifest-Version: 1.0\r\nMain-Class: net.x.Main\r\n").unwrap();
            w.finish().unwrap();
        }
        assert_eq!(main_class_of(&jar).unwrap(), "net.x.Main");
    }
}
