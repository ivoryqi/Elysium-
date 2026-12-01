//! Java discovery and version parsing.
use crate::{Error, Result};
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct JavaVersion {
    pub major: u32,
    pub full: String,
}

/// Parse the output of `java -version` (stderr). Handles `1.8.0_392` and `17.0.9` styles.
pub fn parse_version_output(out: &str) -> Result<JavaVersion> {
    for line in out.lines() {
        if let Some(start) = line.find('"') {
            if let Some(len) = line[start + 1..].find('"') {
                let full = &line[start + 1..start + 1 + len];
                return Ok(JavaVersion { major: major_of(full)?, full: full.to_string() });
            }
        }
    }
    Err(Error::BadJavaVersion(out.lines().next().unwrap_or("").to_string()))
}

fn major_of(full: &str) -> Result<u32> {
    let bad = || Error::BadJavaVersion(full.to_string());
    let mut it = full.split(|c| c == '.' || c == '_' || c == '-' || c == '+');
    let first: u32 = it.next().ok_or_else(bad)?.parse().map_err(|_| bad())?;
    if first == 1 {
        it.next().ok_or_else(bad)?.parse().map_err(|_| bad())
    } else {
        Ok(first)
    }
}

pub fn probe(java: &Path) -> Result<JavaVersion> {
    let out = Command::new(java).arg("-version").output()?;
    parse_version_output(&String::from_utf8_lossy(&out.stderr))
}

/// Candidate `java` executables from JAVA_HOME, PATH and common install dirs.
pub fn candidates() -> Vec<PathBuf> {
    let exe = if cfg!(windows) { "java.exe" } else { "java" };
    let mut c: Vec<PathBuf> = Vec::new();
    if let Some(h) = std::env::var_os("JAVA_HOME") {
        c.push(PathBuf::from(h).join("bin").join(exe));
    }
    if let Some(p) = std::env::var_os("PATH") {
        c.extend(std::env::split_paths(&p).map(|d| d.join(exe)));
    }
    for root in ["/usr/lib/jvm", "/usr/lib64/jvm", "/opt/java", "/Library/Java/JavaVirtualMachines"] {
        if let Ok(rd) = std::fs::read_dir(root) {
            for e in rd.flatten() {
                c.push(e.path().join("bin").join(exe));
            }
        }
    }
    let mut seen = Vec::new();
    c.retain(|p| p.is_file() && {
        let canon = std::fs::canonicalize(p).unwrap_or(p.clone());
        if seen.contains(&canon) { false } else { seen.push(canon); true }
    });
    c
}

pub fn detect() -> Vec<(PathBuf, JavaVersion)> {
    candidates().into_iter().filter_map(|p| probe(&p).ok().map(|v| (p, v))).collect()
}

/// Pick an install whose major matches `required` exactly, else the lowest one above it.
pub fn pick(found: &[(PathBuf, JavaVersion)], required: u32) -> Option<&(PathBuf, JavaVersion)> {
    found.iter().find(|(_, v)| v.major == required).or_else(|| {
        found.iter().filter(|(_, v)| v.major > required).min_by_key(|(_, v)| v.major)
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn old_style() {
        let o = "openjdk version \"1.8.0_392\"\nOpenJDK Runtime Environment";
        let v = parse_version_output(o).unwrap();
        assert_eq!((v.major, v.full.as_str()), (8, "1.8.0_392"));
    }
    #[test]
    fn new_style() {
        assert_eq!(parse_version_output("java version \"17.0.9\" 2023-10-17").unwrap().major, 17);
        assert_eq!(parse_version_output("openjdk version \"21\" 2023-09-19").unwrap().major, 21);
        assert_eq!(parse_version_output("openjdk version \"22-ea\" 2024-03-19").unwrap().major, 22);
    }
    #[test]
    fn java_25_and_picking_for_26x() {
        assert_eq!(parse_version_output("openjdk version \"25.0.1\" 2025-10-21").unwrap().major, 25);
        assert_eq!(parse_version_output("openjdk version \"25\" 2025-09-16").unwrap().major, 25);
        let mk = |m| (PathBuf::from(format!("/j{m}")), JavaVersion { major: m, full: m.to_string() });
        let f = vec![mk(17), mk(21)];
        assert!(pick(&f, 25).is_none()); // must report missing Java 25, not silently use 21
        let f = vec![mk(17), mk(25)];
        assert_eq!(pick(&f, 25).unwrap().1.major, 25);
    }
    #[test]
    fn garbage() {
        assert!(parse_version_output("command not found").is_err());
    }
    #[test]
    fn picking() {
        let mk = |m| (PathBuf::from(format!("/j{m}")), JavaVersion { major: m, full: m.to_string() });
        let f = vec![mk(8), mk(21), mk(17)];
        assert_eq!(pick(&f, 17).unwrap().1.major, 17);
        assert_eq!(pick(&f, 11).unwrap().1.major, 17);
        assert!(pick(&f, 25).is_none());
    }
    #[test]
    fn detect_does_not_panic() {
        let _ = detect();
    }
}
