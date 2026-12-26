// The mods each way of playing starts with. They are in SandboxMode\mods beside ViceHook.dll, where ViceHook doesn't load
// them by itself, and are loaded once the player has picked. SandboxMode\SandboxMode.ini says which:
//
//   [sandbox]              all of them, but for those with 0
//   Some Mod.asi = 0
//   [story]                none of them, but for those with 1
//   Some Helper.asi = 1
#pragma once
#include "landing.h"  // windows.h as this plugin wants it

#include <string>
#include <vector>

namespace mods {
std::wstring folder();                                   // ...\SandboxMode, no slash at its end
std::vector<std::wstring> chosen(bool sandbox);          // the .asi files to load, by name
int load(bool sandbox, void (*log)(const char*));        // loads them, and gives how many did
}  // namespace mods
