//! Account store: a JSON file holding Minecraft accounts and their refresh tokens.
//!
//! SECURITY NOTE: tokens are stored in PLAINTEXT in this file. On Unix the file is created with
//! mode 0600, but it is not encrypted. Moving this to the OS keyring is future work.
use crate::Result;
use serde::{Deserialize, Serialize};
use std::path::Path;

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq)]
pub struct Account {
    pub uuid: String,
    pub name: String,
    pub mc_access_token: String,
    /// Unix seconds when `mc_access_token` expires.
    pub mc_expires_at: u64,
    pub msa_refresh_token: Option<String>,
}

impl Account {
    pub fn is_expired(&self, now: u64) -> bool {
        now + 60 >= self.mc_expires_at
    }
}

#[derive(Debug, Clone, Default, Serialize, Deserialize, PartialEq, Eq)]
pub struct AccountStore {
    pub accounts: Vec<Account>,
    pub selected: Option<String>,
}

impl AccountStore {
    pub fn load(path: &Path) -> Result<Self> {
        match std::fs::read_to_string(path) {
            Ok(s) => Ok(serde_json::from_str(&s)?),
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Self::default()),
            Err(e) => Err(e.into()),
        }
    }

    pub fn save(&self, path: &Path) -> Result<()> {
        if let Some(p) = path.parent() {
            std::fs::create_dir_all(p)?;
        }
        let tmp = path.with_extension("tmp");
        #[cfg(unix)]
        {
            use std::os::unix::fs::OpenOptionsExt;
            use std::io::Write;
            let mut f = std::fs::OpenOptions::new().write(true).create(true).truncate(true).mode(0o600).open(&tmp)?;
            f.write_all(serde_json::to_string_pretty(self)?.as_bytes())?;
        }
        #[cfg(not(unix))]
        std::fs::write(&tmp, serde_json::to_string_pretty(self)?)?;
        std::fs::rename(&tmp, path)?;
        Ok(())
    }

    /// Insert or replace by uuid. The first account added becomes selected.
    pub fn upsert(&mut self, a: Account) {
        if self.selected.is_none() {
            self.selected = Some(a.uuid.clone());
        }
        match self.accounts.iter_mut().find(|x| x.uuid == a.uuid) {
            Some(x) => *x = a,
            None => self.accounts.push(a),
        }
    }

    pub fn remove(&mut self, uuid: &str) {
        self.accounts.retain(|a| a.uuid != uuid);
        if self.selected.as_deref() == Some(uuid) {
            self.selected = self.accounts.first().map(|a| a.uuid.clone());
        }
    }

    pub fn selected(&self) -> Option<&Account> {
        let s = self.selected.as_deref()?;
        self.accounts.iter().find(|a| a.uuid == s)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn acc(u: &str) -> Account {
        Account { uuid: u.into(), name: format!("n{u}"), mc_access_token: "t".into(), mc_expires_at: 1000, msa_refresh_token: Some("r".into()) }
    }
    #[test]
    fn upsert_select_remove() {
        let mut s = AccountStore::default();
        s.upsert(acc("a"));
        s.upsert(acc("b"));
        assert_eq!(s.selected().unwrap().uuid, "a");
        let mut a2 = acc("a");
        a2.name = "renamed".into();
        s.upsert(a2);
        assert_eq!(s.accounts.len(), 2);
        assert_eq!(s.selected().unwrap().name, "renamed");
        s.remove("a");
        assert_eq!(s.selected().unwrap().uuid, "b");
    }
    #[test]
    fn expiry() {
        assert!(acc("a").is_expired(950));
        assert!(!acc("a").is_expired(100));
    }
    #[test]
    fn save_load_roundtrip_and_mode() {
        let p = std::env::temp_dir().join(format!("elysium-acc-{}", std::process::id())).join("accounts.json");
        let _ = std::fs::remove_file(&p);
        assert_eq!(AccountStore::load(&p).unwrap(), AccountStore::default());
        let mut s = AccountStore::default();
        s.upsert(acc("a"));
        s.save(&p).unwrap();
        assert_eq!(AccountStore::load(&p).unwrap(), s);
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            assert_eq!(std::fs::metadata(&p).unwrap().permissions().mode() & 0o777, 0o600);
        }
    }
}
