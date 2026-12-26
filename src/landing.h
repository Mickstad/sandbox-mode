// "SANDBOX (square)" on the game's start screen, beside its own "ACCOUNT PICKER (triangle)" and "PLAYER (cross)", before
// the save is loaded.
//
// ViceHook draws and reads the pad only once the game's scripts run, which is after that screen. So this is a small
// window of our own over the game's, click-through and never focused, our own look at the pads, and letters close
// to the game's (row.cpp). It finds the game's prompts in the picture on the screen, stands beside them at their size, and goes when
// they go. end() is called by the first script frame.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

namespace landing {
// The game's prompts in a picture of the screen's bottom right: where they start and end, their buttons' height in
// pixels and those buttons' centre.
struct Row { bool found = false; int left = 0, right = 0, disc = 0, middle = 0; };
Row find(const std::vector<uint32_t>& bgra, int w, int h, int windowHeight);

struct Host {
    void (*words)(std::wstring& name, std::wstring& picked, std::wstring& impossible) = nullptr;  // the prompt's, in the game's language
    bool (*makeCopy)() = nullptr;           // queues the copy of the saves
    int (*copyState)() = nullptr;           // 0 not yet, 1 done, -1 it can't be made
    void (*log)(const char*) = nullptr;
};
// PICKED: the sandbox is chosen from the start, whichever button starts the game.
void begin(const Host& host, bool picked);
void end();
bool shown();    // the choice was on the screen
bool wanted();   // the sandbox was picked
int copied();    // for it: 1 the copy of the saves is made, 0 not yet, -1 it can't be
}  // namespace landing
