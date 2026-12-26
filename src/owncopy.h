// A copy of the saves of our own, for a launcher ViceHook doesn't know (it goes by the program's name: tequila.exe,
// vodka-continued.exe and others aren't on its list). Nothing in the save folder is written.
#pragma once
#include <string>

namespace owncopy {
// ...\7952987A\saves of the running launcher; empty when that isn't certain. A launcher says it in an environment
// variable (LARP_DATA_DIR, DARNER_DATA_DIR...); without one, the usual places count when only one of them has saves.
std::wstring find();
// Copies SAVES to %LOCALAPPDATA%\SandboxMode\copies\<date-time>, keeps the last five, and gives the copy's name; empty
// when a file couldn't be copied whole.
std::string make(const std::wstring& saves);
}  // namespace owncopy
