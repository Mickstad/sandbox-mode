"""Runs SandboxMode.asi in the simulator, with no game: python tests/run.py <vhsim.exe> <SandboxMode.asi>"""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sim, asi = (str(Path(p).resolve()) for p in sys.argv[1:3])
IN = ["--result", "IS_PLAYER_PLAYING=1", "--result", "IS_SCREEN_FADED_IN=1"]
SANDBOX = ["--ticks", "60", "--key", "0x27", "--ticks", "2", "--key", "0x0D"]
bad = 0
def case(name, steps, env=(), yes=(), no=(), start="", state=""):
    global bad
    with tempfile.TemporaryDirectory() as top:
        d = Path(top) / "data" / "7952987A" / "saves"; d.mkdir(parents=True)
        for s in ("SARC0015~1", "Player~1"): (Path(d) / s / "v1").mkdir(parents=True); (Path(d) / s / "v1" / "0").write_text("story")
        (Path(top) / "local").mkdir()
        e = dict(os.environ, SIM_SAVES=str(d), LOCALAPPDATA=str(Path(top) / "local"), **({} if "NO_DIR" in env else {"LARP_DATA_DIR": str(Path(top) / "data")}), SIM_LANDING=start, SANDBOXMODE_STATE=state, **{k: "1" for k in env}, **({"SIM_LEAK": "p"} if "PROFILE" in env else {}))
        p = subprocess.run([sim, asi, *steps], env=e, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=50)
        out = p.stdout + p.stderr
        global copies
        copies = [sorted(str(f.relative_to(c)) for f in c.rglob("*") if f.is_file()) for c in (Path(top) / "local" / "SandboxMode" / "copies").glob("*")]
        wrong = [f"manque « {t} »" for t in yes if t not in out] + [f"en trop « {t} »" for t in no if t in out]
        print("ok " if not wrong else "NON", name, *wrong)
        bad += bool(wrong)
        return out
case("rien avant que le monde soit la", ["--ticks", "200"], no=["text:", "savesBackup", "holdGameSaves on"])
case("la question, et rien de bloque avant la reponse", [*IN, "--ticks", "60"], yes=["Histoire" if "--fr" in sys.argv else "text:"], no=["holdGameSaves on", "savesBackup"])
case("histoire : les sauvegardes restent libres", [*IN, "--ticks", "60", "--key", "0x0D", "--ticks", "200"], yes=["the story goes on"], no=["holdGameSaves", "dropHeldSaves", "holdPauseSave", "savesBackup", "sandbox is open"])
case("Echap : l'histoire", [*IN, "--ticks", "60", "--key", "0x27", "--ticks", "2", "--key", "0x1B", "--ticks", "60"], yes=["the story goes on"], no=["savesBackup"])
o = case("bac a sable : bloque, oublie, copie", [*IN, *SANDBOX, "--ticks", "400"], yes=["holdGameSaves on", "holdPauseSave on", "dropHeldSaves autosave", "savesBackup", "sandbox is open, with the copy 20261226-223000"], no=["holdGameSaves off", "holdPauseSave off", "savesRestore", "got through"])
n = o.count("called holdGameSaves on"); print("ok " if n > 390 else "NON", "bloque a chaque image :", n); bad += n <= 390
i, j = o.find("holdGameSaves on"), o.find("savesBackup"); print("ok " if 0 <= i < j else "NON", "bloque avant la copie"); bad += not 0 <= i < j
case("sauvegardes du jeu impossibles a bloquer : refuse", [*IN, *SANDBOX, "--ticks", "100"], ["SIM_NO_HOLD"], yes=["can't be blocked", "holdGameSaves off"], no=["sandbox is open", "savesBackup"])
case("menu pause impossible a bloquer : refuse", [*IN, *SANDBOX, "--ticks", "100"], ["SIM_NO_PAUSE"], yes=["can't be blocked"], no=["sandbox is open", "savesBackup"])
case("copie impossible : refuse", [*IN, *SANDBOX, "--ticks", "100"], ["SIM_NO_COPY"], yes=["couldn't be copied", "holdGameSaves off"], no=["sandbox is open"])
case("une sauvegarde passe : la copie revient", [*IN, *SANDBOX, "--ticks", "600"], ["SIM_LEAK"], yes=["got through", "savesRestore 20261226-223000"])
# Picked on the game's start screen
WORLD = [*IN, "--ticks", "200"]
case("accueil : histoire, aucune question ensuite", WORLD, start="s", yes=["start screen: the story"], no=["text:", "holdGameSaves", "savesBackup"])
o = case("accueil : bac a sable, bloque des la premiere image", ["--ticks", "200"], start="swc", yes=["sandbox is open", "holdPauseSave on"], no=["Comment veux-tu", "How do you want", "holdGameSaves off", "savesBackup"])
i = [l.strip() for l in o.splitlines() if l.strip().startswith(("called hold", "native "))]; first = bool(i) and "holdGameSaves on" in i[0]
print("ok " if first else "NON", "le blocage est le tout premier geste"); bad += not first
case("accueil : choisi au dernier moment, la copie se finit", [*IN, "--ticks", "300"], start="sw", yes=["holdGameSaves on", "savesBackup", "sandbox is open"], no=["holdGameSaves off"])
case("accueil : copie impossible, histoire et avertissement", WORLD, start="swf", yes=["couldn't be copied", "holdGameSaves off", "text:"], no=["sandbox is open"])
case("accueil : blocage impossible, histoire et avertissement", WORLD, ["SIM_NO_HOLD"], start="swc", yes=["can't be blocked", "text:"], no=["sandbox is open"])
case("accueil : une sauvegarde passe quand meme", [*IN, "--ticks", "600"], ["SIM_LEAK"], start="swc", yes=["got through", "savesRestore 20261226-223000"])
case("le profil du joueur reecrit par le jeu : pas une alerte", [*IN, "--ticks", "600"], ["PROFILE"], start="swc", yes=["sandbox is open"], no=["got through", "savesRestore"])
# A launcher ViceHook doesn't know: our own copy
WHOLE = [sorted([str(Path("SARC0015~1/v1/0")), str(Path("Player~1/v1/0"))])]
for name, start in (("accueil", "sw"), ("question", "")):
    case(f"launcher inconnu ({name}) : notre copie, et le bac a sable s'ouvre", [*IN, *(SANDBOX if not start else ["--ticks", "300"]), "--ticks", "300"], ["SIM_OFF"], start=start, yes=["our own copy of the saves", "sandbox is open"], no=["savesBackup", "holdGameSaves off"])
    print("ok " if copies == WHOLE else "NON", "  la copie est entiere", "" if copies == WHOLE else copies); bad += copies != WHOLE
case("launcher inconnu, une sauvegarde passe : on dit ou est la copie", [*IN, "--ticks", "600"], ["SIM_OFF", "SIM_LEAK"], start="sw", yes=["got through", "SandboxMode\\copies"], no=["savesRestore"])
case("launcher inconnu et sauvegardes introuvables : refuse", [*IN, "--ticks", "300"], ["SIM_OFF", "NO_DIR"], start="sw", yes=["couldn't be copied", "holdGameSaves off"], no=["sandbox is open"])
# The mods of each way of playing
box = Path(sim).parent / "SandboxMode"; (box / "mods").mkdir(parents=True, exist_ok=True)
shutil.copy(Path(asi).with_name("TestMod.asi"), box / "mods" / "Test Mod.asi")
def ini(text): (box / "SandboxMode.ini").write_text(text, encoding="utf-8")
try:
    ini(""); IN_MOD = "the mod Test Mod.asi is loaded"
    case("mods : aucun dans l'histoire", WORLD, start="s", yes=["the story starts without any mod"], no=[IN_MOD, "test mod runs"])
    o = case("mods : tous dans le bac a sable", ["--ticks", "200"], start="swc", yes=[IN_MOD, "test mod was told", "test mod runs"])
    c = [l.strip() for l in o.splitlines() if "called holdGameSaves" in l]; tail = c[-300:]
    ok = c[-1].endswith(" on") and all(not (a.endswith("off") and b.endswith("off")) for a, b in zip(tail, tail[1:]))
    print("ok " if ok else "NON", "un mod relache le blocage : le notre a le dernier mot a chaque image"); bad += not ok
    ini("[sandbox]\nTest Mod.asi = 0\n[story]\nTest Mod.asi = 1\n")
    case("reglage : ce mod dans l'histoire", WORLD, start="s", yes=[IN_MOD, "test mod runs"])
    case("reglage : pas dans le bac a sable", ["--ticks", "100"], start="swc", yes=["no mod to load for the sandbox", "sandbox is open"], no=[IN_MOD])
finally:
    shutil.rmtree(box)
case("rechargement : le bac a sable continue", [*IN, "--ticks", "200"], start="", state="sandbox 20261226-223000", yes=["goes on after a reload", "holdGameSaves on"], no=["text: Comment", "savesBackup", "holdGameSaves off"])
sys.exit(bad)
