//! Toolkit-independent core for prism-rs. No GUI code lives here.
pub mod instance;
pub mod java;
pub mod launch;
pub mod manifest;
pub mod maven;
pub mod rules;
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
}
pub type Result<T> = std::result::Result<T, Error>;
