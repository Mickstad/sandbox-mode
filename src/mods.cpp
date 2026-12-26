#include "mods.h"

namespace mods {
namespace {
std::string utf8(const std::wstring& w) {
    std::string s(size_t(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), &s[0], int(s.size()), nullptr, nullptr);
    return s;
}
struct Job {
    std::vector<std::wstring> files;
    void (*log)(const char*);
    int loaded = 0;
};
// On a thread of its own: a plugin's start-up code may want more stack than a script has.
DWORD WINAPI run(void* p) {
    Job& job = *static_cast<Job*>(p);
    for (const std::wstring& name : job.files) {
        const std::wstring path = folder() + L"\\mods\\" + name;
        const HMODULE m = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!m) {
            job.log(("the mod " + utf8(name) + " didn't load (Windows error " + std::to_string(GetLastError()) + ")").c_str());
            continue;
        }
        ++job.loaded;
        job.log(("the mod " + utf8(name) + " is loaded").c_str());
        // ViceHook calls this for the plugins it loads itself
        if (const auto f = reinterpret_cast<void (*)()>(reinterpret_cast<void*>(GetProcAddress(m, "ViceHookOnLoad")))) f();
    }
    return 0;
}
}  // namespace

std::wstring folder() {
    wchar_t path[MAX_PATH * 4] = L"";
    GetModuleFileNameW(GetModuleHandleW(L"ViceHook.dll"), path, DWORD(std::size(path)));
    const std::wstring all = path;
    return all.substr(0, all.find_last_of(L'\\')) + L"\\SandboxMode";
}

std::vector<std::wstring> chosen(bool sandbox) {
    std::vector<std::wstring> out;
    const std::wstring ini = folder() + L"\\SandboxMode.ini";
    WIN32_FIND_DATAW f;
    const HANDLE find = FindFirstFileW((folder() + L"\\mods\\*.asi").c_str(), &f);  // NTFS gives them by name
    if (find == INVALID_HANDLE_VALUE) return out;
    do
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && GetPrivateProfileIntW(sandbox ? L"sandbox" : L"story", f.cFileName, sandbox ? 1 : 0, ini.c_str())) out.push_back(f.cFileName);
    while (FindNextFileW(find, &f));
    FindClose(find);
    return out;
}

int load(bool sandbox, void (*log)(const char*)) {
    Job job{chosen(sandbox), log};
    if (job.files.empty()) return log(sandbox ? "no mod to load for the sandbox" : "the story starts without any mod"), 0;
    const HANDLE t = CreateThread(nullptr, 0, run, &job, 0, nullptr);
    if (!t) return 0;
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
    return job.loaded;
}
}  // namespace mods
