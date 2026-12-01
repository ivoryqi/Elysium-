//! Extract native libraries from jars into the natives directory.
use crate::{Error, Result};
use std::io::Read;
use std::path::Path;

/// Extract all files from `jar` into `out_dir`, skipping `META-INF/` and directories.
/// Rejects entries that would escape `out_dir`. Returns the file names written.
pub fn extract(jar: &Path, out_dir: &Path) -> Result<Vec<String>> {
    let f = std::fs::File::open(jar)?;
    let mut z = zip::ZipArchive::new(f).map_err(|e| Error::Zip(e.to_string()))?;
    std::fs::create_dir_all(out_dir)?;
    let mut written = Vec::new();
    for i in 0..z.len() {
        let mut e = z.by_index(i).map_err(|e| Error::Zip(e.to_string()))?;
        if e.is_dir() {
            continue;
        }
        let Some(rel) = e.enclosed_name() else {
            return Err(Error::Zip(format!("unsafe entry path: {}", e.name())));
        };
        if rel.starts_with("META-INF") {
            continue;
        }
        let dest = out_dir.join(&rel);
        if let Some(p) = dest.parent() {
            std::fs::create_dir_all(p)?;
        }
        let mut buf = Vec::new();
        e.read_to_end(&mut buf)?;
        std::fs::write(&dest, buf)?;
        written.push(rel.to_string_lossy().into_owned());
    }
    Ok(written)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;
    fn make_jar(path: &Path, files: &[(&str, &[u8])]) {
        let mut w = zip::ZipWriter::new(std::fs::File::create(path).unwrap());
        let o = zip::write::SimpleFileOptions::default();
        for (n, b) in files {
            w.start_file(*n, o).unwrap();
            w.write_all(b).unwrap();
        }
        w.finish().unwrap();
    }
    #[test]
    fn extracts_and_skips_meta_inf() {
        let d = std::env::temp_dir().join(format!("elysium-nat-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        std::fs::create_dir_all(&d).unwrap();
        let jar = d.join("n.jar");
        make_jar(&jar, &[("liblwjgl.so", b"ELF"), ("META-INF/MANIFEST.MF", b"m"), ("sub/x.so", b"y")]);
        let out = d.join("natives");
        let mut w = extract(&jar, &out).unwrap();
        w.sort();
        assert_eq!(w, vec!["liblwjgl.so", "sub/x.so"]);
        assert_eq!(std::fs::read(out.join("liblwjgl.so")).unwrap(), b"ELF");
        assert!(!out.join("META-INF").exists());
    }
    #[test]
    fn rejects_path_traversal() {
        let d = std::env::temp_dir().join(format!("elysium-nat2-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        std::fs::create_dir_all(&d).unwrap();
        let jar = d.join("evil.jar");
        make_jar(&jar, &[("../evil.so", b"x")]);
        assert!(extract(&jar, &d.join("out")).is_err());
        assert!(!d.join("evil.so").exists());
    }
}
