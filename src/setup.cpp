// Chiev VI setup: one .exe for people who have never installed a mod. It carries the Chiev VI files inside it. The
// user points it at two things: the game folder, and larp (its larp.exe, or the larp folder: the release's Larp\
// with bin\larp.exe, or a source build with target\release\larp.exe). It then puts:
//   <game>\shvi\...                       the menu (plugins\trainer.asi), languages, native table, the core's copy
//   <larp.exe folder>\mods\shvi_core.dll  the core. larp loads every DLL in <larp root>\mods, <exe dir>\mods and
//                                         %LOCALAPPDATA%\larp\mods (the first file of a name wins), so a copy already
//                                         in one of the others is replaced by the new one too.
// It goes online for one thing only, when the user presses "Check for updates": it asks GitHub for the latest
// release of Lechefdev/chiev-vi and, if that is newer and the user says yes, downloads its Chiev-VI-Setup.exe,
// checks the SHA-256 published with the release, puts it in place of this program and starts it. Nothing about
// the PC is sent, and nothing runs in the background. The menu and the core in the game never go online.
//
// Without arguments (or with only --updated, after an update) it opens a window. For tests it also runs without one:
//   Chiev-VI-Setup.exe --action install|uninstall|check --game DIR --larp EXE_OR_DIR [--localappdata DIR] [--log FILE] [--force]
//   Chiev-VI-Setup.exe --action update-check              (asks GitHub for the latest version)
//   Chiev-VI-Setup.exe --action update-fetch --out FILE   (downloads the latest Setup.exe and checks its SHA-256)
// (exit code 0 when everything is fine, 1 otherwise).
#ifndef UNICODE
#define UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <dxgi.h>
#include <shlwapi.h>
#include <objidl.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <cwctype>
#include <string>
#include <tuple>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
}  // namespace Gdiplus
#include <gdiplus.h>

#include "payload_ids.h"

namespace {

constexpr wchar_t kExeName[] = L"game_scarlett_master.exe";
constexpr wchar_t kTitle[] = L"Chiev Launcher " CHIEV_VERSION_W;
constexpr wchar_t kLarpFile[] = L"chiev-larp.txt";  // in <game>\shvi: the larp.exe picked, for Check and Uninstall

// ------------------------------------------------------------------ text helpers
std::wstring Widen(const std::string& s) {
    if (s.empty()) return {};
    UINT cp = CP_UTF8;
    int n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) { cp = CP_ACP; n = MultiByteToWideChar(cp, 0, s.data(), static_cast<int>(s.size()), nullptr, 0); }
    std::wstring w(static_cast<std::size_t>(std::max(n, 0)), L'\0');
    if (n > 0) MultiByteToWideChar(cp, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}
std::string Narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(std::max(n, 0)), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
std::wstring Lower(std::wstring s) {
    for (wchar_t& c : s) c = static_cast<wchar_t>(std::towlower(c));
    return s;
}
bool EndsWith(const std::wstring& s, const std::wstring& tail) {
    return s.size() >= tail.size() && Lower(s.substr(s.size() - tail.size())) == Lower(tail);
}
std::wstring Join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    return (a.back() == L'\\' || a.back() == L'/') ? a + b : a + L"\\" + b;
}
std::wstring Parent(const std::wstring& p) {
    const auto i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? std::wstring() : p.substr(0, i);
}
std::wstring Leaf(const std::wstring& p) {
    const auto i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? p : p.substr(i + 1);
}
// A path the way people actually write it: BOM, quotes, spaces, several lines, a trailing slash.
std::wstring CleanDir(std::wstring s) {
    if (!s.empty() && s[0] == 0xFEFF) s.erase(0, 1);
    const std::size_t start = s.find_first_not_of(L"\r\n");
    if (start == std::wstring::npos) return {};
    s = s.substr(start);
    s = s.substr(0, s.find_first_of(L"\r\n"));
    auto trim = [](std::wstring& t, const wchar_t* chars) {
        const auto a = t.find_first_not_of(chars);
        if (a == std::wstring::npos) { t.clear(); return; }
        t = t.substr(a, t.find_last_not_of(chars) - a + 1);
    };
    trim(s, L" \t");
    trim(s, L"\"");
    trim(s, L" \t");
    while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
    return s;
}

// ------------------------------------------------------------------ file helpers
bool IsFile(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return !p.empty() && a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool IsDir(const std::wstring& p) {
    const DWORD a = GetFileAttributesW(p.c_str());
    return !p.empty() && a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
bool IsGameDir(const std::wstring& d) { return !d.empty() && IsFile(Join(d, kExeName)); }
bool MakeDirs(const std::wstring& d) {
    if (d.empty() || IsDir(d)) return true;
    const int r = SHCreateDirectoryExW(nullptr, d.c_str(), nullptr);
    return r == ERROR_SUCCESS || r == ERROR_ALREADY_EXISTS || r == ERROR_FILE_EXISTS;
}
bool ReadAll(const std::wstring& p, std::string& out, long long limit = 64ll << 20) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < limit;
    if (ok) {
        out.resize(static_cast<std::size_t>(size.QuadPart));
        DWORD got = 0;
        ok = out.empty() || (ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size());
    }
    CloseHandle(h);
    return ok;
}
DWORD WriteInPlace(const std::wstring& p, const void* data, std::size_t size, DWORD disposition) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD put = 0;
    BOOL ok = size == 0 || WriteFile(h, data, static_cast<DWORD>(size), &put, nullptr);
    if (ok) ok = SetEndOfFile(h);
    const DWORD err = ok && put == size ? 0 : (GetLastError() ? GetLastError() : ERROR_WRITE_FAULT);
    CloseHandle(h);
    return err;
}
// Whether this user may delete (so also replace by rename) an existing file. Some game folders let users
// write and overwrite files but not delete or rename them.
bool CanDelete(const std::wstring& p) {
    HANDLE h = CreateFileW(p.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}
// A new file is written straight away. An existing one is replaced through a temporary file, so a failed write
// never leaves half a DLL behind, where the folder allows renames; elsewhere it is overwritten in place.
// Returns the Windows error.
DWORD WriteAll(const std::wstring& p, const void* data, std::size_t size) {
    if (!MakeDirs(Parent(p))) return GetLastError() ? GetLastError() : ERROR_PATH_NOT_FOUND;
    const std::wstring tmp = p + L".chiev-new";
    DeleteFileW(tmp.c_str());  // a leftover of an older installer, where it can go
    if (!IsFile(p)) return WriteInPlace(p, data, size, CREATE_NEW);
    if (!CanDelete(p)) return WriteInPlace(p, data, size, OPEN_EXISTING);
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD put = 0;
    const BOOL ok = size == 0 || WriteFile(h, data, static_cast<DWORD>(size), &put, nullptr);
    DWORD err = ok && put == size ? 0 : (GetLastError() ? GetLastError() : ERROR_WRITE_FAULT);
    CloseHandle(h);
    if (!err && !MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err = GetLastError();
    if (err) DeleteFileW(tmp.c_str());
    return err;
}
DWORD WriteText(const std::wstring& p, const std::wstring& text) {
    const std::string s = Narrow(text) + "\r\n";
    return WriteAll(p, s.data(), s.size());
}
std::wstring ReadDirFile(const std::wstring& f) {
    std::string bytes;
    if (!IsFile(f) || !ReadAll(f, bytes)) return {};
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF && static_cast<unsigned char>(bytes[1]) == 0xBB &&
        static_cast<unsigned char>(bytes[2]) == 0xBF)
        bytes.erase(0, 3);
    return CleanDir(Widen(bytes));
}
std::vector<std::wstring> SubDirs(const std::wstring& d) {
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileExW(Join(d, L"*").c_str(), FindExInfoBasic, &fd, FindExSearchLimitToDirectories, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        out.push_back(Join(d, n));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return out;
}
std::wstring Env(const wchar_t* name) {
    wchar_t buf[2048];
    const DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    return n && n < std::size(buf) ? std::wstring(buf, n) : std::wstring();
}
std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::wstring out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) out = p;
    CoTaskMemFree(p);
    return out;
}
bool RegValueSet(HKEY root, const wchar_t* key, const wchar_t* name) {
    DWORD size = 0;
    return RegGetValueW(root, key, name, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, nullptr, nullptr, &size) == ERROR_SUCCESS &&
           size > sizeof(wchar_t);
}
std::wstring ErrorText(DWORD e) {
    wchar_t* msg = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, e, 0,
                   reinterpret_cast<LPWSTR>(&msg), 0, nullptr);
    std::wstring s = msg ? msg : L"error " + std::to_wstring(e);
    LocalFree(msg);
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r' || s.back() == L' ' || s.back() == L'.')) s.pop_back();
    return s;
}

// ------------------------------------------------------------------ larp
// larp.exe from what the user picked: the exe itself, or a folder holding it (the release's Larp\ -> bin\larp.exe,
// a source build -> target\release\larp.exe). Also the larp-based hosts: VODKA (vodka.exe), LarpCity Neo
// (LarpNeo\bin\larp.exe), Clancy (Clancy\bin\clancy.exe), mothercore (mothercore.exe), Luna (luna.exe) and MiniXS.
std::wstring ResolveLarp(const std::wstring& picked) {
    const std::wstring p = CleanDir(picked);
    if (p.empty()) return {};
    if (IsFile(p)) return EndsWith(p, L".exe") ? p : std::wstring();
    for (const wchar_t* rel : {L"larp.exe", L"bin\\larp.exe", L"target\\release\\larp.exe", L"release\\larp.exe", L"Larp\\bin\\larp.exe",
                               L"larp\\target\\release\\larp.exe", L"LarpNeo\\bin\\larp.exe", L"vodka.exe", L"bin\\vodka.exe",
                               L"target\\release\\vodka.exe", L"clancy.exe", L"bin\\clancy.exe", L"Clancy\\bin\\clancy.exe",
                               L"target\\release\\clancy.exe", L"mothercore.exe", L"bin\\mothercore.exe", L"luna.exe", L"bin\\luna.exe",
                               L"MiniXS.exe"})
        if (IsFile(Join(p, rel))) return Join(p, rel);
    return {};
}
// larp 1.1.8 and newer have the built-in mods\ loader; the name of its switch-off variable is in the exe (LarpCity
// Neo keeps it as a UTF-16 string).
enum class LarpKind { Missing, NoLoader, Ok };
LarpKind CheckLarp(const std::wstring& exe) {
    if (!IsFile(exe)) return LarpKind::Missing;
    std::string bytes;
    if (!ReadAll(exe, bytes, 1ll << 30)) return LarpKind::Missing;
    // LARP_NO_MODS, and the forks' own names for it (CLANCY_NO_MODS, MOTHERCORE_NO_MODS; Luna builds LUNA_ / LARP_ at
    // run time): any "_NO_MODS", 8-bit or UTF-16.
    static const std::string wide("_\0N\0O\0_\0M\0O\0D\0S\0", 16);
    return bytes.find("_NO_MODS") != std::string::npos || bytes.find(wide) != std::string::npos ? LarpKind::Ok : LarpKind::NoLoader;
}

// ------------------------------------------------------------------ what Chiev VI needs from the PC and the game
// Chiev VI is built with the C++ runtime inside it (no Visual C++ redistributable to install). Its core needs
// Direct3D 12, DXGI and the D3D shader compiler (d3dcompiler_47.dll), all part of Windows 10 and 11. The game must
// be the build its native table and signatures are for: build 1794606036, the Xbox Series 1.0.2.1 exe, whose PE
// header date stamp is 0x6AF783D4.
constexpr std::uint32_t kGameStamp = 0x6AF783D4u;
constexpr wchar_t kGameBuild[] = L"Xbox build 1.0.2.1";
bool PeStamp(const std::wstring& exe, std::uint32_t* stamp) {
    HANDLE h = CreateFileW(exe.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    unsigned char hdr[4096] = {};
    DWORD got = 0;
    const bool read = ReadFile(h, hdr, sizeof(hdr), &got, nullptr) && got >= 0x40;
    CloseHandle(h);
    if (!read || hdr[0] != 'M' || hdr[1] != 'Z') return false;
    std::uint32_t pe = 0;
    std::memcpy(&pe, hdr + 0x3C, 4);
    if (pe + 12 > got || std::memcmp(hdr + pe, "PE\0\0", 4) != 0) return false;
    std::memcpy(stamp, hdr + pe + 8, 4);
    return true;
}
enum class GameKind { Missing, Unreadable, Other, Ok };
GameKind CheckGame(const std::wstring& dir, std::uint32_t* stamp) {
    if (!IsGameDir(dir)) return GameKind::Missing;
    if (!PeStamp(Join(dir, kExeName), stamp)) return GameKind::Unreadable;
    return *stamp == kGameStamp ? GameKind::Ok : GameKind::Other;
}
DWORD WindowsBuild(DWORD* major) {
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    OSVERSIONINFOW v{sizeof(v)};
    if (auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"))) fn(&v);
    *major = v.dwMajorVersion;
    return v.dwBuildNumber;
}
std::wstring Hex8(std::uint32_t v) {
    wchar_t b[16];
    swprintf_s(b, L"%08X", v);
    return b;
}

// ------------------------------------------------------------------ the files inside this program
struct PayloadFile {
    int id;
    const wchar_t* rel;  // under <game>\shvi
};
constexpr PayloadFile kPayload[] = {
    {IDR_SHVI_CORE, L"shvi_core.dll"},
    {IDR_TRAINER, L"plugins\\trainer.asi"},
    {IDR_NATIVES, L"natives\\1794606036.json"},
#ifdef IDR_LANG_AR
    {IDR_LANG_AR, L"lang\\ar.txt"},
    {IDR_LANG_ES, L"lang\\es.txt"},
    {IDR_LANG_FR, L"lang\\fr.txt"},
    {IDR_LANG_PT, L"lang\\pt.txt"},
    {IDR_LANG_ZH, L"lang\\zh.txt"},
#endif
};
// Modmee Character Editor and VISE: under the folder of larp.exe (VISE is loaded by larp through its xinput1_4.dll,
// Modmee is a VISE plugin). keep: the player's own settings, not replaced when there.
struct AddonFile {
    const wchar_t* rel;
    bool keep;
};
constexpr AddonFile kModmee[] = {
    {L"xinput1_4.dll", false},
    {L"vise_core.dll", false},
    {L"vise.ini", true},
    {L"vise-bundle.json", false},
    {L"profiles\\1.0.2.1.json", false},
    {L"profiles\\natives.1.0.2.1.json", false},
    {L"LICENSE-VISE.txt", false},
    {L"plugins\\modmee.asi", false},  // Modmee 0.20+ (before: lucia_mandy.asi, which modmee.asi switches off itself)
    {L"plugins\\modmee_core\\modmee_core.dll", false},
    {L"plugins\\modmee_people.txt", true},
    {L"plugins\\modmee_src_shape.txt", false},
    {L"plugins\\modmee_controls_default.txt", true},
    {L"plugins\\modmee_controls_default_072b3ff4.txt", true},
    {L"plugins\\Modmee-LICENSE.txt", false},
    {L"plugins\\Modmee-NOTICE.md", false},
    {L"plugins\\Modmee-NOTICE-Z-ROX.md", false},
};
bool Resource(int id, const void** data, std::size_t* size);
bool HasModmee() {
    const void* d = nullptr;
    std::size_t n = 0;
    return Resource(IDR_MM_FIRST, &d, &n);
}
bool EnsureMenu(std::wstring* err);  // launcher.inc
// Chiev Launcher carries no menu: the Chiev VI menu's files (core, menu, natives, languages, Modmee) are read from
// the menu's own Chiev-VI-Setup.exe, taken from github.com/Lechefdev/chiev-vi's latest release and opened as data
// only (LOAD_LIBRARY_AS_DATAFILE: nothing in it runs). See EnsureMenu in launcher.inc.
HMODULE g_menuModule = nullptr;
std::wstring g_menuVersion;  // the Chiev VI menu version that module is, "" until fetched
bool IsMenuFile(int id) { return id != IDR_LOGO && id != IDI_CHIEV && id != IDR_TRANSLATIONS; }
bool Resource(int id, const void** data, std::size_t* size) {
    HMODULE from = nullptr;
    if (IsMenuFile(id)) {
        if (!g_menuModule) return false;
        from = g_menuModule;
    }
    HRSRC r = FindResourceW(from, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    if (!r) return false;
    HGLOBAL g = LoadResource(from, r);
    if (!g) return false;
    *data = LockResource(g);
    *size = SizeofResource(from, r);
    return *data != nullptr && *size > 0;
}

#include "i18n.inc"

// ------------------------------------------------------------------ updates (only when the user asks)
// The launcher's own updates (the Chiev VI menu has its own repository and releases).
constexpr char kDownloadPrefix[] = "https://github.com/Lechefdev/chiev-launcher/releases/download/";
constexpr char kSetupAsset[] = "Chiev-Launcher.exe";

// An HTTPS GET (redirects followed: GitHub sends downloads on to its file host). The HTTP status, 0 when it failed.
int HttpsGet(const std::wstring& url, std::string& body, std::size_t limit, std::wstring* err, std::atomic<std::size_t>* progress = nullptr) {
    body.clear();
    URL_COMPONENTS uc{sizeof(uc)};
    wchar_t host[256] = {}, path[2048] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(std::size(host));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) { *err = T(L"not an https address"); return 0; }
    HINTERNET s = WinHttpOpen(L"Chiev-VI-Setup/" CHIEV_VERSION_W, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(L"Chiev-VI-Setup/" CHIEV_VERSION_W, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET c = s ? WinHttpConnect(s, host, uc.nPort, 0) : nullptr;
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
    int status = 0;
    if (r && WinHttpSendRequest(r, L"Accept: application/vnd.github+json, application/octet-stream\r\n", static_cast<DWORD>(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, nullptr)) {
        DWORD code = 0, size = sizeof(code);
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX);
        status = static_cast<int>(code);
        for (;;) {
            DWORD avail = 0;
            if (!WinHttpQueryDataAvailable(r, &avail)) { status = 0; break; }
            if (!avail) break;
            if (body.size() + avail > limit) { *err = T(L"the answer is too large"); status = 0; break; }
            const std::size_t at = body.size();
            body.resize(at + avail);
            DWORD got = 0;
            if (!WinHttpReadData(r, body.data() + at, avail, &got)) { status = 0; break; }
            body.resize(at + got);
            if (progress) progress->store(body.size());
        }
    }
    if (!status && err->empty()) {
        const DWORD e = GetLastError();
        *err = e ? F(L"no connection to %1 (%2)", host, std::to_wstring(e)) : F(L"no answer from %1", host);
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
    return status;
}
// A repository's latest release from GitHub's API; when GitHub refuses (60 requests an hour without a sign-in, or down),
// the copy chiev.chiefos.fun keeps of it (the same answer, the same SHA-256 digests; downloads still come from GitHub).
int GitHubLatest(const std::string& repo, std::string& json, std::wstring* err) {
    const int status = HttpsGet(L"https://api.github.com/repos/" + Widen(repo) + L"/releases/latest", json, 8u << 20, err);
    if (status == 200) return status;
    std::string copy;
    std::wstring e2;
    if (HttpsGet(L"https://chiev.chiefos.fun/api/v1/releases/latest?repo=" + Widen(repo), copy, 8u << 20, &e2) == 200 &&
        copy.find("\"tag_name\"") != std::string::npos) {
        json = std::move(copy);
        if (err) err->clear();
        return 200;
    }
    return status;
}

// The string value of the first "key" at or after `from` in a JSON text (escapes decoded; \u only for ASCII).
// npos in *at when there is none.
std::string JsonString(const std::string& json, const char* key, std::size_t from, std::size_t* at = nullptr) {
    const std::string k = std::string("\"") + key + "\"";
    for (std::size_t p = json.find(k, from); p != std::string::npos; p = json.find(k, p + 1)) {
        std::size_t i = p + k.size();
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n')) ++i;
        if (i >= json.size() || json[i] != ':') continue;
        ++i;
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n')) ++i;
        if (i >= json.size() || json[i] != '"') continue;
        std::string out;
        for (++i; i < json.size() && json[i] != '"'; ++i) {
            if (json[i] != '\\' || i + 1 >= json.size()) { out += json[i]; continue; }
            const char e = json[++i];
            if (e == 'n') out += '\n';
            else if (e == 't') out += '\t';
            else if (e == 'r') out += '\r';
            else if (e == 'u' && i + 4 < json.size()) {
                const unsigned v = std::strtoul(json.substr(i + 1, 4).c_str(), nullptr, 16);
                out += v < 0x80 ? static_cast<char>(v) : '?';
                i += 4;
            } else out += e;
        }
        if (at) *at = p;
        return out;
    }
    if (at) *at = std::string::npos;
    return {};
}
bool IsHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
std::string UpperHex(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
// The SHA-256 the release notes give for a file: "`Chiev-VI-Setup.exe`: `B746...`". Empty when there is none.
std::string NotesHash(const std::string& notes, const char* file) {
    for (std::size_t p = notes.find(file); p != std::string::npos; p = notes.find(file, p + 1)) {
        std::size_t i = p + std::strlen(file);
        while (i < notes.size() && std::strchr("`*: \t", notes[i])) ++i;
        std::size_t n = 0;
        while (i + n < notes.size() && IsHex(notes[i + n])) ++n;
        if (n == 64) return UpperHex(notes.substr(i, 64));
    }
    return {};
}
// "v0.5.1" or "0.5" -> {0, 5, 1}.
std::vector<int> VersionParts(const std::string& v) {
    std::vector<int> out;
    std::size_t i = (!v.empty() && (v[0] == 'v' || v[0] == 'V')) ? 1 : 0;
    while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i]))) {
        int n = 0;
        while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i]))) n = n * 10 + (v[i++] - '0');
        out.push_back(n);
        if (i < v.size() && v[i] == '.') ++i;
        else break;
    }
    return out;
}
bool NewerVersion(const std::string& latest, const std::string& mine) {
    std::vector<int> a = VersionParts(latest), b = VersionParts(mine);
    if (a.empty()) return false;
    const std::size_t n = std::max(a.size(), b.size());
    a.resize(n, 0);
    b.resize(n, 0);
    return a > b;
}
std::string Sha256Hex(const std::string& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    unsigned char digest[32] = {};
    bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
              BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) >= 0 &&
              BCryptHashData(h, reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())), static_cast<ULONG>(data.size()), 0) >= 0 &&
              BCryptFinishHash(h, digest, sizeof(digest), 0) >= 0;
    if (h) BCryptDestroyHash(h);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok) return {};
    std::string out;
    char b[3];
    for (unsigned char d : digest) {
        std::snprintf(b, sizeof(b), "%02X", d);
        out += b;
    }
    return out;
}

struct Release {
    std::string version;   // "0.5.2"
    std::string url;       // the Setup.exe download
    std::string sha256;    // upper-case hex, from the release notes (or GitHub's own digest of the file)
    std::wstring error;    // why the check failed
    bool newer = false;    // newer than this installer
};
Release LatestRelease() {
    Release rel;
    std::string json;
    const int status = GitHubLatest("Lechefdev/chiev-launcher", json, &rel.error);
    if (status != 200) {
        if (status) rel.error = status == 403 ? F(L"GitHub answered %1 (too many checks: try again in an hour)", std::to_wstring(status))
                                              : F(L"GitHub answered %1", std::to_wstring(status));
        return rel;
    }
    std::string tag = JsonString(json, "tag_name", 0);
    rel.version = !tag.empty() && (tag[0] == 'v' || tag[0] == 'V') ? tag.substr(1) : tag;
    if (VersionParts(tag).empty()) { rel.error = T(L"the latest release has no version number"); return rel; }
    rel.newer = NewerVersion(tag, Narrow(CHIEV_VERSION_W));
    // The Setup.exe asset; GitHub's "digest" of an asset comes before its download address in the same object.
    std::size_t prev = 0, at = 0;
    for (std::size_t from = 0;; from = at + 1) {
        const std::string u = JsonString(json, "browser_download_url", from, &at);
        if (at == std::string::npos) break;
        if (u.size() > std::strlen(kSetupAsset) && u.compare(u.size() - std::strlen(kSetupAsset), std::string::npos, kSetupAsset) == 0 &&
            u.rfind(kDownloadPrefix, 0) == 0) {
            rel.url = u;
            std::size_t d = 0;
            const std::string digest = JsonString(json, "digest", prev, &d);
            if (d != std::string::npos && d < at && digest.rfind("sha256:", 0) == 0 && digest.size() == 71) rel.sha256 = UpperHex(digest.substr(7));
            break;
        }
        prev = at + 1;
    }
    const std::string notesHash = NotesHash(JsonString(json, "body", 0), kSetupAsset);
    if (!notesHash.empty()) rel.sha256 = notesHash;
    if (rel.url.empty()) rel.error = T(L"the latest release has no Chiev-Launcher.exe");
    else if (rel.sha256.empty()) rel.error = T(L"the latest release gives no SHA-256 for Chiev-Launcher.exe, so it can't be checked");
    return rel;
}
// Downloads the release's Setup.exe and checks it against the published SHA-256.
bool FetchSetup(const Release& rel, std::string& bytes, std::wstring* err) {
    const int status = HttpsGet(Widen(rel.url), bytes, 64u << 20, err);
    if (status != 200) {
        if (status) *err = F(L"the download answered %1", std::to_wstring(status));
        return false;
    }
    if (bytes.size() < 2 || bytes[0] != 'M' || bytes[1] != 'Z') { *err = T(L"the download is not a program"); return false; }
    const std::string got = Sha256Hex(bytes);
    if (got != rel.sha256) {
        *err = F(L"the download's SHA-256 (%1) is not the one published (%2): not installed", Widen(got), Widen(rel.sha256));
        return false;
    }
    return true;
}
std::wstring SelfPath() {
    wchar_t buf[MAX_PATH * 4] = {};
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    return n && n < std::size(buf) ? std::wstring(buf, n) : std::wstring();
}
// Puts the new Setup.exe where this one is (a running program can be renamed, not overwritten: this one becomes
// .old and is deleted on the next start). Where that folder can't be written, the new one goes to %TEMP%.
// Returns the program to start, empty on failure.
std::wstring PlaceSetup(const std::string& bytes, const std::string& version, std::wstring* err) {
    const std::wstring self = SelfPath();
    if (!self.empty()) {
        const std::wstring fresh = self + L".new", old = self + L".old";
        DeleteFileW(fresh.c_str());
        DeleteFileW(old.c_str());
        if (!WriteInPlace(fresh, bytes.data(), bytes.size(), CREATE_NEW)) {
            if (MoveFileExW(self.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                if (MoveFileExW(fresh.c_str(), self.c_str(), MOVEFILE_WRITE_THROUGH)) return self;
                MoveFileExW(old.c_str(), self.c_str(), MOVEFILE_REPLACE_EXISTING);  // put this one back
            }
            DeleteFileW(fresh.c_str());
        }
    }
    wchar_t tmp[MAX_PATH + 1] = {};
    GetTempPathW(MAX_PATH, tmp);
    const std::wstring alt = Join(tmp, L"Chiev-VI-Setup-v" + Widen(version) + L".exe");
    DeleteFileW(alt.c_str());
    if (const DWORD e = WriteInPlace(alt, bytes.data(), bytes.size(), CREATE_NEW)) { *err = F(L"could not save it: %1", ErrorText(e)); return {}; }
    return alt;
}

// ------------------------------------------------------------------ the installer itself
std::wstring WriteError(const std::wstring& file, DWORD e) {
    return e == ERROR_ACCESS_DENIED ? F(L"could not write %1: %2 (right click the installer > Run as administrator)", file, ErrorText(e))
                                    : F(L"could not write %1: %2", file, ErrorText(e));
}
enum class Kind { Info, Ok, Note, Error, Head };

struct Installer {
    std::wstring localAppData, sharedMods;
    bool force = false;
    bool modmee = false;  // also put Modmee Character Editor (and VISE) next to larp.exe
    void (*sink)(Kind, const std::wstring&, void*) = nullptr;
    void* sinkUser = nullptr;
    int errors = 0;

    void Init(const std::wstring& lad) {
        localAppData = lad.empty() ? KnownFolder(FOLDERID_LocalAppData) : lad;
        sharedMods = Join(localAppData, L"larp\\mods");
    }
    void Say(Kind k, const std::wstring& t) {
        if (k == Kind::Error) ++errors;
        if (sink) sink(k, t, sinkUser);
    }
    // Every folder this larp reads mods from, in larp's order: <root>\mods, <exe dir>\mods, %LOCALAPPDATA%\larp\mods.
    std::vector<std::wstring> ModsFolders(const std::wstring& larpExe) const {
        std::vector<std::wstring> out;
        if (!larpExe.empty()) {
            const std::wstring bin = Parent(larpExe);
            if (!Parent(bin).empty()) out.push_back(Join(Parent(bin), L"mods"));
            out.push_back(Join(bin, L"mods"));
        }
        out.push_back(sharedMods);
        return out;
    }

    // Game folders to offer: from the last install, larp's own settings, then two folders deep on every fixed drive.
    std::vector<std::wstring> FindGameDirs(const std::wstring& larpExe) const {
        std::vector<std::wstring> found;
        auto add = [&](const std::wstring& raw) {
            const std::wstring d = CleanDir(raw);
            if (!IsGameDir(d)) return;
            for (const auto& f : found)
                if (Lower(f) == Lower(d)) return;
            found.push_back(d);
        };
        add(Env(L"LARP_GAME_DIR"));
        for (const auto& m : ModsFolders(larpExe)) add(ReadDirFile(Join(m, L"shvi-game-dir.txt")));
        if (!larpExe.empty()) {
            const std::wstring bin = Parent(larpExe);
            for (const std::wstring& d : {bin, Parent(bin), Parent(Parent(bin))}) add(ReadDirFile(Join(d, L"game-dir.txt")));
        }
        wchar_t drives[512];
        const DWORD len = GetLogicalDriveStringsW(static_cast<DWORD>(std::size(drives)), drives);
        for (const wchar_t* d = drives; len && *d; d += wcslen(d) + 1) {
            if (GetDriveTypeW(d) != DRIVE_FIXED) continue;
            const std::wstring root = d;
            add(root);
            for (const auto& a : SubDirs(root)) {
                add(a);
                for (const auto& b : SubDirs(a)) add(b);
            }
        }
        return found;
    }

    static bool GameRunning() {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;
        PROCESSENTRY32W pe{sizeof(pe)};
        bool running = false;
        for (BOOL ok = Process32FirstW(snap, &pe); ok && !running; ok = Process32NextW(snap, &pe)) {
            const std::wstring n = Lower(pe.szExeFile);
            running = n == L"larp.exe" || n == L"vodka.exe" || n == L"clancy.exe" || n == L"mothercore.exe" || n == L"luna.exe" ||
                      n == L"minixs.exe" || n == L"game_scarlett_master.exe";
        }
        CloseHandle(snap);
        return running;
    }
    // What the last install wrote down.
    std::wstring KnownGame() const { return ReadDirFile(Join(sharedMods, L"shvi-game-dir.txt")); }
    std::wstring KnownLarp(const std::wstring& game) const {
        return game.empty() ? std::wstring() : ReadDirFile(Join(game, std::wstring(L"shvi\\") + kLarpFile));
    }

    // Windows, its Direct3D 12 files and the game's version. True when nothing is missing.
    bool Requirements(const std::wstring& game) {
        Say(Kind::Head, T(L"What Chiev VI needs:"));
        bool ok = true;
        DWORD major = 0;
        const DWORD build = WindowsBuild(&major);
        if (major >= 10) Say(Kind::Ok, F(L"Windows %1, 64-bit (build %2)", build >= 22000 ? L"11" : L"10", std::to_wstring(build)));
        else { Say(Kind::Error, T(L"Chiev VI needs Windows 10 or 11 (64-bit).")); ok = false; }
        wchar_t sys[MAX_PATH] = {};
        GetSystemDirectoryW(sys, MAX_PATH);
        std::wstring missing;
        for (const wchar_t* f : {L"d3d12.dll", L"dxgi.dll", L"d3dcompiler_47.dll"})
            if (!IsFile(Join(sys, f))) missing += (missing.empty() ? L"" : L", ") + std::wstring(f);
        if (missing.empty()) Say(Kind::Ok, T(L"DirectX 12 files (d3d12, dxgi, d3dcompiler_47)"));
        else { Say(Kind::Error, F(L"Windows files missing: %1. Run Windows Update, then try again.", missing)); ok = false; }
        Say(Kind::Ok, T(L"no Visual C++ runtime needed (it is built into Chiev VI)"));
        std::uint32_t stamp = 0;
        switch (CheckGame(game, &stamp)) {
        case GameKind::Ok: Say(Kind::Ok, F(L"game version: %1 (the one Chiev VI is made for)", kGameBuild)); break;
        case GameKind::Other:
            Say(Kind::Error, F(L"your game is a different version (%1). Chiev VI only works with %2 (%3).", Hex8(stamp), kGameBuild, Hex8(kGameStamp)));
            ok = false;
            break;
        case GameKind::Unreadable: Say(Kind::Error, T(L"could not read the version of game_scarlett_master.exe (is the file complete?)")); ok = false; break;
        case GameKind::Missing: break;  // said by the caller
        }
        return ok;
    }

    bool Check(const std::wstring& game, const std::wstring& larpPicked) {
        bool okAll = Requirements(game);
        Say(Kind::Head, T(L"What is installed:"));
        if (IsGameDir(game)) Say(Kind::Ok, F(L"game folder: %1", game));
        else { Say(Kind::Error, T(L"no game folder (pick the one with game_scarlett_master.exe)")); okAll = false; }
        if (IsGameDir(game)) {
            for (const wchar_t* f : {L"shvi\\plugins\\trainer.asi", L"shvi\\shvi_core.dll"}) {
                if (IsFile(Join(game, f))) Say(Kind::Ok, F(L"%1 in the game folder", f));
                else { Say(Kind::Error, F(L"%1 missing from the game folder: press Install", f)); okAll = false; }
            }
        }
        std::wstring larp = ResolveLarp(larpPicked);
        if (larp.empty()) larp = KnownLarp(game);
        const LarpKind lk = CheckLarp(larp);
        if (lk == LarpKind::Missing) { Say(Kind::Error, T(L"no larp.exe picked")); okAll = false; }
        else if (lk == LarpKind::NoLoader) {
            Say(Kind::Error, F(L"this larp.exe has no mods loader: Chiev VI needs larp 1.1.8 or newer (%1)", larp));
            okAll = false;
        } else {
            Say(Kind::Ok, F(L"larp: %1", larp));
            bool core = false;
            for (const auto& m : ModsFolders(larp)) {
                if (!IsFile(Join(m, L"shvi_core.dll"))) continue;
                Say(core ? Kind::Note : Kind::Ok, core ? F(L"shvi_core.dll in %1 (a second copy: larp uses the first one)", m) : F(L"shvi_core.dll in %1", m));
                core = true;
            }
            if (!core) { Say(Kind::Error, T(L"shvi_core.dll is in none of this larp's mods folders: press Install")); okAll = false; }
            if ((IsFile(Join(Parent(larp), L"plugins\\modmee.asi")) || IsFile(Join(Parent(larp), L"plugins\\lucia_mandy.asi"))) &&
                IsFile(Join(Parent(larp), L"vise_core.dll")))
                Say(Kind::Ok, T(L"Modmee Character Editor: installed (Appearance > Character Editor in the menu)"));
            else Say(Kind::Info, T(L"Modmee Character Editor: not installed (tick it, then press Install, to add it)"));
        }
        for (const wchar_t* v : {L"SHVI_LOAD_DLLS", L"LARP_LOAD_DLLS"}) {
            if (RegValueSet(HKEY_CURRENT_USER, L"Environment", v) ||
                RegValueSet(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment", v))
                Say(Kind::Note, F(L"%1 is set in your Windows settings: that is the old patched-launcher way, and it turns the "
                                  L"mods-folder start off. Remove it (Start > \"Edit environment variables for your account\").", v));
        }
        if (IsGameDir(game)) {
            const std::wstring log = Join(game, L"shvi\\shvi.log");
            std::string bytes;
            if (IsFile(log) && ReadAll(log, bytes)) {
                std::string ready, why;
                std::size_t pos = 0;
                while (pos < bytes.size()) {
                    std::size_t end = bytes.find('\n', pos);
                    if (end == std::string::npos) end = bytes.size();
                    const std::string line = bytes.substr(pos, end - pos);
                    if (line.find("ready:") != std::string::npos) ready = line;
                    for (const char* w : {"refused", "staying inert", "failed", "unsupported"})
                        if (line.find(w) != std::string::npos) why = line;
                    pos = end + 1;
                }
                if (!ready.empty()) Say(Kind::Ok, T(L"last start: Chiev VI was ready"));
                else if (!why.empty()) Say(Kind::Error, F(L"last start: %1", CleanDir(Widen(why))));
                else Say(Kind::Note, T(L"last start: no result in shvi\\shvi.log yet"));
            } else {
                Say(Kind::Note, T(L"Chiev VI has not started yet (no shvi\\shvi.log). Start the game once, then press Check."));
            }
        }
        return okAll;
    }

    bool Install(const std::wstring& game, const std::wstring& larpPicked) {
        errors = 0;
        if (GameRunning() && !force) {
            Say(Kind::Error, T(L"The game (larp) is running. Close it first, then press Install again."));
            return false;
        }
        if (!IsGameDir(game)) {
            Say(Kind::Error, F(L"There is no game_scarlett_master.exe in %1. Pick the folder that has it.", game.empty() ? T(L"(no folder picked)") : game.c_str()));
            return false;
        }
        const std::wstring larp = ResolveLarp(larpPicked);
        const LarpKind lk = CheckLarp(larp);
        if (lk == LarpKind::Missing) {
            Say(Kind::Error, F(L"No larp.exe found in %1. Pick your larp.exe, or your larp folder (the release's Larp folder, or your source build).",
                               larpPicked.empty() ? T(L"(nothing picked)") : larpPicked.c_str()));
            return false;
        }
        if (lk == LarpKind::NoLoader) {
            Say(Kind::Error, F(L"This larp.exe has no mods loader: Chiev VI needs larp 1.1.8 or newer. Update larp, then try again. (%1)", larp));
            return false;
        }
        if (!Requirements(game)) {
            Say(Kind::Error, T(L"Nothing was installed: fix the lines marked above first."));
            return false;
        }
        {
            std::wstring why;
            if (!EnsureMenu(&why)) {
                Say(Kind::Error, F(L"Could not get the Chiev VI menu from github.com/Lechefdev/chiev-vi: %1", why));
                return false;
            }
            Say(Kind::Info, F(L"Chiev VI menu %1 (from github.com/Lechefdev/chiev-vi)", g_menuVersion));
        }
        Say(Kind::Head, T(L"Installing ..."));
        Say(Kind::Info, F(L"game: %1", game));
        Say(Kind::Info, F(L"larp: %1", larp));
        // 1. The menu, languages, native table and the core's own copy -> <game>\shvi (settings and logs stay).
        const std::wstring dest = Join(game, L"shvi");
        int put = 0;
        for (const PayloadFile& f : kPayload) {
            const void* data = nullptr;
            std::size_t size = 0;
            if (!Resource(f.id, &data, &size)) { Say(Kind::Error, F(L"this installer is damaged: %1 is missing in it", f.rel)); continue; }
            if (const DWORD e = WriteAll(Join(dest, f.rel), data, size)) {
                Say(Kind::Error, WriteError(Join(dest, f.rel), e));
                continue;
            }
            ++put;
        }
        if (put == static_cast<int>(std::size(kPayload))) Say(Kind::Ok, F(L"menu and languages -> %1", dest));
        if (const DWORD e = WriteText(Join(dest, kLarpFile), larp)) Say(Kind::Note, F(L"could not note the larp picked: %1", ErrorText(e)));
        // 2. The core -> <exe dir>\mods, and over any older copy in larp's other mods folders (the first one found wins).
        const void* core = nullptr;
        std::size_t coreSize = 0;
        if (Resource(IDR_SHVI_CORE, &core, &coreSize)) {
            const std::wstring main = Join(Parent(larp), L"mods");
            for (const auto& m : ModsFolders(larp)) {
                const bool isMain = Lower(m) == Lower(main);
                if (!isMain && !IsFile(Join(m, L"shvi_core.dll"))) continue;
                if (const DWORD e = WriteAll(Join(m, L"shvi_core.dll"), core, coreSize)) {
                    Say(Kind::Error, WriteError(Join(m, L"shvi_core.dll"), e));
                    continue;
                }
                WriteText(Join(m, L"shvi-game-dir.txt"), game);
                Say(Kind::Ok, isMain ? F(L"core -> %1", m) : F(L"older core replaced in %1", m));
            }
            // Check and the next install find the game from here.
            MakeDirs(sharedMods);
            WriteText(Join(sharedMods, L"shvi-game-dir.txt"), game);
        }
        // 3. Common mix-ups from manual installs: the menu in a mods folder, or files loose in the game or larp folder.
        std::vector<std::wstring> suspects;
        for (const auto& m : ModsFolders(larp)) suspects.push_back(Join(m, L"trainer.asi"));
        suspects.push_back(Join(game, L"mods\\trainer.asi"));
        suspects.push_back(Join(game, L"trainer.asi"));
        suspects.push_back(Join(game, L"shvi_core.dll"));
        suspects.push_back(Join(Parent(larp), L"shvi_core.dll"));
        const std::wstring moved = Join(dest, L"misplaced-files");
        for (const auto& s : suspects) {
            if (!IsFile(s)) continue;
            MakeDirs(moved);
            const std::wstring to = Join(moved, Leaf(Parent(s)) + L"-" + Leaf(s));
            if (MoveFileExW(s.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED))
                Say(Kind::Note, F(L"moved a misplaced %1 out of the way: %2 -> %3", Leaf(s), s, to));
            else Say(Kind::Note, F(L"a misplaced %1 is in %2: delete it by hand.", Leaf(s), Parent(s)));
        }
        if (modmee) InstallModmee(Parent(larp));
        if (IsDir(Join(dest, L"shvi")))
            Say(Kind::Note, F(L"%1\\shvi is a leftover from a manual install (a shvi folder inside shvi). It is not used; you can delete it.", dest));
        const int installErrors = errors;
        Check(game, larp);
        return installErrors == 0;
    }

    // Modmee Character Editor and VISE -> the folder of larp.exe. An xinput1_4.dll that is not VISE's is kept aside.
    void InstallModmee(const std::wstring& bin) {
        if (!HasModmee()) {
            Say(Kind::Note, T(L"this Chiev VI menu release has no Modmee Character Editor in it: skipped"));
            return;
        }
        const std::wstring proxy = Join(bin, L"xinput1_4.dll");
        if (IsFile(proxy) && !IsFile(Join(bin, L"vise_core.dll"))) {
            const std::wstring aside = proxy + L".before-vise";
            if (MoveFileExW(proxy.c_str(), aside.c_str(), MOVEFILE_REPLACE_EXISTING))
                Say(Kind::Note, F(L"another xinput1_4.dll was next to larp.exe: kept as %1", aside));
        }
        int put = 0;
        for (int i = 0; i < static_cast<int>(std::size(kModmee)); ++i) {
            const AddonFile& f = kModmee[i];
            const std::wstring to = Join(bin, f.rel);
            if (f.keep && IsFile(to)) { ++put; continue; }  // the player's own settings
            const void* data = nullptr;
            std::size_t size = 0;
            if (!Resource(IDR_MM_FIRST + i, &data, &size)) { Say(Kind::Error, F(L"this installer is damaged: %1 is missing in it", f.rel)); continue; }
            if (const DWORD e = WriteAll(to, data, size)) {
                Say(Kind::Error, WriteError(to, e));
                continue;
            }
            ++put;
        }
        if (put == static_cast<int>(std::size(kModmee)))
            Say(Kind::Ok, F(L"Modmee Character Editor (by Modmee, on VISE by letilav0) -> %1", bin + L"\\plugins"));
    }

    bool Uninstall(const std::wstring& gamePicked, const std::wstring& larpPicked) {
        errors = 0;
        if (GameRunning() && !force) {
            Say(Kind::Error, T(L"The game (larp) is running. Close it first, then press Uninstall again."));
            return false;
        }
        const std::wstring g = IsGameDir(gamePicked) ? gamePicked : KnownGame();
        std::wstring larp = ResolveLarp(larpPicked);
        if (larp.empty()) larp = KnownLarp(g);
        Say(Kind::Head, T(L"Taking Chiev VI out ..."));
        for (const auto& m : ModsFolders(larp)) {
            for (const wchar_t* f : {L"shvi_core.dll", L"shvi-game-dir.txt"}) {
                const std::wstring p = Join(m, f);
                if (!IsFile(p)) continue;
                if (DeleteFileW(p.c_str())) Say(Kind::Ok, F(L"removed %1", p));
                else Say(Kind::Error, F(L"could not remove %1: %2", p, ErrorText(GetLastError())));
            }
        }
        if (IsGameDir(g)) {
            for (const std::wstring f : {std::wstring(L"shvi\\plugins\\trainer.asi"), std::wstring(L"shvi\\shvi_core.dll"),
                                         std::wstring(L"shvi\\") + kLarpFile}) {
                const std::wstring p = Join(g, f);
                if (!IsFile(p)) continue;
                if (DeleteFileW(p.c_str())) Say(Kind::Ok, F(L"removed %1", p));
                else Say(Kind::Error, F(L"could not remove %1: %2", p, ErrorText(GetLastError())));
            }
            Say(Kind::Info, F(L"Your Chiev VI settings and logs stay in %1 (delete that folder too if you want).", g + L"\\shvi"));
        }
        if (!errors) Say(Kind::Ok, T(L"Chiev VI is off. The game runs as before."));
        return errors == 0;
    }
};

#include "launcher.inc"

// ------------------------------------------------------------------ without a window (tests)
struct Headless {
    HANDLE log = INVALID_HANDLE_VALUE;
    static void Sink(Kind k, const std::wstring& t, void* user) {
        auto* self = static_cast<Headless*>(user);
        const wchar_t* tag = k == Kind::Ok ? L"  OK    " : k == Kind::Note ? L"  NOTE  " : k == Kind::Error ? L"  ERROR " : L"";
        const std::string line = Narrow(tag + t) + "\r\n";
        DWORD put = 0;
        if (self->log != INVALID_HANDLE_VALUE) WriteFile(self->log, line.data(), static_cast<DWORD>(line.size()), &put, nullptr);
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        if (out && out != INVALID_HANDLE_VALUE) WriteFile(out, line.data(), static_cast<DWORD>(line.size()), &put, nullptr);
    }
};
int RunHeadless(int argc, wchar_t** argv) {
    std::wstring action = L"install", game, larp, lad, logPath, outPath, mod;
    bool force = false, modmee = false;
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::wstring(argv[++i]) : std::wstring(); };
        if (a == L"--action") action = Lower(next());
        else if (a == L"--game") game = CleanDir(next());
        else if (a == L"--larp") larp = CleanDir(next());
        else if (a == L"--localappdata") lad = CleanDir(next());
        else if (a == L"--log") logPath = next();
        else if (a == L"--force") force = true;
        else if (a == L"--modmee") modmee = true;
        else if (a == L"--out") outPath = next();
        else if (a == L"--config") g_configOverride = next();
        else if (a == L"--mod") mod = next();
    }
    AttachConsole(ATTACH_PARENT_PROCESS);
    Headless h;
    if (!logPath.empty())
        h.log = CreateFileW(logPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    Installer ins;
    ins.Init(lad);
    ins.force = force;
    ins.modmee = modmee;
    ins.sink = &Headless::Sink;
    ins.sinkUser = &h;
    bool ok = false;
    if (action == L"menu") {  // fetch the Chiev VI menu from its repository and say what it holds
        std::wstring why;
        ok = EnsureMenu(&why);
        Headless::Sink(ok ? Kind::Ok : Kind::Error,
                       ok ? L"Chiev VI menu " + g_menuVersion + (HasModmee() ? L" (with Modmee)" : L" (no Modmee)") : L"no menu: " + why, &h);
        const void* d = nullptr;
        std::size_t n = 0;
        if (ok) Headless::Sink(Resource(IDR_TRAINER, &d, &n) ? Kind::Ok : Kind::Error, L"trainer.asi: " + std::to_wstring(n) + L" bytes", &h);
    } else if (action == L"update-check" || action == L"update-fetch") {
        const Release rel = LatestRelease();
        ok = rel.error.empty();
        if (!ok) Headless::Sink(Kind::Error, rel.error, &h);
        else {
            Headless::Sink(Kind::Ok, L"latest release: " + Widen(rel.version) + (rel.newer ? L" (newer than " : L" (this is ") + CHIEV_VERSION_W L")", &h);
            Headless::Sink(Kind::Info, L"  " + Widen(rel.url) + L"\r\n  SHA-256 " + Widen(rel.sha256), &h);
        }
        if (ok && action == L"update-fetch") {
            std::string bytes;
            std::wstring err;
            ok = FetchSetup(rel, bytes, &err) && !outPath.empty();
            if (ok) {
                const DWORD e = WriteAll(outPath, bytes.data(), bytes.size());
                ok = e == 0;
                if (!ok) err = ErrorText(e);
            }
            Headless::Sink(ok ? Kind::Ok : Kind::Error,
                           ok ? L"downloaded, SHA-256 matches: " + outPath : (err.empty() ? std::wstring(L"give --out FILE") : err), &h);
        }
    } else if (action == L"mods") {
        // Lists the mods the launcher finds for a host, and whether each is on now.
        for (const Mod& m : FindMods(ins, ResolveLarp(larp), game.empty() ? ins.KnownGame() : game))
            Headless::Sink(Kind::Info, std::wstring(m.on ? L"on   " : L"off  ") + m.kind + L"  " + m.path, &h);
        ok = true;
    } else if (action == L"store-files" || action == L"store-remove") {
        // The files a Store install of --mod NAME put down for the host; store-remove sends them to the Recycle Bin.
        for (const auto& f : StoreFiles(ins, ResolveLarp(larp), mod)) Headless::Sink(Kind::Info, L"  " + f, &h);
        ok = true;
        if (action == L"store-remove") {
            int n = 0;
            std::wstring err;
            ok = RemoveStoreMod(ins, ResolveLarp(larp), mod, &n, &err);
            Headless::Sink(ok ? Kind::Ok : Kind::Error, ok ? L"removed " + std::to_wstring(n) : err, &h);
        }
    } else if (action == L"ensure-runtime") {  // fetches Microsoft's D3D12 runtime into the host given if it asks for it and lacks it
        const std::wstring exe = ResolveLarp(larp);
        unsigned v = 0;
        std::wstring folder;
        const bool missing = AgilityMissing(exe, &v, &folder);
        Headless::Sink(Kind::Info, L"host: " + exe + L"\r\nasks for: " + std::to_wstring(v) + L" in " + folder, &h);
        const std::wstring why = missing ? FetchAgility(v, folder) : L"";
        ok = why.empty();
        Headless::Sink(ok ? Kind::Ok : Kind::Error, !missing ? L"nothing to do" : ok ? L"fetched" : why, &h);
    } else if (action == L"update-status") {  // what the launcher's check at start finds
        const Release l = LatestRelease();
        const HostRelease m = LatestModRelease("Lechefdev/chiev-vi", "chiev-vi-setup|.exe||");
        Headless::Sink(Kind::Info, L"launcher: have " CHIEV_VERSION_W L", latest " + Widen(l.version) + (l.newer ? L" (newer)" : L"") + (l.error.empty() ? L"" : L" error: " + l.error), &h);
        Headless::Sink(Kind::Info, L"menu: have " + InstalledMenu() + L", latest " + Widen(m.tag) + (m.error.empty() ? L"" : L" error: " + m.error) +
                                       (m.error.empty() && NewerVersion(m.tag, Narrow(InstalledMenu())) ? L" (newer)" : L""), &h);
        ok = true;
    } else if (action == L"carry-mods") {  // copies the mods of the host --mod EXE into the host --larp EXE (what the popup's Yes does)
        const auto files = ModsToCarry(mod, ResolveLarp(larp));
        for (const auto& f : files) Headless::Sink(Kind::Info, L"  " + f.first + L" -> " + f.second, &h);
        std::wstring err;
        const int n = CarryMods(files, &err);
        ok = err.empty();
        Headless::Sink(ok ? Kind::Ok : Kind::Error, L"copied " + std::to_wstring(n) + (err.empty() ? L"" : L": " + err), &h);
    } else if (action == L"ensure-core") {  // puts Chiev VI's core in the host given (or VODKA's setup folder) if it lacks it
        const std::wstring exe = larp.empty() ? InstalledVodka() : ResolveLarp(larp);
        const std::wstring put = EnsureCore(ins, exe, game.empty() ? ins.KnownGame() : game);
        Headless::Sink(Kind::Info, L"host: " + exe + L"\r\n" + (put.empty() ? L"nothing to do" : put), &h);
        ok = true;
    } else if (action == L"uninstall") ok = ins.Uninstall(game, larp);
    else if (action == L"check") ok = ins.Check(game.empty() ? ins.KnownGame() : game, larp);
    else ok = ins.Install(game, larp);
    if (h.log != INVALID_HANDLE_VALUE) CloseHandle(h.log);
    return ok ? 0 : 1;
}

#include "window.inc"

}  // namespace


int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    const bool updated = argv && argc == 2 && std::wstring(argv[1]) == L"--updated";
    g_showWelcome = argv && argc == 2 && std::wstring(argv[1]) == L"--welcome";  // the first-start window again
    const int rc = argv && argc > 1 && !updated && !g_showWelcome ? RunHeadless(argc, argv) : RunWindow(inst, show, updated);
    if (argv) LocalFree(argv);
    CoUninitialize();
    return rc;
}
