//! Mojang rule evaluation.
use serde::Deserialize;
use std::collections::HashMap;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Environment {
    pub os_name: String, // "linux" | "windows" | "osx"
    pub os_arch: String, // "x86" | "x86_64" | "arm64" ...
    pub features: HashMap<String, bool>,
}

impl Environment {
    pub fn current() -> Self {
        let os_name = match std::env::consts::OS {
            "macos" => "osx",
            o => o,
        };
        let os_arch = match std::env::consts::ARCH {
            "x86_64" => "x86_64",
            "x86" => "x86",
            "aarch64" => "arm64",
            o => o,
        };
        Environment { os_name: os_name.into(), os_arch: os_arch.into(), features: HashMap::new() }
    }
    pub fn with_feature(mut self, k: &str, v: bool) -> Self {
        self.features.insert(k.into(), v);
        self
    }
}

#[derive(Debug, Clone, Deserialize, Default)]
pub struct OsRule {
    pub name: Option<String>,
    pub arch: Option<String>,
    // `version` (regex) is intentionally not evaluated yet.
}

#[derive(Debug, Clone, Deserialize)]
pub struct Rule {
    pub action: String,
    pub os: Option<OsRule>,
    pub features: Option<HashMap<String, bool>>,
}

impl Rule {
    fn matches(&self, env: &Environment) -> bool {
        if let Some(os) = &self.os {
            if let Some(n) = &os.name {
                if n != &env.os_name {
                    return false;
                }
            }
            if let Some(a) = &os.arch {
                if a != &env.os_arch {
                    return false;
                }
            }
        }
        if let Some(f) = &self.features {
            for (k, want) in f {
                if env.features.get(k).copied().unwrap_or(false) != *want {
                    return false;
                }
            }
        }
        true
    }
}

/// Empty rule list allows. Otherwise the last matching rule decides; no match disallows.
pub fn allowed(rules: &[Rule], env: &Environment) -> bool {
    if rules.is_empty() {
        return true;
    }
    let mut result = false;
    for r in rules {
        if r.matches(env) {
            result = r.action == "allow";
        }
    }
    result
}

#[cfg(test)]
mod tests {
    use super::*;
    fn rules(j: &str) -> Vec<Rule> {
        serde_json::from_str(j).unwrap()
    }
    fn env(os: &str) -> Environment {
        Environment { os_name: os.into(), os_arch: "x86_64".into(), features: HashMap::new() }
    }
    #[test]
    fn empty_allows() {
        assert!(allowed(&[], &env("linux")));
    }
    #[test]
    fn allow_all_then_disallow_osx() {
        let r = rules(r#"[{"action":"allow"},{"action":"disallow","os":{"name":"osx"}}]"#);
        assert!(allowed(&r, &env("linux")));
        assert!(!allowed(&r, &env("osx")));
    }
    #[test]
    fn only_windows() {
        let r = rules(r#"[{"action":"allow","os":{"name":"windows"}}]"#);
        assert!(!allowed(&r, &env("linux")));
        assert!(allowed(&r, &env("windows")));
    }
    #[test]
    fn feature_gate() {
        let r = rules(r#"[{"action":"allow","features":{"is_demo_user":true}}]"#);
        assert!(!allowed(&r, &env("linux")));
        assert!(allowed(&r, &env("linux").with_feature("is_demo_user", true)));
    }
    #[test]
    fn arch_gate() {
        let r = rules(r#"[{"action":"allow","os":{"arch":"x86"}}]"#);
        assert!(!allowed(&r, &env("linux")));
    }
}
