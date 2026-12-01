//! Gradle-style specifier `group:artifact:version[:classifier][@ext]`.
use crate::{Error, Result};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Coordinate {
    pub group: String,
    pub artifact: String,
    pub version: String,
    pub classifier: Option<String>,
    pub extension: String,
}

impl Coordinate {
    pub fn parse(s: &str) -> Result<Self> {
        let bad = || Error::BadCoordinate(s.to_string());
        let (main, ext) = match s.split_once('@') {
            Some((m, e)) if !e.is_empty() => (m, e.to_string()),
            Some(_) => return Err(bad()),
            None => (s, "jar".to_string()),
        };
        let parts: Vec<&str> = main.split(':').collect();
        if !(3..=4).contains(&parts.len()) || parts.iter().any(|p| p.is_empty()) {
            return Err(bad());
        }
        Ok(Coordinate {
            group: parts[0].into(),
            artifact: parts[1].into(),
            version: parts[2].into(),
            classifier: parts.get(3).map(|c| c.to_string()),
            extension: ext,
        })
    }

    pub fn with_classifier(&self, c: &str) -> Self {
        let mut n = self.clone();
        n.classifier = Some(c.to_string());
        n
    }

    pub fn file_name(&self) -> String {
        match &self.classifier {
            Some(c) => format!("{}-{}-{}.{}", self.artifact, self.version, c, self.extension),
            None => format!("{}-{}.{}", self.artifact, self.version, self.extension),
        }
    }

    /// Relative repository path, e.g. `org/ow2/asm/asm/9.3/asm-9.3.jar`.
    pub fn path(&self) -> String {
        format!(
            "{}/{}/{}/{}",
            self.group.replace('.', "/"),
            self.artifact,
            self.version,
            self.file_name()
        )
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn plain() {
        let c = Coordinate::parse("org.ow2.asm:asm:9.3").unwrap();
        assert_eq!(c.path(), "org/ow2/asm/asm/9.3/asm-9.3.jar");
    }
    #[test]
    fn classifier_and_ext() {
        let c = Coordinate::parse("net.minecraftforge:forge:1.20.1-47.2.0:installer@zip").unwrap();
        assert_eq!(
            c.path(),
            "net/minecraftforge/forge/1.20.1-47.2.0/forge-1.20.1-47.2.0-installer.zip"
        );
    }
    #[test]
    fn natives_classifier() {
        let c = Coordinate::parse("org.lwjgl:lwjgl:3.3.1").unwrap().with_classifier("natives-linux");
        assert_eq!(c.file_name(), "lwjgl-3.3.1-natives-linux.jar");
    }
    #[test]
    fn rejects_bad() {
        assert!(Coordinate::parse("a:b").is_err());
        assert!(Coordinate::parse("a::c").is_err());
        assert!(Coordinate::parse("a:b:c@").is_err());
        assert!(Coordinate::parse("a:b:c:d:e").is_err());
    }
}
