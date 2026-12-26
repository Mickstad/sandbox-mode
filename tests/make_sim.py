"""Makes ViceHook's plugin simulator answer for the saves too, as the tests need, in the folder given.
SIM_NO_HOLD, SIM_NO_PAUSE: that hold fails. SIM_NO_COPY: savesBackup does. SIM_LEAK: a file of the save folder changes
once the sandbox runs. SIM_SAVES: the save folder."""
import re, sys
from pathlib import Path
src, out = Path(sys.argv[1]), Path(sys.argv[2])
(out / "sim").mkdir(parents=True, exist_ok=True)
(out / "inc").mkdir(exist_ok=True)
for f in (src / "inc").iterdir(): (out / "inc" / f.name).write_bytes(f.read_bytes())
for f in ("vhsim.cpp", "run.cpp", "names.inc"): (out / "sim" / f).write_bytes((src / "sim" / f).read_bytes())
fake = {
    "holdGameSaves": '{ simCalled(ms ? "holdGameSaves on" : "holdGameSaves off"); static int n; ++n; if (n == 30 && getenv("SIM_LEAK")) { std::string f = std::string(getenv("SIM_SAVES")) + (*getenv("SIM_LEAK") == 112 ? "\\\\Player~1" : "\\\\SARC0015~1") + "\\\\v1\\\\0"; if (FILE* h = fopen(f.c_str(), "ab")) { fputs("leak", h); fclose(h); } } return getenv("SIM_NO_HOLD") ? 0xFFFFFFFFu : ms ? 4u : 0u; }',
    "dropHeldSaves": '{ simCalled(bits & 4 ? "dropHeldSaves autosave" : "dropHeldSaves none"); }',
    "holdPauseSave": '{ simCalled(ms ? "holdPauseSave on" : "holdPauseSave off"); (void)why; return getenv("SIM_NO_PAUSE") ? FALSE : TRUE; }',
    "savesState": '{ static int n; if (getenv("SIM_OFF")) return VH_SAVES_OFF; return ++n % 5 == 2 ? VH_SAVES_BUSY : VH_SAVES_IDLE; }',
    "savesInfo": '{ if (getenv("SIM_OFF")) return snprintf(out, cap, "\\n\\nunknown"); return snprintf(out, cap, "%s\\n\\nfine", getenv("SIM_SAVES")); }',
    "savesList": '{ return snprintf(out, cap, "{\\"id\\": \\"20261226-223000\\", \\"before\\": false}\\n{\\"id\\": \\"old\\"}\\n"); }',
    "savesBackup": '{ simCalled("savesBackup"); return getenv("SIM_NO_COPY") ? 0 : 1; }',
    "savesRestore": '{ simCalled((std::string("savesRestore ") + id).c_str()); return 1; }',
}
text = (src / "sim" / "stubs.inc").read_text(encoding="utf-8")
for name, body in fake.items():
    text, n = re.subn(rf"(?m)^(VH_API [^\n]*\b{name}\([^\n]*?\)) \{{.*\}}$", lambda m: m[1] + " " + body, text)
    assert n == 1, name
(out / "sim" / "stubs.inc").write_text(text, encoding="utf-8")
