#include "owncopy.h"

#include "landing.h"  // windows.h as this plugin wants it

#include <algorithm>
#include <vector>

namespace owncopy {
namespace {
constexpr wchar_t kTitle[] = L"\\7952987A\\saves";

bool folder(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
std::wstring env(const wchar_t* name) {
    std::wstring v(32768, L'\0');
    v.resize(GetEnvironmentVariableW(name, &v[0], DWORD(v.size())));
    return v;
}
std::vector<WIN32_FIND_DATAW> entries(const std::wstring& dir) {
    std::vector<WIN32_FIND_DATAW> out;
    WIN32_FIND_DATAW f;
    const HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return out;
    do
        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..")) out.push_back(f);
    while (FindNextFileW(h, &f));
    FindClose(h);
    return out;
}
uint64_t sizeOf(const WIN32_FIND_DATAW& f) { return uint64_t(f.nFileSizeHigh) << 32 | f.nFileSizeLow; }

bool copy(const std::wstring& from, const std::wstring& to, int depth, int& files) {
    if (depth > 10 || (!CreateDirectoryW(to.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)) return false;
    for (const auto& f : entries(from)) {
        const std::wstring a = from + L"\\" + f.cFileName, b = to + L"\\" + f.cFileName;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) return false;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!copy(a, b, depth + 1, files)) return false;
            continue;
        }
        WIN32_FILE_ATTRIBUTE_DATA d{};
        if (!CopyFileW(a.c_str(), b.c_str(), TRUE) || !GetFileAttributesExW(b.c_str(), GetFileExInfoStandard, &d) ||
            (uint64_t(d.nFileSizeHigh) << 32 | d.nFileSizeLow) != sizeOf(f) || ++files > 20000)
            return false;
    }
    return true;
}
// Only ever a folder this file made: its parent is ours and its name is a stamp.
void remove(const std::wstring& dir) {
    for (const auto& f : entries(dir)) {
        const std::wstring p = dir + L"\\" + f.cFileName;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) remove(p);
        else DeleteFileW(p.c_str());
    }
    RemoveDirectoryW(dir.c_str());
}
bool stamp(const std::wstring& n) {
    if (n.size() != 15 || n[8] != L'-') return false;
    for (size_t i = 0; i < n.size(); ++i)
        if (i != 8 && (n[i] < L'0' || n[i] > L'9')) return false;
    return true;
}
}  // namespace

std::wstring find() {
    std::vector<std::wstring> found;
    const auto add = [&found](const std::wstring& data) {
        const std::wstring p = data + kTitle;
        if (data.size() > 2 && folder(p) && std::find(found.begin(), found.end(), p) == found.end()) found.push_back(p);
    };
    wchar_t* const all = GetEnvironmentStringsW();
    for (const wchar_t* p = all; p && *p; p += wcslen(p) + 1) {
        const std::wstring line = p;
        const size_t eq = line.find(L'=', 1);
        const std::wstring end = L"_DATA_DIR";
        if (eq != std::wstring::npos && eq > end.size() && !_wcsnicmp(line.c_str() + eq - end.size(), end.c_str(), end.size())) add(line.substr(eq + 1));
    }
    if (all) FreeEnvironmentStringsW(all);
    if (!found.empty()) return found.size() == 1 ? found[0] : std::wstring();

    wchar_t exe[MAX_PATH * 4] = L"";
    GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
    const std::wstring path = exe, beside = path.substr(0, path.find_last_of(L'\\'));
    std::wstring name = path.substr(beside.size() + 1);
    name = name.substr(0, name.find_last_of(L'.'));
    // larp and its forks use the folder beside the program when there is one
    add(beside + L"\\data");
    if (!found.empty()) return found[0];
    add(beside.substr(0, beside.find_last_of(L'\\')) + L"\\data");
    if (const std::wstring local = env(L"LOCALAPPDATA"); !local.empty()) add(local + L"\\" + name + L"\\data"), add(local + L"\\larp\\data");
    return found.size() == 1 ? found[0] : std::wstring();
}

std::string make(const std::wstring& saves) {
    std::wstring dir = env(L"LOCALAPPDATA");
    if (dir.empty() || saves.empty()) return {};
    for (const wchar_t* part : {L"\\SandboxMode", L"\\copies"}) dir += part, CreateDirectoryW(dir.c_str(), nullptr);
    SYSTEMTIME t;
    GetLocalTime(&t);
    char name[32];
    sprintf_s(name, "%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const std::wstring to = dir + L"\\" + std::wstring(name, name + strlen(name));
    int files = 0;
    if (folder(to) || !copy(saves, to, 0, files) || !files) return {};
    std::vector<std::wstring> old;
    for (const auto& f : entries(dir))
        if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && stamp(f.cFileName)) old.push_back(f.cFileName);
    std::sort(old.begin(), old.end());
    for (size_t i = 0; i + 5 < old.size(); ++i) remove(dir + L"\\" + old[i]);
    return name;
}
}  // namespace owncopy
