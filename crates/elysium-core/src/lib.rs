//! Toolkit-independent core for elysium. No GUI code lives here.
pub mod accounts;
pub mod assets;
pub mod auth;
pub mod download;
pub mod install;
pub mod forge;
pub mod instance;
pub mod java;
pub mod launch;
pub mod manifest;
pub mod loaders;
pub mod modrinth;
pub mod mods;
pub mod mrpack;
pub mod maven;
pub mod natives;
pub mod rules;
pub mod runner;
pub mod version;

#[derive(Debug, thiserror::Error)]
pub enum Error {
    #[error("invalid maven coordinate: {0}")]
    BadCoordinate(String),
    #[error("json: {0}")]
    Json(#[from] serde_json::Error),
    #[error("io: {0}")]
    Io(#[from] std::io::Error),
    #[error("unparseable java version: {0}")]
    BadJavaVersion(String),
    #[error("not found: {0}")]
    NotFound(String),
    #[error("http: {0}")]
    Http(String),
    #[error("sha1 mismatch for {path}: expected {expected}, got {actual}")]
    Sha1Mismatch { path: String, expected: String, actual: String },
    #[error("zip: {0}")]
    Zip(String),
}
pub type Result<T> = std::result::Result<T, Error>;
