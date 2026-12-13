// ------------------------------------------------------------------ the launcher (included by setup.cpp)
// Before every start the player picks a profile (host, settings, which mods are on), and PLAY switches the mods
// in or out and starts the game through the host. The idea comes from the PortWatch launchers (AmericasLauncher,
// Kia Launcher, LARP Launcher, Scarlett Launcher, VIctory-Launcher and others): profiles, mods ticked on or off before
// each start, GPU settings, save backups. Written for Chiev VI; no code was copied from them.
// A mod that is off is renamed to <file>.off, so no loader picks it up; ticking it renames it back. Nothing here
// goes online.

struct LaunchSettings {
    std::wstring res = L"1920x1080", display = L"borderless", upscale = L"balanced", console = L"series-x";
    int budget = 3200;
    bool experimental = false;
    bool hdr = false;    // HDR10 output (needs Windows HDR on for the screen)
    int paperWhite = 150, maxNits = 0;  // nits: menus and text on HDR (80..500); the brightest the game draws (0: the screen's own)
    std::wstring extra;  // KEY=VALUE; KEY=VALUE
};
struct Profile {
    std::wstring name, host = L"larp";
    LaunchSettings s;
    std::vector<std::wstring> off;  // lower-case full paths (without .off) of the mods switched off
    std::wstring saves;             // the save home every build of this profile uses (%LOCALAPPDATA%\larp, ...); empty: the host's own
};
struct HostKind {
    const wchar_t* id;
    const wchar_t* label;
    const wchar_t* badge;  // drawn on the host's badge in the sidebar
};
// The larp-based hosts people play on (PortWatch "Works on port" list). Each is started the way larp is:
// <exe> run <game exe> --execute --console ... --stream-budget ...
constexpr HostKind kHosts[] = {{L"larp", L"larp (LarpCity)", L"LC"},   {L"neo", L"LarpCity Neo", L"NEO"},
                               {L"vodka", L"VODKA", L"VK"},             {L"larpamd", L"larp-amd", L"AMD"},
                               {L"minixs", L"MiniXS", L"XS"},
                               {L"bogdy", L"VIctory-bogdy", L"VB"},     {L"clancy", L"Clancy", L"CL"},
                               {L"mothercore", L"mothercore", L"MC"},   {L"funk", L"funk-larp", L"FK"},
                               {L"cnf", L"larp (CNF build)", L"CNF"},   {L"other", N(L"Another larp-based host"), L"+"}};
// Resolution choices, by shape. Wider than 16:9 turns on the host's built-in VI-Ultrawide (see StartGame).
constexpr const wchar_t* kResolutions[] = {L"1280x720",  L"1600x900",  L"1920x1080", L"2560x1440", L"3840x2160",  // 16:9
                                           L"1920x1200", L"2560x1600",                                         // 16:10
                                           L"2560x1080", L"3440x1440", L"3840x1600", L"5120x2160",             // 21:9 ultrawide
                                           L"3840x1080", L"5120x1440"};                                        // 32:9 super ultrawide
// "3440x1440" -> "21:9 ultrawide": the shape shown beside each choice.
std::wstring ResShape(const std::wstring& res) {
    int w = 0, h = 0;
    if (swscanf_s(res.c_str(), L"%dx%d", &w, &h) != 2 || w <= 0 || h <= 0) return L"";
    const double r = static_cast<double>(w) / h;
    if (r > 3.3) return N(L"32:9 super ultrawide");
    if (r > 2.2) return N(L"21:9 ultrawide");
    if (r > 1.7) return L"16:9";
    if (r > 1.55) return L"16:10";
    return L"";
}
// The list label ("3440x1440   21:9 ultrawide") back to the value ("3440x1440").
std::wstring ResValue(std::wstring label) {
    label = label.substr(0, label.find_first_of(L" \t\x00B7("));
    return label;
}
constexpr const wchar_t* kDisplays[] = {N(L"borderless"), N(L"fullscreen"), N(L"windowed")};  // values in launcher.ini; shown translated
constexpr const wchar_t* kUpscales[] = {N(L"quality"), N(L"balanced"), N(L"performance"), N(L"ultra performance")};
constexpr const wchar_t* kConsoles[] = {L"series-x", L"series-s"};

std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> out;
    std::size_t at = 0;
    while (at <= s.size()) {
        std::size_t end = s.find(sep, at);
        if (end == std::wstring::npos) end = s.size();
        std::wstring part = s.substr(at, end - at);
        while (!part.empty() && iswspace(part.front())) part.erase(part.begin());
        while (!part.empty() && iswspace(part.back())) part.pop_back();
        if (!part.empty()) out.push_back(part);
        at = end + 1;
    }
    return out;
}
std::wstring JoinList(const std::vector<std::wstring>& v, wchar_t sep) {
    std::wstring s;
    for (const auto& x : v) s += (s.empty() ? L"" : std::wstring(1, sep)) + x;
    return s;
}

// %LOCALAPPDATA%\Chiev VI\launcher.ini
std::wstring g_configOverride;
std::wstring ConfigPath() {
    return g_configOverride.empty() ? Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\launcher.ini") : g_configOverride;
}
std::wstring IniGet(const std::wstring& sec, const wchar_t* key, const std::wstring& def = L"") {
    std::wstring b(16384, L'\0');
    const DWORD n = GetPrivateProfileStringW(sec.c_str(), key, def.c_str(), b.data(), static_cast<DWORD>(b.size()), ConfigPath().c_str());
    b.resize(n);
    return b;
}
void IniSet(const std::wstring& sec, const wchar_t* key, const std::wstring& val) {
    MakeDirs(Parent(ConfigPath()));
    WritePrivateProfileStringW(sec.c_str(), key, val.c_str(), ConfigPath().c_str());
}

std::vector<std::wstring> ProfileNames() {
    std::vector<std::wstring> v = Split(IniGet(L"launcher", L"profiles"), L'|');
    if (v.empty()) v = {L"Normal", L"Video", L"Test"};
    return v;
}
Profile LoadProfile(const std::wstring& name) {
    Profile p;
    p.name = name;
    const std::wstring sec = L"profile " + name;
    p.host = IniGet(sec, L"host", L"larp");
    p.s.res = IniGet(sec, L"resolution", p.s.res);
    p.s.display = IniGet(sec, L"display", p.s.display);
    p.s.upscale = IniGet(sec, L"upscaler", p.s.upscale);
    p.s.console = IniGet(sec, L"console", p.s.console);
    p.s.budget = _wtoi(IniGet(sec, L"stream_budget", std::to_wstring(p.s.budget)).c_str());
    if (p.s.budget < 512) p.s.budget = 3200;
    p.s.experimental = IniGet(sec, L"experimental", L"0") == L"1";
    p.s.extra = IniGet(sec, L"extra");
    p.s.hdr = IniGet(sec, L"hdr", L"0") == L"1";
    p.s.paperWhite = std::clamp(_wtoi(IniGet(sec, L"hdr_paper_white", L"150").c_str()), 80, 500);
    p.s.maxNits = std::max(0, _wtoi(IniGet(sec, L"hdr_max_nits", L"0").c_str()));
    p.off = Split(Lower(IniGet(sec, L"off")), L'|');
    p.saves = IniGet(sec, L"saves");
    return p;
}
void SaveProfile(const Profile& p) {
    const std::wstring sec = L"profile " + p.name;
    IniSet(sec, L"host", p.host);
    IniSet(sec, L"resolution", p.s.res);
    IniSet(sec, L"display", p.s.display);
    IniSet(sec, L"upscaler", p.s.upscale);
    IniSet(sec, L"console", p.s.console);
    IniSet(sec, L"stream_budget", std::to_wstring(p.s.budget));
    IniSet(sec, L"experimental", p.s.experimental ? L"1" : L"0");
    IniSet(sec, L"extra", p.s.extra);
    IniSet(sec, L"hdr", p.s.hdr ? L"1" : L"0");
    IniSet(sec, L"hdr_paper_white", std::to_wstring(p.s.paperWhite));
    IniSet(sec, L"hdr_max_nits", std::to_wstring(p.s.maxNits));
    IniSet(sec, L"off", JoinList(p.off, L'|'));
    IniSet(sec, L"saves", p.saves);
    std::vector<std::wstring> names = ProfileNames();
    bool known = false;
    for (const auto& n : names) known = known || Lower(n) == Lower(p.name);
    if (!known) names.push_back(p.name);
    IniSet(L"launcher", L"profiles", JoinList(names, L'|'));
    IniSet(L"launcher", L"last", p.name);
}
void DeleteProfile(const std::wstring& name) {
    MakeDirs(Parent(ConfigPath()));
    WritePrivateProfileStringW((L"profile " + name).c_str(), nullptr, nullptr, ConfigPath().c_str());
    std::vector<std::wstring> names = ProfileNames(), keep;
    for (const auto& n : names)
        if (Lower(n) != Lower(name)) keep.push_back(n);
    if (keep.empty()) keep.push_back(L"Normal");
    IniSet(L"launcher", L"profiles", JoinList(keep, L'|'));
}
std::wstring HostExe(const std::wstring& host) { return IniGet(L"hosts", host.c_str()); }
void SetHostExe(const std::wstring& host, const std::wstring& exe) { IniSet(L"hosts", host.c_str(), exe); }

// ------------------------------------------------------------------ mods
struct Mod {
    std::wstring path;  // the file's name when it is on (no .off)
    std::wstring name, kind, where;
    bool on = true;
};
std::wstring ModName(const std::wstring& file) {
    const std::wstring l = Lower(file);
    if (l == L"shvi_core.dll") return T(L"Chiev VI core (needed by the Chiev VI menu)");
    if (l == L"trainer.asi") return T(L"Chiev VI menu (F4)");
    if (l == L"modmee.asi") return L"Modmee Character Editor";
    if (l == L"lucia_mandy.asi") return T(L"Modmee (old name)");
    if (l == L"xinput1_4.dll") return T(L"VISE plugin loader (needed by Modmee and VISE plugins)");
    return file;
}
std::vector<Mod> FindMods(const Installer& ins, const std::wstring& hostExe, const std::wstring& game) {
    std::vector<Mod> out;
    auto known = [&](const std::wstring& p) {
        for (const auto& m : out)
            if (Lower(m.path) == Lower(p)) return true;
        return false;
    };
    auto scan = [&](const std::wstring& dir, const wchar_t* ext, const wchar_t* only, const wchar_t* kind) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(Join(dir, L"*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring file = fd.cFileName;
            const bool off = EndsWith(Lower(file), L".off");
            if (off) file.resize(file.size() - 4);
            if (!EndsWith(Lower(file), ext)) continue;
            if (only && Lower(file) != only) continue;
            const std::wstring path = Join(dir, file);
            if (known(path)) continue;
            out.push_back({path, ModName(file), kind, dir, !off});
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    };
    if (!hostExe.empty()) {
        for (const auto& m : ins.ModsFolders(hostExe)) {
            scan(m, L".dll", nullptr, L"host mod");
            scan(m, L".asi", nullptr, L"host mod");
        }
        const std::wstring bin = Parent(hostExe);
        if (IsFile(Join(bin, L"vise_core.dll"))) {
            scan(bin, L".dll", L"xinput1_4.dll", L"loader");
            scan(Join(bin, L"plugins"), L".asi", nullptr, L"VISE plugin");
        }
    }
    if (IsGameDir(game)) scan(Join(game, L"shvi\\plugins"), L".asi", nullptr, L"Chiev VI plugin");
    return out;
}
// Mod menus each take over the same keys and draw over the game: only one may be on at a time.
bool IsModMenu(const Mod& m) {
    const std::wstring l = Lower(Leaf(m.path));
    if (l == L"trainer.asi") return true;
    for (const wchar_t* k : {L"kerosene", L"palmline", L"worldsmith", L"vimenu", L"menyoo", L"larp-trainer", L"larp_trainer"})
        if (l.find(k) != std::wstring::npos) return true;
    return false;
}
bool IsOff(const Profile& p, const std::wstring& path) {
    const std::wstring l = Lower(path);
    for (const auto& o : p.off)
        if (o == l) return true;
    return false;
}
void SetOff(Profile& p, const std::wstring& path, bool off) {
    const std::wstring l = Lower(path);
    p.off.erase(std::remove(p.off.begin(), p.off.end(), l), p.off.end());
    if (off) p.off.push_back(l);
}
// Renames the file to match `on`. Empty when it already matches or the rename worked; else what went wrong.
std::wstring SwitchMod(const Mod& m, bool on) {
    const std::wstring offPath = m.path + L".off";
    if (on && !IsFile(m.path) && IsFile(offPath)) {
        if (!MoveFileExW(offPath.c_str(), m.path.c_str(), 0)) return ErrorText(GetLastError());
    } else if (!on && IsFile(m.path)) {
        if (!MoveFileExW(m.path.c_str(), offPath.c_str(), MOVEFILE_REPLACE_EXISTING)) return ErrorText(GetLastError());
    }
    return {};
}

// ------------------------------------------------------------------ the graphics card
// The card's own memory, in MB (the biggest one that is not a software adapter). 0 when unknown.
UINT g_gpuVendor = 0;  // PCI vendor of the card measured: 0x1002 AMD, 0x10DE NVIDIA, 0x8086 Intel
std::uint64_t VideoMemoryMB() {
    using CreateFn = HRESULT(WINAPI*)(REFIID, void**);
    HMODULE dxgi = LoadLibraryW(L"dxgi.dll");
    if (!dxgi) return 0;
    std::uint64_t best = 0;
    if (auto create = reinterpret_cast<CreateFn>(GetProcAddress(dxgi, "CreateDXGIFactory1"))) {
        IDXGIFactory1* f = nullptr;
        if (SUCCEEDED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&f))) && f) {
            IDXGIAdapter1* a = nullptr;
            for (UINT i = 0; f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
                DXGI_ADAPTER_DESC1 d{};
                if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && (d.DedicatedVideoMemory >> 20) > best) {
                    best = d.DedicatedVideoMemory >> 20;
                    g_gpuVendor = d.VendorId;
                }
                a->Release();
            }
            f->Release();
        }
    }
    FreeLibrary(dxgi);
    return best;
}
// The streaming budget that stayed safe: on a 12 GB card 3800 MB held and 4400 MB ran the card out of memory
// (Chiev VI testing, 2026-12-11, 3440x1440). About 32% of the card, in steps of 100.
int SafeBudget(std::uint64_t vramMB) { return vramMB ? static_cast<int>(vramMB * 32 / 100 / 100 * 100) : 0; }

// ------------------------------------------------------------------ starting the game
std::wstring ShaderReplace(const std::wstring& hostExe) {
    const std::wstring bin = Parent(hostExe);
    for (const std::wstring& d : {Join(Parent(bin), L"shader-replace"), Join(bin, L"shader-replace")})
        if (IsDir(d)) return d;
    return {};
}
std::wstring DlssPath() {
    const std::wstring d = Join(KnownFolder(FOLDERID_LocalAppData), L"darner\\nvidia-sdk\\Streamline\\bin\\x64");
    return IsDir(d) ? d : std::wstring();
}
std::wstring LaunchLog(const std::wstring& hostExe) { return Join(Parent(hostExe), L"chiev-launch.log"); }

struct Launched {
    HANDLE proc = nullptr;
    DWORD startTick = 0;
    FILETIME startTime{};
    std::wstring log, game;
};
// Sets the profile's variables in this process (the game inherits them) and starts the host. Empty when it started.
// Sets the profile's variables in this process: the host started next (the game, or Prepare shaders) inherits them.
void SetGameEnv(const Profile& p, const std::wstring& hostExe, const std::wstring& game) {
    // Clancy and mothercore read CLANCY_* / MOTHERCORE_* where larp reads LARP_*: each LARP_ value is set under
    // their name too (Luna reads LUNA_ and falls back to LARP_ itself).
    const std::wstring leaf = Lower(Leaf(hostExe));
    const std::wstring brand = leaf == L"clancy.exe" ? L"CLANCY_" : leaf == L"mothercore.exe" ? L"MOTHERCORE_" : L"";
    auto set = [&brand](const wchar_t* k, const std::wstring& v) {
        SetEnvironmentVariableW(k, v.empty() ? nullptr : v.c_str());
        if (!brand.empty() && wcsncmp(k, L"LARP_", 5) == 0) SetEnvironmentVariableW((brand + (k + 5)).c_str(), v.empty() ? nullptr : v.c_str());
    };
    set(L"LARP_RESOLUTION", p.s.res);
    set(L"LARP_DISPLAY_MODE", p.s.display);
    // Wider than 16:9 (2560x1080, 3440x1440, 5120x1440): turn on the host's built-in VI-Ultrawide (by outcome), or VODKA
    // draws a 16:9 picture with black bars at the sides. 16:9 and narrower leave it off, as the hosts do by default.
    {
        int w = 0, h = 0;
        const bool wide = swscanf_s(p.s.res.c_str(), L"%dx%d", &w, &h) == 2 && h > 0 && w * 9 > h * 16 + h / 4;
        set(L"LARP_ULTRAWIDE", wide ? L"1" : L"");
    }
    // VODKA takes the upscaler mode as a number (0.667), larp as its name.
    std::wstring scale = p.s.upscale;
    if (Lower(Leaf(hostExe)) == L"vodka.exe") {
        const std::pair<const wchar_t*, const wchar_t*> nums[] = {{L"ultra quality", L"0.77"}, {L"quality", L"0.667"}, {L"balanced", L"0.58"},
                                                                  {L"performance", L"0.5"}, {L"ultra performance", L"0.34"}};
        for (const auto& [n, v] : nums)
            if (Lower(scale) == n) scale = v;
    }
    set(L"LARP_UPSCALER_SCALE", scale);
    set(L"LARP_GAME_DIR", game);
    set(L"VICTORY_GAME_DIR", game);  // VIctory builds
    // A dlss folder beside the host (VODKA's downloader puts DLSS and Ray Reconstruction there) wins over the shared one.
    static const std::wstring dlssBefore = Env(L"LARP_DLSS_PATH");
    const std::wstring ownDlss = Join(Parent(hostExe), L"dlss");
    set(L"LARP_DLSS_PATH", IsFile(Join(ownDlss, L"nvngx_dlss.dll")) ? ownDlss : !dlssBefore.empty() ? dlssBefore : DlssPath());
    set(L"LARP_SHADER_REPLACE", ShaderReplace(hostExe));
    set(L"SHVI_LOAD_DLLS", L"");  // the old patched-launcher way: it turns the mods-folder start off
    set(L"LARP_LOAD_DLLS", L"");
    // The save the player picked: every larp-based build reads its data (saves, settings) from LARP_DATA_DIR.
    static const std::wstring dataDirBefore = Env(L"LARP_DATA_DIR");
    set(L"LARP_DATA_DIR", p.saves.empty() ? dataDirBefore : Join(p.saves, L"data"));
    // HDR10 (larp and VODKA hdr.rs): off says nothing, so the host's own choice stays.
    set(L"LARP_HDR", p.s.hdr ? L"1" : L"");
    set(L"LARP_HDR_PAPER_WHITE", p.s.hdr ? std::to_wstring(p.s.paperWhite) : L"");
    set(L"LARP_HDR_MAX_NITS", p.s.hdr && p.s.maxNits > 0 ? std::to_wstring(p.s.maxNits) : L"");
    set(L"SHVI_EXPERIMENTAL_ITEM", p.s.experimental ? L"1" : L"");
    set(L"SHVI_EXPERIMENTAL_BECOME", p.s.experimental ? L"1" : L"");
    for (const auto& kv : Split(p.s.extra, L';')) {
        const std::size_t eq = kv.find(L'=');
        if (eq != std::wstring::npos && eq > 0) set(kv.substr(0, eq).c_str(), kv.substr(eq + 1));
    }
}
// LoadLibraryW(dll) in another process of the player's (a host the launcher just started, still suspended), waited for.
bool LoadInto(HANDLE proc, const std::wstring& dll) {
    const SIZE_T bytes = (dll.size() + 1) * sizeof(wchar_t);
    void* mem = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) return false;
    bool ok = WriteProcessMemory(proc, mem, dll.c_str(), bytes, nullptr) != 0;
    const auto load = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
    HANDLE t = ok && load ? CreateRemoteThread(proc, nullptr, 0, load, mem, 0, nullptr) : nullptr;
    DWORD code = 0;
    if (t) {
        ok = WaitForSingleObject(t, 30000) == WAIT_OBJECT_0 && GetExitCodeThread(t, &code) && code != 0;
        CloseHandle(t);
    } else ok = false;
    VirtualFreeEx(proc, mem, 0, MEM_RELEASE);
    return ok;
}
std::wstring StartGame(const Profile& p, const std::wstring& hostExe, const std::wstring& game, Launched* out) {
    SetGameEnv(p, hostExe, game);
    const std::wstring log = LaunchLog(hostExe);
    if (IsFile(log)) CopyFileW(log.c_str(), (Join(Parent(hostExe), L"chiev-launch.prev.log")).c_str(), FALSE);
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE out_ = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    // VIctory builds (VIctory-bogdy's victory.exe / victory-amd.exe) have no --stream-budget and no mods folder.
    const bool victory = Lower(Leaf(hostExe)).rfind(L"victory", 0) == 0;
    std::wstring cmd = L"\"" + hostExe + L"\" run \"" + Join(game, kExeName) + L"\" --execute --console " + p.s.console;
    if (!victory) cmd += L" --stream-budget " + std::to_wstring(p.s.budget);
    STARTUPINFOW si{sizeof(si)};
    if (out_ != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = out_;
        si.hStdError = out_;
        si.hStdInput = nullptr;
    }
    PROCESS_INFORMATION pi{};
    const std::wstring dir = Parent(hostExe);
    const BOOL ok = CreateProcessW(hostExe.c_str(), cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | (victory ? CREATE_SUSPENDED : 0),
                                   nullptr, dir.c_str(), &si, &pi);
    const DWORD e = GetLastError();
    if (out_ != INVALID_HANDLE_VALUE) CloseHandle(out_);
    if (!ok) return F(L"could not start %1: %2", hostExe, ErrorText(e));
    if (victory) {
        // No mods folder to start Chiev VI from: load its core into the host before it runs. The core then waits for
        // the host to map the title (victory-image-*.dll), as it does in larp's mods folder.
        const std::wstring core = Join(game, L"shvi\\shvi_core.dll");
        if (IsFile(core) && IsFile(Join(game, L"shvi\\plugins\\trainer.asi")) && !LoadInto(pi.hProcess, core))
            OutputDebugStringW(L"chiev launcher: could not load shvi_core.dll into the VIctory host\n");
        ResumeThread(pi.hThread);
    }
    CloseHandle(pi.hThread);
    out->proc = pi.hProcess;
    out->startTick = GetTickCount();
    GetSystemTimeAsFileTime(&out->startTime);
    out->log = log;
    out->game = game;
    return {};
}
// Prepare shaders: the host's own "prepare-shaders <game> --pipelines" (VODKA and larp builds that have it), with the same
// settings as PLAY, so the first start does not stop to build them. It prints "PROGRESS done/total" (or "programs N
// translated of M"); onLine gets each line, onProgress the numbers. Returns the exit code, or -1 when it could not start
// (err says why). *cancel set to true stops it. Its output is also in chiev-prepare.log beside the host.
int PrepareShaders(const Profile& p, const std::wstring& hostExe, const std::wstring& game, std::atomic<bool>* cancel,
                   const std::function<void(unsigned, unsigned)>& onProgress, const std::function<void(const std::string&)>& onLine,
                   std::wstring& err) {
    SetGameEnv(p, hostExe, game);
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) {
        err = ErrorText(GetLastError());
        return -1;
    }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{sizeof(si)};
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = wr;
    si.hStdError = wr;
    PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"" + hostExe + L"\" prepare-shaders \"" + game + L"\" --pipelines";
    const std::wstring dir = Parent(hostExe);
    const BOOL ok = CreateProcessW(hostExe.c_str(), cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS,
                                   nullptr, dir.c_str(), &si, &pi);
    const DWORD e = GetLastError();
    CloseHandle(wr);
    if (!ok) {
        CloseHandle(rd);
        err = F(L"could not start %1: %2", hostExe, ErrorText(e));
        return -1;
    }
    CloseHandle(pi.hThread);
    HANDLE log = CreateFileW(Join(dir, L"chiev-prepare.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
    std::string pending;
    char buf[4096];
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr)) break;  // the host closed its end: done
        if (cancel && *cancel) {
            TerminateProcess(pi.hProcess, 1);
            break;
        }
        if (!avail) {
            if (WaitForSingleObject(pi.hProcess, 100) == WAIT_OBJECT_0) {
                if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) || !avail) break;
            } else continue;
        }
        DWORD got = 0;
        if (!ReadFile(rd, buf, sizeof(buf), &got, nullptr) || !got) break;
        if (log != INVALID_HANDLE_VALUE) {
            DWORD put = 0;
            WriteFile(log, buf, got, &put, nullptr);
        }
        pending.append(buf, got);
        std::size_t nl;
        while ((nl = pending.find_first_of("\r\n")) != std::string::npos) {
            std::string line = pending.substr(0, nl);
            pending.erase(0, nl + 1);
            if (line.empty()) continue;
            unsigned a = 0, b = 0;
            if (sscanf_s(line.c_str(), "PROGRESS %u/%u", &a, &b) == 2 || sscanf_s(line.c_str(), "programs %u translated of %u", &a, &b) == 2) {
                if (b) onProgress(std::min(a, b), b);
            } else onLine(line);
        }
    }
    WaitForSingleObject(pi.hProcess, 5000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(rd);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    return static_cast<int>(code);
}
// The last lines of the log worth showing after the game closed: errors first, else the last few.
std::vector<std::wstring> LogTail(const std::wstring& log, std::size_t lines) {
    std::string bytes;
    std::vector<std::wstring> all, bad;
    if (!ReadAll(log, bytes)) return {};
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF && static_cast<unsigned char>(bytes[1]) == 0xFE)
        bytes = Narrow(std::wstring(reinterpret_cast<const wchar_t*>(bytes.data() + 2), (bytes.size() - 2) / 2));
    std::size_t pos = 0;
    while (pos < bytes.size()) {
        std::size_t end = bytes.find('\n', pos);
        if (end == std::string::npos) end = bytes.size();
        std::string line = bytes.substr(pos, end - pos);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        // drop the terminal colour codes tracing writes
        std::string clean;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '\x1b') {
                while (i < line.size() && !std::isalpha(static_cast<unsigned char>(line[i]))) ++i;
                continue;
            }
            clean += line[i];
        }
        if (!clean.empty()) {
            all.push_back(Widen(clean));
            std::string l = clean;
            for (auto& c : l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (l.find("panic") != std::string::npos || l.find(" error") != std::string::npos || l.find("fatal") != std::string::npos ||
                l.find("crash") != std::string::npos || l.find("device removed") != std::string::npos || l.find("out of memory") != std::string::npos)
                bad.push_back(Widen(clean));
        }
        pos = end + 1;
    }
    std::vector<std::wstring>& from = bad.empty() ? all : bad;
    if (from.size() > lines) from.erase(from.begin(), from.end() - static_cast<std::ptrdiff_t>(lines));
    return from;
}
// A Chiev VI crash report written since `since` (<game>\shvi\crashes\<time>\), empty when none.
std::wstring NewCrashReport(const std::wstring& game, const FILETIME& since) {
    const std::wstring dir = Join(game, L"shvi\\crashes");
    std::wstring found;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return {};
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
        if (CompareFileTime(&fd.ftCreationTime, &since) >= 0) found = Join(dir, fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

// ------------------------------------------------------------------ saves
// larp keeps saves in %LOCALAPPDATA%\larp\data\<title>\saves (LARP_DATA_DIR moves it); VODKA in its own folder.
// Every build keeps its saves in <home>\data\<game title>\saves: larp (also used by VODKA and larp-amd) in
// %LOCALAPPDATA%\larp, LarpCity Neo in larp-neo, Darner in darner, VIctory and its forks under names ending in
// "victory", portable builds beside their program. All of those are looked through.
constexpr const wchar_t* kGameTitle = L"7952987A";  // GTA VI's title id, the folder name under data
std::vector<std::wstring> SaveHomes(const std::vector<std::wstring>& hostExes) {
    std::vector<std::wstring> homes;
    auto add = [&](const std::wstring& h) {
        if (h.empty()) return;
        for (const auto& x : homes)
            if (Lower(x) == Lower(h)) return;
        homes.push_back(h);
    };
    if (!Env(L"LARP_DATA_DIR").empty()) add(Parent(Env(L"LARP_DATA_DIR")));
    for (const std::wstring& root : {KnownFolder(FOLDERID_LocalAppData), KnownFolder(FOLDERID_LocalAppDataLow)}) {
        for (const auto& d : SubDirs(root))
            if (IsDir(Join(d, L"data"))) add(d);
        for (const auto& d : SubDirs(Join(root, L"victory-side"))) add(Join(d, L"victory"));
    }
    for (const auto& exe : hostExes) {
        if (exe.empty()) continue;
        const std::wstring bin = Parent(exe);
        for (const std::wstring& h : {bin, Parent(bin)})
            if (IsDir(Join(h, L"data"))) add(h);
    }
    return homes;
}
std::vector<std::wstring> SaveFolders(const std::vector<std::wstring>& hostExes = {}) {
    std::vector<std::wstring> out;
    for (const auto& h : SaveHomes(hostExes))
        for (const auto& t : SubDirs(Join(h, L"data")))
            if (IsDir(Join(t, L"saves"))) out.push_back(Join(t, L"saves"));
    return out;
}
// Who uses a save folder, from its home's name.
std::wstring SaveOwner(const std::wstring& saves) {
    const std::wstring home = Parent(Parent(Parent(saves))), n = Lower(Leaf(home));
    if (n == L"larp") return T(L"larp, VODKA and larp-amd (shared)");
    if (n == L"larp-neo") return L"LarpCity Neo";
    if (n == L"darner") return L"Darner";
    if (n == L"vodka") return L"VODKA";
    if (EndsWith(n, L"victory")) return n == L"victory" ? L"VIctory" : F(L"VIctory fork (%1)", Leaf(home));
    return Leaf(home);
}
struct SaveSpot {
    std::wstring path, owner;
    int count = 0;       // save files
    FILETIME newest{};   // the last one written
};
SaveSpot LookAtSaves(const std::wstring& path) {
    SaveSpot s{path, SaveOwner(path)};
    std::function<void(const std::wstring&)> walk = [&](const std::wstring& d) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(Join(d, L"*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            const std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) walk(Join(d, n));
            else {
                ++s.count;
                if (CompareFileTime(&fd.ftLastWriteTime, &s.newest) > 0) s.newest = fd.ftLastWriteTime;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    };
    walk(path);
    return s;
}
std::wstring WhenText(const FILETIME& ft) {
    if (!ft.dwHighDateTime && !ft.dwLowDateTime) return L"never";
    FILETIME local;
    SYSTEMTIME t;
    FileTimeToLocalFileTime(&ft, &local);
    FileTimeToSystemTime(&local, &t);
    wchar_t b[48];
    swprintf_s(b, L"%04d-%02d-%02d %02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
    return b;
}
// Where a host's saves go, existing or not yet (it makes them on its first save): for the "send to" list.
std::vector<std::pair<std::wstring, std::wstring>> SaveTargets(const std::vector<std::wstring>& found) {
    std::vector<std::pair<std::wstring, std::wstring>> out;
    for (const auto& f : found) out.push_back({SaveOwner(f), f});
    const std::wstring lad = KnownFolder(FOLDERID_LocalAppData);
    for (const wchar_t* home : {L"larp", L"larp-neo", L"darner"}) {
        const std::wstring p = Join(Join(Join(lad, home), L"data"), Join(kGameTitle, L"saves"));
        bool have = false;
        for (const auto& f : found) have = have || Lower(f) == Lower(p);
        if (!have) out.push_back({F(L"%1 (no saves yet)", SaveOwner(p)), p});
    }
    return out;
}
std::wstring BackupRoot() { return Join(KnownFolder(FOLDERID_Documents), L"Chiev VI\\Save backups"); }
// Copies a folder and everything in it. The number of files that could not be copied.
int CopyTree(const std::wstring& from, const std::wstring& to) {
    int failed = 0;
    MakeDirs(to);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(from, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) failed += CopyTree(Join(from, n), Join(to, n));
        else if (!CopyFileW(Join(from, n).c_str(), Join(to, n).c_str(), FALSE)) ++failed;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return failed;
}
// Each save folder -> <backups>\<date time>\<host>-<title>\. The new backup's folder, empty when there was nothing.
std::vector<std::wstring> g_saveHosts;  // the hosts' programs, so portable builds' saves are found too
std::wstring BackupSaves(int* failed) {
    *failed = 0;
    const auto folders = SaveFolders(g_saveHosts);
    if (folders.empty()) return {};
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t stamp[32];
    swprintf_s(stamp, L"%04d-%02d-%02d %02d.%02d.%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const std::wstring dest = Join(BackupRoot(), stamp);
    for (const auto& f : folders) {
        const std::wstring title = Parent(f), host = Leaf(Parent(Parent(title)));
        *failed += CopyTree(f, Join(dest, host + L"-" + Leaf(title)));
    }
    WriteText(Join(dest, L"from.txt"), JoinList(folders, L'\n'));
    return dest;
}
std::vector<std::wstring> Backups() {
    std::vector<std::wstring> v = SubDirs(BackupRoot());
    std::sort(v.begin(), v.end(), [](const std::wstring& a, const std::wstring& b) { return a > b; });  // newest first
    return v;
}
// Puts a backup back over the save folders it came from. The number of files that failed, -1 when it has no list.
int RestoreSaves(const std::wstring& backup) {
    std::string list;
    if (!ReadAll(Join(backup, L"from.txt"), list)) return -1;
    if (list.size() >= 3 && list.compare(0, 3, "\xEF\xBB\xBF") == 0) list.erase(0, 3);
    std::vector<std::wstring> from = Split(Widen(list), L'\n');
    for (auto& f : from)
        while (!f.empty() && f.back() == L'\r') f.pop_back();
    if (from.empty()) return -1;
    int failed = 0;
    for (const auto& f : from) {
        const std::wstring title = Parent(f), host = Leaf(Parent(Parent(title)));
        const std::wstring src = Join(backup, host + L"-" + Leaf(title));
        if (IsDir(src)) failed += CopyTree(src, f);
    }
    return failed;
}

// ------------------------------------------------------------------ getting a host (only when the player presses DOWNLOAD)
// The latest release from the host's own GitHub repository: the build for the player's graphics card, checked
// against the SHA-256 GitHub publishes for it, unpacked into %LOCALAPPDATA%\Chiev VI\hosts\<host>\<version>.
// Nothing is sent but the requests themselves. No game files are in any of these releases.
struct HostSource {
    const wchar_t* id;
    const char* repo;
    const char* nvidia;  // part of the asset's name, NVIDIA and Intel cards
    const char* amd;     // the same for AMD cards
    const wchar_t* exes; // the program to start, first found wins
};
constexpr HostSource kSources[] = {
    {L"larp", "larpcity/larp", "-windows-FULL.zip", "-amd-windows-amd-FULL.zip", L"larp.exe"},
    {L"neo", "larpcity/larpcity-neo", "-windows-nvidia-FULL.zip", "-windows-amd-FULL.zip", L"larp.exe"},
    {L"vodka", "skuza-oss/vodka", "vodka-win64.zip", "vodka-win64.zip", L"vodka.exe"},
    {L"larpamd", "iceboerg00/larp-amd", ".zip", ".zip", L"larp.exe;larp-amd.exe"},
    {L"minixs", "Androtim/MiniXS", "MiniXS.exe", "MiniXS.exe", L"MiniXS.exe"},
    {L"bogdy", "ByBogdy/victory-bogdy", "-windows-x64", "-windows-x64", L"victory.exe;victory-bogdy.exe;larp.exe"},
    // 2026-12-13, PortWatch's top builds. Clancy and mothercore are larp forks that rename larp's variables
    // (CLANCY_*, MOTHERCORE_*: SetGameEnv sets those too); funk-larp and the CNF build keep larp's.
    {L"clancy", "ka1qux/clancy-larp", "Clancy-", "Clancy-", L"clancy.exe"},
    {L"mothercore", "motherforge/mothercore", "mothercore.exe", "mothercore.exe", L"mothercore.exe"},
    {L"funk", "funkyraptorzz/funk-larp", "-win64.zip", "-win64.zip", L"larp.exe;funk-larp.exe"},
    {L"cnf", "build-CNF-larp/larp", "-x64.7z", "-x64.7z", L"larp.exe"},
};
const HostSource* SourceOf(const std::wstring& id) {
    for (const auto& s : kSources)
        if (id == s.id) return &s;
    return nullptr;
}
struct HostRelease {
    std::string tag, name, url, sha256;
    long long size = 0;
    std::wstring error;
};
long long JsonNumber(const std::string& json, const char* key, std::size_t from, std::size_t to) {
    const std::string k = std::string("\"") + key + "\":";
    const std::size_t at = json.find(k, from);
    if (at == std::string::npos || at >= to) return -1;
    return std::atoll(json.c_str() + at + k.size());
}
HostRelease LatestHostRelease(const HostSource& src) {
    HostRelease rel;
    std::string json;
    const int status = GitHubLatest(src.repo, json, &rel.error);
    if (status != 200) {
        if (status) rel.error = status == 403 ? F(L"GitHub answered %1 (too many requests: try again in an hour)", std::to_wstring(status))
                                              : F(L"GitHub answered %1", std::to_wstring(status));
        return rel;
    }
    rel.tag = JsonString(json, "tag_name", 0);
    const std::string want = g_gpuVendor == 0x1002 ? src.amd : src.nvidia;
    const std::size_t assets = json.find("\"assets\"");
    std::size_t prev = assets == std::string::npos ? 0 : assets, at = 0;
    for (std::size_t from = prev;; from = at + 1) {
        const std::string u = JsonString(json, "browser_download_url", from, &at);
        if (at == std::string::npos) break;
        std::size_t n = 0;
        const std::string name = JsonString(json, "name", prev, &n);
        const std::wstring lname = Lower(Widen(name));
        if (n != std::string::npos && n < at && name.find(want) != std::string::npos && lname.find(L"linux") == std::wstring::npos &&
            (EndsWith(lname, L".zip") || EndsWith(lname, L".7z") || EndsWith(lname, L".exe")) && u.rfind("https://github.com/", 0) == 0) {
            rel.name = name;
            rel.url = u;
            rel.size = JsonNumber(json, "size", prev, at);
            std::size_t d = 0;
            const std::string digest = JsonString(json, "digest", prev, &d);
            if (d != std::string::npos && d < at && digest.rfind("sha256:", 0) == 0 && digest.size() == 71) rel.sha256 = UpperHex(digest.substr(7));
            break;
        }
        prev = at + 1;
    }
    if (rel.url.empty()) rel.error = F(L"its latest release (%1) has no Windows build for your card", Widen(rel.tag));
    else if (rel.sha256.empty()) rel.error = F(L"GitHub gives no SHA-256 for %1, so it can't be checked", Widen(rel.name));
    return rel;
}
std::wstring FindExe(const std::wstring& dir, const std::vector<std::wstring>& names, int depth = 4) {
    for (const auto& n : names)
        if (IsFile(Join(dir, n))) return Join(dir, n);
    if (depth <= 0) return {};
    for (const auto& sub : SubDirs(dir))
        if (auto e = FindExe(sub, names, depth - 1); !e.empty()) return e;
    return {};
}
// Downloads, checks and unpacks a host. Its program, or empty with *err.
std::wstring InstallHost(const HostSource& src, const HostRelease& rel, std::atomic<std::size_t>* progress, std::wstring* err) {
    std::string bytes;
    const int status = HttpsGet(Widen(rel.url), bytes, static_cast<std::size_t>(rel.size) + (1u << 20), err, progress);
    if (status != 200) {
        if (status) *err = F(L"the download answered %1", std::to_wstring(status));
        return {};
    }
    if (Sha256Hex(bytes) != rel.sha256) {
        *err = T(L"the file doesn't match the SHA-256 GitHub published for it: nothing was installed");
        return {};
    }
    std::wstring tag = Widen(rel.tag);
    for (auto& c : tag)
        if (wcschr(L"\\/:*?\"<>|", c)) c = L'_';
    const std::wstring dir = Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\hosts"), Join(src.id, tag));
    MakeDirs(dir);
    const std::wstring file = Join(dir, Widen(rel.name));
    if (const DWORD e = WriteAll(file, bytes.data(), bytes.size())) {
        *err = F(L"could not write %1: %2", file, ErrorText(e));
        return {};
    }
    bytes.clear();
    bytes.shrink_to_fit();
    if (EndsWith(Lower(file), L".zip") || EndsWith(Lower(file), L".7z")) {
        // Windows' own tar (libarchive) unpacks zip and 7z files.
        wchar_t sys[MAX_PATH] = {};
        GetSystemDirectoryW(sys, MAX_PATH);
        const std::wstring tar = Join(sys, L"tar.exe");
        std::wstring cmd = L"\"" + tar + L"\" -xf \"" + file + L"\" -C \"" + dir + L"\"";
        STARTUPINFOW si{sizeof(si)};
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(tar.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dir.c_str(), &si, &pi)) {
            *err = F(L"could not unpack %1: %2", file, ErrorText(GetLastError()));
            return {};
        }
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        if (code != 0) {
            *err = F(L"could not unpack %1 (tar %2)", file, std::to_wstring(code));
            return {};
        }
        DeleteFileW(file.c_str());
    }
    const std::wstring exe = FindExe(dir, Split(src.exes, L';'));
    if (exe.empty()) *err = F(L"unpacked to %1, but none of %2 is in it: pick its program in Settings", dir, src.exes);
    return exe;
}

// ------------------------------------------------------------------ Store installs (only when the player presses INSTALL)
// The asset named in the catalog from the mod's latest GitHub release, checked against GitHub's SHA-256, unpacked in
// %LOCALAPPDATA%\Chiev VI\store\dl, then its files put where the host loads them:
//   a "mods" folder in the zip -> the host's mods folder (as the authors' guides say: Kerosene, Palmline ...)
//   .asi files                 -> the host's VISE plugins folder (VISE comes with Chiev VI's Modmee)
//   .dll files                 -> the host's mods folder
// Kerosene's own loader (bin\xinput1_4.dll) goes beside the host's program, as its INSTALL.txt says.
std::wstring Recipe(const char* spec) {
    const auto parts = Split(Widen(spec), L'|');
    return parts.size() > 3 ? parts[3] : L"";
}
std::string Sha1Hex(const std::string& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    unsigned char digest[20] = {};
    bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, nullptr, 0) >= 0 && BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) >= 0 &&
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
// A file kept in the repository itself (no releases): git's own hash of it, from GitHub's tree of the default branch.
HostRelease RepoFile(const char* repo, const std::wstring& path) {
    HostRelease rel;
    std::string json;
    const int status = HttpsGet(L"https://api.github.com/repos/" + Widen(repo) + L"/git/trees/HEAD?recursive=1", json, 16u << 20, &rel.error);
    if (status != 200) {
        if (status) rel.error = F(L"GitHub answered %1", std::to_wstring(status));
        return rel;
    }
    const std::string key = "\"path\":\"" + Narrow(path) + "\"";
    const std::size_t at = json.find(key);
    if (at == std::string::npos) {
        rel.error = F(L"the repository no longer has %1", path);
        return rel;
    }
    const std::size_t end = json.find('}', at);
    std::size_t d = 0;
    const std::string sha = JsonString(json, "sha", at, &d);
    if (d == std::string::npos || d > end || sha.size() != 40) {
        rel.error = F(L"GitHub gives no hash for %1", path);
        return rel;
    }
    rel.sha256 = "GIT:" + UpperHex(sha);
    rel.size = JsonNumber(json, "size", at, end);
    rel.tag = "latest";
    rel.name = Narrow(Leaf(path));
    rel.url = "https://raw.githubusercontent.com/" + std::string(repo) + "/HEAD/" + Narrow(path);
    return rel;
}
HostRelease LatestModRelease(const char* repo, const char* spec) {
    if (const std::wstring r = Recipe(spec); r.rfind(L"raw:", 0) == 0) return RepoFile(repo, r.substr(4));
    HostRelease rel;
    const auto parts = Split(Widen(spec), L'|');
    const std::string start = parts.size() > 0 ? Narrow(Lower(parts[0])) : "", ext = parts.size() > 1 ? Narrow(Lower(parts[1])) : "",
                      must = parts.size() > 2 ? Narrow(Lower(parts[2])) : "";
    std::string json;
    const int status = GitHubLatest(repo, json, &rel.error);
    if (status != 200) {
        if (status) rel.error = status == 403 ? F(L"GitHub answered %1 (too many requests: try again in an hour)", std::to_wstring(status))
                                              : F(L"GitHub answered %1", std::to_wstring(status));
        return rel;
    }
    rel.tag = JsonString(json, "tag_name", 0);
    const std::size_t assets = json.find("\"assets\"");
    std::size_t prev = assets == std::string::npos ? 0 : assets, at = 0;
    for (std::size_t from = prev;; from = at + 1) {
        const std::string u = JsonString(json, "browser_download_url", from, &at);
        if (at == std::string::npos) break;
        std::size_t n = 0;
        const std::string name = JsonString(json, "name", prev, &n);
        std::string l = name;
        for (auto& c : l) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        bool bad = false;
        for (const char* b : {"source", "linux", "sdk", "relay", "sha256", "installer", "victory-darner"})
            if (l.find(b) != std::string::npos) bad = true;
        if (n != std::string::npos && n < at && !bad && l.rfind(start, 0) == 0 && l.size() >= ext.size() &&
            l.compare(l.size() - ext.size(), ext.size(), ext) == 0 && (must.empty() || l.find(must) != std::string::npos) &&
            u.rfind("https://github.com/", 0) == 0) {
            rel.name = name;
            rel.url = u;
            rel.size = JsonNumber(json, "size", prev, at);
            std::size_t d = 0;
            const std::string digest = JsonString(json, "digest", prev, &d);
            if (d != std::string::npos && d < at && digest.rfind("sha256:", 0) == 0 && digest.size() == 71) rel.sha256 = UpperHex(digest.substr(7));
            break;
        }
        prev = at + 1;
    }
    if (rel.url.empty()) rel.error = F(L"its latest release (%1) has no file Chiev VI knows how to install", Widen(rel.tag));
    else if (rel.sha256.empty()) rel.error = F(L"GitHub gives no SHA-256 for %1, so it can't be checked", Widen(rel.name));
    return rel;
}
bool CopyTree(const std::wstring& from, const std::wstring& to, std::vector<std::wstring>& placed, std::wstring* err) {
    MakeDirs(to);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(from, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = CopyTree(Join(from, n), Join(to, n), placed, err) && ok;
        else if (CopyFileW(Join(from, n).c_str(), Join(to, n).c_str(), FALSE)) placed.push_back(Join(to, n));
        else {
            *err = F(L"could not copy %1 to %2: %3 (close the game first)", n, to, ErrorText(GetLastError()));
            ok = false;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}
std::wstring FindDirNamed(const std::wstring& dir, const wchar_t* name, int depth = 2) {
    for (const auto& sub : SubDirs(dir)) {
        if (Lower(Leaf(sub)) == name) return sub;
        if (depth > 0)
            if (auto f = FindDirNamed(sub, name, depth - 1); !f.empty()) return f;
    }
    return {};
}
void FindFilesExt(const std::wstring& dir, const wchar_t* ext, std::vector<std::wstring>& out, int depth = 2) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth > 0) FindFilesExt(Join(dir, n), ext, out, depth - 1);
        } else if (EndsWith(Lower(n), ext)) out.push_back(Join(dir, n));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
bool CopyModFiles(const std::wstring& from, const std::wstring& to, std::vector<std::wstring>& placed, std::wstring* err) {
    MakeDirs(to);
    for (const auto& sub : SubDirs(from))
        if (!CopyTree(sub, Join(to, Leaf(sub)), placed, err)) return false;
    for (const wchar_t* ext : {L".asi", L".dll", L".ini", L".json"}) {
        std::vector<std::wstring> f;
        FindFilesExt(from, ext, f, 0);
        for (const auto& x : f) {
            if (!CopyFileW(x.c_str(), Join(to, Leaf(x)).c_str(), FALSE)) {
                *err = F(L"could not copy %1 to %2 (close the game first)", Leaf(x), to);
                return false;
            }
            placed.push_back(Join(to, Leaf(x)));
        }
    }
    return true;
}
bool Unzip(const std::wstring& file, const std::wstring& dir, std::wstring* err) {
    wchar_t sys[MAX_PATH] = {};
    GetSystemDirectoryW(sys, MAX_PATH);
    const std::wstring tar = Join(sys, L"tar.exe");
    std::wstring cmd = L"\"" + tar + L"\" -xf \"" + file + L"\" -C \"" + dir + L"\"";
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(tar.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dir.c_str(), &si, &pi)) {
        *err = F(L"could not unpack %1: %2", file, ErrorText(GetLastError()));
        return false;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    if (code) *err = F(L"could not unpack %1 (tar %2)", file, std::to_wstring(code));
    return code == 0;
}

// ------------------------------------------------------------------ Microsoft's D3D12 runtime a host asks for
// A host's program can name, in two exports (D3D12SDKVersion, D3D12SDKPath), the D3D12Core.dll it runs on. With that folder
// missing Windows makes no D3D12 device and the game stops at its first one ("D3D12SerializeVersionedRootSignature" failing).
// VODKA 0.6's zip comes without it (its own launcher fetches it). The same file then comes from Microsoft's package on
// nuget.org, checked against the SHA-256 VODKA pins for it. Only when a host asks for it.
struct AgilityPin {
    unsigned version;
    const wchar_t* url;
    const char* sha256;  // of build/native/bin/x64/D3D12Core.dll in the package
};
constexpr AgilityPin kAgility[] = {
    {620, L"https://api.nuget.org/v3-flatcontainer/microsoft.direct3d.d3d12/1.620.2/microsoft.direct3d.d3d12.1.620.2.nupkg",
     "70A6D47D335B4A15180544C01A35B84474522A369DC582D85FE057313A3AEAA0"},
};
// The version the host's program asks for (0: none) and the folder it reads it from. Read from the file, nothing run.
unsigned AgilityWanted(const std::wstring& exe, std::wstring* folder) {
    HMODULE m = LoadLibraryExW(exe.c_str(), nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE | LOAD_LIBRARY_AS_DATAFILE);
    if (!m) return 0;
    const auto* base = reinterpret_cast<const unsigned char*>(reinterpret_cast<ULONG_PTR>(m) & ~static_cast<ULONG_PTR>(3));
    unsigned version = 0;
    std::string path;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (dos->e_magic == IMAGE_DOS_SIGNATURE && nt->Signature == IMAGE_NT_SIGNATURE && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        const DWORD size = nt->OptionalHeader.SizeOfImage;
        auto in = [&](ULONGLONG rva, ULONGLONG n) { return rva < size && n <= size - rva; };
        const auto& dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        if (dd.VirtualAddress && in(dd.VirtualAddress, sizeof(IMAGE_EXPORT_DIRECTORY))) {
            const auto* ex = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + dd.VirtualAddress);
            if (in(ex->AddressOfNames, 4ull * ex->NumberOfNames) && in(ex->AddressOfNameOrdinals, 2ull * ex->NumberOfNames) &&
                in(ex->AddressOfFunctions, 4ull * ex->NumberOfFunctions)) {
                const auto* names = reinterpret_cast<const DWORD*>(base + ex->AddressOfNames);
                const auto* ords = reinterpret_cast<const WORD*>(base + ex->AddressOfNameOrdinals);
                const auto* funcs = reinterpret_cast<const DWORD*>(base + ex->AddressOfFunctions);
                auto find = [&](const char* want) -> DWORD {
                    for (DWORD i = 0; i < ex->NumberOfNames; ++i) {
                        if (!in(names[i], 1)) continue;
                        const char* n = reinterpret_cast<const char*>(base + names[i]);
                        if (std::string(n, strnlen(n, size - names[i])) == want && ords[i] < ex->NumberOfFunctions) return funcs[ords[i]];
                    }
                    return 0;
                };
                if (const DWORD v = find("D3D12SDKVersion"); v && in(v, 4)) version = *reinterpret_cast<const unsigned*>(base + v);
                if (const DWORD p = find("D3D12SDKPath"); p && in(p, 8)) {
                    const ULONGLONG at = *reinterpret_cast<const ULONGLONG*>(base + p) - nt->OptionalHeader.ImageBase;
                    if (in(at, 1)) path.assign(reinterpret_cast<const char*>(base + at), strnlen(reinterpret_cast<const char*>(base + at), size - at));
                }
            }
        }
    }
    FreeLibrary(m);
    if (!version) return 0;
    std::wstring rel = Widen(path.empty() ? ".\\D3D12\\" : path);
    while (rel.rfind(L".\\", 0) == 0) rel = rel.substr(2);
    while (!rel.empty() && (rel.back() == L'\\' || rel.back() == L'/')) rel.pop_back();
    *folder = rel.find(L':') != std::wstring::npos ? rel : Join(Parent(exe), rel);
    return version;
}
// True when the host asks for a D3D12Core.dll it doesn't have.
bool AgilityMissing(const std::wstring& exe, unsigned* version, std::wstring* folder) {
    *version = exe.empty() ? 0 : AgilityWanted(exe, folder);
    return *version && !IsFile(Join(*folder, L"D3D12Core.dll"));
}
// Fetches it into the folder. Empty when done, else why not.
std::wstring FetchAgility(unsigned version, const std::wstring& folder) {
    const AgilityPin* pin = nullptr;
    for (const auto& a : kAgility)
        if (a.version == version) pin = &a;
    if (!pin) return F(L"it asks for Microsoft's D3D12 runtime %1, which Chiev doesn't know yet: start it once with its own launcher", std::to_wstring(version));
    std::string bytes;
    std::wstring err;
    const int status = HttpsGet(pin->url, bytes, 128u << 20, &err);
    if (status != 200) return F(L"the download of Microsoft's D3D12 runtime stopped: %1", status ? F(L"nuget.org answered %1", std::to_wstring(status)) : err);
    const std::wstring stage = Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\store\\dl\\d3d12-" + std::to_wstring(version));
    MakeDirs(stage);
    const std::wstring pkg = Join(stage, L"package.zip");
    if (const DWORD e = WriteAll(pkg, bytes.data(), bytes.size())) return F(L"could not write %1: %2", pkg, ErrorText(e));
    bytes.clear();
    if (!Unzip(pkg, stage, &err)) return err;
    const std::wstring got = Join(stage, L"build\\native\\bin\\x64\\D3D12Core.dll");
    std::string core;
    std::wstring out;
    if (!ReadAll(got, core) || Sha256Hex(core) != pin->sha256) out = T(L"Microsoft's D3D12 runtime doesn't match the SHA-256 VODKA pins for it: nothing was put in");
    else {
        MakeDirs(folder);
        if (!CopyFileW(got.c_str(), Join(folder, L"D3D12Core.dll").c_str(), FALSE))
            out = F(L"could not put D3D12Core.dll in %1: %2", folder, ErrorText(GetLastError()));
        else CopyFileW(Join(stage, L"LICENSE.txt").c_str(), Join(folder, L"LICENSE.txt").c_str(), FALSE);
    }
    std::wstring from = stage + std::wstring(1, L'\0');
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_NO_UI;
    SHFileOperationW(&op);
    return out;
}
// Puts the mod in the host. Returns the files placed (empty with *err on failure).
// recipe "run:FILE" / "unpack": the files go in %LOCALAPPDATA%\Chiev VI\apps\<mod>; *open is then the file to start or the folder to open.
std::vector<std::wstring> InstallStoreMod(const Installer& ins, const std::wstring& hostExe, const std::wstring& id, const HostRelease& rel,
                                          const std::wstring& recipe, std::wstring* open, std::atomic<std::size_t>* progress, std::wstring* err) {
    std::vector<std::wstring> placed;
    std::string bytes;
    const int status = HttpsGet(Widen(rel.url), bytes, static_cast<std::size_t>(rel.size) + (1u << 20), err, progress);
    if (status != 200) {
        if (status) *err = F(L"the download answered %1", std::to_wstring(status));
        return {};
    }
    const bool git = rel.sha256.rfind("GIT:", 0) == 0;
    if (git ? Sha1Hex("blob " + std::to_string(bytes.size()) + std::string(1, '\0') + bytes) != rel.sha256.substr(4) : Sha256Hex(bytes) != rel.sha256) {
        *err = git ? T(L"the file doesn't match git's hash of it on GitHub: nothing was installed")
                   : T(L"the file doesn't match the SHA-256 GitHub published for it: nothing was installed");
        return {};
    }
    std::wstring safe = id;
    for (auto& c : safe)
        if (!iswalnum(c)) c = L'_';
    const std::wstring stage = Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\store\\dl"), safe);
    SHFILEOPSTRUCTW del{};  // a clean folder each time
    std::wstring dbl = stage + std::wstring(1, L'\0');
    del.wFunc = FO_DELETE;
    del.pFrom = dbl.c_str();
    del.fFlags = FOF_NO_UI;
    if (IsDir(stage)) SHFileOperationW(&del);
    MakeDirs(stage);
    const std::wstring file = Join(stage, Widen(rel.name));
    if (const DWORD e = WriteAll(file, bytes.data(), bytes.size())) {
        *err = F(L"could not write %1: %2", file, ErrorText(e));
        return {};
    }
    bytes.clear();
    if (recipe.rfind(L"run:", 0) == 0 || recipe == L"unpack") {
        // programs and packs with their own installer: kept in Chiev VI's apps folder, never in the game
        const std::wstring app = Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\apps"), safe);
        if (IsDir(app)) {
            std::wstring d2 = app + std::wstring(1, L'\0');
            SHFILEOPSTRUCTW op{};
            op.wFunc = FO_DELETE;
            op.pFrom = d2.c_str();
            op.fFlags = FOF_NO_UI;
            SHFileOperationW(&op);
        }
        MakeDirs(app);
        if (EndsWith(Lower(file), L".zip")) {
            if (!Unzip(file, app, err)) return {};
        } else if (!CopyFileW(file.c_str(), Join(app, Leaf(file)).c_str(), FALSE)) {
            *err = F(L"could not copy it into %1", app);
            return {};
        }
        *open = app;
        if (recipe != L"unpack") {
            const std::wstring want = recipe.substr(4);
            *open = FindExe(app, {want});
            if (open->empty()) {
                *err = F(L"unpacked in %1, but %2 isn't in it", app, want);
                return {};
            }
        }
        return {*open};
    }
    const std::wstring bin = Parent(hostExe), mods = ins.ModsFolders(hostExe).front(), plugins = Join(bin, L"plugins");
    const bool vise = IsFile(Join(bin, L"vise_core.dll"));
    const std::wstring lf = Lower(file);
    if (EndsWith(lf, L".dll")) {
        CopyTree(stage, mods, placed, err);
        return placed;
    }
    if (EndsWith(lf, L".asi") && recipe == L"mods") {
        CopyTree(stage, mods, placed, err);
        return placed;
    }
    if (EndsWith(lf, L".asi")) {
        if (!vise) {
            *err = T(L"it's a VISE plugin, and VISE isn't in this host: install Chiev VI with Modmee on the Install page first");
            return {};
        }
        MakeDirs(plugins);
        if (CopyFileW(file.c_str(), Join(plugins, Leaf(file)).c_str(), FALSE)) placed.push_back(Join(plugins, Leaf(file)));
        else *err = F(L"could not copy it into %1 (close the game first)", plugins);
        return placed;
    }
    const std::wstring un = Join(stage, L"files");
    MakeDirs(un);
    if (!Unzip(file, un, err)) return {};
    if (const std::wstring m = FindDirNamed(un, L"mods"); !m.empty()) {
        if (!CopyTree(m, mods, placed, err)) return {};
        if (const std::wstring b = Join(Parent(m), L"bin\\xinput1_4.dll"); IsFile(b)) {  // Kerosene's loader
            const std::wstring dst = Join(bin, L"xinput1_4.dll");
            if (IsFile(dst) && !IsFile(dst + L".chiev-backup")) CopyFileW(dst.c_str(), (dst + L".chiev-backup").c_str(), TRUE);
            if (CopyFileW(b.c_str(), dst.c_str(), FALSE)) placed.push_back(dst);
        }
        return placed;
    }
    std::vector<std::wstring> asis, dlls;
    FindFilesExt(un, L".asi", asis);
    FindFilesExt(un, L".dll", dlls);
    if (!asis.empty() && recipe == L"mods") {
        if (!CopyModFiles(Parent(asis.front()), mods, placed, err)) return {};
        return placed;
    }
    if (!asis.empty()) {
        if (!vise) {
            *err = T(L"it's a VISE plugin, and VISE isn't in this host: install Chiev VI with Modmee on the Install page first");
            return {};
        }
        // the .asi files with what sits beside them (helper dlls, data folders), not the readme and licence
        if (!CopyModFiles(Parent(asis.front()), plugins, placed, err)) return {};
        return placed;
    }
    if (!dlls.empty()) {
        if (!CopyModFiles(Parent(dlls.front()), mods, placed, err)) return {};
        return placed;
    }
    *err = F(L"its zip has no mod file Chiev VI knows where to put. It's unpacked in %1: see the mod's page for how to install it", un);
    return {};
}

// ------------------------------------------------------------------ hosts installed by their own setup
// VODKA 0.6.0 and newer come with a Windows setup that installs into %LOCALAPPDATA%\VODKA (HKCU\Software\VODKA
// InstallDir; its version in the Uninstall entry). Its own updater keeps that folder current.
std::wstring RegText(HKEY root, const wchar_t* key, const wchar_t* value) {
    wchar_t b[1024] = {};
    DWORD n = sizeof(b);
    if (RegGetValueW(root, key, value, RRF_RT_REG_SZ, nullptr, b, &n) != ERROR_SUCCESS) return {};
    return b;
}
std::wstring InstalledVodka(std::wstring* version = nullptr) {
    std::wstring dir = RegText(HKEY_CURRENT_USER, L"Software\\VODKA", L"InstallDir");
    if (dir.empty() || !IsFile(Join(dir, L"vodka.exe"))) dir = Join(KnownFolder(FOLDERID_LocalAppData), L"VODKA");
    if (!IsFile(Join(dir, L"vodka.exe"))) return {};
    if (version) *version = RegText(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VODKA", L"DisplayVersion");
    return Join(dir, L"vodka.exe");
}
// Chiev VI installed in the game but its core missing from the host about to run (a new VODKA folder, a new build):
// the core's copy kept in <game>\shvi goes into the host's mods folder. Returns what was done, empty if nothing.
// A core the player switched off (.off) counts as there.
std::wstring EnsureCore(const Installer& ins, const std::wstring& hostExe, const std::wstring& game) {
    if (hostExe.empty() || !IsGameDir(game) || (!ins.force && Installer::GameRunning())) return {};
    const std::wstring src = Join(game, L"shvi\\shvi_core.dll");
    if (!IsFile(Join(game, L"shvi\\plugins\\trainer.asi")) || !IsFile(src)) return {};
    const std::wstring dst = Join(Parent(hostExe), L"mods");
    // VODKA reads only the mods folder beside its program; larp and the others read all of ModsFolders
    const std::vector<std::wstring> folders = Lower(Leaf(hostExe)) == L"vodka.exe" ? std::vector<std::wstring>{dst} : ins.ModsFolders(hostExe);
    std::string want, have;
    if (!ReadAll(src, want)) return {};
    for (const auto& f : folders) {
        if (IsFile(Join(f, L"shvi_core.dll.off"))) return {};
        const std::wstring core = Join(f, L"shvi_core.dll");
        if (!IsFile(core)) continue;
        if (ReadAll(core, have) && have == want) return {};
        // an older core than the menu installed in the game (Install put the new one in another host): bring it up
        if (!CopyFileW(src.c_str(), core.c_str(), FALSE)) return F(L"The Chiev VI core in %1 is older than the menu and could not be replaced: %2.", f, ErrorText(GetLastError()));
        return F(L"The Chiev VI core in %1 was older than the menu: updated.", f);
    }
    MakeDirs(dst);
    if (!CopyFileW(src.c_str(), Join(dst, L"shvi_core.dll").c_str(), FALSE))
        return F(L"Chiev VI isn't in %1 and could not be put there: %2. Press Install on the Install page.", Parent(hostExe), ErrorText(GetLastError()));
    WriteText(Join(dst, L"shvi-game-dir.txt"), game);
    return F(L"Chiev VI wasn't in %1 yet: its core is now in %2 (F4 in game).", Parent(hostExe), dst);
}

// ------------------------------------------------------------------ Store removals
// Each install writes the files it put down to %LOCALAPPDATA%\Chiev VI\store\installed\<mod>.txt. For a mod installed
// before that list existed (launcher 1.0.1), the list is worked out from the copy kept in store\dl\<mod>: a file of the
// same name and size where the install puts files. Remove sends the files to the Recycle Bin.
std::wstring StoreSafe(const std::wstring& id) {
    std::wstring safe = id;
    for (auto& c : safe)
        if (!iswalnum(c)) c = L'_';
    return safe;
}
std::wstring StoreRoot() { return Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\store"); }
std::wstring StoreListFile(const std::wstring& id) { return Join(Join(StoreRoot(), L"installed"), StoreSafe(id) + L".txt"); }
void SaveStoreList(const std::wstring& id, const std::vector<std::wstring>& placed) {
    std::string text;
    for (const auto& f : placed) text += Narrow(f) + "\n";
    MakeDirs(Parent(StoreListFile(id)));
    WriteAll(StoreListFile(id), text.data(), text.size());
}
bool IsChievOwn(const std::wstring& path) {
    const std::wstring l = Lower(Leaf(path));
    return l == L"shvi_core.dll" || l == L"trainer.asi" || l == L"vise_core.dll";
}
long long FileSize(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return -1;
    return (static_cast<long long>(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
}
void AllFiles(const std::wstring& dir, std::vector<std::wstring>& out) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(Join(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) AllFiles(Join(dir, n), out);
        else out.push_back(Join(dir, n));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
// The files (and app folders) a store install of `id` put on this PC that are still there.
std::vector<std::wstring> StoreFiles(const Installer& ins, const std::wstring& hostExe, const std::wstring& id) {
    std::vector<std::wstring> out;
    auto add = [&](const std::wstring& p) {
        if (IsChievOwn(p)) return;
        for (const auto& o : out)
            if (Lower(o) == Lower(p)) return;
        if (IsFile(p) || IsFile(p + L".off") || IsDir(p)) out.push_back(p);
    };
    std::string text;
    if (ReadAll(StoreListFile(id), text)) {
        for (const auto& line : Split(Widen(text), L'\n')) {
            std::wstring f = line;
            while (!f.empty() && (f.back() == L'\r' || f.back() == L' ')) f.pop_back();
            if (!f.empty()) add(f);
        }
        return out;
    }
    const std::wstring safe = StoreSafe(id);
    if (const std::wstring app = Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\apps"), safe); IsDir(app)) add(app);
    if (hostExe.empty()) return out;
    const std::wstring stage = Join(Join(StoreRoot(), L"dl"), safe), bin = Parent(hostExe), plugins = Join(bin, L"plugins");
    std::vector<std::wstring> targets = ins.ModsFolders(hostExe);
    targets.push_back(plugins);
    std::vector<std::wstring> kept;
    AllFiles(stage, kept);
    for (const auto& f : kept) {
        const long long size = FileSize(f);
        if (Lower(Leaf(f)) == L"xinput1_4.dll" && Lower(Leaf(Parent(f))) == L"bin") {  // Kerosene's loader
            if (FileSize(Join(bin, L"xinput1_4.dll")) == size) add(Join(bin, L"xinput1_4.dll"));
            continue;
        }
        // the file's path below the stage, tried from its whole length down to its name, in each folder installs fill
        std::wstring rel = f.substr(stage.size() + 1);
        for (;;) {
            for (const auto& t : targets) {
                const std::wstring cand = Join(t, rel);
                if (FileSize(cand) == size || FileSize(cand + L".off") == size) add(cand);
            }
            const std::size_t cut = rel.find(L'\\');
            if (cut == std::wstring::npos) break;
            rel = rel.substr(cut + 1);
        }
    }
    return out;
}
// Sends the files to the Recycle Bin, puts back a program's own xinput1_4.dll, drops folders the install left empty.
bool RemoveStoreMod(const Installer& ins, const std::wstring& hostExe, const std::wstring& id, int* removed, std::wstring* err) {
    const auto files = StoreFiles(ins, hostExe, id);
    std::wstring list;
    for (const auto& f : files) {
        list += (IsFile(f + L".off") && !IsFile(f) ? f + L".off" : f) + std::wstring(1, L'\0');
        if (IsFile(f) && IsFile(f + L".off")) list += f + L".off" + std::wstring(1, L'\0');
    }
    *removed = static_cast<int>(files.size());
    if (!files.empty()) {
        list += L'\0';
        SHFILEOPSTRUCTW op{};
        op.wFunc = FO_DELETE;
        op.pFrom = list.c_str();
        op.fFlags = FOF_ALLOWUNDO | FOF_NO_UI;
        if (SHFileOperationW(&op) != 0 || op.fAnyOperationsAborted) {
            *err = T(L"Windows could not move every file to the Recycle Bin (close the game first)");
            return false;
        }
    }
    std::vector<std::wstring> roots = hostExe.empty() ? std::vector<std::wstring>{} : ins.ModsFolders(hostExe);
    if (!hostExe.empty()) roots.push_back(Join(Parent(hostExe), L"plugins"));
    for (const auto& f : files) {
        if (Lower(Leaf(f)) == L"xinput1_4.dll" && IsFile(f + L".chiev-backup") && !IsFile(f)) MoveFileW((f + L".chiev-backup").c_str(), f.c_str());
        for (std::wstring d = Parent(f); !d.empty(); d = Parent(d)) {  // empty folders below the mods / plugins folder
            bool below = false;
            for (const auto& r : roots) below = below || (Lower(d).rfind(Lower(r) + L"\\", 0) == 0);
            if (!below || !RemoveDirectoryW(d.c_str())) break;
        }
    }
    DeleteFileW(StoreListFile(id).c_str());
    const std::wstring stage = Join(Join(StoreRoot(), L"dl"), StoreSafe(id));
    if (IsDir(stage)) {
        std::wstring d2 = stage + std::wstring(1, L'\0');
        SHFILEOPSTRUCTW op{};
        op.wFunc = FO_DELETE;
        op.pFrom = d2.c_str();
        op.fFlags = FOF_NO_UI;
        SHFileOperationW(&op);
    }
    WritePrivateProfileStringW(L"store", id.c_str(), nullptr, ConfigPath().c_str());
    return true;
}
// Sends one mod file (on or off) to the Recycle Bin.
bool RemoveModFile(const std::wstring& path, std::wstring* err) {
    std::wstring list;
    if (IsFile(path)) list += path + std::wstring(1, L'\0');
    if (IsFile(path + L".off")) list += path + L".off" + std::wstring(1, L'\0');
    if (list.empty()) return true;
    list += L'\0';
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = list.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NO_UI;
    if (SHFileOperationW(&op) != 0 || op.fAnyOperationsAborted) {
        *err = T(L"Windows could not move it to the Recycle Bin (close the game first)");
        return false;
    }
    return true;
}

// ------------------------------------------------------------------ the Chiev VI menu (its own repository)
// Install and Update take the menu from github.com/Lechefdev/chiev-vi: its latest Chiev-VI-Setup.exe, checked against
// the SHA-256 GitHub publishes, kept in %LOCALAPPDATA%\Chiev VI\menu\<version>, opened as data. Offline, the newest
// copy kept there is used.
bool OpenMenuFile(const std::wstring& exe, const std::wstring& version) {
    HMODULE m = LoadLibraryExW(exe.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!m) return false;
    if (g_menuModule) FreeLibrary(g_menuModule);
    g_menuModule = m;
    g_menuVersion = version;
    return true;
}
bool EnsureMenu(std::wstring* err) {
    const std::wstring root = Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\menu");
    HostRelease rel = LatestModRelease("Lechefdev/chiev-vi", "chiev-vi-setup|.exe||");
    if (rel.error.empty()) {
        std::wstring tag = Widen(rel.tag);
        for (auto& c : tag)
            if (wcschr(L"\\/:*?\"<>|", c)) c = L'_';
        if (g_menuModule && g_menuVersion == tag) return true;
        const std::wstring exe = Join(Join(root, tag), L"Chiev-VI-Setup.exe");
        if (IsFile(exe)) {
            std::string have;
            if (ReadAll(exe, have) && Sha256Hex(have) == rel.sha256) return OpenMenuFile(exe, tag) || (*err = F(L"could not open %1", exe), false);
        }
        std::string bytes;
        const int status = HttpsGet(Widen(rel.url), bytes, static_cast<std::size_t>(rel.size) + (1u << 20), err);
        if (status == 200 && Sha256Hex(bytes) == rel.sha256) {
            MakeDirs(Parent(exe));
            if (const DWORD e = WriteAll(exe, bytes.data(), bytes.size())) {
                *err = F(L"could not write %1: %2", exe, ErrorText(e));
                return false;
            }
            return OpenMenuFile(exe, tag) || (*err = F(L"could not open %1", exe), false);
        }
        if (status == 200) *err = T(L"the download doesn't match the SHA-256 GitHub published for it");
        else if (status) *err = F(L"the download answered %1", std::to_wstring(status));
    } else *err = rel.error;
    // offline or GitHub refused: the newest menu kept from before
    auto kept = SubDirs(root);
    std::sort(kept.begin(), kept.end(), [](const std::wstring& a, const std::wstring& b) { return a > b; });
    for (const auto& d : kept)
        if (IsFile(Join(d, L"Chiev-VI-Setup.exe")) && OpenMenuFile(Join(d, L"Chiev-VI-Setup.exe"), Leaf(d))) {
            err->clear();
            return true;
        }
    return false;
}

// ------------------------------------------------------------------ your mods in a new host version
// A new version of a host is a new folder: the mods in the old one's own mods and VISE plugins folders aren't in it.
// These are the files to copy (from, to): what the new one lacks, without Chiev VI's own files (Install puts its current
// ones in) and without logs. Files switched off (.off) stay off. Folders shared by every version need nothing.
std::vector<std::pair<std::wstring, std::wstring>> ModsToCarry(const std::wstring& fromExe, const std::wstring& toExe) {
    std::vector<std::pair<std::wstring, std::wstring>> out;
    if (fromExe.empty() || toExe.empty() || !IsFile(fromExe) || Lower(Parent(fromExe)) == Lower(Parent(toExe))) return out;
    for (const wchar_t* sub : {L"mods", L"plugins"}) {
        const std::wstring a = Join(Parent(fromExe), sub), b = Join(Parent(toExe), sub);
        std::vector<std::wstring> files;
        AllFiles(a, files);
        for (const auto& f : files) {
            std::wstring name = Lower(Leaf(f));
            if (EndsWith(name, L".off")) name.resize(name.size() - 4);
            if (IsChievOwn(name) || name == L"shvi-game-dir.txt" || EndsWith(name, L".log")) continue;
            const std::wstring to = Join(b, f.substr(a.size() + 1));
            if (IsFile(to) || IsFile(to + L".off") || (EndsWith(Lower(to), L".off") && IsFile(to.substr(0, to.size() - 4)))) continue;
            out.emplace_back(f, to);
        }
    }
    return out;
}
// Copies them. The Store's lists of what it installed get the new copies too, so REMOVE takes them away as well.
int CarryMods(const std::vector<std::pair<std::wstring, std::wstring>>& files, std::wstring* err) {
    int n = 0;
    std::vector<std::pair<std::wstring, std::wstring>> done;
    for (const auto& [from, to] : files) {
        MakeDirs(Parent(to));
        if (CopyFileW(from.c_str(), to.c_str(), TRUE)) {
            ++n;
            done.emplace_back(Lower(from), to);
        } else if (err->empty()) *err = F(L"could not copy %1: %2", Leaf(from), ErrorText(GetLastError()));
    }
    std::vector<std::wstring> lists;
    AllFiles(Join(StoreRoot(), L"installed"), lists);
    for (const auto& l : lists) {
        std::string text;
        if (!ReadAll(l, text)) continue;
        std::string add;
        for (const auto& line : Split(Widen(text), L'\n')) {
            std::wstring p = line;
            while (!p.empty() && (p.back() == L'\r' || p.back() == L' ')) p.pop_back();
            for (const auto& [from, to] : done)
                if (Lower(p) == from || Lower(p) + L".off" == from) add += Narrow(to) + "\n";
        }
        if (!add.empty()) {
            text += add;
            WriteAll(l, text.data(), text.size());
        }
    }
    return n;
}

// The Chiev VI menu version in the game: what the last Install put in (the menu's files carry no number). Before 1.0.4
// that wasn't kept: then the newest menu kept in %LOCALAPPDATA%\Chiev VI\menu, which Install took.
std::wstring InstalledMenu() {
    std::wstring v = IniGet(L"menu", L"installed");
    if (!v.empty()) return v;
    auto kept = SubDirs(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\menu"));
    std::sort(kept.begin(), kept.end(), [](const std::wstring& a, const std::wstring& b) { return NewerVersion(Narrow(Leaf(a)), Narrow(Leaf(b))); });
    for (const auto& d : kept)
        if (IsFile(Join(d, L"Chiev-VI-Setup.exe"))) return Leaf(d);
    return {};
}
// After an Install that worked: the menu version it put in.
void RememberMenu() {
    if (!g_menuVersion.empty()) IniSet(L"menu", L"installed", g_menuVersion);
}
