// Sandbox Mode (Bac à sable): on the game's start screen, one button picks the sandbox (landing.cpp). In the sandbox the
// game can't save, so nothing you do there reaches your story. Where that screen couldn't be drawn on, "Story" or
// "Sandbox" is asked once your game is loaded. A plugin for ViceHook 0.32.0 or newer, offline story mode only.
//
// Three things stand between the sandbox and the save:
//  1. ViceHook holds the game's own saves and refuses the pause menu's (holdGameSaves, holdPauseSave), renewed every
//     frame. A held save would be made once the hold ends, so it is forgotten every frame too (dropHeldSaves).
//  2. Before the sandbox opens, a copy of the saves is made and has to succeed (savesBackup, or a copy of our own for a
//     launcher ViceHook doesn't know: owncopy.h).
//  3. The save folder is watched. If a file changes all the same, that copy is queued to go back at the next start
//     (savesRestore), and a line on the screen says so.
// If 1 or 2 isn't possible the sandbox doesn't open, and the game goes on as the story.
//
// The mods in SandboxMode\mods are loaded once the choice is made: all of them in the sandbox, none in the story unless
// SandboxMode.ini says so (mods.h).
//
// ViceHook has one holder of saves at a time: the last call of a frame wins, and scripts run in the order they were
// registered. A mod may let go of a hold of its own, as Kerosene does, so a second script of ours, registered after the
// mods', renews the hold at the end of every frame (guardMain).
#include "natives.h"  // includes main.h, types.h and nativecaller.h

#include "landing.h"
#include "mods.h"
#include "owncopy.h"
#include "words.h"

#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>

namespace {

HMODULE g_module;

constexpr DWORD kHoldMs = 10 * 60 * 1000;  // long: a loading screen runs no frames, and the hold must not lapse in it
constexpr uint32_t kCantHold = 0xFFFFFFFFu;
constexpr uint32_t kEverySave = 7;   // the three bits of holdGameSaves
constexpr int kReadyFrames = 45;     // the player stands in a faded-in world this long before the question
constexpr int kCopyFrames = 60 * 60; // about a minute for the copy of the saves
constexpr int kWatchFrames = 120;

enum class Mode { Waiting, Asking, Copying, Story, Sandbox };
Mode g_mode = Mode::Waiting;
words::Lang g_lang = words::English;
bool g_leak = false;         // a save got through: the copy goes back at the next start
bool g_leakQueued = false;
std::string g_copy;          // the id of the copy made for this sandbox
std::atomic<bool> g_askedCopy{false};
const char* g_warning = nullptr;  // why the sandbox didn't open, shown for a while in the world
int g_warnFrames = 0;
uint64_t g_print = 0;        // what the save folder looked like when the sandbox opened

const char* say(words::Id id) { return words::get(g_lang, id); }
const char* say(const char* fr, const char* en) { return g_lang == words::French ? fr : en; }  // the question in the world

void note(const char* text) {
    char line[320];
    snprintf(line, sizeof line, "Sandbox Mode: %s", text);
    logLine(line);
}

// ---- The saves ------------------------------------------------------------

// Both holds, for this frame. FALSE when either can't be had: then the sandbox can't be trusted.
bool holdSaves() {
    const uint32_t waiting = holdGameSaves(kHoldMs);
    const BOOL menu = holdPauseSave(kHoldMs, say(words::Nothing));
    if (waiting != kCantHold && waiting) dropHeldSaves(waiting & kEverySave);
    return waiting != kCantHold && menu;
}

void letGo() {
    dropHeldSaves(kEverySave);
    holdGameSaves(0);
    holdPauseSave(0, nullptr);
}

// ViceHook doesn't know where this launcher keeps its saves: the copy is ours to make.
bool own() { return savesState() == VH_SAVES_OFF; }
const std::wstring& ownFolder() {
    static const std::wstring dir = owncopy::find();
    return dir;
}

std::string saveFolder() {  // UTF-8, the first line of savesInfo; empty when ViceHook doesn't know it
    char text[2048] = "";
    savesInfo(text, sizeof text);
    const std::string all = text;
    return all.substr(0, all.find('\n'));
}

std::wstring wide(const std::string& s) {
    std::wstring w(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), &w[0], int(w.size()));
    return w;
}

// Names, sizes and times of every story save below DIR in one number. Nothing is opened. A story save is a folder named
// SARC and four digits; the game's small "Player" and settings files are written on every load, sandbox or not, and
// don't count.
void fingerprint(const std::wstring& dir, int depth, uint64_t& h, bool story = false) {
    WIN32_FIND_DATAW f;
    const HANDLE find = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (find == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring name = f.cFileName;
        if (name == L"." || name == L".." || (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        uint64_t one = 1469598103934665603ull;
        const auto mix = [&one](uint64_t v) { one = (one ^ v) * 1099511628211ull; };
        for (wchar_t c : dir + L"\\" + name) mix(c);
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth < 8) fingerprint(dir + L"\\" + name, depth + 1, h, story || !_wcsnicmp(name.c_str(), L"SARC", 4));
            continue;
        }
        if (!story) continue;
        {
            mix(f.nFileSizeLow), mix(f.nFileSizeHigh), mix(f.ftLastWriteTime.dwLowDateTime), mix(f.ftLastWriteTime.dwHighDateTime);
        }
        h += one;  // a sum: the order the files come in doesn't matter
    } while (FindNextFileW(find, &f));
    FindClose(find);
}

uint64_t savesNow() {
    const std::wstring dir = own() ? ownFolder() : wide(saveFolder());
    uint64_t h = 1;
    if (!dir.empty()) fingerprint(dir, 0, h);
    return h;
}

std::string newestCopy() {  // "id" of savesList's first line
    static char list[65536];
    list[0] = 0;
    savesList(list, sizeof list);
    const std::string first = std::string(list).substr(0, std::string(list).find('\n'));
    const size_t key = first.find("\"id\"");
    const size_t from = key == std::string::npos ? key : first.find('"', first.find(':', key));
    const size_t to = from == std::string::npos ? from : first.find('"', from + 1);
    return to == std::string::npos ? std::string() : first.substr(from + 1, to - from - 1);
}

std::mutex g_ownLock;
std::string g_ownCopy;  // the name of the copy we made, "" before; "-" when it can't be made

std::string copyName() {
    if (!own()) return newestCopy();
    std::lock_guard<std::mutex> lock(g_ownLock);
    return g_ownCopy == "-" ? std::string() : g_ownCopy;
}

// Any thread, the start screen's or the script's. FALSE: ask again in a moment.
bool makeCopy() {
    if (own()) {
        std::lock_guard<std::mutex> lock(g_ownLock);
        if (g_ownCopy.empty()) {
            g_ownCopy = owncopy::make(ownFolder());
            note(g_ownCopy.empty() ? "ViceHook doesn't know this launcher's saves, and our own copy couldn't be made" : ("our own copy of the saves: " + g_ownCopy).c_str());
            if (g_ownCopy.empty()) g_ownCopy = "-";
        }
        return true;
    }
    if (savesState() == VH_SAVES_BUSY || !savesBackup()) return false;
    g_askedCopy = true;
    return true;
}
int copyState() {
    const int s = savesState();
    if (s != VH_SAVES_OFF && (s == VH_SAVES_BUSY || !g_askedCopy.load())) return 0;
    return copyName().empty() ? -1 : 1;
}

void leaked(const char* how) {
    if (!g_leak) {
        char line[200];
        snprintf(line, sizeof line, own() ? "a save got through (%s): the copy %s is in SandboxMode\\copies" : "a save got through (%s): the copy %s goes back at the next start", how, g_copy.c_str());
        note(line);
    }
    g_leak = true;
}

void onSaveStarted(const char*, const char*, void*) {
    if (g_mode == Mode::Sandbox) leaked("the autosave started");
}

// ---- The question ---------------------------------------------------------

// TRUE once per press, from the keyboard or the pad.
bool pressed(int slot, int key, int pad) {
    static bool was[4] = {true, true, true, true};  // held since before the question: not a press
    const bool now = keyIsDown(key) || keyIsDown(pad);
    const bool hit = now && !was[slot];
    was[slot] = now;
    return hit;
}

void panel(float x, bool chosen, const char* title, const char* one, const char* two) {
    drawRect(x, 0.40f, 0.26f, 0.24f, chosen ? 0xF2709CF2u : 0x1B1B2AE6u);
    drawText(title, x + 0.13f, 0.435f, 0.045f, 0xFFFFFFFF, 1);
    drawText(one, x + 0.13f, 0.52f, 0.022f, 0xFFFFFFE0, 1);
    drawText(two, x + 0.13f, 0.555f, 0.022f, 0xFFFFFFE0, 1);
}

// 0 while the player thinks, 1 for the story, 2 for the sandbox.
int ask() {
    static bool sandbox = false;
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
    const bool left = pressed(0, VK_LEFT, VK_GAMEPAD_DPAD_LEFT), right = pressed(1, VK_RIGHT, VK_GAMEPAD_DPAD_RIGHT);
    const bool ok = pressed(2, VK_RETURN, VK_GAMEPAD_A), back = pressed(3, VK_ESCAPE, VK_GAMEPAD_B);
    if (left) sandbox = false;
    if (right) sandbox = true;
    drawRect(0, 0, 1, 1, 0x000000A0);
    drawText(say("Comment veux-tu jouer ?", "How do you want to play?"), 0.5f, 0.31f, 0.045f, 0xFFFFFFFF, 1);
    panel(0.22f, !sandbox, say("Histoire", "Story"), say("Ta partie, comme d'habitude.", "Your game, as always."),
          say("Les sauvegardes marchent.", "Saves work."));
    panel(0.52f, sandbox, say("Bac à sable", "Sandbox"), say("Fais ce que tu veux.", "Do anything you like."),
          say("Rien n'est sauvegardé.", "Nothing is saved."));
    drawText(say("Gauche / droite pour choisir, Entrée ou Croix (A) pour valider", "Left / right to choose, Enter or Cross (A) to confirm"),
             0.5f, 0.69f, 0.022f, 0xFFFFFFC0, 1);
    if (ok) return sandbox ? 2 : 1;
    return back ? 1 : 0;
}

bool ready() {
    static int frames = 0;
    const bool in = PLAYER::IS_PLAYER_PLAYING(0) && CAM::IS_SCREEN_FADED_IN();
    frames = in ? frames + 1 : 0;
    return frames >= kReadyFrames;
}

// How this session was opened, for a reload of the plugins (ViceHook's Insert key): it goes on as it was.
constexpr wchar_t kState[] = L"SANDBOXMODE_STATE";

// The holds are only let go of when they are ours: another mod may have its own.
void story(const char* why, bool ours) {
    if (ours) letGo();
    g_mode = Mode::Story;
    note(why);
    SetEnvironmentVariableW(kState, L"story");
    mods::load(false, note);
}

void refuse(words::Id why) {
    story(words::get(words::English, why), true);
    g_warning = say(why);
}

void badge() {
    if (g_leak) {
        drawRect(0.25f, 0.015f, 0.50f, 0.055f, 0xB02020E0);
        drawText(say(own() ? words::LeakOwn : g_leakQueued ? words::Leak : words::LeakAlone), 0.5f, 0.03f, 0.022f, 0xFFFFFFFF, 1);
        return;
    }
    drawText(say(words::Nothing), 0.985f, 0.015f, 0.020f, 0xFFFFFFB0, 2);
}

// Registered after the mods' own scripts, so it has the last word in every frame.
void guardMain() {
    for (;; WAIT(0))
        if (g_mode == Mode::Sandbox) holdSaves();
}

void open() {
    g_copy = copyName();
    g_print = savesNow();
    g_mode = Mode::Sandbox;
    char line[160];
    snprintf(line, sizeof line, "the sandbox is open, with the copy %s", g_copy.c_str());
    note(line);
    SetEnvironmentVariableW(kState, wide("sandbox " + g_copy).c_str());
    mods::load(true, note);
    scriptRegisterAdditionalThread(g_module, guardMain);
}

// TRUE when a reload of the plugins brought us back into a session already opened.
bool resumed() {
    wchar_t v[200] = L"";
    if (!GetEnvironmentVariableW(kState, v, 200)) return false;
    const std::wstring s = v;
    if (s == L"story") return g_mode = Mode::Story, true;
    if (!holdSaves()) leaked("the saves can't be held after a reload");
    g_copy.clear();
    for (size_t i = 8; i < s.size(); ++i) g_copy += static_cast<char>(s[i]);  // an id: digits and a dash
    g_print = savesNow();
    g_mode = Mode::Sandbox;
    scriptRegisterAdditionalThread(g_module, guardMain);
    note("the sandbox goes on after a reload");
    return true;
}

constexpr uint32_t kSettingsLabel = 0x2226FB22;  // the pause menu's Settings row, as ViceHook has it

void language() {
    char lang[16] = "";
    configGetString("SandboxMode", "language", "auto", lang, sizeof lang);
    // Its own word for "Settings" tells the game's language, once it has its texts. Until then: Windows'.
    wchar_t locale[LOCALE_NAME_MAX_LENGTH] = L"";
    GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH);
    char settings[64] = "";
    textLabelGet(kSettingsLabel, settings, sizeof settings);
    g_lang = words::ofTag(lang, words::ofSettings(settings, words::ofLocale(locale)));
    static bool told = false;
    if (settings[0] && !told) {
        told = true;
        char line[120];
        snprintf(line, sizeof line, "the game says \"%s\": %s", settings, words::tag(g_lang));
        note(line);
    }
}

// The first frame the game's scripts run: what the start screen was told.
void afterLanding(int& frames) {
    landing::end();
    if (!landing::shown()) return;  // not seen: asked in the world
    if (!landing::wanted()) return story("the start screen: the story", false);
    if (!holdSaves())
        return refuse(words::NoHold);
    if (landing::copied() < 0)
        return refuse(words::NoCopy);
    if (landing::copied() == 1) return open();
    frames = 0;  // picked a moment ago: the copy is still being made
    g_mode = Mode::Copying;
}

void scriptMain() {
    language();
    eventSubscribe(g_module, "save_started", onSaveStarted, nullptr);
    int frames = 0;
    bool told = false;
    if (resumed()) landing::end();
    else afterLanding(frames);
    for (;; WAIT(0)) {
        switch (g_mode) {
            case Mode::Waiting:
                if (ready()) g_mode = Mode::Asking;
                break;
            case Mode::Asking: {
                const int answer = ask();
                if (answer == 1) story("the story goes on", false);
                if (answer != 2) break;
                if (!holdSaves()) {
                    refuse(words::NoHold);
                    break;
                }
                frames = 0;
                g_mode = Mode::Copying;
                break;
            }
            case Mode::Copying: {
                // An autosave from before the question is written first; then the copy is made of a folder at rest.
                static bool asked;
                static int failed;
                if (!frames) asked = false, failed = 0;
                holdSaves();
                blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
                drawRect(0, 0, 1, 1, 0x000000A0);
                drawText(say(words::Copying), 0.5f, 0.47f, 0.035f, 0xFFFFFFFF, 1);
                const int state = savesState();
                if (!asked) {
                    if (autosaveRunning() != 1 && state != VH_SAVES_BUSY) {
                        asked = makeCopy();
                        if (!asked && ++failed > 30) {  // not a copy already running: it can't be made
                            refuse(words::NoCopy);
                            break;
                        }
                    }
                } else if (state != VH_SAVES_BUSY) {
                    if (copyState() != 1) {
                        refuse(words::NoCopy);
                        break;
                    }
                    open();
                    frames = 0;
                    break;
                }
                if (++frames > kCopyFrames)
                    refuse(words::NoCopy);
                break;
            }
            case Mode::Sandbox:
                if (!holdSaves()) leaked("the saves can't be held any more");
                if (++frames % kWatchFrames == 0 && savesNow() != g_print) leaked("a story save changed");
                if (g_leak && !g_leakQueued && !own() && frames % kWatchFrames == 0 && savesState() != VH_SAVES_BUSY) g_leakQueued = savesRestore(g_copy.c_str()) != 0;
                badge();
                if (!told && ready()) {
                    told = true;
                    showNotification(say(GetModuleHandleW(L"Kerosene.asi") ? words::Kerosene : words::Nothing));
                }
                break;
            case Mode::Story:
                if (g_warning && (g_warnFrames || ready())) {  // red, for about ten seconds once the world is there
                    drawRect(0.18f, 0.015f, 0.64f, 0.055f, 0xB02020E0);
                    drawText(g_warning, 0.5f, 0.03f, 0.022f, 0xFFFFFFFF, 1);
                    if (++g_warnFrames > 600) g_warning = nullptr;
                }
                if (!g_warning) WAIT(1000);
                break;
        }
    }
}

}  // namespace

// Right after ViceHook loads the plugin, long before the game's scripts run: the start screen's bar goes up.
extern "C" __declspec(dllexport) void ViceHookOnLoad() {
    language();
    if (!configGetBool("SandboxMode", "start_screen", TRUE)) return;
    landing::Host host;
    host.words = [](std::wstring& name, std::wstring& picked, std::wstring& impossible) {
        language();
        name = wide(say(words::Name)), picked = wide(say(words::Picked)), impossible = wide(say(words::Impossible));
    };
    host.makeCopy = makeCopy, host.copyState = copyState, host.log = note;
    landing::begin(host, configGetBool("SandboxMode", "preselect", FALSE) != FALSE);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        landing::end();
        scriptUnregister(module);
    }
    return TRUE;
}
