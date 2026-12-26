#include "landing.h"

#include <xinput.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

#include "row.h"

using std::max;
using std::min;

namespace landing {
namespace {

std::atomic<bool> g_run{false}, g_shown{false}, g_wanted{false};
std::atomic<int> g_copy{0};
Host g_host;

// ---- What the player holds, read by ourselves ------------------------------

bool playstationIcons() {  // the layer was told to show a PlayStation's buttons for every pad
    static const bool on = [] {
        wchar_t v[32] = L"";
        GetEnvironmentVariableW(L"LARP_PROMPTS", v, 32);
        return !_wcsicmp(v, L"playstation") || !_wcsicmp(v, L"ps5") || !_wcsicmp(v, L"ps");
    }();
    return on;
}

struct Pads {
    bool there = false, used = false, west = false;  // WEST: the left one of the four buttons
    row::Shape shape = row::Shape::LetterX;          // of the pad used, else of one that is there
    void add(bool moved, bool left, row::Shape s) {
        if (!there || (moved && !used)) shape = s;
        there = true, used |= moved, west |= left;
    }
};

using XInputFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);

void readXInput(Pads& p) {
    static XInputFn read = [] {
        HMODULE m = GetModuleHandleW(L"xinput1_4.dll");
        if (!m) m = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m ? reinterpret_cast<XInputFn>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState"))) : nullptr;
    }();
    if (!read) return;
    static ULONGLONG again[4];  // an empty slot is slow to ask: once every 2 s
    const ULONGLONG now = GetTickCount64();
    for (DWORD i = 0; i < 4; ++i) {
        if (now < again[i]) continue;
        XINPUT_STATE s{};
        if (read(i, &s) != ERROR_SUCCESS) {
            again[i] = now + 2000;
            continue;
        }
        const auto& g = s.Gamepad;
        const auto far_ = [](SHORT v) { return v > 14000 || v < -14000; };
        p.add(g.wButtons || g.bLeftTrigger > 60 || g.bRightTrigger > 60 || far_(g.sThumbLX) || far_(g.sThumbLY) || far_(g.sThumbRX) || far_(g.sThumbRY),
              (g.wButtons & XINPUT_GAMEPAD_X) != 0, playstationIcons() ? row::Shape::Square : row::Shape::LetterX);
    }
}

// The pads the layer itself opened through SDL 3 (DualSense, DualShock 4...). They are only looked at, never opened.
void readSdl(Pads& p) {
    const HMODULE m = GetModuleHandleW(L"SDL3.dll");
    if (!m) return;
    const auto fn = [m](const char* name) { return reinterpret_cast<void*>(GetProcAddress(m, name)); };
    static const auto list = reinterpret_cast<uint32_t* (*)(int*)>(fn("SDL_GetGamepads"));
    static const auto from = reinterpret_cast<void* (*)(uint32_t)>(fn("SDL_GetGamepadFromID"));
    static const auto button = reinterpret_cast<bool (*)(void*, int)>(fn("SDL_GetGamepadButton"));
    static const auto axis = reinterpret_cast<int16_t (*)(void*, int)>(fn("SDL_GetGamepadAxis"));
    static const auto type = reinterpret_cast<int (*)(void*)>(fn("SDL_GetGamepadType"));
    static const auto release = reinterpret_cast<void (*)(void*)>(fn("SDL_free"));
    if (!list || !from || !button || !axis || !type || !release) return;
    int n = 0;
    uint32_t* ids = list(&n);
    for (int i = 0; ids && i < n; ++i) {
        void* const pad = from(ids[i]);
        if (!pad) continue;
        bool moved = false;
        for (int b = 0; b < 21; ++b) moved |= button(pad, b);
        for (int a = 0; a < 6; ++a) moved |= abs(int(axis(pad, a))) > 14000;
        const int t = type(pad);  // 4 to 6: PlayStation 3, 4, 5. 7 to 10: Nintendo Switch, whose left button is Y
        p.add(moved, button(pad, 2), t >= 4 && t <= 6 ? row::Shape::Square : t >= 7 && t <= 10 ? row::Shape::LetterY : playstationIcons() ? row::Shape::Square : row::Shape::LetterX);
    }
    if (ids) release(ids);
}

// A key or a mouse button is down, or the mouse has moved.
bool deskUsed() {
    static POINT was = [] { POINT p{}; return GetCursorPos(&p), p; }();
    POINT now{};
    GetCursorPos(&now);
    const bool moved = abs(now.x - was.x) + abs(now.y - was.y) > 6;
    was = now;
    if (moved) return true;
    for (int k = 1; k < 255; ++k)
        if ((k < VK_GAMEPAD_A || k > VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT) && (GetAsyncKeyState(k) & 0x8000)) return true;
    return false;
}

// ---- The window -----------------------------------------------------------

HWND gameWindow() {
    struct Find { HWND best; LONG area; } f{};
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || IsIconic(h)) return TRUE;
        if (GetWindowLongPtrW(h, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT)) return TRUE;
        RECT r{};
        GetClientRect(h, &r);
        auto* f = reinterpret_cast<Find*>(p);
        if (r.right >= 640 && r.bottom >= 360 && r.right * r.bottom > f->area) f->best = h, f->area = r.right * r.bottom;
        return TRUE;
    }, reinterpret_cast<LPARAM>(&f));
    return f.best;
}

void put(HWND window, const std::vector<uint32_t>& px, int w, int h, POINT at) {
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    const HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    const HBITMAP bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bmp && bits) {
        memcpy(bits, px.data(), px.size() * 4);
        const HGDIOBJ old = SelectObject(dc, bmp);
        SIZE size{w, h};
        POINT from{0, 0};
        BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(window, screen, &at, &size, dc, &from, 0, &blend, ULW_ALPHA);
        SelectObject(dc, old);
    }
    if (bmp) DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
}

// The screen's pixels in a box, top row first.
std::vector<uint32_t> look(int x, int y, int w, int h) {
    std::vector<uint32_t> px;
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    const HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    const HBITMAP bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bmp && bits) {
        const HGDIOBJ old = SelectObject(dc, bmp);
        if (BitBlt(dc, 0, 0, w, h, screen, x, y, SRCCOPY)) {
            GdiFlush();
            px.assign(static_cast<uint32_t*>(bits), static_cast<uint32_t*>(bits) + size_t(w) * h);
        }
        SelectObject(dc, old);
    }
    if (bmp) DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    return px;
}

void enter(bool down) {  // the layers' keyboard has Enter as the pad's A (Cross)
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = VK_RETURN, in.ki.wScan = 0x1C;  // both: some layers go by the one, some by the other
    in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof in);
}

DWORD WINAPI run(void*) {
    std::vector<uint8_t> fonts;
    std::string why;
    const wchar_t* const kClass = L"SandboxModeLanding";
    WNDCLASSW c{};
    c.lpfnWndProc = DefWindowProcW;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = kClass;
    RegisterClassW(&c);
    const HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kClass, L"",
                                        WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, c.hInstance, nullptr);
    // As the game does: the buttons of what was used last, and a pad's before anything was
    row::Shape shape = row::Shape::KeyB, shown = shape;
    bool first = true;
    const auto prompt = [&](const std::wstring& text, float disc, row::Picture& p) { return row::draw(fonts, row::kFont, text, shape, disc, p, &why); };
    const auto word = [&](const std::wstring& own, const wchar_t* english) { return row::has(fonts, row::kFont, own) ? own : std::wstring(english); };
    std::wstring name, picked, impossible;

    bool was = true, up = false, asked = false, go = false, saidFound = false;
    Row at;             // the game's own prompts, in the strip
    POINT place{-1, -1};
    int height = 0, presses = 0, misses = 0;
    std::wstring drawn;
    ULONGLONG lookAt = 0, pressAt = 0, releaseAt = 0;
    const auto hide = [&] { if (up) ShowWindow(window, SW_HIDE); up = false, drawn.clear(); };
    while (window && g_run.load()) {
        MSG m;
        while (PeekMessageW(&m, window, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        const ULONGLONG t = GetTickCount64();
        const HWND game = gameWindow();
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        const bool here = game && pid == GetCurrentProcessId();
        if (releaseAt && t >= releaseAt) enter(false), releaseAt = 0;
        if (here && t >= lookAt) {
            lookAt = t + 80;
            RECT r{};
            POINT o{};
            GetClientRect(game, &r), ClientToScreen(game, &o);
            // The strip at the bottom right where the game puts its prompts
            const int x0 = r.right * 3 / 10, y0 = r.bottom * 21 / 25, w = r.right - x0, h = r.bottom - y0;
            if (o.x != place.x || o.y != place.y || r.bottom != height) hide(), at = Row{}, place = o, height = r.bottom;
            // Ours is in the picture too once it is up: then only the game's own part is looked at
            const int from = up ? max(0, at.left - at.disc / 3) : 0;
            Row now = find(look(o.x + x0 + from, o.y + y0, w - from, h), w - from, h, r.bottom);
            now.left += from, now.right += from;
            const bool same = now.found && (!at.found || !up || (abs(now.left - at.left) <= 2 && abs(now.middle - at.middle) <= 2));
            if (!same) {
                if (++misses >= 2) hide(), at = Row{};
            } else {
                misses = 0;
                if (!up) {  // asked now: the game has its texts once it shows its prompts
                    g_host.words(name, picked, impossible);
                    name = word(name, L"SANDBOX"), picked = word(picked, L"SANDBOX PICKED"), impossible = word(impossible, L"SANDBOX NOT POSSIBLE");
                }
                const std::wstring& text = g_copy.load() < 0 && g_wanted.load() ? impossible : go && presses > 3 ? picked : name;
                if (!up || text != drawn || shape != shown) {
                    if (!up) at = now;
                    row::Picture p;
                    if (!prompt(text, float(at.disc) - 0.4f, p)) return g_host.log(why.c_str()), 0;
                    const int x = o.x + x0 + at.left - int(std::lround(at.disc * 0.79f)) - p.right, y = o.y + y0 + at.middle - int(p.middle);
                    put(window, p.px, p.w, p.h, {x, y});
                    if (!up) SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                    up = true, drawn = text, shown = shape, g_shown = true;
                    if (!saidFound) {
                        char line[160];
                        sprintf_s(line, "the start screen's prompts: at %d, %d, a button of %d pixels in a window %d high", x0 + at.left, y0 + at.middle, at.disc, r.bottom);
                        g_host.log(line), saidFound = true;
                    }
                }
            }
        } else if (!here) {
            hide();
        }
        Pads pads;
        readXInput(pads), readSdl(pads);
        if (first && pads.there) shape = pads.shape;
        first = false;
        if (here && pads.used) shape = pads.shape;
        else if (here && !go && deskUsed()) shape = row::Shape::KeyB;  // once picked, the Enter is ours
        // B on the keyboard; the square of a PlayStation pad is X on an Xbox one
        const bool now = here && ((GetAsyncKeyState('B') & 0x8000) || pads.west);
        if (now && !was && up) go = true, g_wanted = true;
        was = now;
        if (g_wanted.load() && g_copy.load() == 0) {  // the copy, while the player is still on this screen
            if (!asked) asked = g_host.makeCopy();
            g_copy = g_host.copyState();
        }
        // The copy is made: the game is started as Cross does it, until its prompts are gone
        if (go && here && up && g_copy.load() == 1 && t >= pressAt && presses < 60) {
            enter(true);
            releaseAt = t + 150, pressAt = t + 2000, ++presses;
        }
        Sleep(15);
    }
    if (releaseAt) enter(false);
    if (window) DestroyWindow(window);
    return 0;
}

}  // namespace

Row find(const std::vector<uint32_t>& px, int w, int h, int windowHeight) {
    Row r;
    if (w < 40 || h < 20 || px.size() != size_t(w) * h) return r;
    // The screen is one dark colour (32, 32, 44) but for its prompts
    size_t back = 0;
    std::vector<int> rows(h, 0), cols(w, 0);
    const auto bright = [&](int x, int y) {
        const uint32_t c = px[size_t(y) * w + x];
        return (c & 255) > 150 && (c >> 8 & 255) > 150 && (c >> 16 & 255) > 150;
    };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint32_t c = px[size_t(y) * w + x];
            back += abs(int(c & 255) - 44) < 12 && abs(int(c >> 8 & 255) - 32) < 12 && abs(int(c >> 16 & 255) - 32) < 12;
            if (bright(x, y)) ++rows[y], ++cols[x];
        }
    if (back * 100 < px.size() * 70) return r;
    int top = 0, bottom = h - 1;
    while (top < h && !rows[top]) ++top;
    while (bottom > top && !rows[bottom]) --bottom;
    const int band = bottom - top + 1;
    if (top >= h || band * 1000 < windowHeight * 14 || band * 1000 > windowHeight * 45) return r;  // one line, of a prompt's height
    r.left = -1;
    for (int x = 0; x < w; ++x) {
        if (!cols[x]) continue;
        if (r.left < 0) r.left = x;
        int end = x;
        while (end + 1 < w && cols[end + 1]) ++end;
        int a = h, b = -1;
        for (int y = top; y <= bottom; ++y)
            for (int i = x; i <= end; ++i)
                if (bright(i, y)) a = min(a, y), b = max(b, y);
        const int high = b - a + 1, wide = end - x + 1;
        // A button, or a key's cap: higher than the letters, and as wide as it is high or more
        if (high * 100 >= band * 80 && wide * 100 >= high * 85 && wide <= high * 4 && high > r.disc) r.disc = high, r.middle = (a + b + 1) / 2;
        r.right = end;
        x = end;
    }
    r.found = r.disc >= 8;
    return r;
}

void begin(const Host& host, bool picked) {
    if (g_run.exchange(true)) return;
    g_wanted = picked;
    HMODULE self;  // the thread may outlive a reload of the plugin: its code has to stay
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&run), &self);
    g_host = host;
    if (const HANDLE t = CreateThread(nullptr, 0, run, nullptr, 0, nullptr)) CloseHandle(t);
}
void end() { g_run = false; }
bool shown() { return g_shown.load(); }
bool wanted() { return g_wanted.load(); }
int copied() { return g_copy.load(); }

}  // namespace landing
