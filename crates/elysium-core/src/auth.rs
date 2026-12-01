//! Microsoft -> Xbox Live -> XSTS -> Minecraft services login.
//! Endpoints are configurable so the flow can be tested against a local server.
//! The endpoint shapes are written from knowledge of the public flow and have NOT been
//! verified against the live services.
use crate::{Error, Result};
use serde::Deserialize;
use serde_json::json;

#[derive(Debug, Clone)]
pub struct Endpoints {
    pub device_code: String,
    pub token: String,
    pub xbl: String,
    pub xsts: String,
    pub mc_login: String,
    pub mc_profile: String,
}

impl Endpoints {
    pub fn live() -> Self {
        Endpoints {
            device_code: "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode".into(),
            token: "https://login.microsoftonline.com/consumers/oauth2/v2.0/token".into(),
            xbl: "https://user.auth.xboxlive.com/user/authenticate".into(),
            xsts: "https://xsts.auth.xboxlive.com/xsts/authorize".into(),
            mc_login: "https://api.minecraftservices.com/authentication/login_with_xbox".into(),
            mc_profile: "https://api.minecraftservices.com/minecraft/profile".into(),
        }
    }
    pub fn with_base(base: &str) -> Self {
        let b = |p: &str| format!("{base}{p}");
        Endpoints {
            device_code: b("/devicecode"), token: b("/token"), xbl: b("/xbl"),
            xsts: b("/xsts"), mc_login: b("/mclogin"), mc_profile: b("/profile"),
        }
    }
}

#[derive(Debug, Clone, Deserialize)]
pub struct DeviceCode {
    pub device_code: String,
    pub user_code: String,
    pub verification_uri: String,
    pub expires_in: u64,
    pub interval: Option<u64>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MsaTokens {
    pub access_token: String,
    pub refresh_token: Option<String>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Poll {
    Pending,
    SlowDown,
    Done(MsaTokens),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct McAccount {
    pub access_token: String,
    pub expires_in: u64,
    pub uuid: String,
    pub name: String,
}

const SCOPE: &str = "XboxLive.signin offline_access";

fn http(e: ureq::Error) -> Error {
    match e {
        ureq::Error::Status(c, r) => Error::Http(format!("status {c}: {}", r.into_string().unwrap_or_default())),
        o => Error::Http(o.to_string()),
    }
}

pub fn start_device_flow(ep: &Endpoints, client_id: &str) -> Result<DeviceCode> {
    let r = ureq::post(&ep.device_code)
        .send_form(&[("client_id", client_id), ("scope", SCOPE)])
        .map_err(http)?;
    Ok(r.into_json()?)
}

#[derive(Deserialize)]
struct TokenResp {
    access_token: Option<String>,
    refresh_token: Option<String>,
    error: Option<String>,
}

fn token_request(ep: &Endpoints, form: &[(&str, &str)]) -> Result<TokenResp> {
    match ureq::post(&ep.token).send_form(form) {
        Ok(r) => Ok(r.into_json()?),
        // OAuth errors (authorization_pending etc.) come back as 400 with a JSON body.
        Err(ureq::Error::Status(_, r)) => Ok(r.into_json()?),
        Err(e) => Err(http(e)),
    }
}

pub fn poll_device_flow(ep: &Endpoints, client_id: &str, device_code: &str) -> Result<Poll> {
    let t = token_request(ep, &[
        ("grant_type", "urn:ietf:params:oauth:grant-type:device_code"),
        ("client_id", client_id),
        ("device_code", device_code),
    ])?;
    match (t.access_token, t.error.as_deref()) {
        (Some(a), _) => Ok(Poll::Done(MsaTokens { access_token: a, refresh_token: t.refresh_token })),
        (None, Some("authorization_pending")) => Ok(Poll::Pending),
        (None, Some("slow_down")) => Ok(Poll::SlowDown),
        (None, e) => Err(Error::Http(format!("device flow failed: {}", e.unwrap_or("no token")))),
    }
}

pub fn refresh(ep: &Endpoints, client_id: &str, refresh_token: &str) -> Result<MsaTokens> {
    let t = token_request(ep, &[
        ("grant_type", "refresh_token"),
        ("client_id", client_id),
        ("refresh_token", refresh_token),
        ("scope", SCOPE),
    ])?;
    match t.access_token {
        Some(a) => Ok(MsaTokens { access_token: a, refresh_token: t.refresh_token.or(Some(refresh_token.into())) }),
        None => Err(Error::Http(format!("refresh failed: {}", t.error.unwrap_or_default()))),
    }
}

#[derive(Deserialize)]
struct XboxResp {
    #[serde(rename = "Token")]
    token: String,
    #[serde(rename = "DisplayClaims")]
    claims: XboxClaims,
}
#[derive(Deserialize)]
struct XboxClaims {
    xui: Vec<XuiEntry>,
}
#[derive(Deserialize)]
struct XuiEntry {
    uhs: String,
}

pub fn xsts_error_message(code: u64) -> &'static str {
    match code {
        2148916233 => "This Microsoft account has no Xbox account. Create one at xbox.com first.",
        2148916235 => "Xbox Live is not available in this account's country/region.",
        2148916238 => "This is a child account. An adult must add it to a Microsoft family.",
        _ => "Xbox authorization was refused.",
    }
}

fn xbox_post(url: &str, body: serde_json::Value) -> Result<XboxResp> {
    match ureq::post(url).set("Accept", "application/json").send_json(body) {
        Ok(r) => Ok(r.into_json()?),
        Err(ureq::Error::Status(_, r)) => {
            let v: serde_json::Value = r.into_json().unwrap_or_default();
            match v.get("XErr").and_then(|x| x.as_u64()) {
                Some(c) => Err(Error::Http(xsts_error_message(c).into())),
                None => Err(Error::Http("Xbox request failed".into())),
            }
        }
        Err(e) => Err(http(e)),
    }
}

/// MSA access token -> Minecraft account (token + profile).
pub fn minecraft_login(ep: &Endpoints, msa_access_token: &str) -> Result<McAccount> {
    let xbl = xbox_post(&ep.xbl, json!({
        "Properties": {"AuthMethod": "RPS", "SiteName": "user.auth.xboxlive.com", "RpsTicket": format!("d={msa_access_token}")},
        "RelyingParty": "http://auth.xboxlive.com", "TokenType": "JWT"
    }))?;
    let xsts = xbox_post(&ep.xsts, json!({
        "Properties": {"SandboxId": "RETAIL", "UserTokens": [xbl.token]},
        "RelyingParty": "rp://api.minecraftservices.com/", "TokenType": "JWT"
    }))?;
    let uhs = xsts.claims.xui.first().ok_or_else(|| Error::Http("XSTS reply had no user hash".into()))?.uhs.clone();
    let login: serde_json::Value = ureq::post(&ep.mc_login)
        .send_json(json!({"identityToken": format!("XBL3.0 x={uhs};{}", xsts.token)}))
        .map_err(http)?
        .into_json()?;
    let access_token = login["access_token"].as_str().ok_or_else(|| Error::Http("no minecraft access_token".into()))?.to_string();
    let expires_in = login["expires_in"].as_u64().unwrap_or(86400);
    let p = match ureq::get(&ep.mc_profile).set("Authorization", &format!("Bearer {access_token}")).call() {
        Ok(r) => r.into_json::<serde_json::Value>()?,
        Err(ureq::Error::Status(404, _)) => return Err(Error::Http("This account does not own Minecraft Java Edition.".into())),
        Err(e) => return Err(http(e)),
    };
    Ok(McAccount {
        access_token,
        expires_in,
        uuid: p["id"].as_str().ok_or_else(|| Error::Http("profile had no id".into()))?.into(),
        name: p["name"].as_str().ok_or_else(|| Error::Http("profile had no name".into()))?.into(),
    })
}

/// Refresh the account's Minecraft token if it is (about to be) expired, using its MSA refresh token.
/// Updates `store` in place; the caller saves it. Returns true if a refresh happened.
pub fn ensure_fresh(store: &mut crate::accounts::AccountStore, uuid: &str, ep: &Endpoints, client_id: &str, now: u64) -> Result<bool> {
    let acc = store.accounts.iter().find(|a| a.uuid == uuid).ok_or_else(|| Error::NotFound(format!("account {uuid}")))?.clone();
    if !acc.is_expired(now) {
        return Ok(false);
    }
    let rt = acc.msa_refresh_token.as_deref().ok_or_else(|| Error::Http("token expired and no refresh token saved; log in again".into()))?;
    let t = refresh(ep, client_id, rt)?;
    let mc = minecraft_login(ep, &t.access_token)?;
    store.upsert(crate::accounts::Account {
        uuid: mc.uuid,
        name: mc.name,
        mc_access_token: mc.access_token,
        mc_expires_at: now + mc.expires_in,
        msa_refresh_token: t.refresh_token,
    });
    Ok(true)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{Read, Write};
    use std::net::TcpListener;
    use std::sync::{Arc, Mutex};

    type Log = Arc<Mutex<Vec<String>>>;
    /// path -> (status, body). Records "METHOD path\nbody" per request.
    fn server(routes: Vec<(&'static str, u16, String)>) -> (String, Log) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let base = format!("http://{}", l.local_addr().unwrap());
        let log: Log = Arc::new(Mutex::new(vec![]));
        let lg = log.clone();
        std::thread::spawn(move || {
            while let Ok((mut s, _)) = l.accept() {
                let mut data = Vec::new();
                let mut buf = [0u8; 4096];
                loop {
                    let n = s.read(&mut buf).unwrap_or(0);
                    data.extend_from_slice(&buf[..n]);
                    let t = String::from_utf8_lossy(&data).to_string();
                    if let Some(h) = t.find("\r\n\r\n") {
                        let cl = t.lines().find_map(|l| l.to_lowercase().strip_prefix("content-length:").map(|v| v.trim().parse::<usize>().unwrap_or(0))).unwrap_or(0);
                        if data.len() >= h + 4 + cl || n == 0 { break; }
                    } else if n == 0 { break; }
                }
                let t = String::from_utf8_lossy(&data).to_string();
                let first = t.lines().next().unwrap_or("").to_string();
                let path = first.split_whitespace().nth(1).unwrap_or("").to_string();
                let body = t.split("\r\n\r\n").nth(1).unwrap_or("").to_string();
                lg.lock().unwrap().push(format!("{first}\n{body}"));
                let (code, resp) = routes.iter().find(|(p, _, _)| *p == path).map(|(_, c, b)| (*c, b.clone())).unwrap_or((404, "{}".into()));
                let _ = write!(s, "HTTP/1.1 {code} X\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{resp}", resp.len());
            }
        });
        (base, log)
    }

    #[test]
    fn device_flow_pending_then_done() {
        let (base, _) = server(vec![
            ("/devicecode", 200, r#"{"device_code":"DC","user_code":"ABCD","verification_uri":"https://x/link","expires_in":900,"interval":5}"#.into()),
        ]);
        let ep = Endpoints::with_base(&base);
        let d = start_device_flow(&ep, "cid").unwrap();
        assert_eq!((d.user_code.as_str(), d.interval), ("ABCD", Some(5)));

        let (b2, _) = server(vec![("/token", 400, r#"{"error":"authorization_pending"}"#.into())]);
        assert_eq!(poll_device_flow(&Endpoints::with_base(&b2), "cid", "DC").unwrap(), Poll::Pending);
        let (b3, _) = server(vec![("/token", 400, r#"{"error":"slow_down"}"#.into())]);
        assert_eq!(poll_device_flow(&Endpoints::with_base(&b3), "cid", "DC").unwrap(), Poll::SlowDown);
        let (b4, _) = server(vec![("/token", 400, r#"{"error":"expired_token"}"#.into())]);
        assert!(poll_device_flow(&Endpoints::with_base(&b4), "cid", "DC").is_err());
        let (b5, log) = server(vec![("/token", 200, r#"{"access_token":"AT","refresh_token":"RT"}"#.into())]);
        let r = poll_device_flow(&Endpoints::with_base(&b5), "cid", "DC").unwrap();
        assert_eq!(r, Poll::Done(MsaTokens { access_token: "AT".into(), refresh_token: Some("RT".into()) }));
        assert!(log.lock().unwrap()[0].contains("device_code=DC"));
    }

    #[test]
    fn refresh_keeps_old_refresh_token_if_none_returned() {
        let (b, _) = server(vec![("/token", 200, r#"{"access_token":"AT2"}"#.into())]);
        let t = refresh(&Endpoints::with_base(&b), "cid", "OLD").unwrap();
        assert_eq!((t.access_token.as_str(), t.refresh_token.as_deref()), ("AT2", Some("OLD")));
    }

    #[test]
    fn full_minecraft_login() {
        let (b, log) = server(vec![
            ("/xbl", 200, r#"{"Token":"XBLTOK","DisplayClaims":{"xui":[{"uhs":"UHS1"}]}}"#.into()),
            ("/xsts", 200, r#"{"Token":"XSTSTOK","DisplayClaims":{"xui":[{"uhs":"UHS1"}]}}"#.into()),
            ("/mclogin", 200, r#"{"access_token":"MCTOK","expires_in":86400}"#.into()),
            ("/profile", 200, r#"{"id":"069a79f444e94726a5befca90e38aaf5","name":"Notch"}"#.into()),
        ]);
        let a = minecraft_login(&Endpoints::with_base(&b), "MSATOK").unwrap();
        assert_eq!((a.name.as_str(), a.uuid.as_str(), a.access_token.as_str()), ("Notch", "069a79f444e94726a5befca90e38aaf5", "MCTOK"));
        let l = log.lock().unwrap();
        assert!(l[0].contains("d=MSATOK"));
        assert!(l[1].contains("XBLTOK"));
        assert!(l[2].contains("XBL3.0 x=UHS1;XSTSTOK"));
    }

    #[test]
    fn xsts_child_account_error_is_readable() {
        let (b, _) = server(vec![
            ("/xbl", 200, r#"{"Token":"T","DisplayClaims":{"xui":[{"uhs":"U"}]}}"#.into()),
            ("/xsts", 401, r#"{"XErr":2148916238}"#.into()),
        ]);
        let e = minecraft_login(&Endpoints::with_base(&b), "x").unwrap_err().to_string();
        assert!(e.contains("child account"), "{e}");
    }

    #[test]
    fn no_minecraft_ownership() {
        let (b, _) = server(vec![
            ("/xbl", 200, r#"{"Token":"T","DisplayClaims":{"xui":[{"uhs":"U"}]}}"#.into()),
            ("/xsts", 200, r#"{"Token":"S","DisplayClaims":{"xui":[{"uhs":"U"}]}}"#.into()),
            ("/mclogin", 200, r#"{"access_token":"M"}"#.into()),
            ("/profile", 404, r#"{}"#.into()),
        ]);
        let e = minecraft_login(&Endpoints::with_base(&b), "x").unwrap_err().to_string();
        assert!(e.contains("does not own"), "{e}");
    }

    #[test]
    fn ensure_fresh_refreshes_only_when_expired() {
        use crate::accounts::{Account, AccountStore};
        let (b, _) = server(vec![
            ("/token", 200, r#"{"access_token":"AT2","refresh_token":"RT2"}"#.into()),
            ("/xbl", 200, r#"{"Token":"X","DisplayClaims":{"xui":[{"uhs":"U"}]}}"#.into()),
            ("/xsts", 200, r#"{"Token":"S","DisplayClaims":{"xui":[{"uhs":"U"}]}}"#.into()),
            ("/mclogin", 200, r#"{"access_token":"NEWMC","expires_in":1000}"#.into()),
            ("/profile", 200, r#"{"id":"u1","name":"Steve"}"#.into()),
        ]);
        let ep = Endpoints::with_base(&b);
        let mut s = AccountStore::default();
        s.upsert(Account { uuid: "u1".into(), name: "Steve".into(), mc_access_token: "OLD".into(), mc_expires_at: 5000, msa_refresh_token: Some("RT1".into()) });
        assert!(!ensure_fresh(&mut s, "u1", &ep, "cid", 100).unwrap());
        assert_eq!(s.accounts[0].mc_access_token, "OLD");
        assert!(ensure_fresh(&mut s, "u1", &ep, "cid", 6000).unwrap());
        assert_eq!(s.accounts.len(), 1);
        assert_eq!(s.accounts[0].mc_access_token, "NEWMC");
        assert_eq!(s.accounts[0].mc_expires_at, 7000);
        assert_eq!(s.accounts[0].msa_refresh_token.as_deref(), Some("RT2"));
        s.accounts[0].msa_refresh_token = None;
        assert!(ensure_fresh(&mut s, "u1", &ep, "cid", 9000).is_err());
    }
}
