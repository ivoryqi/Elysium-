//! Mojang version JSON: libraries, arguments, classpath.
use crate::maven::Coordinate;
use crate::rules::{allowed, Environment, Rule};
use crate::Result;
use serde::Deserialize;
use std::collections::HashMap;
use std::path::{Path, PathBuf};

#[derive(Debug, Clone, Deserialize)]
pub struct Artifact {
    pub path: Option<String>,
    pub sha1: Option<String>,
    pub size: Option<u64>,
    pub url: Option<String>,
}

#[derive(Debug, Clone, Deserialize, Default)]
pub struct LibDownloads {
    pub artifact: Option<Artifact>,
    pub classifiers: Option<HashMap<String, Artifact>>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct Library {
    pub name: String,
    #[serde(default)]
    pub downloads: LibDownloads,
    #[serde(default)]
    pub rules: Vec<Rule>,
    pub natives: Option<HashMap<String, String>>,
    /// Maven repo base for libraries without `downloads` (Forge/Fabric style).
    pub url: Option<String>,
}

impl Library {
    pub fn applies(&self, env: &Environment) -> bool {
        allowed(&self.rules, env)
    }

    /// Native classifier for this env, e.g. `natives-linux`, if the library declares one.
    pub fn native_classifier(&self, env: &Environment) -> Option<String> {
        let c = self.natives.as_ref()?.get(&env.os_name)?;
        let arch = if env.os_arch.contains("64") { "64" } else { "32" };
        Some(c.replace("${arch}", arch))
    }

    pub fn coordinate(&self) -> Result<Coordinate> {
        Coordinate::parse(&self.name)
    }

    /// Relative path of the main jar inside the libraries dir.
    pub fn jar_path(&self) -> Result<String> {
        if let Some(p) = self.downloads.artifact.as_ref().and_then(|a| a.path.clone()) {
            return Ok(p);
        }
        Ok(self.coordinate()?.path())
    }
}

#[derive(Debug, Clone, Deserialize)]
#[serde(untagged)]
pub enum ArgValue {
    One(String),
    Many(Vec<String>),
}

#[derive(Debug, Clone, Deserialize)]
#[serde(untagged)]
pub enum Argument {
    Plain(String),
    Ruled { rules: Vec<Rule>, value: ArgValue },
}

impl Argument {
    pub fn resolve(&self, env: &Environment) -> Vec<String> {
        match self {
            Argument::Plain(s) => vec![s.clone()],
            Argument::Ruled { rules, value } if allowed(rules, env) => match value {
                ArgValue::One(s) => vec![s.clone()],
                ArgValue::Many(v) => v.clone(),
            },
            _ => vec![],
        }
    }
}

#[derive(Debug, Clone, Deserialize, Default)]
pub struct Arguments {
    #[serde(default)]
    pub game: Vec<Argument>,
    #[serde(default)]
    pub jvm: Vec<Argument>,
}

#[derive(Debug, Clone, Deserialize)]
pub struct AssetIndexRef {
    pub id: String,
    pub sha1: Option<String>,
    pub url: Option<String>,
}

#[derive(Debug, Clone, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct JavaVersionReq {
    pub major_version: u32,
}

#[derive(Debug, Clone, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct VersionFile {
    pub id: String,
    pub main_class: String,
    pub arguments: Option<Arguments>,
    pub minecraft_arguments: Option<String>,
    #[serde(default)]
    pub libraries: Vec<Library>,
    pub asset_index: Option<AssetIndexRef>,
    pub assets: Option<String>,
    pub java_version: Option<JavaVersionReq>,
    #[serde(rename = "type")]
    pub kind: Option<String>,
}

impl VersionFile {
    pub fn parse(json: &str) -> Result<Self> {
        Ok(serde_json::from_str(json)?)
    }

    pub fn required_java_major(&self) -> u32 {
        self.java_version.as_ref().map(|j| j.major_version).unwrap_or(8)
    }

    pub fn asset_index_id(&self) -> String {
        self.asset_index.as_ref().map(|a| a.id.clone()).or(self.assets.clone()).unwrap_or_else(|| "legacy".into())
    }

    /// Jar paths (relative to libraries dir) that go on the classpath. Native-only entries are skipped.
    pub fn classpath_entries(&self, env: &Environment) -> Result<Vec<String>> {
        let mut out = Vec::new();
        for l in self.libraries.iter().filter(|l| l.applies(env)) {
            if l.natives.is_some() && l.downloads.artifact.is_none() {
                continue;
            }
            let p = l.jar_path()?;
            if !out.contains(&p) {
                out.push(p);
            }
        }
        Ok(out)
    }

    pub fn classpath(&self, env: &Environment, libs_dir: &Path, client_jar: &Path) -> Result<String> {
        let sep = if env.os_name == "windows" { ";" } else { ":" };
        let mut parts: Vec<String> = self
            .classpath_entries(env)?
            .into_iter()
            .map(|p| libs_dir.join(p).to_string_lossy().into_owned())
            .collect();
        parts.push(client_jar.to_string_lossy().into_owned());
        Ok(parts.join(sep))
    }

    /// Paths of native jars to extract for this env: (relative path, url if known).
    pub fn native_jars(&self, env: &Environment) -> Vec<(PathBuf, Option<String>)> {
        let mut v = Vec::new();
        for l in self.libraries.iter().filter(|l| l.applies(env)) {
            let Some(cls) = l.native_classifier(env) else { continue };
            if let Some(a) = l.downloads.classifiers.as_ref().and_then(|c| c.get(&cls)) {
                if let Some(p) = &a.path {
                    v.push((PathBuf::from(p), a.url.clone()));
                }
            }
        }
        v
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn env() -> Environment {
        Environment { os_name: "linux".into(), os_arch: "x86_64".into(), features: HashMap::new() }
    }
    const MODERN: &str = r#"{
      "id":"1.20.1","type":"release","mainClass":"net.minecraft.client.main.Main",
      "javaVersion":{"component":"java-runtime-gamma","majorVersion":17},
      "assetIndex":{"id":"5","sha1":"x","url":"https://x"},
      "arguments":{
        "game":["--username","${auth_player_name}",{"rules":[{"action":"allow","features":{"is_demo_user":true}}],"value":"--demo"}],
        "jvm":[{"rules":[{"action":"allow","os":{"name":"osx"}}],"value":["-XstartOnFirstThread"]},"-cp","${classpath}"]},
      "libraries":[
        {"name":"com.mojang:logging:1.1.1","downloads":{"artifact":{"path":"com/mojang/logging/1.1.1/logging-1.1.1.jar","sha1":"a","size":1,"url":"https://libraries.minecraft.net/com/mojang/logging/1.1.1/logging-1.1.1.jar"}}},
        {"name":"org.lwjgl:lwjgl:3.3.1","downloads":{"artifact":{"path":"org/lwjgl/lwjgl/3.3.1/lwjgl-3.3.1.jar","url":"u"}},"rules":[{"action":"allow"},{"action":"disallow","os":{"name":"windows"}}]},
        {"name":"win:only:1","downloads":{"artifact":{"path":"win/only/1/only-1.jar","url":"u"}},"rules":[{"action":"allow","os":{"name":"windows"}}]}
      ]}"#;
    const OLD: &str = r#"{
      "id":"1.7.10","mainClass":"net.minecraft.client.main.Main",
      "minecraftArguments":"--username ${auth_player_name} --version ${version_name}",
      "assets":"1.7.10",
      "libraries":[{"name":"org.lwjgl.lwjgl:lwjgl-platform:2.9.4-nightly-20150209",
        "natives":{"linux":"natives-linux","windows":"natives-windows"},
        "downloads":{"classifiers":{"natives-linux":{"path":"org/lwjgl/lwjgl/lwjgl-platform/2.9.4-nightly-20150209/lwjgl-platform-2.9.4-nightly-20150209-natives-linux.jar","url":"u"}}}},
        {"name":"net.fabricmc:intermediary:1.20.1","url":"https://maven.fabricmc.net/"}]}"#;

    #[test]
    fn modern_classpath_filters_rules() {
        let v = VersionFile::parse(MODERN).unwrap();
        assert_eq!(v.required_java_major(), 17);
        assert_eq!(v.asset_index_id(), "5");
        let e = v.classpath_entries(&env()).unwrap();
        assert_eq!(e, vec!["com/mojang/logging/1.1.1/logging-1.1.1.jar", "org/lwjgl/lwjgl/3.3.1/lwjgl-3.3.1.jar"]);
        let win = Environment { os_name: "windows".into(), ..env() };
        let e = v.classpath_entries(&win).unwrap();
        assert!(e.iter().any(|p| p.starts_with("win/only")));
        assert!(!e.iter().any(|p| p.contains("lwjgl-3.3.1")));
    }
    #[test]
    fn modern_arguments_resolve() {
        let v = VersionFile::parse(MODERN).unwrap();
        let a = v.arguments.unwrap();
        let g: Vec<String> = a.game.iter().flat_map(|x| x.resolve(&env())).collect();
        assert_eq!(g, vec!["--username", "${auth_player_name}"]);
        let j: Vec<String> = a.jvm.iter().flat_map(|x| x.resolve(&env())).collect();
        assert_eq!(j, vec!["-cp", "${classpath}"]);
        let demo = env().with_feature("is_demo_user", true);
        assert!(a.game.iter().flat_map(|x| x.resolve(&demo)).any(|s| s == "--demo"));
    }
    #[test]
    fn legacy_natives_and_maven_fallback() {
        let v = VersionFile::parse(OLD).unwrap();
        assert_eq!(v.required_java_major(), 8);
        assert_eq!(v.asset_index_id(), "1.7.10");
        let n = v.native_jars(&env());
        assert_eq!(n.len(), 1);
        assert!(n[0].0.to_string_lossy().ends_with("natives-linux.jar"));
        let e = v.classpath_entries(&env()).unwrap();
        assert_eq!(e, vec!["net/fabricmc/intermediary/1.20.1/intermediary-1.20.1.jar"]);
    }
    #[test]
    fn classpath_string() {
        let v = VersionFile::parse(MODERN).unwrap();
        let cp = v.classpath(&env(), Path::new("/l"), Path::new("/c/client.jar")).unwrap();
        assert_eq!(cp, "/l/com/mojang/logging/1.1.1/logging-1.1.1.jar:/l/org/lwjgl/lwjgl/3.3.1/lwjgl-3.3.1.jar:/c/client.jar");
    }
}
