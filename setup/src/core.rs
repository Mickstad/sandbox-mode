//! What the window does, without the window: finding ViceHook, putting the plugin beside it, moving the mods, and the
//! list of the mods of each way of playing (`SandboxMode\SandboxMode.ini`, read by the plugin).

use std::path::{Path, PathBuf};

/// The plugin itself, built before this program (see README.md, "Build").
pub const PLUGIN: &[u8] = include_bytes!("../../build/Release/SandboxMode.asi");
const NAME: &str = "SandboxMode.asi";
/// ViceHook's own plugins: they keep their files beside ViceHook.dll, so they aren't moved.
const STAYS: [&str; 6] = ["vicemenu.asi", "vicelua.asi", "viceluau.asi", "vicejs.asi", "vicehook.net.asi", "vicemodsdk.asi"];

#[derive(Debug, Clone, PartialEq)]
pub struct Mod {
    pub file: String,
    pub sandbox: bool,
    pub story: bool,
}

fn asi(dir: &Path) -> Vec<String> {
    let mut v: Vec<String> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .flatten()
        .filter(|e| e.file_type().is_ok_and(|t| t.is_file()))
        .map(|e| e.file_name().to_string_lossy().into_owned())
        .filter(|n| n.to_lowercase().ends_with(".asi"))
        .collect();
    v.sort_by_key(|n| n.to_lowercase());
    v
}

/// The folders with a ViceHook.dll in or below `dir`, links and copies kept by tools left out.
pub fn find(dir: &Path) -> Vec<PathBuf> {
    fn look(d: &Path, depth: usize, out: &mut Vec<PathBuf>) {
        if d.join("ViceHook.dll").is_file() {
            out.push(d.to_path_buf());
        }
        if depth == 0 || out.len() >= 20 {
            return;
        }
        let skip = ["cache", "data", "shaders", "packs", "logs", "game", "node_modules", "target"];
        for e in std::fs::read_dir(d).into_iter().flatten().flatten() {
            let n = e.file_name().to_string_lossy().to_lowercase();
            // A junction or link isn't a "dir" here, so the same folder is never found twice
            if e.file_type().is_ok_and(|t| t.is_dir()) && !skip.contains(&n.as_str()) && !n.contains("backup") {
                look(&e.path(), depth - 1, out);
            }
        }
    }
    let mut out = Vec::new();
    look(dir, 4, &mut out);
    out
}

pub fn installed(mods: &Path) -> bool {
    mods.join(NAME).is_file()
}
pub fn up_to_date(mods: &Path) -> bool {
    std::fs::read(mods.join(NAME)).is_ok_and(|b| b == PLUGIN)
}
/// Windows keeps a loaded DLL from being written: that is how the game is seen to run, whatever its name.
pub fn game_running(mods: &Path) -> bool {
    [NAME, "ViceHook.dll"].iter().any(|f| mods.join(f).is_file() && std::fs::OpenOptions::new().write(true).open(mods.join(f)).is_err())
}
/// The mods beside ViceHook.dll, which load both ways until they are moved.
pub fn movable(mods: &Path) -> Vec<String> {
    asi(mods).into_iter().filter(|n| !n.eq_ignore_ascii_case(NAME) && !STAYS.contains(&n.to_lowercase().as_str())).collect()
}
pub fn stays(mods: &Path) -> Vec<String> {
    asi(mods).into_iter().filter(|n| STAYS.contains(&n.to_lowercase().as_str())).collect()
}

/// Moves a mod and the folder and files of its name. Nothing is replaced: when one is already there, nothing moves.
fn shift(file: &str, from: &Path, to: &Path) -> Result<(), String> {
    let stem = &file[..file.len() - 4];
    let names: Vec<String> = [file.to_string(), stem.to_string(), format!("{stem}.ini")].into_iter().filter(|n| from.join(n).exists()).collect();
    if let Some(n) = names.iter().find(|n| to.join(n).exists()) {
        return Err(format!("{n}: already in {}", to.display()));
    }
    let mut done: Vec<&String> = Vec::new();
    for n in &names {
        if let Err(e) = std::fs::rename(from.join(n), to.join(n)) {
            for d in done {
                let _ = std::fs::rename(to.join(d), from.join(d));
            }
            return Err(format!("{n}: {e}"));
        }
        done.push(n);
    }
    Ok(())
}

/// Puts the plugin in and moves the mods. Gives what couldn't be done.
pub fn install(mods: &Path) -> Result<Vec<String>, String> {
    if game_running(mods) {
        return Err("game".into());
    }
    let own = mods.join("SandboxMode").join("mods");
    std::fs::create_dir_all(&own).map_err(|e| e.to_string())?;
    let tmp = mods.join("SandboxMode.new");
    std::fs::write(&tmp, PLUGIN).and_then(|()| std::fs::rename(&tmp, mods.join(NAME))).map_err(|e| e.to_string())?;
    Ok(movable(mods).iter().filter_map(|m| shift(m, mods, &own).err()).collect())
}

/// Takes the plugin out and puts the mods back. The folder goes once it is empty of mods.
pub fn uninstall(mods: &Path) -> Result<Vec<String>, String> {
    if game_running(mods) {
        return Err("game".into());
    }
    let own = mods.join("SandboxMode").join("mods");
    let left: Vec<String> = asi(&own).iter().filter_map(|m| shift(m, &own, mods).err()).collect();
    std::fs::remove_file(mods.join(NAME)).map_err(|e| e.to_string())?;
    let _ = std::fs::remove_dir(&own); // only when empty
    if !own.exists() {
        let _ = std::fs::remove_file(mods.join("SandboxMode").join("SandboxMode.ini"));
        let _ = std::fs::remove_dir(mods.join("SandboxMode"));
    }
    Ok(left)
}

/// UTF-16 with its mark (as this program writes it, and Windows reads it), else UTF-8.
fn decode(b: &[u8]) -> String {
    match b.strip_prefix(&[0xFF, 0xFE]) {
        Some(w) => String::from_utf16_lossy(&w.chunks_exact(2).map(|c| u16::from_le_bytes([c[0], c[1]])).collect::<Vec<_>>()),
        None => String::from_utf8_lossy(b).trim_start_matches('\u{feff}').to_string(),
    }
}
fn value(ini: &str, section: &str, file: &str, default: bool) -> bool {
    let mut here = false;
    for l in ini.lines().map(str::trim) {
        if let Some(s) = l.strip_prefix('[').and_then(|s| s.strip_suffix(']')) {
            here = s.trim().eq_ignore_ascii_case(section);
        } else if let Some((k, v)) = l.split_once('=').filter(|_| here && !l.starts_with(';')) {
            if k.trim().to_lowercase() == file.to_lowercase() {
                return v.trim().parse::<i32>().is_ok_and(|n| n != 0);
            }
        }
    }
    default
}
pub fn list(mods: &Path) -> Vec<Mod> {
    let dir = mods.join("SandboxMode");
    let ini = std::fs::read(dir.join("SandboxMode.ini")).map(|b| decode(&b)).unwrap_or_default();
    asi(&dir.join("mods")).into_iter().map(|file| Mod { sandbox: value(&ini, "sandbox", &file, true), story: value(&ini, "story", &file, false), file }).collect()
}
pub fn save(mods: &Path, list: &[Mod]) -> std::io::Result<()> {
    let mut t = String::from("; 1: the mod loads, 0: it doesn't. Without a line: all of them in the sandbox, none in the story.\r\n[sandbox]\r\n");
    list.iter().for_each(|m| t += &format!("{} = {}\r\n", m.file, i32::from(m.sandbox)));
    t += "[story]\r\n";
    list.iter().for_each(|m| t += &format!("{} = {}\r\n", m.file, i32::from(m.story)));
    let mut b = vec![0xFF, 0xFE];
    t.encode_utf16().for_each(|u| b.extend(u.to_le_bytes()));
    std::fs::write(mods.join("SandboxMode").join("SandboxMode.ini"), b)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn game(name: &str, mods: &str) -> (PathBuf, PathBuf) {
        let root = std::env::temp_dir().join(format!("sandbox-setup-{name}-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let m = root.join(mods);
        std::fs::create_dir_all(m.join("Kerosene").join("locales")).unwrap();
        for f in ["ViceHook.dll", "Kerosene.asi", "Kerosene\\locales\\fr.ini", "Aide été.asi", "Aide été.ini", "ViceMenu.asi", "readme.txt"] {
            std::fs::write(m.join(f), f).unwrap();
        }
        (root, m)
    }
    fn tree(d: &Path) -> Vec<String> {
        fn go(d: &Path, base: &Path, out: &mut Vec<String>) {
            for e in std::fs::read_dir(d).unwrap().flatten() {
                out.push(e.path().strip_prefix(base).unwrap().display().to_string());
                if e.path().is_dir() {
                    go(&e.path(), base, out);
                }
            }
        }
        let mut v = Vec::new();
        go(d, d, &mut v);
        v.sort();
        v
    }

    #[test]
    fn finds_vicehook_in_any_layout() {
        for (n, layout) in [("larp", "mods"), ("vodka", "bin\\mods"), ("deep", "a\\b\\c\\mods")] {
            let (root, m) = game(n, layout);
            assert_eq!(find(&root), [m.clone()]);
            assert_eq!(find(&m), [m]);
            std::fs::remove_dir_all(root).unwrap();
        }
    }

    #[test]
    fn install_moves_the_mods_and_uninstall_puts_everything_back() {
        let (root, m) = game("round", "mods");
        let before = tree(&m);
        assert_eq!(movable(&m), ["Aide été.asi", "Kerosene.asi"]);
        assert_eq!(stays(&m), ["ViceMenu.asi"]);
        assert_eq!(install(&m).unwrap(), Vec::<String>::new());
        assert!(installed(&m) && up_to_date(&m) && movable(&m).is_empty());
        let own = m.join("SandboxMode").join("mods");
        assert!(own.join("Kerosene").join("locales").join("fr.ini").is_file() && own.join("Aide été.ini").is_file() && m.join("ViceMenu.asi").is_file());
        let mut l = list(&m);
        assert!(l.iter().all(|x| x.sandbox && !x.story) && l.len() == 2);
        l[0].story = true;
        save(&m, &l).unwrap();
        assert_eq!(list(&m), l);
        assert_eq!(install(&m).unwrap(), Vec::<String>::new()); // again: an update, the choices stay
        assert_eq!(list(&m), l);
        assert_eq!(uninstall(&m).unwrap(), Vec::<String>::new());
        assert_eq!(tree(&m), before);
        std::fs::remove_dir_all(root).unwrap();
    }

    #[test]
    fn a_mod_already_there_is_never_replaced() {
        let (root, m) = game("twice", "mods");
        let own = m.join("SandboxMode").join("mods");
        std::fs::create_dir_all(own.join("Kerosene")).unwrap();
        let left = install(&m).unwrap();
        assert_eq!(left.len(), 1);
        assert!(m.join("Kerosene.asi").is_file() && m.join("Kerosene").join("locales").join("fr.ini").is_file() && !own.join("Kerosene.asi").exists());
        std::fs::remove_dir_all(root).unwrap();
    }

    #[test]
    fn nothing_is_touched_while_the_game_runs() {
        use std::os::windows::fs::OpenOptionsExt;
        let (root, m) = game("run", "mods");
        let before = tree(&m);
        let held = std::fs::OpenOptions::new().read(true).share_mode(1).open(m.join("ViceHook.dll")).unwrap(); // read-only sharing, as a loaded DLL
        assert_eq!(install(&m), Err("game".to_string()));
        assert_eq!(tree(&m), before);
        drop(held);
        std::fs::remove_dir_all(root).unwrap();
    }
}
