//! Blocking, SHA1-verified file download.
use crate::{Error, Result};
use sha1::{Digest, Sha1};
use std::io::{Read, Write};
use std::path::Path;

pub fn sha1_hex(bytes: &[u8]) -> String {
    let mut h = Sha1::new();
    h.update(bytes);
    h.finalize().iter().map(|b| format!("{b:02x}")).collect()
}

pub fn sha1_file(path: &Path) -> Result<String> {
    let mut f = std::fs::File::open(path)?;
    let mut h = Sha1::new();
    let mut buf = [0u8; 65536];
    loop {
        let n = f.read(&mut buf)?;
        if n == 0 {
            break;
        }
        h.update(&buf[..n]);
    }
    Ok(h.finalize().iter().map(|b| format!("{b:02x}")).collect())
}

/// True if `dest` exists and matches `sha1` (when given).
pub fn is_valid(dest: &Path, sha1: Option<&str>) -> bool {
    match (dest.is_file(), sha1) {
        (false, _) => false,
        (true, None) => true,
        (true, Some(s)) => sha1_file(dest).map(|a| a.eq_ignore_ascii_case(s)).unwrap_or(false),
    }
}

/// Download `url` to `dest` unless a valid copy is already there.
/// Writes to `dest.part` and renames only after the hash matches.
/// Returns true if a download happened.
pub fn fetch(url: &str, dest: &Path, sha1: Option<&str>) -> Result<bool> {
    if is_valid(dest, sha1) {
        return Ok(false);
    }
    if let Some(parent) = dest.parent() {
        std::fs::create_dir_all(parent)?;
    }
    let resp = ureq::get(url).call().map_err(|e| Error::Http(format!("{url}: {e}")))?;
    let mut body = Vec::new();
    resp.into_reader().read_to_end(&mut body)?;
    if let Some(expected) = sha1 {
        let actual = sha1_hex(&body);
        if !actual.eq_ignore_ascii_case(expected) {
            return Err(Error::Sha1Mismatch { path: dest.display().to_string(), expected: expected.into(), actual });
        }
    }
    let mut part = dest.as_os_str().to_owned();
    part.push(".part");
    let part = std::path::PathBuf::from(part);
    std::fs::File::create(&part)?.write_all(&body)?;
    std::fs::rename(&part, dest)?;
    Ok(true)
}

#[cfg(test)]
pub(crate) mod testserver {
    use std::io::{Read, Write};
    use std::net::TcpListener;
    /// Serves `body` for every request, `n` times. Returns base URL.
    pub fn serve(body: Vec<u8>, n: usize) -> String {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        std::thread::spawn(move || {
            for _ in 0..n {
                let Ok((mut s, _)) = l.accept() else { return };
                let mut buf = [0u8; 2048];
                let _ = s.read(&mut buf);
                let _ = write!(s, "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n", body.len());
                let _ = s.write_all(&body);
            }
        });
        format!("http://{addr}")
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn tmp(name: &str) -> std::path::PathBuf {
        let d = std::env::temp_dir().join(format!("elysium-dl-{}-{name}", std::process::id()));
        let _ = std::fs::remove_dir_all(&d);
        d
    }
    #[test]
    fn known_sha1() {
        assert_eq!(sha1_hex(b"abc"), "a9993e364706816aba3e25717850c26c9cd0d89d");
    }
    #[test]
    fn downloads_verifies_and_skips() {
        let url = testserver::serve(b"abc".to_vec(), 1);
        let dest = tmp("ok").join("sub/f.bin");
        assert!(fetch(&url, &dest, Some("a9993e364706816aba3e25717850c26c9cd0d89d")).unwrap());
        assert_eq!(std::fs::read(&dest).unwrap(), b"abc");
        // second call must not hit the (now closed) server
        assert!(!fetch(&url, &dest, Some("a9993e364706816aba3e25717850c26c9cd0d89d")).unwrap());
    }
    #[test]
    fn rejects_bad_hash_and_leaves_no_file() {
        let url = testserver::serve(b"abc".to_vec(), 1);
        let dest = tmp("bad").join("f.bin");
        let e = fetch(&url, &dest, Some("0000000000000000000000000000000000000000")).unwrap_err();
        assert!(matches!(e, Error::Sha1Mismatch { .. }));
        assert!(!dest.exists());
        assert!(!dest.with_extension("bin.part").exists());
    }
    #[test]
    fn redownloads_corrupt_file() {
        let url = testserver::serve(b"abc".to_vec(), 1);
        let dest = tmp("corrupt").join("f.bin");
        std::fs::create_dir_all(dest.parent().unwrap()).unwrap();
        std::fs::write(&dest, b"xxx").unwrap();
        assert!(fetch(&url, &dest, Some("a9993e364706816aba3e25717850c26c9cd0d89d")).unwrap());
        assert_eq!(std::fs::read(&dest).unwrap(), b"abc");
    }
}
