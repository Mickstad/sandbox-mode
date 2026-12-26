#include "natives.h"
static void scriptMain() { for (;; WAIT(0)) logLine("test mod runs"), holdGameSaves(0); }
extern "C" __declspec(dllexport) void ViceHookOnLoad() { logLine("test mod was told it is loaded"); }
BOOL APIENTRY DllMain(HMODULE m, DWORD why, LPVOID) { if (why == DLL_PROCESS_ATTACH) scriptRegister(m, scriptMain); return TRUE; }
