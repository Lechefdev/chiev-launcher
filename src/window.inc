// ------------------------------------------------------------------ the window (included by setup.cpp)
// A launcher laid out like Kira Launcher (realBritakee, GPL-3.0; the layout only, no code): hosts down the left,
// pages along the top, the start panel over a big picture, a log bar along the bottom. The picture is one the
// player picks on their own PC (Settings); without one it is Chiev VI's own sunset. Nothing is shipped.
enum : int {
    IDC_GAME = 100, IDC_BROWSE, IDC_STATUS, IDC_LARP, IDC_LARPEXE, IDC_LARPDIR, IDC_LARPSTATUS,
    IDC_INSTALL, IDC_UNINSTALL, IDC_CHECK, IDC_LOG, IDC_CLOSE, IDC_LINK, IDC_UPDATE, IDC_MODMEE,
    IDC_NAV = 200,      // + page
    IDC_HOSTBTN = 700,  // + host (up to 40 hosts)
    IDC_PLAY = 220, IDC_STOP, IDC_GOSETTINGS, IDC_PROFILE, IDC_CONSOLE, IDC_UPSCALE, IDC_RES, IDC_LOGBAR,
    IDC_MODLIST = 240, IDC_MREFRESH, IDC_MALLON, IDC_MOPEN,
    IDC_PNAME = 260, IDC_PNEW, IDC_PDELETE, IDC_HOSTEXE, IDC_HOSTPICK, IDC_DISPLAY, IDC_BUDGET, IDC_BUDGETNOTE, IDC_EXPER, IDC_EXTRA,
    IDC_BGPATH, IDC_BGPICK, IDC_BGCLEAR, IDC_GAMENOTE, IDC_HOSTLABEL,
    IDC_SAVELIST = 290, IDC_BACKUP, IDC_SOPEN, IDC_BACKUPS, IDC_RESTORE, IDC_SAVEMSG,
    IDC_PLAYLOG = 300,
    IDC_DOWNLOAD = 330, IDC_HAVEIT,
    IDC_HOSTVER = 340, IDC_HOSTUPD, IDC_HOSTGET, IDC_HOSTUPDNOTE, IDC_VERPICK, IDC_SAVEPICK, IDC_AUTOCHECK,
    IDC_LANG = 350, IDC_KEYS, IDC_PREP, IDC_AUTOUPD, IDC_HDR, IDC_PAPER, IDC_NITS,
    IDC_SEL = 320,  // + picker (profile, version, console, upscaler, resolution, save)
};
#include "store.inc"
enum Page { kPlay, kMods, kStore, kSettings, kSaves, kInstall, kLog, kPages };
const wchar_t* const kPageTitle[kPages] = {N(L"PLAY"), N(L"MY MODS"), N(L"STORE"), N(L"SETTINGS"), N(L"SAVES"), N(L"INSTALL"), N(L"LOG")};
// The tabs along the top. STORY and SIXM both open the Play page: STORY plays the story profile with SixM off,
// SIXM the roleplay profile with SixM on (see PlayAs).
constexpr int kNavCount = 7;
const wchar_t* const kNavTitle[kNavCount] = {N(L"STORY"), N(L"SIXM"), N(L"MY MODS"), N(L"STORE"), N(L"SETTINGS"), N(L"SAVES"), N(L"INSTALL")};
constexpr int kNavPage[kNavCount] = {kPlay, kPlay, kMods, kStore, kSettings, kSaves, kInstall};
constexpr int kHostCount = static_cast<int>(std::size(kHosts));
static_assert(kHostCount <= 40, "host buttons use IDC_HOSTBTN .. IDC_HOSTBTN + 39");
constexpr int kPickers = 6;
constexpr UINT WM_APP_SEARCH = WM_APP + 1;
constexpr UINT WM_APP_RELEASE = WM_APP + 2;  // lParam: Release* (the check's answer)
constexpr UINT WM_APP_FETCHED = WM_APP + 3;  // lParam: Fetch* (the download's result)
constexpr UINT WM_APP_EXITED = WM_APP + 4;   // wParam: the host's exit code
constexpr UINT WM_APP_HOSTREL = WM_APP + 5;  // lParam: HostRelease* (the host's latest release)
constexpr UINT WM_APP_HOSTDONE = WM_APP + 6; // lParam: HostDone* (the download's result)
constexpr UINT WM_APP_PREVIEW = WM_APP + 7;  // wParam: store item whose preview is in the cache
constexpr UINT WM_APP_MODREL = WM_APP + 8;   // lParam: HostRelease* (a store mod's latest release)
constexpr UINT WM_APP_MODDONE = WM_APP + 9;  // lParam: ModDone*
constexpr UINT WM_APP_HOSTCHECK = WM_APP + 10;  // wParam: host index, lParam: HostRelease* (Check for updates)
constexpr UINT WM_APP_APPCHECK = WM_APP + 12;  // lParam: AppCheck* (the launcher's and the menu's newest releases)
constexpr UINT WM_APP_PREP = WM_APP + 13;      // wParam: done, lParam: total (Prepare shaders)
constexpr UINT WM_APP_PREPDONE = WM_APP + 14;  // wParam: exit code, lParam: std::wstring* (a line to show)
constexpr UINT WM_APP_AGILITY = WM_APP + 11;   // lParam: std::wstring* (empty: Microsoft's D3D12 runtime is in)
struct ModDone {
    std::vector<std::wstring> placed;
    std::wstring error, open;
};
struct StoreJob {
    int item = -1;  // the store item being installed, -1: none
    HostRelease rel;
    std::wstring exe;
    std::atomic<std::size_t> got{0};
} g_job;
constexpr UINT_PTR kDlTimer = 1;
constexpr UINT_PTR kUpdTimer = 2;  // the check for new versions again, every 6 hours while the launcher is open
struct HostDone {
    std::wstring exe, error, agility;  // agility: why Microsoft's D3D12 runtime couldn't be put in
    bool fetchedAgility = false;
};
bool g_agilityBusy = false;
struct Download {
    bool active = false;
    int host = 0;
    HostRelease rel;
    std::atomic<std::size_t> got{0};
} g_dl;

constexpr int kW = 1120, kH = 660, kSideW = 200, kTopH = 48, kBarH = 40;
constexpr COLORREF kBlack = RGB(0x08, 0x07, 0x0E), kBg = RGB(0x12, 0x0E, 0x1C), kPanel = RGB(0x1E, 0x14, 0x2E), kField = RGB(0x24, 0x1B, 0x36),
                   kLine = RGB(0x3A, 0x2E, 0x55), kText = RGB(0xEE, 0xEC, 0xF8), kDim = RGB(0x9A, 0x94, 0xB0), kPink = RGB(0xFF, 0x2D, 0x95),
                   kOrange = RGB(0xFF, 0x9F, 0x43), kCoral = RGB(0xFF, 0x5E, 0x6E), kCyan = RGB(0x2D, 0xE2, 0xD6), kGreen = RGB(0x3D, 0xDC, 0x84);
constexpr COLORREF kHostColor[] = {kPink, kOrange, kCyan, RGB(0x1E, 0x96, 0xFF), RGB(0x9B, 0x5C, 0xFF), kGreen};
constexpr wchar_t kWhatsNew[] = L"STORY and SIXM tabs: each with its own profile, mods and saves. SixM installs from the Store. vodka-rdna for Radeon cards, and a shorter host list.";

struct Fetch {
    Release rel;
    std::string bytes;
    std::wstring error;
    bool ok = false;
};

struct Ui {
    HWND wnd = nullptr, game = nullptr, status = nullptr, larp = nullptr, larpStatus = nullptr, log = nullptr;
    HWND profile = nullptr, console = nullptr, upscale = nullptr, res = nullptr, modList = nullptr, pname = nullptr, hostExe = nullptr,
         display = nullptr, budget = nullptr, budgetNote = nullptr, exper = nullptr, extra = nullptr, hdr = nullptr, paper = nullptr, nits = nullptr, bgPath = nullptr, gameNote = nullptr,
         hostLabel = nullptr, saveList = nullptr, backups = nullptr, saveMsg = nullptr, playLog = nullptr, hostVer = nullptr,
         hostUpdNote = nullptr, verPick = nullptr, savePick = nullptr, langPick = nullptr;
    HFONT font = nullptr, bold = nullptr, big = nullptr, title = nullptr, nav = nullptr, tiny = nullptr, huge = nullptr;
    HBRUSH bgBrush = nullptr, fieldBrush = nullptr;
    int dpi = 96;
    bool gameOk = false, larpOk = false;
    bool updated = false;  // started by the update of an older installer
    bool filling = false;  // controls being filled from the profile: their change messages are not the player's
    bool budgetOver = false, saveOk = true;
    Installer ins;
    int page = kPlay, host = 0;
    std::vector<HWND> pages[kPages];
    Profile cur;
    std::vector<Mod> mods;
    Launched run;
    std::wstring lastLine, status_;
    COLORREF statusColor = kGreen;
    std::uint64_t vram = 0;
    int modScroll = 0, storeScroll = 0, storeCat = -1;  // scrolls in pixels; -1: every category
    HDC cacheDc = nullptr;
    HGDIOBJ cacheOld = nullptr;
    int cacheW = 0, cacheH = 0;
    HBRUSH glassBrush = nullptr, menuBrush = nullptr;
    bool hostMissing = false;
    bool sixmTab = false;  // the Play page is on the SIXM tab (else STORY)
    int checking = 0;                // hosts a Check for updates is still asking GitHub about
    std::string newer[kHostCount];   // per host: the newer release the last check found, empty: none
    std::vector<std::wstring> checkFound;  // what the running check found, for its summary
    COLORREF updColor = kDim;
    std::wstring modNotice;
    std::vector<SaveSpot> spots;  // the save folders found, for the Saves page
    std::vector<Gdiplus::Bitmap*> previews;  // one per store item, scaled to its card; null until fetched
    bool previewsStarted = false;
    Gdiplus::Bitmap* logo = nullptr;
    Gdiplus::Bitmap* picture = nullptr;
    int S(int v) const { return MulDiv(v, dpi, 96); }
};
Ui g_ui;
int g_page = -1, g_dx = 0, g_dy = 0;  // where Make puts the next control

// ------------------------------------------------------------------ language of the window
// Make() keeps the English text of every label, button and check box, so a new language (Settings) can put its
// text on each of them again; the rest is written again by the functions that fill the pages.
struct UiText {
    HWND wnd;
    std::wstring en;
    int kind;   // 0 button, 1 label, 2 check box
    bool flip;  // a label written from the left in English: from the right in a right-to-left language
    int page;   // the page it is on, or -1
    int w;      // its width as made
};
std::vector<UiText> g_uiTexts;
std::wstring HostLabel(int h) { return T(kHosts[h].label); }
int MsgBox(HWND w, const std::wstring& text, UINT flags) {
    return MessageBoxW(w, text.c_str(), kTitle, flags | (Rtl() ? MB_RTLREADING | MB_RIGHT : 0));
}
// Right to left: labels and check boxes read from the right; buttons and pictures stay where they are.
void Direction(const UiText& u) {
    LONG_PTR ex = GetWindowLongPtrW(u.wnd, GWL_EXSTYLE), st = GetWindowLongPtrW(u.wnd, GWL_STYLE);
    ex = Rtl() ? ex | WS_EX_RTLREADING : ex & ~static_cast<LONG_PTR>(WS_EX_RTLREADING);
    if (u.kind == 1 && u.flip) st = (st & ~static_cast<LONG_PTR>(SS_TYPEMASK)) | (Rtl() ? SS_RIGHT : SS_LEFT);
    if (u.kind == 2) st = Rtl() ? st | BS_RIGHT | BS_RIGHTBUTTON : st & ~static_cast<LONG_PTR>(BS_RIGHT | BS_RIGHTBUTTON);
    SetWindowLongPtrW(u.wnd, GWL_EXSTYLE, ex);
    SetWindowLongPtrW(u.wnd, GWL_STYLE, st);
    if (u.kind != 1 || !u.flip) return;
    // Read from the right, a label would run under the box next to it: it ends before that box instead.
    RECT me;
    GetWindowRect(u.wnd, &me);
    MapWindowPoints(nullptr, GetParent(u.wnd), reinterpret_cast<POINT*>(&me), 2);
    int w = u.w;
    if (Rtl() && u.page >= 0)
        for (HWND o : g_ui.pages[u.page]) {
            if (o == u.wnd) continue;
            RECT r;
            GetWindowRect(o, &r);
            MapWindowPoints(nullptr, GetParent(o), reinterpret_cast<POINT*>(&r), 2);
            if (r.top < me.bottom && r.bottom > me.top && r.left > me.left && r.left < me.left + w) w = r.left - me.left - g_ui.S(6);
        }
    SetWindowPos(u.wnd, nullptr, 0, 0, std::max(w, 1), me.bottom - me.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}
// The value of a list whose items are translated: the English one at the same place, or keep when none is picked.
template <std::size_t N>
std::wstring ComboValue(HWND cb, const wchar_t* const (&values)[N], const std::wstring& keep) {
    const LRESULT i = SendMessageW(cb, CB_GETCURSEL, 0, 0);
    return i >= 0 && static_cast<std::size_t>(i) < N ? values[i] : keep;
}

// The network part runs on its own thread so the window keeps answering; the result comes back as a message.
DWORD WINAPI CheckThread(LPVOID wnd) {
    PostMessageW(static_cast<HWND>(wnd), WM_APP_RELEASE, 0, reinterpret_cast<LPARAM>(new Release(LatestRelease())));
    return 0;
}
DWORD WINAPI FetchThread(LPVOID p) {
    auto* f = static_cast<Fetch*>(p);
    f->ok = FetchSetup(f->rel, f->bytes, &f->error);
    PostMessageW(g_ui.wnd, WM_APP_FETCHED, 0, reinterpret_cast<LPARAM>(f));
    return 0;
}
DWORD WINAPI HostRelThread(LPVOID) {
    const HostSource* src = SourceOf(kHosts[g_dl.host].id);
    auto* rel = new HostRelease(src ? LatestHostRelease(*src) : HostRelease{});
    PostMessageW(g_ui.wnd, WM_APP_HOSTREL, 0, reinterpret_cast<LPARAM>(rel));
    return 0;
}
DWORD WINAPI HostCheckThread(LPVOID host) {
    const int h = static_cast<int>(reinterpret_cast<INT_PTR>(host));
    const HostSource* src = SourceOf(kHosts[h].id);
    auto* rel = new HostRelease(src ? LatestHostRelease(*src) : HostRelease{});
    PostMessageW(g_ui.wnd, WM_APP_HOSTCHECK, static_cast<WPARAM>(h), reinterpret_cast<LPARAM>(rel));
    return 0;
}
DWORD WINAPI AgilityThread(LPVOID exe) {
    std::unique_ptr<std::wstring> path(static_cast<std::wstring*>(exe));
    unsigned v = 0;
    std::wstring folder;
    auto* res = new std::wstring(AgilityMissing(*path, &v, &folder) ? FetchAgility(v, folder) : L"");
    PostMessageW(g_ui.wnd, WM_APP_AGILITY, 0, reinterpret_cast<LPARAM>(res));
    return 0;
}
DWORD WINAPI HostGetThread(LPVOID) {
    auto* done = new HostDone;
    if (const HostSource* src = SourceOf(kHosts[g_dl.host].id)) done->exe = InstallHost(*src, g_dl.rel, &g_dl.got, &done->error);
    unsigned v = 0;
    std::wstring folder;
    if (!done->exe.empty() && AgilityMissing(done->exe, &v, &folder)) {
        done->agility = FetchAgility(v, folder);
        done->fetchedAgility = done->agility.empty();
    }
    PostMessageW(g_ui.wnd, WM_APP_HOSTDONE, 0, reinterpret_cast<LPARAM>(done));
    return 0;
}
std::wstring PreviewFile(std::size_t i) {
    wchar_t b[32];
    swprintf_s(b, L"%016llx.img", static_cast<unsigned long long>(std::hash<std::wstring>{}(kStoreItems[i].preview)));
    return Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\store"), b);
}
// The Store's previews, from the authors' own pages, once each (kept in %LOCALAPPDATA%\Chiev VI\store).
DWORD WINAPI PreviewThread(LPVOID) {
    for (std::size_t i = 0; i < std::size(kStoreItems); ++i) {
        if (!kStoreItems[i].preview[0]) continue;
        const std::wstring f = PreviewFile(i);
        if (!IsFile(f)) {
            std::string body;
            std::wstring err;
            if (HttpsGet(kStoreItems[i].preview, body, 8u << 20, &err) != 200 || body.size() < 64) continue;
            MakeDirs(Parent(f));
            if (WriteAll(f, body.data(), body.size())) continue;
        }
        PostMessageW(g_ui.wnd, WM_APP_PREVIEW, i, 0);
    }
    return 0;
}
DWORD WINAPI ModRelThread(LPVOID) {
    const StoreItem& it = kStoreItems[g_job.item];
    PostMessageW(g_ui.wnd, WM_APP_MODREL, 0, reinterpret_cast<LPARAM>(new HostRelease(LatestModRelease(it.repo, it.asset))));
    return 0;
}
DWORD WINAPI ModGetThread(LPVOID) {
    auto* d = new ModDone;
    d->placed = InstallStoreMod(g_ui.ins, g_job.exe, kStoreItems[g_job.item].name, g_job.rel, Recipe(kStoreItems[g_job.item].asset), &d->open, &g_job.got,
                                &d->error);
    PostMessageW(g_ui.wnd, WM_APP_MODDONE, 0, reinterpret_cast<LPARAM>(d));
    return 0;
}
std::wstring StoreInstalled(int i) { return IniGet(L"store", kStoreItems[i].name); }
DWORD WINAPI WaitThread(LPVOID proc) {
    WaitForSingleObject(static_cast<HANDLE>(proc), INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(static_cast<HANDLE>(proc), &code);
    PostMessageW(g_ui.wnd, WM_APP_EXITED, code, 0);
    return 0;
}
void RunThread(LPTHREAD_START_ROUTINE fn, void* arg) {
    if (HANDLE t = CreateThread(nullptr, 0, fn, arg, 0, nullptr)) CloseHandle(t);
}

void AppendTo(HWND edit, const std::wstring& line) {
    const int len = GetWindowTextLengthW(edit);
    SendMessageW(edit, EM_SETSEL, len, len);
    SendMessageW(edit, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(line.c_str()));
}
void AppendLog(Kind k, const std::wstring& t, void*) {
    const wchar_t* tag = k == Kind::Ok ? L"\x2714  " : k == Kind::Note ? L"\x2139  " : k == Kind::Error ? L"\x2716  " : L"";
    AppendTo(g_ui.log, (k == Kind::Head ? L"\r\n" : L"") + std::wstring(tag) + t + L"\r\n");
}
RECT BarRect() {
    RECT r;
    GetClientRect(g_ui.wnd, &r);
    r.left = g_ui.S(kSideW);
    r.top = r.bottom - g_ui.S(kBarH);
    return r;
}
void PlayLog(const std::wstring& t) {
    SYSTEMTIME s;
    GetLocalTime(&s);
    wchar_t when[16];
    swprintf_s(when, L"%02d:%02d  ", s.wHour, s.wMinute);
    if (g_ui.playLog) AppendTo(g_ui.playLog, when + t + L"\r\n");
    g_ui.lastLine = t;
    const RECT r = BarRect();
    InvalidateRect(g_ui.wnd, &r, FALSE);
}
std::wstring RawText(HWND c) {
    const int n = GetWindowTextLengthW(c);
    std::wstring s(static_cast<std::size_t>(n) + 1, L'\0');
    GetWindowTextW(c, s.data(), n + 1);
    s.resize(static_cast<std::size_t>(n));
    return s;
}
std::wstring Text(HWND c) { return CleanDir(RawText(c)); }
void UpdateStatus() {
    const std::wstring d = Text(g_ui.game);
    std::uint32_t stamp = 0;
    const GameKind gk = CheckGame(d, &stamp);
    g_ui.gameOk = gk == GameKind::Ok;
    if (g_ui.gameOk) SetWindowTextW(g_ui.status, (L"\x2714  " + F(L"Game found: %1, the version Chiev VI is made for.", kGameBuild)).c_str());
    else if (d.empty()) SetWindowTextW(g_ui.status, T(L"Pick your game folder with Browse (the folder that has game_scarlett_master.exe)."));
    else if (gk == GameKind::Other)
        SetWindowTextW(g_ui.status, (L"\x2716  " + F(L"This game is a different version (%1). Chiev VI only works with %2.", Hex8(stamp), kGameBuild)).c_str());
    else if (gk == GameKind::Unreadable) SetWindowTextW(g_ui.status, (std::wstring(L"\x2716  ") + T(L"Could not read game_scarlett_master.exe (is the file complete?).")).c_str());
    else SetWindowTextW(g_ui.status, (std::wstring(L"\x2716  ") + T(L"No game_scarlett_master.exe in that folder. Use Browse to pick the right one.")).c_str());

    const std::wstring lp = Text(g_ui.larp);
    const std::wstring exe = ResolveLarp(lp);
    const LarpKind lk = CheckLarp(exe);
    g_ui.larpOk = lk == LarpKind::Ok;
    if (lp.empty()) SetWindowTextW(g_ui.larpStatus, T(L"Pick your larp.exe, or your larp folder (the release's Larp folder, or your source build)."));
    else if (lk == LarpKind::Missing) SetWindowTextW(g_ui.larpStatus, (std::wstring(L"\x2716  ") + T(L"No larp.exe there. Pick larp.exe itself, or the folder that has it.")).c_str());
    else if (lk == LarpKind::NoLoader) SetWindowTextW(g_ui.larpStatus, (std::wstring(L"\x2716  ") + T(L"This larp is too old (no mods loader). Chiev VI needs larp 1.1.8 or newer.")).c_str());
    else SetWindowTextW(g_ui.larpStatus, (L"\x2714  " + F(L"larp found: %1", exe)).c_str());
    EnableWindow(GetDlgItem(g_ui.wnd, IDC_INSTALL), g_ui.gameOk && g_ui.larpOk);
    InvalidateRect(g_ui.status, nullptr, TRUE);
    InvalidateRect(g_ui.larpStatus, nullptr, TRUE);
}
enum class PickKind { Folder, Host, Picture };
std::wstring PickPath(PickKind kind, const wchar_t* title) {
    std::wstring out;
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return out;
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | (kind == PickKind::Folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
    dlg->SetTitle(T(title));
    if (kind == PickKind::Host) {
        const COMDLG_FILTERSPEC filter[] = {{T(L"Host (larp.exe, vodka.exe)"), L"larp*.exe;vodka*.exe"}, {T(L"Programs (*.exe)"), L"*.exe"}};
        dlg->SetFileTypes(2, filter);
    } else if (kind == PickKind::Picture) {
        const COMDLG_FILTERSPEC filter[] = {{T(L"Pictures"), L"*.png;*.jpg;*.jpeg;*.bmp"}};
        dlg->SetFileTypes(1, filter);
    }
    if (SUCCEEDED(dlg->Show(g_ui.wnd))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
                out = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dlg->Release();
    return out;
}

HWND Make(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, DWORD ex = 0, HFONT f = nullptr) {
    const bool button = lstrcmpiW(cls, L"BUTTON") == 0;
    if (button) {
        const DWORD t = style & BS_TYPEMASK;
        if (t == BS_PUSHBUTTON || t == BS_DEFPUSHBUTTON) style = (style & ~BS_TYPEMASK) | BS_OWNERDRAW;
    }
    if (ex & WS_EX_CLIENTEDGE) {
        ex &= ~WS_EX_CLIENTEDGE;
        style |= WS_BORDER;
    }
    HWND c = CreateWindowExW(ex, cls, T(text), WS_CHILD | style, g_ui.S(x + g_dx), g_ui.S(y + g_dy), g_ui.S(w), g_ui.S(h), g_ui.wnd,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    const bool label = lstrcmpiW(cls, L"STATIC") == 0, check = button && (style & BS_TYPEMASK) == BS_AUTOCHECKBOX;
    if (label || button) {
        g_uiTexts.push_back({c, text, label ? 1 : check ? 2 : 0, label && (style & SS_TYPEMASK) == SS_LEFT, g_page, g_ui.S(w)});
        Direction(g_uiTexts.back());
    }
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f ? f : g_ui.font), TRUE);
    if (lstrcmpiW(cls, L"COMBOBOX") == 0) SetWindowTheme(c, L"DarkMode_CFD", nullptr);
    else if (lstrcmpiW(cls, L"EDIT") == 0) SetWindowTheme(c, L"DarkMode_Explorer", nullptr);
    else if (button && (style & BS_TYPEMASK) == BS_AUTOCHECKBOX) SetWindowTheme(c, L"", L"");
    if (g_page >= 0) g_ui.pages[g_page].push_back(c);
    else ShowWindow(c, SW_SHOW);
    return c;
}

// ------------------------------------------------------------------ launcher state <-> controls
std::wstring CurrentGame() {
    const std::wstring g = g_ui.game ? Text(g_ui.game) : std::wstring();
    return IsGameDir(g) ? g : g_ui.ins.KnownGame();
}
int HostIndex(const std::wstring& id) {
    for (int i = 0; i < kHostCount; ++i)
        if (id == kHosts[i].id) return i;
    for (int i = 0; i < kHostCount; ++i)  // unknown: larp, as before
        if (!wcscmp(kHosts[i].id, L"larp")) return i;
    return 0;
}
std::wstring HostExePath(int h) {
    std::wstring v = HostExe(kHosts[h].id);
    if (v.empty() && h == 0) v = g_ui.ins.KnownLarp(CurrentGame());
    if (ResolveLarp(v).empty() && !wcscmp(kHosts[h].id, L"vodka")) v = InstalledVodka();  // VODKA's own setup
    return v;
}
std::wstring CurrentHostExe() { return ResolveLarp(HostExePath(g_ui.host)); }

// ------------------------------------------------------------------ installed versions of a host
// The builds of a host on this PC: the ones Download unpacked into %LOCALAPPDATA%\Chiev VI\hosts\<host>\<version>,
// and every program the player picked for it in Settings (their own source builds), remembered in [host builds].
// Nothing here goes online.
struct HostBuild {
    std::wstring exe, label, version;  // version: the numbers found in its name, empty if none
};
std::vector<HostBuild> g_builds;  // the builds listed in Settings for the host shown there
std::wstring VersionIn(const std::wstring& name) {
    for (std::size_t i = 0; i < name.size(); ++i) {
        if (!iswdigit(name[i]) || (i && iswalnum(name[i - 1]) && name[i - 1] != L'v' && name[i - 1] != L'V')) continue;
        std::size_t e = i;
        while (e < name.size() && (iswdigit(name[e]) || (name[e] == L'.' && e + 1 < name.size() && iswdigit(name[e + 1])))) ++e;
        if (name.substr(i, e - i).find(L'.') != std::wstring::npos) return name.substr(i, e - i);
        i = e;
    }
    return {};
}
// The folder that names a build: the first one above the program that is not target, release, bin and the like.
std::wstring BuildName(const std::wstring& exe) {
    std::wstring d = Parent(exe);
    for (int i = 0; i < 6 && !d.empty(); ++i, d = Parent(d)) {
        const std::wstring n = Lower(Leaf(d));
        if (n != L"release" && n != L"debug" && n != L"target" && n != L"bin" && n != L"x64" && !n.empty()) return Leaf(d);
    }
    return Leaf(exe);
}
void RememberHostBuild(const std::wstring& host, const std::wstring& exe) {
    if (exe.empty()) return;
    std::vector<std::wstring> v = Split(IniGet(L"host builds", host.c_str()), L'|');
    for (const auto& x : v)
        if (Lower(x) == Lower(exe)) return;
    v.push_back(exe);
    IniSet(L"host builds", host.c_str(), JoinList(v, L'|'));
}
std::vector<std::wstring> NearbyBuilds(int h);
void SetUpdNote(const std::wstring& t, COLORREF c);
std::vector<HostBuild> HostBuilds(int h) {
    std::vector<HostBuild> out;
    auto add = [&](const std::wstring& exe, const std::wstring& label, const std::wstring& version) {
        for (const auto& b : out)
            if (Lower(b.exe) == Lower(exe)) return;
        out.push_back({exe, label, version});
    };
    if (const HostSource* src = SourceOf(kHosts[h].id)) {
        const std::wstring root = Join(Join(KnownFolder(FOLDERID_LocalAppData), L"Chiev VI\\hosts"), src->id);
        for (const auto& dir : SubDirs(root))
            if (const std::wstring exe = FindExe(dir, Split(src->exes, L';')); !exe.empty())
                add(exe, Leaf(dir) + L"  " + T(L"(downloaded)"), VersionIn(Leaf(dir)));
    }
    if (!wcscmp(kHosts[h].id, L"vodka")) {
        std::wstring ver;
        if (const std::wstring exe = InstalledVodka(&ver); !exe.empty())
            add(exe, L"VODKA " + (ver.empty() ? std::wstring() : ver) + L"  " + T(L"(installed by its setup)"), ver);
    }
    std::vector<std::wstring> picked = Split(IniGet(L"host builds", kHosts[h].id), L'|');
    picked.push_back(HostExePath(h));
    for (const auto& p : picked)
        if (const std::wstring exe = ResolveLarp(p); !exe.empty()) add(exe, BuildName(exe) + L"  " + T(L"(your build)"), VersionIn(BuildName(exe)));
    for (const auto& exe : NearbyBuilds(h)) add(exe, BuildName(exe) + L"  " + T(L"(your build)"), VersionIn(BuildName(exe)));
    std::stable_sort(out.begin(), out.end(), [](const HostBuild& a, const HostBuild& b) {
        if (a.version.empty() != b.version.empty()) return !a.version.empty();
        return !a.version.empty() && NewerVersion(Narrow(a.version), Narrow(b.version));
    });
    return out;
}
// Folders beside the builds already known whose name says which host they are (larp-1.2.4, vodka-0.5.5, neo-run),
// so every version kept side by side shows up without picking each one.
bool NameIsHost(const std::wstring& id, std::wstring n) {
    n = Lower(n);
    // Other larp builds (Neo, CNF, ...) are not LarpCity's.
    const bool neo = n.find(L"neo") != std::wstring::npos, amd = n.find(L"amd") != std::wstring::npos;
    const bool cnf = n.find(L"cnf") != std::wstring::npos, rdna = n.find(L"rdna") != std::wstring::npos;
    if (id == L"larp") return n.rfind(L"larp", 0) == 0 && !neo && !amd && !cnf;
    if (id == L"vodka") return n.rfind(L"vodka", 0) == 0 && !rdna;
    if (id == L"vodkardna") return rdna;
    if (id == L"larpamd") return n.find(L"larp-amd") != std::wstring::npos || n.find(L"larpamd") != std::wstring::npos;
    return false;
}
std::vector<std::wstring> NearbyBuilds(int h) {
    std::vector<std::wstring> roots, out;
    const HostSource* src = SourceOf(kHosts[h].id);
    if (!src) return out;
    for (int i = 0; i < kHostCount; ++i) {
        std::vector<std::wstring> known = Split(IniGet(L"host builds", kHosts[i].id), L'|');
        known.push_back(HostExe(kHosts[i].id));
        for (const auto& k : known) {
            const std::wstring exe = ResolveLarp(k);
            if (exe.empty()) continue;
            std::wstring d = Parent(exe);
            while (!d.empty() && Lower(Leaf(d)) != Lower(BuildName(exe))) d = Parent(d);
            const std::wstring root = Parent(d);
            if (root.empty()) continue;
            bool have = false;
            for (const auto& r : roots) have = have || Lower(r) == Lower(root);
            if (!have) roots.push_back(root);
        }
    }
    const std::vector<std::wstring> names = Split(src->exes, L';');
    for (const auto& root : roots)
        for (const auto& dir : SubDirs(root)) {
            if (!NameIsHost(kHosts[h].id, Leaf(dir))) continue;
            std::wstring exe = FindExe(Join(dir, L"target\\release"), names, 0);
            if (exe.empty()) exe = FindExe(dir, names, 3);
            if (!exe.empty() && Lower(exe).find(L"\\deps\\") == std::wstring::npos) out.push_back(exe);
        }
    return out;
}
// The Play page's Version menu: the builds of the selected host, then Get (when a check found a newer release) and
// Check for updates.
std::vector<int> g_verActions;  // per item: a build index, -1 get the newer release, -2 check for updates
std::wstring ShortBuild(const HostBuild& b) {
    const std::size_t at = b.label.find(L"  (");
    std::wstring n = b.label.substr(0, at);
    if (b.label.find(T(L"(downloaded)")) != std::wstring::npos) n = std::wstring(kHosts[g_ui.host].badge) + L" " + n;
    return n;
}
void FillVersionPicker() {
    if (!g_ui.verPick) return;
    const bool was = g_ui.filling;
    g_ui.filling = true;
    SendMessageW(g_ui.verPick, CB_RESETCONTENT, 0, 0);
    g_verActions.clear();
    const std::wstring cur = Lower(CurrentHostExe());
    int pick = -1;
    for (std::size_t i = 0; i < g_builds.size(); ++i) {
        SendMessageW(g_ui.verPick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ShortBuild(g_builds[i]).c_str()));
        g_verActions.push_back(static_cast<int>(i));
        if (Lower(g_builds[i].exe) == cur) pick = static_cast<int>(i);
    }
    if (!g_ui.newer[g_ui.host].empty()) {
        SendMessageW(g_ui.verPick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>((L"\x2B07  " + F(L"Get %1 (new)", Widen(g_ui.newer[g_ui.host]))).c_str()));
        g_verActions.push_back(-1);
    }
    if (SourceOf(kHosts[g_ui.host].id)) {
        SendMessageW(g_ui.verPick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(g_ui.checking ? T(L"Checking...") : (std::wstring(L"\x21BB  ") + T(L"Check for updates")).c_str()));
        g_verActions.push_back(-2);
    }
    SendMessageW(g_ui.verPick, CB_SETCURSEL, static_cast<WPARAM>(pick), 0);
    g_ui.filling = was;
    InvalidateRect(GetDlgItem(g_ui.wnd, IDC_SEL + 1), nullptr, FALSE);
}
// The Play page's Save menu: the save folders on this PC (LarpCity, LarpCity Neo, Darner, ...). The one picked is
// the one every build of the profile plays with (LARP_DATA_DIR), so one save works on larp, VODKA, Neo and the rest.
std::vector<std::wstring> g_saveHomes;  // per menu item: the save home, empty for the host's own
std::wstring SaveHomeName(const std::wstring& home) {
    const std::wstring n = Lower(Leaf(home));
    if (n == L"larp") return L"LarpCity";
    if (n == L"larp-neo") return L"LarpCity Neo";
    if (n == L"darner") return L"Darner";
    if (n == L"vodka") return L"VODKA";
    return Leaf(home);
}
void FillSavePicker() {
    if (!g_ui.savePick) return;
    const bool was = g_ui.filling;
    g_ui.filling = true;
    SendMessageW(g_ui.savePick, CB_RESETCONTENT, 0, 0);
    g_saveHomes.clear();
    SendMessageW(g_ui.savePick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T(L"Host's own")));
    g_saveHomes.push_back({});
    int pick = 0;
    for (const auto& home : SaveHomes(g_saveHosts)) {
        const std::wstring sv = Join(Join(Join(home, L"data"), kGameTitle), L"saves");
        if (!IsDir(sv)) continue;
        const SaveSpot sp = LookAtSaves(sv);
        if (!sp.count) continue;
        std::wstring when = WhenText(sp.newest);  // yyyy-mm-dd hh:mm
        if (when.size() >= 16) when = when.substr(8, 2) + L"/" + when.substr(5, 2) + L" " + when.substr(11, 5);
        const std::wstring t = SaveHomeName(home) + L"  \x00B7  " + when;
        if (Lower(home) == Lower(g_ui.cur.saves)) pick = static_cast<int>(g_saveHomes.size());
        SendMessageW(g_ui.savePick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t.c_str()));
        g_saveHomes.push_back(home);
    }
    SendMessageW(g_ui.savePick, CB_SETCURSEL, static_cast<WPARAM>(pick), 0);
    g_ui.filling = was;
    InvalidateRect(GetDlgItem(g_ui.wnd, IDC_SEL + 5), nullptr, FALSE);
}
// Asks GitHub about every host that has a version on this PC (and the one selected). Only when the player asks,
// or at start when they switched that on in Settings.
DWORD WINAPI HostCheckThread(LPVOID host);
struct AppCheck {
    Release launcher;
    HostRelease menu;
};
DWORD WINAPI AppCheckThread(LPVOID) {
    auto* c = new AppCheck{LatestRelease(), LatestModRelease("Lechefdev/chiev-vi", "chiev-vi-setup|.exe||")};
    PostMessageW(g_ui.wnd, WM_APP_APPCHECK, 0, reinterpret_cast<LPARAM>(c));
    return 0;
}
bool g_appChecking = false;
void StartUpdateCheck() {
    if (!g_appChecking) {
        g_appChecking = true;
        RunThread(AppCheckThread, nullptr);
    }
    if (g_ui.checking) return;
    g_ui.checkFound.clear();
    for (int h = 0; h < kHostCount; ++h) {
        if (!SourceOf(kHosts[h].id)) continue;
        if (h != g_ui.host && HostBuilds(h).empty()) continue;
        ++g_ui.checking;
        RunThread(HostCheckThread, reinterpret_cast<void*>(static_cast<INT_PTR>(h)));
    }
    if (g_ui.checking) {
        EnableWindow(GetDlgItem(g_ui.wnd, IDC_HOSTUPD), FALSE);
        SetUpdNote(T(L"Asking GitHub for the newest releases ..."), kCyan);
        PlayLog(T(L"Checking for new versions on GitHub ..."));
        FillVersionPicker();
    }
}
// Fills the Installed versions list of the host shown in Settings and picks the one in use.
void FillHostBuilds() {
    if (!g_ui.hostVer) return;
    g_builds = HostBuilds(g_ui.host);
    const bool was = g_ui.filling;
    g_ui.filling = true;
    SendMessageW(g_ui.hostVer, CB_RESETCONTENT, 0, 0);
    const std::wstring cur = Lower(CurrentHostExe());
    int pick = -1;
    for (std::size_t i = 0; i < g_builds.size(); ++i) {
        SendMessageW(g_ui.hostVer, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(g_builds[i].label.c_str()));
        if (Lower(g_builds[i].exe) == cur) pick = static_cast<int>(i);
    }
    if (g_builds.empty()) {
        SendMessageW(g_ui.hostVer, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T(L"none on this PC yet")));
        pick = 0;
    }
    SendMessageW(g_ui.hostVer, CB_SETCURSEL, static_cast<WPARAM>(pick), 0);
    EnableWindow(g_ui.hostVer, !g_builds.empty());
    g_ui.filling = was;
    const bool canCheck = SourceOf(kHosts[g_ui.host].id) != nullptr;
    EnableWindow(GetDlgItem(g_ui.wnd, IDC_HOSTUPD), canCheck && !g_ui.checking);
    if (g_ui.page == kSettings) ShowWindow(GetDlgItem(g_ui.wnd, IDC_HOSTGET), !g_ui.newer[g_ui.host].empty() && !g_dl.active ? SW_SHOW : SW_HIDE);
    FillVersionPicker();
}
// The label of the build in use, for the Play page.
std::wstring CurrentBuildLabel() {
    const std::wstring cur = Lower(CurrentHostExe());
    for (const auto& b : HostBuilds(g_ui.host))
        if (Lower(b.exe) == cur) return b.label.substr(0, b.label.find(L"  ("));
    return {};
}
void SetUpdNote(const std::wstring& t, COLORREF c) {
    g_ui.updColor = c;
    if (!g_ui.hostUpdNote) return;
    SetWindowTextW(g_ui.hostUpdNote, t.c_str());
    InvalidateRect(g_ui.hostUpdNote, nullptr, TRUE);
}
void SelectCombo(HWND cb, const std::wstring& v) {
    const LRESULT i = SendMessageW(cb, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(v.c_str()));
    if (i != CB_ERR) SendMessageW(cb, CB_SETCURSEL, static_cast<WPARAM>(i), 0);
    else SetWindowTextW(cb, v.c_str());
}
// The picked item of a list, or what is typed in an editable one.
std::wstring ComboText(HWND cb) {
    const LRESULT i = SendMessageW(cb, CB_GETCURSEL, 0, 0);
    if ((GetWindowLongW(cb, GWL_STYLE) & 3) != CBS_DROPDOWNLIST || i == CB_ERR) return RawText(cb);
    const LRESULT n = SendMessageW(cb, CB_GETLBTEXTLEN, static_cast<WPARAM>(i), 0);
    std::wstring s(static_cast<std::size_t>(n) + 1, L'\0');
    SendMessageW(cb, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(s.data()));
    s.resize(static_cast<std::size_t>(n));
    return s;
}
void RefreshPlay();
void RefreshMods() {
    g_ui.mods = FindMods(g_ui.ins, CurrentHostExe(), CurrentGame());
    g_ui.modScroll = 0;
    if (!g_ui.modList) return;
    g_ui.filling = true;
    ListView_DeleteAllItems(g_ui.modList);
    for (int i = 0; i < static_cast<int>(g_ui.mods.size()); ++i) {
        const Mod& m = g_ui.mods[static_cast<std::size_t>(i)];
        LVITEMW it{};
        it.mask = LVIF_TEXT;
        it.iItem = i;
        it.pszText = const_cast<wchar_t*>(m.name.c_str());
        ListView_InsertItem(g_ui.modList, &it);
        ListView_SetItemText(g_ui.modList, i, 1, const_cast<wchar_t*>(m.kind.c_str()));
        ListView_SetItemText(g_ui.modList, i, 2, const_cast<wchar_t*>(m.on ? T(L"on") : T(L"off")));
        ListView_SetItemText(g_ui.modList, i, 3, const_cast<wchar_t*>(m.where.c_str()));
        ListView_SetCheckState(g_ui.modList, i, !IsOff(g_ui.cur, m.path));
    }
    g_ui.filling = false;
}
void UpdateBudgetNote() {
    const int b = _wtoi(RawText(g_ui.budget).c_str());
    const int safe = SafeBudget(g_ui.vram);
    g_ui.budgetOver = safe && b > safe;
    std::wstring t;
    if (!g_ui.vram) t = T(L"MB of graphics memory for streamed textures. If the game closes on the map, lower it.");
    else {
        wchar_t gb[16];
        swprintf_s(gb, L"%.1f", static_cast<double>(g_ui.vram) / 1024.0);
        t = F(L"MB. Your card has %1 GB: up to about %2 MB is safe.", gb, std::to_wstring(safe));
        if (g_ui.budgetOver) t += std::wstring(L" ") + T(L"More can fill the card and close the game.");
    }
    SetWindowTextW(g_ui.budgetNote, t.c_str());
    InvalidateRect(g_ui.budgetNote, nullptr, TRUE);
}
void LoadPicture() {
    delete g_ui.picture;
    g_ui.picture = nullptr;
    const std::wstring p = IniGet(L"launcher", L"picture");
    if (p.empty() || !IsFile(p)) return;
    std::unique_ptr<Gdiplus::Bitmap> b(Gdiplus::Bitmap::FromFile(p.c_str()));
    if (!b || b->GetLastStatus() != Gdiplus::Ok || b->GetWidth() == 0) return;
    // Scaled once to the window (cover), with the best filter, so every frame after is a plain copy.
    const float W = static_cast<float>(g_ui.S(kW)), H = static_cast<float>(g_ui.S(kH));
    const float pw = static_cast<float>(b->GetWidth()), ph = static_cast<float>(b->GetHeight());
    const float k = std::max(W / pw, H / ph);
    auto* fit = new Gdiplus::Bitmap(static_cast<INT>(W), static_cast<INT>(H), PixelFormat32bppARGB);
    {
        Gdiplus::Graphics g(fit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        g.DrawImage(b.get(), (W - pw * k) / 2, (H - ph * k) / 2, pw * k, ph * k);
    }
    g_ui.picture = fit;
}
void FillProfiles() {
    g_ui.filling = true;
    SendMessageW(g_ui.profile, CB_RESETCONTENT, 0, 0);
    for (const auto& n : ProfileNames()) SendMessageW(g_ui.profile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(n.c_str()));
    SelectCombo(g_ui.profile, g_ui.cur.name);
    g_ui.filling = false;
}
void ProfileToUi() {
    g_ui.filling = true;
    g_ui.host = HostIndex(g_ui.cur.host);
    SelectCombo(g_ui.console, g_ui.cur.s.console == L"series-s" ? L"Series S" : L"Series X");
    SelectCombo(g_ui.upscale, T(g_ui.cur.s.upscale));
    {
        // Items carry a shape label: pick the one whose value matches, else show the typed value.
        LRESULT found = CB_ERR;
        const LRESULT n = SendMessageW(g_ui.res, CB_GETCOUNT, 0, 0);
        for (LRESULT i = 0; i < n && found == CB_ERR; ++i) {
            wchar_t buf[96] = {};
            if (SendMessageW(g_ui.res, CB_GETLBTEXTLEN, static_cast<WPARAM>(i), 0) < 95)
                SendMessageW(g_ui.res, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(buf));
            if (ResValue(buf) == g_ui.cur.s.res) found = i;
        }
        if (found != CB_ERR) SendMessageW(g_ui.res, CB_SETCURSEL, static_cast<WPARAM>(found), 0);
        else SetWindowTextW(g_ui.res, g_ui.cur.s.res.c_str());
    }
    SelectCombo(g_ui.display, T(g_ui.cur.s.display));
    SetWindowTextW(g_ui.pname, g_ui.cur.name.c_str());
    SetWindowTextW(g_ui.hostExe, HostExePath(g_ui.host).c_str());
    SetWindowTextW(g_ui.hostLabel, F(L"Program of %1 (its larp.exe or vodka.exe, or its folder):", HostLabel(g_ui.host)).c_str());
    FillHostBuilds();
    FillSavePicker();
    if (g_ui.newer[g_ui.host].empty() && !g_ui.checking)
        SetUpdNote(SourceOf(kHosts[g_ui.host].id) ? T(L"Press Check for updates to ask GitHub for the newest release (only then does the launcher go online).")
                                                  : T(L"This host has no GitHub releases the launcher knows of."), kDim);
    SetWindowTextW(g_ui.budget, std::to_wstring(g_ui.cur.s.budget).c_str());
    SendMessageW(g_ui.exper, BM_SETCHECK, g_ui.cur.s.experimental ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ui.hdr, BM_SETCHECK, g_ui.cur.s.hdr ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(g_ui.paper, std::to_wstring(g_ui.cur.s.paperWhite).c_str());
    SetWindowTextW(g_ui.nits, g_ui.cur.s.maxNits ? std::to_wstring(g_ui.cur.s.maxNits).c_str() : L"");
    EnableWindow(g_ui.paper, g_ui.cur.s.hdr);
    EnableWindow(g_ui.nits, g_ui.cur.s.hdr);
    SetWindowTextW(g_ui.extra, g_ui.cur.s.extra.c_str());
    g_ui.filling = false;
    UpdateBudgetNote();
    RefreshMods();
    RefreshPlay();
    for (int i = 0; i < kHostCount; ++i) InvalidateRect(GetDlgItem(g_ui.wnd, IDC_HOSTBTN + i), nullptr, FALSE);
}
void UiToProfile() {
    g_ui.cur.host = kHosts[g_ui.host].id;
    g_ui.cur.s.console = ComboText(g_ui.console) == L"Series S" ? L"series-s" : L"series-x";
    g_ui.cur.s.upscale = ComboValue(g_ui.upscale, kUpscales, g_ui.cur.s.upscale);
    std::wstring res = ResValue(ComboText(g_ui.res));
    res.erase(std::remove(res.begin(), res.end(), L' '), res.end());
    if (!res.empty()) g_ui.cur.s.res = res;
    g_ui.cur.s.display = ComboValue(g_ui.display, kDisplays, g_ui.cur.s.display);
    const int b = _wtoi(RawText(g_ui.budget).c_str());
    if (b >= 512) g_ui.cur.s.budget = b;
    g_ui.cur.s.experimental = SendMessageW(g_ui.exper, BM_GETCHECK, 0, 0) == BST_CHECKED;
    g_ui.cur.s.hdr = SendMessageW(g_ui.hdr, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (const int pw = _wtoi(RawText(g_ui.paper).c_str()); pw >= 80 && pw <= 500) g_ui.cur.s.paperWhite = pw;
    g_ui.cur.s.maxNits = std::max(0, _wtoi(RawText(g_ui.nits).c_str()));
    g_ui.cur.s.extra = RawText(g_ui.extra);
}
void SaveCurrent() {
    if (g_ui.cur.name.empty()) return;  // the window is still being built: no profile is loaded yet
    UiToProfile();
    SaveProfile(g_ui.cur);
    RefreshPlay();
}
void RefreshSaves();
void ShowPage(int p) {
    g_ui.page = p;
    for (int i = 0; i < kPages; ++i)
        for (HWND c : g_ui.pages[i]) ShowWindow(c, i == p ? SW_SHOW : SW_HIDE);
    if (p == kMods) RefreshMods();
    if (p == kStore && !g_ui.previewsStarted) {
        g_ui.previewsStarted = true;
        g_ui.previews.assign(std::size(kStoreItems), nullptr);
        RunThread(PreviewThread, nullptr);
    }
    if (p == kPlay) RefreshPlay();
    if (p == kSaves) RefreshSaves();
    if (p == kSettings) FillHostBuilds();
    if (p == kSettings) SetWindowTextW(g_ui.gameNote, F(L"Game folder: %1   (change it on the Install page)", CurrentGame()).c_str());
    RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
// Prepare shaders (Play page): one at a time, in a thread; the game can't start meanwhile.
struct PrepJob {
    bool active = false;
    int host = -1;
    unsigned done = 0, total = 0;
    std::atomic<bool> cancel{false};
    Profile prof;
    std::wstring exe, game;
    std::string lastLine;
    bool unknown = false;
} g_prep;
DWORD WINAPI PrepThread(void*) {
    std::wstring err;
    const int code = PrepareShaders(
        g_prep.prof, g_prep.exe, g_prep.game, &g_prep.cancel,
        [](unsigned a, unsigned b) { PostMessageW(g_ui.wnd, WM_APP_PREP, a, b); },
        [](const std::string& l) {
            std::string low = l;
            for (char& c : low) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
            if (low.find("unrecognized subcommand") != std::string::npos || low.find("unexpected argument") != std::string::npos)
                g_prep.unknown = true;
            g_prep.lastLine = l;
        },
        err);
    PostMessageW(g_ui.wnd, WM_APP_PREPDONE, static_cast<WPARAM>(code), reinterpret_cast<LPARAM>(new std::wstring(err)));
    return 0;
}
void StartPrep() {
    if (g_prep.active) {
        if (MsgBox(g_ui.wnd, T(L"Stop preparing shaders? What is done so far is kept."), MB_YESNO | MB_ICONQUESTION) == IDYES) g_prep.cancel = true;
        return;
    }
    if (g_ui.run.proc || Installer::GameRunning()) { PlayLog(T(L"Close the game first: shaders are prepared while it is not running.")); return; }
    const std::wstring game = CurrentGame(), exe = CurrentHostExe();
    if (!IsGameDir(game)) { PlayLog(T(L"Pick your game folder first.")); ShowPage(kInstall); return; }
    if (exe.empty()) { PlayLog(F(L"Pick the program of %1 first.", HostLabel(g_ui.host))); return; }
    if (MsgBox(g_ui.wnd, F(L"Prepare the shaders of %1 now? It uses your processor and graphics card for a while (often 10 to 40 minutes the first time), so the game does not stop to build them later. You can stop it any time.", HostLabel(g_ui.host)),
               MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    UiToProfile();
    g_prep.prof = g_ui.cur;
    g_prep.exe = exe;
    g_prep.game = game;
    g_prep.host = g_ui.host;
    g_prep.done = g_prep.total = 0;
    g_prep.cancel = false;
    g_prep.unknown = false;
    g_prep.lastLine.clear();
    g_prep.active = true;
    PlayLog(F(L"Preparing the shaders of %1 ... (its log: chiev-prepare.log beside it)", HostLabel(g_ui.host)));
    RunThread(PrepThread, nullptr);
    RefreshPlay();
}
void RefreshPlay() {
    HWND play = GetDlgItem(g_ui.wnd, IDC_PLAY), stop = GetDlgItem(g_ui.wnd, IDC_STOP);
    const bool running = g_ui.run.proc != nullptr;
    if (g_ui.page == kPlay) ShowWindow(stop, running ? SW_SHOW : SW_HIDE);
    {
        HWND prep = GetDlgItem(g_ui.wnd, IDC_PREP);
        if (g_ui.page == kPlay) ShowWindow(prep, !running && !CurrentHostExe().empty() ? SW_SHOW : SW_HIDE);
        std::wstring t = std::wstring(L"\x26A1  ") + T(L"PREPARE SHADERS");
        if (g_prep.active) {
            wchar_t pct[16];
            swprintf_s(pct, L"%u%%", g_prep.total ? g_prep.done * 100 / g_prep.total : 0);
            t = g_prep.total ? F(L"STOP (%1)", pct) : std::wstring(T(L"STOP"));
        }
        SetWindowTextW(prep, t.c_str());
    }
    SetWindowTextW(play, running ? T(L"RUNNING") : T(L"PLAY"));
    EnableWindow(play, !running);
    const bool missing = !running && CurrentHostExe().empty();
    const bool canGet = SourceOf(kHosts[g_ui.host].id) != nullptr;
    g_ui.hostMissing = missing;
    if (g_ui.page == kPlay) {
        for (int k = 0; k < kPickers; ++k) ShowWindow(GetDlgItem(g_ui.wnd, IDC_SEL + k), missing ? SW_HIDE : SW_SHOW);
        ShowWindow(play, missing ? SW_HIDE : SW_SHOW);
        ShowWindow(GetDlgItem(g_ui.wnd, IDC_GOSETTINGS), missing ? SW_HIDE : SW_SHOW);
        ShowWindow(GetDlgItem(g_ui.wnd, IDC_DOWNLOAD), missing && canGet ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(g_ui.wnd, IDC_HAVEIT), missing ? SW_SHOW : SW_HIDE);
    }
    EnableWindow(GetDlgItem(g_ui.wnd, IDC_DOWNLOAD), !g_dl.active);
    SetWindowTextW(GetDlgItem(g_ui.wnd, IDC_DOWNLOAD), g_dl.active ? std::wstring(T(L"DOWNLOADING")).c_str() : (std::wstring(L"\x2B07  ") + T(L"DOWNLOAD")).c_str());
    if (g_dl.active && g_dl.host == g_ui.host) {
        const double got = static_cast<double>(g_dl.got.load()) / 1048576.0, all = static_cast<double>(g_dl.rel.size) / 1048576.0;
        wchar_t pct[16], a[16], b[16];
        swprintf_s(pct, L"%.0f", all > 0 ? got * 100.0 / all : 0.0);
        swprintf_s(a, L"%.0f", got);
        swprintf_s(b, L"%.0f", all);
        g_ui.status_ = all > 0 ? F(L"DOWNLOADING %1%  (%2 OF %3 MB)", pct, a, b) : std::wstring(T(L"ASKING GITHUB FOR THE LATEST RELEASE..."));
        g_ui.statusColor = kCyan;
    } else if (running) { g_ui.status_ = T(L"RUNNING"); g_ui.statusColor = kCyan; }
    else if (g_prep.active) {
        g_ui.status_ = g_prep.total ? F(L"PREPARING SHADERS: %1 OF %2", std::to_wstring(g_prep.done), std::to_wstring(g_prep.total))
                                    : std::wstring(T(L"PREPARING SHADERS: LOOKING FOR THEM IN THE GAME FILES..."));
        g_ui.statusColor = kCyan;
    }
    else if (missing) { g_ui.status_ = canGet ? T(L"NOT ON THIS PC YET: PRESS DOWNLOAD") : T(L"NOT ON THIS PC YET: PRESS I HAVE IT AND PICK ITS PROGRAM"); g_ui.statusColor = kOrange; }
    else if (!IsGameDir(CurrentGame())) { g_ui.status_ = T(L"PICK YOUR GAME FOLDER ON THE INSTALL PAGE"); g_ui.statusColor = kCoral; }
    else if (CurrentHostExe().empty()) { g_ui.status_ = T(L"PICK THIS HOST'S PROGRAM IN SETTINGS"); g_ui.statusColor = kCoral; }
    else {
        std::wstring b = CurrentBuildLabel();
        for (auto& c : b) c = static_cast<wchar_t>(towupper(c));
        g_ui.status_ = b.empty() ? std::wstring(T(L"READY TO LAUNCH")) : T(L"READY TO LAUNCH") + (L"  \x00B7  " + b);
        if (!g_ui.newer[g_ui.host].empty()) g_ui.status_ += L"  \x00B7  " + F(L"NEW: %1 (VERSION MENU)", Widen(g_ui.newer[g_ui.host]));
        g_ui.statusColor = kGreen;
    }
    if (g_ui.page == kPlay || g_ui.page == kMods) RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
std::wstring ModsSummary() {
    std::vector<std::wstring> on;
    for (const auto& m : g_ui.mods)
        if (!IsOff(g_ui.cur, m.path) && m.kind != L"loader") on.push_back(m.name.substr(0, m.name.find(L" (")));
    if (on.empty()) return T(L"No mods: the game as it is");
    std::wstring s;
    for (std::size_t i = 0; i < on.size() && i < 3; ++i) s += (i ? L", " : L"") + on[i];
    if (on.size() > 3) s = F(L"%1 and %2 more", s, std::to_wstring(on.size() - 3));
    return F(L"Mods on: %1", s);
}

// After a new version is installed: offer to copy the mods of the one played until now into it.
void AskCarryMods(const std::wstring& before, const std::wstring& now, const std::wstring& label) {
    const auto files = ModsToCarry(before, now);
    if (files.empty()) return;
    std::wstring list;
    for (std::size_t i = 0; i < files.size() && i < 12; ++i) list += L"  " + files[i].first.substr(Parent(before).size() + 1) + L"\n";
    if (files.size() > 12) list += L"  " + F(L"and %1 more", std::to_wstring(files.size() - 12)) + L"\n";
    const std::wstring q = F(L"Would you like to install your mods in %1?\n\nThey're in the version you played until now (%2):\n\n%3\nThey're copied: the old version keeps its own.",
                             label, Parent(before), list);
    if (MsgBox(g_ui.wnd, q, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        PlayLog(F(L"Your mods weren't copied into %1. Get them from the Store, or put them in its mods folder.", label));
        return;
    }
    std::wstring err;
    const int n = CarryMods(files, &err);
    PlayLog(F(L"%1 of your mod files copied into %2.", std::to_wstring(n), label) + (err.empty() ? L"" : L" " + err + L"."));
    g_ui.mods = FindMods(g_ui.ins, CurrentHostExe(), CurrentGame());
}
// ------------------------------------------------------------------ play
void Play() {
    if (g_ui.run.proc) return;
    if (g_prep.active) { PlayLog(T(L"Shaders are being prepared: wait for it to finish, or press STOP.")); return; }
    if (Installer::GameRunning()) { PlayLog(T(L"The game is already running: close it first.")); return; }
    const std::wstring game = CurrentGame();
    if (!IsGameDir(game)) { PlayLog(T(L"Pick your game folder first.")); ShowPage(kInstall); return; }
    const std::wstring exe = CurrentHostExe();
    if (exe.empty()) { PlayLog(F(L"Pick the program of %1 first.", HostLabel(g_ui.host))); ShowPage(kSettings); return; }
    {
        unsigned v = 0;
        std::wstring folder;
        if (g_agilityBusy) { PlayLog(T(L"Still fetching Microsoft's D3D12 runtime: PLAY in a moment.")); return; }
        if (AgilityMissing(exe, &v, &folder)) {
            PlayLog(F(L"%1 needs Microsoft's D3D12 runtime (D3D12Core.dll) in %2, and it isn't there: without it the game stops at once. Fetching it from nuget.org ...",
                      HostLabel(g_ui.host), folder));
            g_agilityBusy = true;
            if (HANDLE t = CreateThread(nullptr, 0, AgilityThread, new std::wstring(exe), 0, nullptr)) CloseHandle(t);
            else g_agilityBusy = false;
            return;
        }
    }
    if (const std::wstring put = EnsureCore(g_ui.ins, exe, game); !put.empty()) PlayLog(put);
    {
        std::vector<std::wstring> menus;
        for (const Mod& m : FindMods(g_ui.ins, exe, game))
            if (IsModMenu(m) && !IsOff(g_ui.cur, m.path)) menus.push_back(m.name);
        if (menus.size() > 1) {
            PlayLog(F(L"Two mod menus are on (%1, %2). They clash: switch one off in My Mods.", menus[0], menus[1]));
            g_ui.modNotice = T(L"Only one mod menu can be on: switch one off, then press PLAY.");
            ShowPage(kMods);
            return;
        }
    }
    SaveCurrent();
    PlayLog(F(L"Starting with profile %1 on %2 ...", g_ui.cur.name, HostLabel(g_ui.host)));
    int switched = 0;
    for (const Mod& m : FindMods(g_ui.ins, exe, game)) {
        const bool want = !IsOff(g_ui.cur, m.path);
        if (m.on == want) continue;
        const std::wstring err = SwitchMod(m, want);
        if (err.empty()) { PlayLog(F(want ? L"on: %1" : L"off: %1", m.name)); ++switched; }
        else PlayLog(F(L"could not switch %1: %2", m.name, err));
    }
    if (!switched) PlayLog(T(L"mods: no change since last time"));
    std::wstring err = StartGame(g_ui.cur, exe, game, &g_ui.run);
    if (!err.empty()) { PlayLog(err); RefreshPlay(); return; }
    PlayLog(F(L"started %1 (%2, %3, %4 MB). Its log: %5", Leaf(exe), g_ui.cur.s.res, T(g_ui.cur.s.upscale), std::to_wstring(g_ui.cur.s.budget), g_ui.run.log));
    HANDLE dup = nullptr;
    DuplicateHandle(GetCurrentProcess(), g_ui.run.proc, GetCurrentProcess(), &dup, SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, 0);
    RunThread(WaitThread, dup);
    RefreshPlay();
}
int StoreIndex(const wchar_t* name) {
    for (int i = 0; i < static_cast<int>(std::size(kStoreItems)); ++i)
        if (!wcscmp(kStoreItems[i].name, name)) return i;
    return -1;
}
// A mod file (lower-case leaf) is in the picked host or game (switched on or off).
bool HasMod(const wchar_t* leaf) {
    const std::wstring exe = CurrentHostExe();
    if (exe.empty()) return false;
    for (const Mod& m : FindMods(g_ui.ins, exe, CurrentGame()))
        if (Lower(Leaf(m.path)) == leaf) return true;
    return false;
}
// SixM is in the picked host's mods folder (switched on or off).
bool SixmInstalled() { return HasMod(L"sixm.dll"); }
// What Chiev roleplay servers on SixM use besides SixM: Modmee (the characters' looks, and the bodies of the
// others) and the Chiev VI menu (being Lucia or Jason). Plain SixM servers play without them.
bool RpPartsInstalled() { return HasMod(L"modmee.asi") && HasMod(L"trainer.asi"); }
void ShowPage(int p);
std::wstring ModeProfile(bool sixm);
// The STORY and SIXM tabs: the Play page with that tab's profile. SIXM without SixM in the host offers to get it.
void PickPlayTab(bool sixm) {
    if (sixm && !CurrentHostExe().empty() && !SixmInstalled()) {
        if (MsgBox(g_ui.wnd, F(L"SixM (multiplayer) isn't installed in %1. Download the SixM mod now?", HostLabel(g_ui.host)), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        const int i = StoreIndex(L"SixM");
        if (i < 0 || g_job.item >= 0) { ShowPage(kStore); return; }
        g_job.exe = CurrentHostExe();
        g_job.item = i;
        g_ui.modNotice = F(L"Asking GitHub for %1's latest release ...", kStoreItems[i].name);
        RunThread(ModRelThread, nullptr);
        ShowPage(kStore);
        return;
    }
    if (sixm && !CurrentHostExe().empty() && !RpPartsInstalled() && IniGet(L"launcher", L"rp_parts_asked") != L"1") {
        IniSet(L"launcher", L"rp_parts_asked", L"1");  // asked once: plain SixM servers play without them
        if (MsgBox(g_ui.wnd, F(L"Roleplay servers on SixM (like Chiev VI City) need Modmee for the characters' looks and the Chiev VI menu for Lucia and Jason. They aren't both in %1. Install Chiev VI with Modmee now?", HostLabel(g_ui.host)), MB_YESNO | MB_ICONQUESTION) == IDYES) {
            ShowPage(kInstall);
            return;
        }
    }
    g_ui.sixmTab = sixm;
    IniSet(L"launcher", L"tab", sixm ? L"sixm" : L"story");
    if (!g_ui.run.proc) {
        const std::wstring name = ModeProfile(sixm);
        if (!name.empty() && Lower(name) != Lower(g_ui.cur.name)) {
            SaveCurrent();
            g_ui.cur = LoadProfile(name);
            IniSet(L"launcher", L"last", g_ui.cur.name);
            ProfileToUi();
        }
    }
    ShowPage(kPlay);
}
// STORY and SIXM: each plays its own profile (its host, version, mods and saves). STORY: [launcher] story_profile,
// else "Normal". SIXM, for any SixM server: [launcher] sixm_profile, else "SixM", else "Chiev RP" (made before the
// SIXM tab). When none is there (a new player), one is made from the profile in use: "SixM" with saves of its own
// (%LOCALAPPDATA%\sixm), so a story save never puts a multiplayer character in a car; or "Normal" on the host's own
// saves. PlayAs switches SixM on or off in it.
std::wstring ModeProfile(bool sixm) {
    const std::wstring set = IniGet(L"launcher", sixm ? L"sixm_profile" : L"story_profile");
    std::vector<std::wstring> wanted;
    if (!set.empty()) wanted.push_back(set);
    if (sixm) wanted.insert(wanted.end(), {L"SixM", L"Chiev RP"});
    else wanted.push_back(L"Normal");
    const auto names = ProfileNames();
    for (const auto& w : wanted)
        for (const auto& n : names)
            if (Lower(n) == Lower(w)) return n;
    Profile p = g_ui.cur;
    p.name = sixm ? L"SixM" : L"Normal";
    const std::wstring own = Join(KnownFolder(FOLDERID_LocalAppData), L"sixm");
    if (sixm) p.saves = own;
    else if (Lower(p.saves) == Lower(own) || Lower(p.saves) == Lower(Join(KnownFolder(FOLDERID_LocalAppData), L"chiev-rp"))) p.saves.clear();
    if (!p.saves.empty()) MakeDirs(p.saves);
    SaveProfile(p);
    FillProfiles();
    PlayLog(F(sixm ? L"Made the profile %1 for SixM: its own saves, SixM on." : L"Made the profile %1 for the story: SixM off.", p.name));
    return p.name;
}
void PlayAs(bool sixm) {
    if (g_ui.run.proc) return;
    const std::wstring name = ModeProfile(sixm);
    if (!name.empty() && Lower(name) != Lower(g_ui.cur.name)) {
        SaveCurrent();
        g_ui.cur = LoadProfile(name);
        IniSet(L"launcher", L"last", g_ui.cur.name);
        ProfileToUi();
    }
    // SixM itself: off for the story, on for SixM, whatever the profile's mod list says
    const std::wstring exe = CurrentHostExe();
    if (!exe.empty()) {
        for (const Mod& m : FindMods(g_ui.ins, exe, CurrentGame())) {
            const std::wstring leaf = Lower(Leaf(m.path));
            const bool own = leaf == L"sixm.dll" || leaf == L"sixm_host.dll";
            // what roleplay servers need goes on for SixM (the story keeps the profile's choice)
            const bool rp = leaf == L"modmee.asi" || leaf == L"xinput1_4.dll" || leaf == L"trainer.asi" || leaf == L"shvi_core.dll";
            if (!own && !(rp && sixm)) continue;
            const std::wstring l = Lower(m.path);
            const bool was = IsOff(g_ui.cur, m.path);
            g_ui.cur.off.erase(std::remove(g_ui.cur.off.begin(), g_ui.cur.off.end(), l), g_ui.cur.off.end());
            if (!sixm) g_ui.cur.off.push_back(l);
            if (was == sixm) SaveProfile(g_ui.cur);
        }
    }
    Play();
}
// After a crash: what the exit code and the host's last lines mean, in plain words, and what to try.
struct CrashHint {
    DWORD code;            // 0: matched by the log text instead
    const char* logText;   // lower-case text in the host's log (or nullptr)
    const wchar_t* what;
    const wchar_t* fix;
};
constexpr CrashHint kCrashHints[] = {
    {0, "device_removed", N(L"The graphics driver stopped the game (the card was reset or ran out of video memory)."),
     N(L"Lower Texture streaming budget in Settings, pick a faster Upscaler, close other programs that use the graphics card, and update its driver.")},
    {0, "device_hung", N(L"The graphics card took too long on one frame, so Windows reset it."),
     N(L"Lower Texture streaming budget and the resolution, or pick a faster Upscaler. Press Prepare shaders before playing.")},
    {0, "out of memory", N(L"The PC ran out of memory."),
     N(L"Close other programs, and let Windows manage the page file size (System > About > Advanced system settings > Performance).")},
    {0, "paging file", N(L"Windows could not give the game more memory (the page file is too small)."),
     N(L"Let Windows manage the page file, or make it at least 32 GB, then restart the PC.")},
    {0, "d3d12core", N(L"Microsoft's D3D12 runtime is missing next to the host."),
     N(L"Press PLAY again: the launcher puts it in. Or download the host again from the Version menu.")},
    {0, "panicked at", N(L"The host stopped on a problem it did not expect (a bug in the host, not in your PC)."),
     N(L"Try the host's newest version from the Version menu. If it happens again, send the log (LOG button) to the host's makers.")},
    {0xC0000005, nullptr, N(L"The game or a mod read memory it should not have (access violation)."),
     N(L"Switch mods off in My Mods and try again; if it stops, switch them back on one by one to find the one.")},
    {0xC0000409, nullptr, N(L"The game stopped itself on purpose after something went wrong (fail-fast)."),
     N(L"Often a mod or an old host version: try with mods off, then the host's newest version.")},
    {0xC00000FD, nullptr, N(L"The game ran out of stack (endless loop in a mod or script)."), N(L"Switch mods off in My Mods and try again.")},
    {0xC0000017, nullptr, N(L"The PC ran out of memory."), N(L"Close other programs and let Windows manage the page file size.")},
    {0xC000012D, nullptr, N(L"Windows could not give the game more memory (the page file is too small)."),
     N(L"Let Windows manage the page file, or make it at least 32 GB, then restart the PC.")},
    {0xC0000135, nullptr, N(L"A file the host needs is missing (a DLL)."),
     N(L"Download the host again from the Version menu, and install the Microsoft Visual C++ Redistributable (x64).")},
    {0xC000007B, nullptr, N(L"A file next to the host is for the wrong kind of Windows (32-bit instead of 64-bit)."),
     N(L"Remove DLLs you copied next to the host by hand, or download the host again.")},
    {0xC0000142, nullptr, N(L"A DLL could not start (often an overlay or a mod loader)."),
     N(L"Close overlays (MSI Afterburner, Discord, Steam), switch loaders off in My Mods, and try again.")},
    {0x887A0005, nullptr, N(L"The graphics driver stopped the game (the card was reset or ran out of video memory)."),
     N(L"Lower Texture streaming budget in Settings, pick a faster Upscaler, and update the graphics driver.")},
    {0x887A0006, nullptr, N(L"The graphics card took too long on one frame, so Windows reset it."),
     N(L"Lower Texture streaming budget and the resolution, or pick a faster Upscaler.")},
    {101, nullptr, N(L"The host stopped on a problem it did not expect (a bug in the host, not in your PC)."),
     N(L"Try the host's newest version from the Version menu. If it happens again, send the log (LOG button) to the host's makers.")},
    {0xE06D7363, nullptr, N(L"The game or a mod threw an error nobody caught."), N(L"Try with mods off in My Mods, then switch them back one by one.")},
};
const CrashHint* FindCrashHint(DWORD code, const std::vector<std::wstring>& lines) {
    for (const CrashHint& h : kCrashHints) {
        if (!h.logText) continue;
        for (const auto& l : lines)
            if (Narrow(Lower(l)).find(h.logText) != std::string::npos) return &h;
    }
    for (const CrashHint& h : kCrashHints)
        if (h.code && h.code == code) return &h;
    return nullptr;
}
void GameExited(DWORD code) {
    const DWORD minutes = (GetTickCount() - g_ui.run.startTick) / 60000;
    const std::wstring crash = NewCrashReport(g_ui.run.game, g_ui.run.startTime);
    if (g_ui.run.proc) CloseHandle(g_ui.run.proc);
    const std::wstring log = g_ui.run.log;
    g_ui.run = Launched{};
    const bool bad = code != 0 || !crash.empty();
    wchar_t hex[16];
    swprintf_s(hex, L"0x%08X", code);
    const std::wstring result = bad ? F(L"closed with an error (%1)", hex) : std::wstring(T(L"closed normally"));
    const int total = _wtoi(IniGet(L"stats", L"minutes", L"0").c_str()) + static_cast<int>(minutes);
    IniSet(L"stats", L"minutes", std::to_wstring(total));
    SYSTEMTIME s;
    GetLocalTime(&s);
    wchar_t when[32];
    swprintf_s(when, L"%02d/%02d %02d:%02d", s.wDay, s.wMonth, s.wHour, s.wMinute);
    IniSet(L"stats", L"last", F(L"%1, %2 min, %3", HostLabel(g_ui.host), std::to_wstring(minutes), when));
    IniSet(L"stats", L"last_result", result);
    PlayLog(F(L"The game %1 after %2 min.", result, std::to_wstring(minutes)));
    if (bad) {
        const auto tail = LogTail(log, 10);
        for (const auto& l : tail) PlayLog(L"   " + l);
        if (const CrashHint* h = FindCrashHint(code, LogTail(log, 60))) {
            PlayLog(F(L"What it means: %1", T(h->what)));
            PlayLog(F(L"What to try: %1", T(h->fix)));
        }
        if (!crash.empty()) PlayLog(F(L"Chiev VI crash report: %1", crash));
    }
    RefreshPlay();
}

// ------------------------------------------------------------------ saves page
void RefreshSaves() {
    g_saveHosts.clear();
    for (int h = 0; h < static_cast<int>(std::size(kHosts)); ++h) g_saveHosts.push_back(ResolveLarp(HostExePath(h)));
    g_ui.spots.clear();
    for (const auto& f : SaveFolders(g_saveHosts)) g_ui.spots.push_back(LookAtSaves(f));
    std::sort(g_ui.spots.begin(), g_ui.spots.end(), [](const SaveSpot& a, const SaveSpot& b) { return CompareFileTime(&a.newest, &b.newest) > 0; });
    if (g_ui.page == kSaves) InvalidateRect(g_ui.wnd, nullptr, FALSE);
    SendMessageW(g_ui.backups, CB_RESETCONTENT, 0, 0);
    for (const auto& b : Backups()) SendMessageW(g_ui.backups, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Leaf(b).c_str()));
    SendMessageW(g_ui.backups, CB_SETCURSEL, 0, 0);
}
void SaveMsg(bool ok, const std::wstring& t) {
    g_ui.saveOk = ok;
    SetWindowTextW(g_ui.saveMsg, t.c_str());
    InvalidateRect(g_ui.saveMsg, nullptr, TRUE);
}

// ------------------------------------------------------------------ drawing
// Glass: every page is drawn over the sunset (or the player's picture), sharp on Play and frosted (drawn small,
// then stretched) elsewhere, with see-through panels on top. The frame is kept (cacheDc) so the buttons and the
// labels can draw what is behind them.
Gdiplus::Color Gc(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }
float Sf(int v) { return static_cast<float>(g_ui.S(v)); }
void Say(Gdiplus::Graphics& g, HDC dc, HFONT f, const std::wstring& t, float x, float y, COLORREF c, float w = 0, float h = 0, BYTE a = 255) {
    Gdiplus::Font font(dc, f);
    Gdiplus::SolidBrush b(Gc(c, a));
    if (Rtl()) {  // right to left: the text reads from the right edge of its box (a box as wide as the text when none is given)
        Gdiplus::StringFormat sf;
        sf.SetFormatFlags(Gdiplus::StringFormatFlagsDirectionRightToLeft);
        if (w <= 0) {
            Gdiplus::RectF box;
            g.MeasureString(t.c_str(), -1, &font, Gdiplus::PointF(0, 0), &sf, &box);
            w = box.Width + 1;
            h = box.Height + 1;
        }
        g.DrawString(t.c_str(), -1, &font, Gdiplus::RectF(x, y, w, h), &sf, &b);
        return;
    }
    if (w > 0) g.DrawString(t.c_str(), -1, &font, Gdiplus::RectF(x, y, w, h), nullptr, &b);
    else g.DrawString(t.c_str(), -1, &font, Gdiplus::PointF(x, y), &b);
}
void Rounded(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    const float d = r * 2;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}
// A frosted pane: a light wash, a brighter top edge and a thin light border.
void Glass(Gdiplus::Graphics& g, float x, float y, float w, float h, float r, BYTE wash = 20, COLORREF tint = RGB(255, 255, 255)) {
    Gdiplus::GraphicsPath p;
    Rounded(p, x, y, w, h, r);
    Gdiplus::SolidBrush fill(Gc(tint, wash));
    g.FillPath(&fill, &p);
    Gdiplus::LinearGradientBrush shine(Gdiplus::RectF(x, y - 1, w, h * 0.5f + 2), Gc(RGB(255, 255, 255), 22), Gc(RGB(255, 255, 255), 0),
                                       Gdiplus::LinearGradientModeVertical);
    Gdiplus::Region keep;
    g.GetClip(&keep);
    g.SetClip(&p, Gdiplus::CombineModeIntersect);
    g.FillRectangle(&shine, x, y, w, h * 0.5f);
    g.SetClip(&keep);
    Gdiplus::Pen edge(Gc(RGB(255, 255, 255), 48), 1.f);
    g.DrawPath(&edge, &p);
}
void Card(Gdiplus::Graphics& g, HDC dc, float x, float y, float w, float h, const std::wstring& tag, const std::wstring& head,
          const std::wstring& body) {
    Glass(g, x, y, w, h, Sf(12), 150, kBlack);
    Say(g, dc, g_ui.tiny, tag, x + Sf(14), y + Sf(12), kOrange);
    Say(g, dc, g_ui.bold, head, x + Sf(14), y + Sf(30), kText, w - Sf(24), Sf(20));
    Say(g, dc, g_ui.font, body, x + Sf(14), y + Sf(52), RGB(0xD0, 0xCC, 0xE0), w - Sf(24), h - Sf(58));
}
// How tall a card must be for its text (longer in some languages), at least the usual 118.
float CardHeight(HDC dc, const std::wstring& body, float w) {
    RECT r{0, 0, static_cast<LONG>(w - Sf(24)), 0};
    const HGDIOBJ old = SelectObject(dc, g_ui.font);
    DrawTextW(dc, body.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | (Rtl() ? DT_RTLREADING : 0));
    SelectObject(dc, old);
    return std::max(Sf(118), Sf(66) + static_cast<float>(r.bottom));
}
// The sunset (or the picture) over the whole window.
void Scene(Gdiplus::Graphics& g, float W, float H) {
    if (g_ui.picture) {
        const float pw = static_cast<float>(g_ui.picture->GetWidth()), ph = static_cast<float>(g_ui.picture->GetHeight());
        const float k = std::max(W / pw, H / ph);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(g_ui.picture, (W - pw * k) / 2, (H - ph * k) / 2, pw * k, ph * k);
        return;
    }
    Gdiplus::LinearGradientBrush sky(Gdiplus::RectF(0, 0, W, H + 1), Gc(RGB(0x3B, 0x14, 0x50)), Gc(kBlack), Gdiplus::LinearGradientModeVertical);
    g.FillRectangle(&sky, 0.f, 0.f, W, H);
    const float r = Sf(230), cx = W - Sf(290), cy = Sf(250);
    Gdiplus::GraphicsPath glow;
    glow.AddEllipse(cx - r * 1.7f, cy - r * 1.7f, r * 3.4f, r * 3.4f);
    Gdiplus::PathGradientBrush gb(&glow);
    gb.SetCenterColor(Gc(kPink, 110));
    Gdiplus::Color edge = Gc(kPink, 0);
    int n = 1;
    gb.SetSurroundColors(&edge, &n);
    g.FillPath(&gb, &glow);
    // a second, cooler glow low on the left
    Gdiplus::GraphicsPath glow2;
    glow2.AddEllipse(Sf(80), H - Sf(420), Sf(700), Sf(560));
    Gdiplus::PathGradientBrush gb2(&glow2);
    gb2.SetCenterColor(Gc(RGB(0x1E, 0x96, 0xFF), 70));
    Gdiplus::Color edge2 = Gc(RGB(0x1E, 0x96, 0xFF), 0);
    gb2.SetSurroundColors(&edge2, &n);
    g.FillPath(&gb2, &glow2);
    Gdiplus::LinearGradientBrush sun(Gdiplus::RectF(cx - r, cy - r, 2 * r, 2 * r + 1), Gc(kOrange), Gc(kPink), Gdiplus::LinearGradientModeVertical);
    g.FillEllipse(&sun, cx - r, cy - r, 2 * r, 2 * r);
    Gdiplus::SolidBrush cut(Gc(RGB(0x24, 0x0F, 0x36)));
    Gdiplus::GraphicsPath disc;
    disc.AddEllipse(cx - r, cy - r, 2 * r, 2 * r);
    g.SetClip(&disc);
    for (int i = 0; i < 6; ++i) g.FillRectangle(&cut, cx - r, cy + Sf(18) + i * Sf(26), 2 * r, Sf(3 + i * 3));
    g.ResetClip();
    const float hz = cy + r * 0.55f;
    Gdiplus::LinearGradientBrush ground(Gdiplus::RectF(0, hz - 1, W, H - hz + 2), Gc(RGB(0x16, 0x08, 0x22)), Gc(kBlack), Gdiplus::LinearGradientModeVertical);
    g.FillRectangle(&ground, 0.f, hz, W, H - hz);
    Gdiplus::Pen grid(Gc(kPink, 70), 1.f);
    for (int i = 1; i < 9; ++i) {
        const float y = hz + (H - hz) * (i * i) / 64.f;
        g.DrawLine(&grid, 0.f, y, W, y);
    }
    for (int i = -14; i <= 14; ++i) g.DrawLine(&grid, cx + i * Sf(20), hz, cx + i * Sf(150), H);
}
std::wstring ModAbout(const Mod& m) {
    const std::wstring l = Lower(Leaf(m.path));
    if (l == L"shvi_core.dll") return T(L"Runs Chiev VI in the game. Off: the menu doesn't load.");
    if (l == L"trainer.asi") return T(L"The Chiev VI menu. Press F4 in the game (controller: RB + D-pad left).");
    if (l == L"modmee.asi") return T(L"Change how your character looks. By Modmee (GPL-3.0).");
    if (l == L"xinput1_4.dll") return T(L"VISE, the loader Modmee and other VISE plugins run on. By letilav0 (MIT).");
    return Leaf(m.path) + L"  \x00B7  " + m.where;
}
// My mods: grouped under headings, scrolled in pixels inside the list area.
constexpr int kModTop = 150, kModBottom = 552, kModCard = 64, kModGap = 10, kModHead = 30;
const wchar_t* const kModGroups[] = {N(L"MOD MENUS  \u00B7  ONLY ONE AT A TIME"), N(L"CHARACTER AND FUN"), N(L"LOADERS AND FRAMEWORKS"), N(L"OTHER MODS")};
int ModGroup(const Mod& m) {
    const std::wstring l = Lower(Leaf(m.path));
    if (IsModMenu(m) || m.kind == L"Chiev VI plugin") return 0;
    if (l == L"modmee.asi" || l == L"lucia_mandy.asi") return 1;
    if (l == L"shvi_core.dll" || m.kind == L"loader") return 2;
    return 3;
}
struct Slot {
    int mod = -1, group = -1;  // a card (mod) or a heading (group)
    RECT r{};
};
std::vector<Slot> ModLayout(int* total = nullptr) {
    std::vector<Slot> out;
    int y = kModTop - g_ui.modScroll / 1;
    const int top = y;
    for (int grp = 0; grp < 4; ++grp) {
        bool any = false;
        for (std::size_t i = 0; i < g_ui.mods.size(); ++i) {
            if (ModGroup(g_ui.mods[i]) != grp) continue;
            if (!any) {
                out.push_back({-1, grp, RECT{g_ui.S(240), g_ui.S(y), g_ui.S(1096), g_ui.S(y + kModHead - 6)}});
                y += kModHead;
                any = true;
            }
            out.push_back({static_cast<int>(i), grp, RECT{g_ui.S(240), g_ui.S(y), g_ui.S(1096), g_ui.S(y + kModCard)}});
            y += kModCard + kModGap;
        }
    }
    if (total) *total = y - top;
    return out;
}
void PaintMods(Gdiplus::Graphics& g, HDC dc) {
    if (g_ui.mods.empty()) {
        Glass(g, Sf(240), Sf(kModTop), Sf(856), Sf(80), Sf(14), 120, kBlack);
        Say(g, dc, g_ui.bold, T(L"No mods found for this host."), Sf(264), Sf(kModTop + 18), kText);
        Say(g, dc, g_ui.font, T(L"Pick its program in Settings, or get mods in the Store."), Sf(264), Sf(kModTop + 42), kDim);
        return;
    }
    if (!g_ui.modNotice.empty()) Say(g, dc, g_ui.bold, L"\x26A0  " + g_ui.modNotice, Sf(560), Sf(572), kOrange, Sf(540), Sf(40));
    Say(g, dc, g_ui.tiny, T(L"CLICK: ON / OFF  \u00B7  RIGHT-CLICK: REMOVE"), Sf(636), Sf(572), kDim);  // beside the buttons, not under them
    g.SetClip(Gdiplus::RectF(Sf(230), Sf(kModTop), Sf(880), Sf(kModBottom - kModTop)));
    for (const Slot& sl : ModLayout()) {
        const float x = static_cast<float>(sl.r.left), y = static_cast<float>(sl.r.top), w = static_cast<float>(sl.r.right - sl.r.left),
                    h = static_cast<float>(sl.r.bottom - sl.r.top);
        if (y > Sf(kModBottom) || y + h < Sf(kModTop)) continue;
        if (sl.mod < 0) {
            Say(g, dc, g_ui.tiny, T(kModGroups[sl.group]), x + Sf(4), y + Sf(8), kOrange);
            Gdiplus::Pen rule(Gc(RGB(255, 255, 255), 30), 1.f);
            g.DrawLine(&rule, x + Sf(250), y + Sf(14), x + w, y + Sf(14));
            continue;
        }
        const Mod& m = g_ui.mods[static_cast<std::size_t>(sl.mod)];
        const bool on = !IsOff(g_ui.cur, m.path);
        Glass(g, x, y, w, h, Sf(14), on ? 120 : 80, kBlack);
        const COLORREF col = sl.group == 0 ? kPink : sl.group == 1 ? kOrange : sl.group == 2 ? kCyan : RGB(0x1E, 0x96, 0xFF);
        Gdiplus::GraphicsPath badge;
        Rounded(badge, x + Sf(14), y + Sf(12), Sf(40), Sf(40), Sf(10));
        Gdiplus::LinearGradientBrush bb(Gdiplus::RectF(x + Sf(14), y + Sf(12), Sf(40), Sf(41)), Gc(col, on ? 255 : 110), Gc(col, on ? 150 : 60),
                                        Gdiplus::LinearGradientModeForwardDiagonal);
        g.FillPath(&bb, &badge);
        const wchar_t letter[2] = {static_cast<wchar_t>(towupper(m.name[0])), 0};
        Gdiplus::Font bf(dc, g_ui.big);
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);
        center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush white(Gc(RGB(255, 255, 255), on ? 255 : 140));
        g.DrawString(letter, 1, &bf, Gdiplus::RectF(x + Sf(14), y + Sf(12), Sf(40), Sf(40)), &center, &white);
        Say(g, dc, g_ui.bold, m.name, x + Sf(68), y + Sf(12), kText, w - Sf(230), Sf(20), on ? 255 : 150);
        Say(g, dc, g_ui.font, ModAbout(m), x + Sf(68), y + Sf(33), kDim, w - Sf(230), Sf(20));
        const float sx = x + w - Sf(70), sy = y + Sf(20), swd = Sf(46), sh = Sf(24);
        Gdiplus::GraphicsPath pill;
        Rounded(pill, sx, sy, swd, sh, sh / 2);
        if (on) {
            Gdiplus::LinearGradientBrush pf(Gdiplus::RectF(sx, sy, swd + 1, sh), Gc(kPink), Gc(kOrange), Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&pf, &pill);
        } else {
            Gdiplus::SolidBrush pf(Gc(RGB(255, 255, 255), 30));
            g.FillPath(&pf, &pill);
        }
        Gdiplus::SolidBrush knob(Gc(RGB(255, 255, 255), on ? 255 : 170));
        g.FillEllipse(&knob, on ? sx + swd - sh + Sf(3) : sx + Sf(3), sy + Sf(3), sh - Sf(6), sh - Sf(6));
        {
            const std::wstring onOff = on ? T(L"ON") : T(L"OFF");
            Gdiplus::Font tf(dc, g_ui.tiny);
            Gdiplus::RectF tb;
            g.MeasureString(onOff.c_str(), -1, &tf, Gdiplus::PointF(0, 0), &tb);
            Say(g, dc, g_ui.tiny, onOff, sx - Sf(8) - tb.Width, sy + Sf(5), on ? kText : kDim);
        }
    }
    g.ResetClip();
}
// Saves: one card per save folder found, newest first, with SEND TO and OPEN.
constexpr int kSaveTop = 136, kSaveCard = 64, kSaveGap = 8, kSaveMax = 4;
RECT SaveCard(int i) { return RECT{g_ui.S(240), g_ui.S(kSaveTop + i * (kSaveCard + kSaveGap)), g_ui.S(1096), g_ui.S(kSaveTop + i * (kSaveCard + kSaveGap) + kSaveCard)}; }
RECT SaveSendBtn(const RECT& c) { return RECT{c.right - g_ui.S(250), c.top + g_ui.S(16), c.right - g_ui.S(110), c.bottom - g_ui.S(16)}; }
RECT SaveOpenBtn(const RECT& c) { return RECT{c.right - g_ui.S(100), c.top + g_ui.S(16), c.right - g_ui.S(16), c.bottom - g_ui.S(16)}; }
void PaintSaves(Gdiplus::Graphics& g, HDC dc) {
    Say(g, dc, g_ui.tiny, F(L"YOUR SAVES, FOUND ON THIS PC  \u00B7  %1 FOLDERS", std::to_wstring(g_ui.spots.size())), Sf(240), Sf(108), kOrange);
    if (g_ui.spots.empty()) {
        Glass(g, Sf(240), Sf(kSaveTop), Sf(856), Sf(kSaveCard), Sf(14), 140, kBlack);
        Say(g, dc, g_ui.bold, T(L"No saves found yet."), Sf(260), Sf(kSaveTop + 12), kText);
        Say(g, dc, g_ui.font, T(L"Play once and save: builds keep them in %LOCALAPPDATA%\\<build>\\data\\7952987A\\saves."), Sf(260), Sf(kSaveTop + 34), kDim);
    }
    for (int i = 0; i < static_cast<int>(g_ui.spots.size()) && i < kSaveMax; ++i) {
        const SaveSpot& sp = g_ui.spots[static_cast<std::size_t>(i)];
        const RECT c = SaveCard(i);
        const float x = static_cast<float>(c.left), y = static_cast<float>(c.top), w = static_cast<float>(c.right - c.left), h = static_cast<float>(c.bottom - c.top);
        Glass(g, x, y, w, h, Sf(14), 150, kBlack);
        Gdiplus::GraphicsPath badge;
        Rounded(badge, x + Sf(12), y + Sf(12), Sf(40), Sf(40), Sf(10));
        const COLORREF col = i == 0 ? kGreen : kCyan;
        Gdiplus::LinearGradientBrush bb(Gdiplus::RectF(x + Sf(12), y + Sf(12), Sf(40), Sf(41)), Gc(col), Gc(col, 120), Gdiplus::LinearGradientModeForwardDiagonal);
        g.FillPath(&bb, &badge);
        Gdiplus::Font bf(dc, g_ui.bold);
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);
        center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush ink(Gc(kBlack));
        g.DrawString(std::to_wstring(sp.count).c_str(), -1, &bf, Gdiplus::RectF(x + Sf(12), y + Sf(12), Sf(40), Sf(40)), &center, &ink);
        Say(g, dc, g_ui.bold, sp.owner + (i == 0 ? L"   \x00B7  " + std::wstring(T(L"NEWEST")) : L""), x + Sf(64), y + Sf(10), kText, w - Sf(330), Sf(20));
        Say(g, dc, g_ui.font, F(sp.count == 1 ? L"%1 file" : L"%1 files", std::to_wstring(sp.count)) + L"  \x00B7  " + F(L"last saved %1", WhenText(sp.newest)) + L"  \x00B7  " + sp.path,
            x + Sf(64), y + Sf(34), kDim, w - Sf(330), Sf(20));
        for (int b = 0; b < 2; ++b) {
            const RECT r = b ? SaveOpenBtn(c) : SaveSendBtn(c);
            const float bx = static_cast<float>(r.left), by = static_cast<float>(r.top), bw = static_cast<float>(r.right - r.left), bh = static_cast<float>(r.bottom - r.top);
            Gdiplus::GraphicsPath bp;
            Rounded(bp, bx, by, bw, bh, Sf(8));
            if (!b) {
                Gdiplus::LinearGradientBrush f(Gdiplus::RectF(bx, by, bw + 1, bh), Gc(kPink), Gc(kOrange), Gdiplus::LinearGradientModeHorizontal);
                g.FillPath(&f, &bp);
            } else {
                Gdiplus::SolidBrush f(Gc(RGB(255, 255, 255), 36));
                g.FillPath(&f, &bp);
            }
            Gdiplus::Font f(dc, g_ui.tiny);
            Gdiplus::SolidBrush t(Gc(RGB(255, 255, 255)));
            g.DrawString(b ? T(L"OPEN") : (T(L"SEND TO BUILD") + std::wstring(L"  \x25BE")).c_str(), -1, &f, Gdiplus::RectF(bx, by, bw, bh), &center, &t);
        }
    }
    if (g_ui.spots.size() > kSaveMax)
        Say(g, dc, g_ui.tiny, F(L"+ %1 MORE: OPEN THE BACKUPS FOLDER AFTER \"BACK UP ALL\" TO SEE THEM ALL", std::to_wstring(g_ui.spots.size() - kSaveMax)), Sf(240), Sf(kSaveTop + kSaveMax * (kSaveCard + kSaveGap)), kDim);
    Say(g, dc, g_ui.tiny, T(L"BACKUPS  \u00B7  DOCUMENTS\\CHIEV VI\\SAVE BACKUPS"), Sf(240), Sf(492), kOrange);
}
// Store: PortWatch's mods by category, two cards a row. A card opens the mod's own page in the browser.
const wchar_t* const kStoreCats[] = {N(L"ALL"), N(L"MOD MENUS"), N(L"FUN AND POWERS"), N(L"TOOLS"), N(L"MULTIPLAYER"), N(L"GRAPHICS"), N(L"FRAMEWORKS")};
constexpr int kStoreTop = 150, kStoreBottom = 604, kStoreCardH = 222, kStoreGap = 14, kStoreCardW = (856 - 14) / 2, kStoreBanner = 120;
std::vector<RECT> StoreChips() {
    std::vector<RECT> out;
    HDC dc = GetDC(g_ui.wnd);
    SelectObject(dc, g_ui.tiny);
    int x = 240;
    for (const wchar_t* cat : kStoreCats) {
        const wchar_t* c = T(cat);
        SIZE sz{};
        GetTextExtentPoint32W(dc, c, lstrlenW(c), &sz);
        const int w = MulDiv(sz.cx, 96, g_ui.dpi) + 28;
        out.push_back(RECT{g_ui.S(x), g_ui.S(104), g_ui.S(x + w), g_ui.S(132)});
        x += w + 8;
    }
    ReleaseDC(g_ui.wnd, dc);
    return out;
}
constexpr int kFeatureH = 200;
bool ShowFeature() { return g_ui.storeCat <= 0; }  // ALL and MOD MENUS
RECT FeaturedRect() { return RECT{g_ui.S(240), g_ui.S(kStoreTop - g_ui.storeScroll), g_ui.S(1096), g_ui.S(kStoreTop - g_ui.storeScroll + kFeatureH)}; }
RECT StoreButton(const RECT& card) {
    return RECT{card.right - g_ui.S(124), card.bottom - g_ui.S(40), card.right - g_ui.S(14), card.bottom - g_ui.S(10)};
}
RECT StoreRemoveButton(const RECT& card) {
    return RECT{card.right - g_ui.S(214), card.bottom - g_ui.S(40), card.right - g_ui.S(134), card.bottom - g_ui.S(10)};
}
std::vector<std::pair<int, RECT>> StoreLayout(int* total = nullptr) {
    std::vector<std::pair<int, RECT>> out;
    const int colW = kStoreCardW;
    int n = 0;
    for (int i = 0; i < static_cast<int>(std::size(kStoreItems)); ++i) {
        if (g_ui.storeCat >= 0 && kStoreItems[i].cat != g_ui.storeCat) continue;
        const int col = n % 2, row = n / 2;
        const int x = 240 + col * (colW + kStoreGap), y = kStoreTop + (ShowFeature() ? kFeatureH + kStoreGap : 0) + row * (kStoreCardH + kStoreGap) - g_ui.storeScroll;
        out.push_back({i, RECT{g_ui.S(x), g_ui.S(y), g_ui.S(x + colW), g_ui.S(y + kStoreCardH)}});
        ++n;
    }
    if (total) *total = ((n + 1) / 2) * (kStoreCardH + kStoreGap) + (ShowFeature() ? kFeatureH + kStoreGap : 0);
    return out;
}
void PaintStore(Gdiplus::Graphics& g, HDC dc) {
    const auto chips = StoreChips();
    for (int c = 0; c < static_cast<int>(chips.size()); ++c) {
        const RECT& r = chips[static_cast<std::size_t>(c)];
        const float x = static_cast<float>(r.left), y = static_cast<float>(r.top), w = static_cast<float>(r.right - r.left), h = static_cast<float>(r.bottom - r.top);
        const bool sel = g_ui.storeCat == c - 1;
        Gdiplus::GraphicsPath p;
        Rounded(p, x, y, w, h, h / 2);
        if (sel) {
            Gdiplus::LinearGradientBrush f(Gdiplus::RectF(x, y, w + 1, h), Gc(kPink), Gc(kOrange), Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&f, &p);
        } else {
            Glass(g, x, y, w, h, h / 2, 110, kBlack);
        }
        Gdiplus::Font f(dc, g_ui.tiny);
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);
        center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush t(Gc(sel ? RGB(255, 255, 255) : RGB(0xC8, 0xC4, 0xD8)));
        g.DrawString(T(kStoreCats[c]), -1, &f, Gdiplus::RectF(x, y, w, h), &center, &t);
    }
    g.SetClip(Gdiplus::RectF(Sf(230), Sf(kStoreTop), Sf(880), Sf(kStoreBottom - kStoreTop)));
    static const COLORREF catCol[] = {kPink, kOrange, kCyan, RGB(0x9B, 0x5C, 0xFF), RGB(0x1E, 0x96, 0xFF), kGreen};
    if (ShowFeature()) {
        // Chiev VI's own menu first: what it puts in one menu, and how to get it
        const RECT fr = FeaturedRect();
        const float x = static_cast<float>(fr.left), y = static_cast<float>(fr.top), w = static_cast<float>(fr.right - fr.left), h = static_cast<float>(fr.bottom - fr.top);
        Gdiplus::GraphicsPath fp;
        Rounded(fp, x, y, w, h, Sf(16));
        Glass(g, x, y, w, h, Sf(16), 175, kBlack);
        Gdiplus::Pen edge(Gc(RGB(255, 255, 255), 60), 1.f);
        g.DrawPath(&edge, &fp);
        {
            // a preview of the menu itself, drawn (no game pictures): header, rows, the selected one lit
            const float mx = x + w - Sf(250), my = y + Sf(16), mw = Sf(196), rh = Sf(19);
            Gdiplus::GraphicsPath panel;
            Rounded(panel, mx, my, mw, Sf(168), Sf(10));
            Gdiplus::SolidBrush pbg(Gc(RGB(0x0C, 0x08, 0x14), 235));
            g.FillPath(&pbg, &panel);
            Gdiplus::GraphicsPath head;
            Rounded(head, mx, my, mw, Sf(34), Sf(10));
            Gdiplus::LinearGradientBrush hb(Gdiplus::RectF(mx, my, mw + 1, Sf(34)), Gc(kPink), Gc(kOrange), Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&hb, &head);
            g.FillRectangle(&hb, mx, my + Sf(24), mw, Sf(10));
            if (g_ui.logo) g.DrawImage(g_ui.logo, mx + Sf(8), my + Sf(5), Sf(24), Sf(24));
            Say(g, dc, g_ui.bold, L"CHIEV VI", mx + Sf(38), my + Sf(8), RGB(255, 255, 255));
            static const wchar_t* rows[] = {N(L"Player"), N(L"Vehicles"), N(L"Lights and siren"), N(L"Open interiors"), N(L"Criminal profile"), N(L"Become someone")};
            for (int k = 0; k < 6; ++k) {
                const float ry = my + Sf(40) + k * rh;
                if (k == 1) {
                    Gdiplus::SolidBrush sel(Gc(RGB(255, 255, 255), 230));
                    g.FillRectangle(&sel, mx + Sf(6), ry, mw - Sf(12), rh);
                }
                Say(g, dc, g_ui.font, T(rows[k]), mx + Sf(14), ry + Sf(1), k == 1 ? RGB(0x10, 0x0A, 0x18) : RGB(0xE8, 0xE4, 0xF0));
                Say(g, dc, g_ui.tiny, L"\x203A", mx + mw - Sf(20), ry + Sf(3), k == 1 ? RGB(0x10, 0x0A, 0x18) : kDim);
            }
        }
        Say(g, dc, g_ui.tiny, T(L"CHIEV VI MENU  \u00B7  F4  \u00B7  FREE, GPL-3.0, OFFLINE"), x + Sf(20), y + Sf(16), kOrange);
        Say(g, dc, g_ui.big, T(L"One menu instead of five"), x + Sf(20), y + Sf(32), RGB(255, 255, 255));
        Say(g, dc, g_ui.font,
            T(L"Other mods each do one thing. The Chiev VI menu puts them together: trainer, car spawner, lights and siren, open interiors, "
              L"criminal profile, become someone, and Modmee's character editor beside it. One install, one key, no two menus fighting over F4."),
            x + Sf(20), y + Sf(64), RGB(0xD8, 0xD4, 0xE4), w - Sf(300), Sf(80));
        const bool have = IsFile(Join(CurrentGame(), L"shvi\\plugins\\trainer.asi"));
        Say(g, dc, g_ui.tiny, have ? L"\x2713  " + std::wstring(T(L"YOU HAVE IT: PRESS F4 IN THE GAME")) : std::wstring(T(L"NOT IN YOUR GAME YET")), x + Sf(176), y + h - Sf(36), have ? kGreen : kDim);
        const float bx = x + Sf(20), by = y + h - Sf(50), bw = Sf(140), bhh = Sf(36);
        Gdiplus::GraphicsPath bp;
        Rounded(bp, bx, by, bw, bhh, Sf(10));
        Gdiplus::SolidBrush bf(Gc(RGB(255, 255, 255)));
        g.FillPath(&bf, &bp);
        Gdiplus::Font f(dc, g_ui.bold);
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);
        center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush t(Gc(kBlack));
        g.DrawString(have ? T(L"MY MODS") : T(L"GET IT"), -1, &f, Gdiplus::RectF(bx, by, bw, bhh), &center, &t);
    }
    for (const auto& [i, r] : StoreLayout()) {
        const float x = static_cast<float>(r.left), y = static_cast<float>(r.top), w = static_cast<float>(r.right - r.left), h = static_cast<float>(r.bottom - r.top);
        if (y > Sf(kStoreBottom) || y + h < Sf(kStoreTop)) continue;
        const StoreItem& it = kStoreItems[i];
        const COLORREF col = catCol[it.cat % 6];
        Glass(g, x, y, w, h, Sf(14), 130, kBlack);
        // the banner: the author's preview, or the category's colours with the first letter
        const float bh = Sf(kStoreBanner);
        Gdiplus::GraphicsPath top;
        Rounded(top, x, y, w, bh + Sf(14), Sf(14));
        g.SetClip(&top, Gdiplus::CombineModeIntersect);
        g.IntersectClip(Gdiplus::RectF(x, y, w, bh));
        Gdiplus::Bitmap* pv = static_cast<std::size_t>(i) < g_ui.previews.size() ? g_ui.previews[static_cast<std::size_t>(i)] : nullptr;
        if (pv) g.DrawImage(pv, x, y, w, bh);
        else {
            Gdiplus::LinearGradientBrush bb(Gdiplus::RectF(x, y, w + 1, bh + 1), Gc(col, 200), Gc(RGB(0x24, 0x0F, 0x36)), Gdiplus::LinearGradientModeForwardDiagonal);
            g.FillRectangle(&bb, x, y, w, bh);
            const wchar_t letter[2] = {static_cast<wchar_t>(towupper(it.name[0])), 0};
            Gdiplus::Font bf(dc, g_ui.huge);
            Gdiplus::StringFormat center;
            center.SetAlignment(Gdiplus::StringAlignmentCenter);
            center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush white(Gc(RGB(255, 255, 255), 200));
            g.DrawString(letter, 1, &bf, Gdiplus::RectF(x, y, w, bh), &center, &white);
        }
        Gdiplus::LinearGradientBrush shade(Gdiplus::RectF(x, y + bh * 0.5f - 1, w, bh * 0.5f + 2), Gc(kBlack, 0), Gc(kBlack, 150), Gdiplus::LinearGradientModeVertical);
        g.FillRectangle(&shade, x, y + bh * 0.5f, w, bh * 0.5f);
        g.SetClip(Gdiplus::RectF(Sf(230), Sf(kStoreTop), Sf(880), Sf(kStoreBottom - kStoreTop)));
        if (it.note[0]) {
            const wchar_t* note = T(it.note);
            Gdiplus::Font tf(dc, g_ui.tiny);
            Gdiplus::RectF tb;
            g.MeasureString(note, -1, &tf, Gdiplus::PointF(0, 0), &tb);
            const bool ours = it.note[0] != L'O';
            const float tx = x + w - tb.Width - Sf(22), ty = y + Sf(10);
            Gdiplus::GraphicsPath tag;
            Rounded(tag, tx, ty, tb.Width + Sf(12), Sf(20), Sf(10));
            Gdiplus::SolidBrush tagFill(Gc(ours ? kCyan : kOrange, 235));
            g.FillPath(&tagFill, &tag);
            Gdiplus::SolidBrush tagText(Gc(kBlack));
            g.DrawString(note, -1, &tf, Gdiplus::PointF(tx + Sf(6), ty + Sf(3)), &tagText);
        }
        Say(g, dc, g_ui.big, it.name, x + Sf(14), y + bh - Sf(30), kText, w - Sf(28), Sf(24));
        Say(g, dc, g_ui.tiny, F(L"BY %1", it.author) + L"  \x00B7  " + it.licence, x + Sf(14), y + bh + Sf(8), kDim, w - Sf(28), Sf(16));
        Say(g, dc, g_ui.font, it.about[0] ? it.about : T(L"No description yet."), x + Sf(14), y + bh + Sf(26), RGB(0xC8, 0xC4, 0xD8), w - Sf(28), Sf(38));
        Say(g, dc, g_ui.tiny, T(L"ITS PAGE") + std::wstring(L"  \x2197"), x + Sf(14), y + h - Sf(28), col);
        const std::wstring inst = StoreInstalled(i);
        if (!inst.empty()) Say(g, dc, g_ui.tiny, L"\x2713 " + inst, x + Sf(100), y + h - Sf(28), kGreen, Sf(100), Sf(16));
        if (!inst.empty() && g_job.item != i) {
            const RECT b = StoreRemoveButton(r);
            const float bx = static_cast<float>(b.left), by = static_cast<float>(b.top), bw = static_cast<float>(b.right - b.left), bhh = static_cast<float>(b.bottom - b.top);
            Gdiplus::GraphicsPath bp;
            Rounded(bp, bx, by, bw, bhh, Sf(8));
            Gdiplus::Pen edge(Gc(kCoral, 200), Sf(1));
            g.DrawPath(&edge, &bp);
            Gdiplus::Font f(dc, g_ui.tiny);
            Gdiplus::StringFormat center;
            center.SetAlignment(Gdiplus::StringAlignmentCenter);
            center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush t(Gc(kCoral));
            g.DrawString(T(L"REMOVE"), -1, &f, Gdiplus::RectF(bx, by, bw, bhh), &center, &t);
        }
        if (it.asset[0]) {
            const RECT b = StoreButton(r);
            const float bx = static_cast<float>(b.left), by = static_cast<float>(b.top), bw = static_cast<float>(b.right - b.left), bhh = static_cast<float>(b.bottom - b.top);
            Gdiplus::GraphicsPath bp;
            Rounded(bp, bx, by, bw, bhh, Sf(8));
            const bool busy = g_job.item == i;
            std::wstring label = inst.empty() ? T(L"INSTALL") : T(L"UPDATE");
            if (busy) {
                label = L"...";
                if (g_job.rel.size > 0) label = std::to_wstring(std::min<long long>(99, static_cast<long long>(g_job.got) * 100 / g_job.rel.size)) + L"%";
            }
            if (busy || inst.empty()) {
                Gdiplus::LinearGradientBrush bf(Gdiplus::RectF(bx, by, bw + 1, bhh), Gc(kPink), Gc(kOrange), Gdiplus::LinearGradientModeHorizontal);
                g.FillPath(&bf, &bp);
            } else {
                Gdiplus::SolidBrush bf(Gc(RGB(255, 255, 255), 40));
                g.FillPath(&bf, &bp);
            }
            Gdiplus::Font f(dc, g_ui.tiny);
            Gdiplus::StringFormat center;
            center.SetAlignment(Gdiplus::StringAlignmentCenter);
            center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush t(Gc(RGB(255, 255, 255)));
            g.DrawString(label.c_str(), -1, &f, Gdiplus::RectF(bx, by, bw, bhh), &center, &t);
        } else if (!it.note[0] || it.note[0] == L'O') {
            Say(g, dc, g_ui.tiny, T(L"NO DOWNLOAD PUBLISHED YET"), x + w - Sf(190), y + h - Sf(28), kDim);
        }
    }
    g.ResetClip();
    Say(g, dc, g_ui.tiny, F(L"FROM PORTWATCH-VI.XYZ  \u00B7  %1 MODS  \u00B7  INSTALLS INTO %2", std::to_wstring(std::size(kStoreItems)), HostLabel(g_ui.host)),
        Sf(560), Sf(76), kDim);
}
// ------------------------------------------------------------------ removing mods
// The store item a mod file came from (its install list holds the file), -1: none.
int StoreItemOf(const std::wstring& path) {
    const std::wstring exe = CurrentHostExe();
    for (int i = 0; i < static_cast<int>(std::size(kStoreItems)); ++i) {
        if (StoreInstalled(i).empty()) continue;
        for (const auto& f : StoreFiles(g_ui.ins, exe, kStoreItems[i].name))
            if (Lower(f) == Lower(path)) return i;
    }
    return -1;
}
void AskRemoveStoreMod(int i) {
    const StoreItem& it = kStoreItems[i];
    if (Installer::GameRunning()) {
        MsgBox(g_ui.wnd, T(L"Close the game first: its mods are in use while it runs."), MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::wstring exe = CurrentHostExe();
    const auto files = StoreFiles(g_ui.ins, exe, it.name);
    std::wstring ask = F(L"Remove %1?", it.name) + L"\n\n";
    if (files.empty()) ask += T(L"None of its files are on this PC any more: Chiev VI just forgets it.");
    else {
        ask += T(L"These go to the Recycle Bin (you can get them back from there):");
        ask += L"\n";
        for (std::size_t k = 0; k < files.size() && k < 10; ++k) ask += L"\n  " + files[k];
        if (files.size() > 10) ask += L"\n  ... " + F(L"and %1 more", std::to_wstring(files.size() - 10));
    }
    if (MsgBox(g_ui.wnd, ask, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    int removed = 0;
    std::wstring err;
    if (RemoveStoreMod(g_ui.ins, exe, it.name, &removed, &err))
        g_ui.modNotice = F(removed == 1 ? L"%1 is removed (%2 item in the Recycle Bin)." : L"%1 is removed (%2 items in the Recycle Bin).", it.name, std::to_wstring(removed));
    else g_ui.modNotice = F(L"Can't remove %1: %2", it.name, err);
    PlayLog(g_ui.modNotice);
    RefreshMods();
    RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
void AskRemoveMod(const Mod& m) {
    if (IsChievOwn(m.path)) {
        MsgBox(g_ui.wnd, T(L"This is Chiev VI itself. To take it off, use Uninstall on the Install page."), MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (const int i = StoreItemOf(m.path); i >= 0) {  // a store mod: all its files go together
        AskRemoveStoreMod(i);
        return;
    }
    if (Installer::GameRunning()) {
        MsgBox(g_ui.wnd, T(L"Close the game first: its mods are in use while it runs."), MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::wstring ask = F(L"Remove %1?", m.name) + L"\n\n" + m.path + L"\n\n" +
                             T(L"It goes to the Recycle Bin (you can get it back from there). Files the mod keeps beside it (settings, data folders) stay.");
    if (MsgBox(g_ui.wnd, ask, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    std::wstring err;
    const std::wstring name = m.name;
    g_ui.modNotice = RemoveModFile(m.path, &err) ? F(L"%1 is removed (in the Recycle Bin).", name) : F(L"Can't remove %1: %2", name, err);
    PlayLog(g_ui.modNotice);
    RefreshMods();
    RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
void Paint(HDC screen) {
    RECT rc;
    GetClientRect(g_ui.wnd, &rc);
    const int W = rc.right, H = rc.bottom;
    if (!g_ui.cacheDc || g_ui.cacheW != W || g_ui.cacheH != H) {
        if (g_ui.cacheDc) {
            DeleteObject(SelectObject(g_ui.cacheDc, g_ui.cacheOld));
            DeleteDC(g_ui.cacheDc);
        }
        g_ui.cacheDc = CreateCompatibleDC(screen);
        g_ui.cacheOld = SelectObject(g_ui.cacheDc, CreateCompatibleBitmap(screen, W, H));
        g_ui.cacheW = W;
        g_ui.cacheH = H;
    }
    HDC dc = g_ui.cacheDc;
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        const float sw = Sf(kSideW), top = Sf(kTopH), bar = Sf(kBarH), Wf = static_cast<float>(W), Hf = static_cast<float>(H), ch = Hf - bar;
        if (g_ui.page == kPlay) {
            Scene(g, Wf, Hf);
        } else {
            // frosted: the scene drawn at a twelfth of the size, then stretched
            const int k = 12;
            Gdiplus::Bitmap mini(std::max(1, W / k), std::max(1, H / k), PixelFormat32bppARGB);
            {
                Gdiplus::Graphics gs(&mini);
                gs.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                gs.ScaleTransform(1.f / k, 1.f / k);
                Scene(gs, Wf, Hf);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
            Gdiplus::ImageAttributes ia;
            ia.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
            g.DrawImage(&mini, Gdiplus::RectF(0, 0, Wf, Hf), 0, 0, static_cast<float>(mini.GetWidth()), static_cast<float>(mini.GetHeight()),
                        Gdiplus::UnitPixel, &ia);
            Gdiplus::SolidBrush dim(Gc(kBlack, 120));
            g.FillRectangle(&dim, 0.f, 0.f, Wf, Hf);
        }
        // the frames: sidebar, top bar and log bar are dark glass
        Gdiplus::SolidBrush side(Gc(kBlack, 205));
        g.FillRectangle(&side, 0.f, 0.f, sw, Hf);
        Gdiplus::SolidBrush topBar(Gc(kBlack, 150));
        g.FillRectangle(&topBar, sw, 0.f, Wf - sw, top);
        Gdiplus::SolidBrush logBar(Gc(kBlack, 190));
        g.FillRectangle(&logBar, sw, ch, Wf - sw, bar);
        Gdiplus::Pen line(Gc(RGB(255, 255, 255), 30), 1.f);
        g.DrawLine(&line, sw, ch, Wf, ch);
        g.DrawLine(&line, sw - 1, 0.f, sw - 1, Hf);
        g.DrawLine(&line, sw, top, Wf, top);

        if (g_ui.page == kPlay) {
            const float fade = Sf(640);
            Gdiplus::LinearGradientBrush left(Gdiplus::RectF(sw - 1, top, fade + 2, ch - top), Gc(kBlack, 215), Gc(kBlack, 0), Gdiplus::LinearGradientModeHorizontal);
            g.FillRectangle(&left, sw, top, fade, ch - top);
            const float low = Sf(300);
            Gdiplus::LinearGradientBrush bottom(Gdiplus::RectF(sw, ch - low - 1, Wf - sw, low + 2), Gc(kBlack, 0), Gc(kBlack, 210), Gdiplus::LinearGradientModeVertical);
            g.FillRectangle(&bottom, sw, ch - low, Wf - sw, low);
            // the start panel: one glass pane behind the title, choices and buttons
            Glass(g, Sf(222), Sf(248), Sf(718), Sf(358), Sf(18), 110, kBlack);
            const float x = Sf(244);
            Say(g, dc, g_ui.tiny, (g_ui.sixmTab ? std::wstring(T(L"SIXM \x00B7 MULTIPLAYER")) : std::wstring(T(L"STORY MODE"))) + std::wstring(L"  \x00B7  CHIEV VI " CHIEV_VERSION_W), x, Sf(264), kOrange);
            Say(g, dc, g_ui.huge, L"Grand Theft Auto VI", x - Sf(3), Sf(280), kText);
            Say(g, dc, g_ui.tiny, T(L"PLAY TIME"), x, Sf(338), kDim);
            const int mins = _wtoi(IniGet(L"stats", L"minutes", L"0").c_str());
            Say(g, dc, g_ui.bold, mins >= 60 ? F(L"%1 h %2 min", std::to_wstring(mins / 60), std::to_wstring(mins % 60)) : F(L"%1 min", std::to_wstring(mins)),
                x, Sf(352), kText);
            Say(g, dc, g_ui.bold, HostLabel(g_ui.host) + (L"  \x00B7  " + F(L"profile %1", g_ui.cur.name)), x, Sf(380), kText);
            Say(g, dc, g_ui.font, ModsSummary(), x, Sf(400), RGB(0xC8, 0xC4, 0xD8));
            if (g_ui.hostMissing) {
                const HostSource* src = SourceOf(kHosts[g_ui.host].id);
                Say(g, dc, g_ui.big, F(L"%1 isn't on this PC yet", HostLabel(g_ui.host)), x, Sf(432), kText);
                Say(g, dc, g_ui.font,
                    src ? F(L"DOWNLOAD gets its latest release from github.com/%1, checks it, and sets it up with Chiev VI. No game files.", Widen(src->repo))
                        : std::wstring(T(L"Get it from its author, then press I HAVE IT and pick its program.")),
                    x, Sf(458), RGB(0xC8, 0xC4, 0xD8), Sf(680), Sf(36));
            } else {
                Say(g, dc, g_ui.tiny, T(L"PROFILE"), Sf(238), Sf(430), kDim);
                Say(g, dc, g_ui.tiny, g_ui.newer[g_ui.host].empty() ? std::wstring(T(L"VERSION")) : T(L"VERSION") + (L"  \x2022 " + std::wstring(T(L"NEW"))), Sf(342), Sf(430),
                    g_ui.newer[g_ui.host].empty() ? kDim : kOrange);
                Say(g, dc, g_ui.tiny, T(L"CONSOLE"), Sf(496), Sf(430), kDim);
                Say(g, dc, g_ui.tiny, T(L"UPSCALER"), Sf(600), Sf(430), kDim);
                Say(g, dc, g_ui.tiny, T(L"RESOLUTION"), Sf(714), Sf(430), kDim);
                Say(g, dc, g_ui.tiny, T(L"SAVE"), Sf(818), Sf(430), kDim);
            }
            Gdiplus::SolidBrush halo(Gc(g_ui.statusColor, 60));
            g.FillEllipse(&halo, x - Sf(3), Sf(559), Sf(14), Sf(14));
            Gdiplus::SolidBrush dot(Gc(g_ui.statusColor));
            g.FillEllipse(&dot, x, Sf(562), Sf(8), Sf(8));
            Say(g, dc, g_ui.tiny, g_ui.status_, x + Sf(16), Sf(559), g_ui.statusColor);
            const std::wstring last = IniGet(L"stats", L"last");
            if (!last.empty()) Say(g, dc, g_ui.font, F(L"Last session: %1, %2", last, IniGet(L"stats", L"last_result")), x, Sf(580), kDim);
            const float newH = CardHeight(dc, T(kWhatsNew), Sf(220));
            Card(g, dc, Wf - Sf(240), Sf(70), Sf(220), newH, T(L"WHAT'S NEW"), L"Chiev Launcher " CHIEV_VERSION_W, T(kWhatsNew));
            Card(g, dc, Wf - Sf(240), Sf(80) + newH, Sf(220), Sf(118), T(L"YOUR SETUP"), g_ui.cur.s.res + L"  \x00B7  " + T(g_ui.cur.s.upscale),
                 F(L"%1 profile, %2 MB textures, %3.", g_ui.cur.s.console == L"series-s" ? L"Series S" : L"Series X", std::to_wstring(g_ui.cur.s.budget),
                   T(g_ui.cur.s.display)));
        } else {
            if (g_ui.page != kInstall)
                Say(g, dc, g_ui.title, g_ui.page == kPlay ? T(g_ui.sixmTab ? L"SIXM" : L"STORY") : T(kPageTitle[g_ui.page]), Sf(236), Sf(60), kText);
            if (g_ui.page == kMods) PaintMods(g, dc);
            else if (g_ui.page == kStore) PaintStore(g, dc);
            else if (g_ui.page == kSaves) PaintSaves(g, dc);
            else if (g_ui.page == kInstall) Glass(g, Sf(222), Sf(56), Sf(620), Sf(548), Sf(18), 16);
            else Glass(g, Sf(222), Sf(98), Wf - Sf(244), ch - Sf(110), Sf(18), 16);
        }
        if (g_ui.logo) {
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(g_ui.logo, Sf(16), Sf(16), Sf(46), Sf(46));
        }
        Say(g, dc, g_ui.title, L"CHIEV", Sf(66), Sf(22), kText);
        {
            Gdiplus::Font f(dc, g_ui.title);
            Gdiplus::RectF box;
            g.MeasureString(L"CHIEV ", -1, &f, Gdiplus::PointF(0, 0), &box);
            Say(g, dc, g_ui.title, L"VI", Sf(66) + box.Width - Sf(6), Sf(22), kPink);
        }
        Say(g, dc, g_ui.tiny, T(L"HOSTS"), Sf(20), Sf(86), kDim);
        Say(g, dc, g_ui.tiny, T(L"Free and open source (GPL-3.0)"), Sf(20), Hf - Sf(50), kDim);
        Say(g, dc, g_ui.tiny, L"github.com/Lechefdev/chiev-launcher", Sf(20), Hf - Sf(32), kDim);
        Say(g, dc, g_ui.font, g_ui.lastLine, Sf(326), ch + Sf(11), kDim, Wf - sw - Sf(136), Sf(20));
    }
    BitBlt(screen, 0, 0, W, H, dc, 0, 0, SRCCOPY);
    // Labels paint with what is behind them.
    if (g_ui.glassBrush) DeleteObject(g_ui.glassBrush);
    g_ui.glassBrush = CreatePatternBrush(static_cast<HBITMAP>(GetCurrentObject(dc, OBJ_BITMAP)));
}
// Copies the frame behind a child window into its DC, so it can draw on top of it.
void Backdrop(HWND child, HDC dc, const RECT& r) {
    POINT pt{0, 0};
    MapWindowPoints(child, g_ui.wnd, &pt, 1);
    if (g_ui.cacheDc) BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, g_ui.cacheDc, pt.x + r.left, pt.y + r.top, SRCCOPY);
}
// ------------------------------------------------------------------ pickers
// The Play page's choices are glass buttons that open a dark menu; the combo boxes behind them stay hidden and
// hold the values, so the rest of the launcher reads them as before.
HWND PickerCombo(int k) {
    HWND c[kPickers] = {g_ui.profile, g_ui.verPick, g_ui.console, g_ui.upscale, g_ui.res, g_ui.savePick};
    return k >= 0 && k < kPickers ? c[k] : nullptr;
}
std::vector<std::wstring> g_menuItems;
std::wstring g_menuCurrent;
int g_menuWidth = 0;
void OpenPicker(int k) {
    if (k == 1) FillVersionPicker();
    if (k == 5) FillSavePicker();
    HWND cb = PickerCombo(k), btn = GetDlgItem(g_ui.wnd, IDC_SEL + k);
    g_menuItems.clear();
    const LRESULT n = SendMessageW(cb, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < n; ++i) {
        const LRESULT len = SendMessageW(cb, CB_GETLBTEXTLEN, static_cast<WPARAM>(i), 0);
        std::wstring t(static_cast<std::size_t>(len) + 1, L'\0');
        SendMessageW(cb, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(t.data()));
        t.resize(static_cast<std::size_t>(len));
        g_menuItems.push_back(t);
    }
    g_menuCurrent = ComboText(cb);
    RECT r;
    GetWindowRect(btn, &r);
    g_menuWidth = r.right - r.left;
    if (k == 1 || k == 5) g_menuWidth = std::max<int>(g_menuWidth, g_ui.S(300));
    if (k == 4) g_menuWidth = std::max<int>(g_menuWidth, g_ui.S(320));  // resolution: room for "21:9 ultrawide"  // long names: wide enough to read
    HMENU m = CreatePopupMenu();
    MENUINFO mi{sizeof(mi)};
    mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = g_ui.menuBrush;
    SetMenuInfo(m, &mi);
    for (std::size_t i = 0; i < g_menuItems.size(); ++i) AppendMenuW(m, MF_OWNERDRAW, i + 1, reinterpret_cast<LPCWSTR>(i));
    const int pick = static_cast<int>(TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_NONOTIFY, r.left,
                                                     r.bottom + g_ui.S(4), 0, g_ui.wnd, nullptr));
    DestroyMenu(m);
    if (pick <= 0 || pick > static_cast<int>(g_menuItems.size())) return;
    const std::wstring v = g_menuItems[static_cast<std::size_t>(pick - 1)];
    if (k == 1) {
        const std::size_t i = static_cast<std::size_t>(pick - 1);
        const int a = i < g_verActions.size() ? g_verActions[i] : -3;
        if (a >= 0 && static_cast<std::size_t>(a) < g_builds.size()) {
            const HostBuild b = g_builds[static_cast<std::size_t>(a)];
            SetHostExe(kHosts[g_ui.host].id, b.exe);
            RememberHostBuild(kHosts[g_ui.host].id, b.exe);
            PlayLog(F(L"%1 now starts %2: %3", HostLabel(g_ui.host), ShortBuild(b), b.exe));
            ProfileToUi();
        } else if (a == -1) {
            SendMessageW(g_ui.wnd, WM_COMMAND, MAKEWPARAM(IDC_HOSTGET, BN_CLICKED), 0);
        } else if (a == -2) {
            StartUpdateCheck();
        }
        FillVersionPicker();
        RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return;
    }
    if (k == 5) {
        const std::size_t i = static_cast<std::size_t>(pick - 1);
        if (i < g_saveHomes.size()) {
            g_ui.cur.saves = g_saveHomes[i];
            SaveProfile(g_ui.cur);
            PlayLog(g_ui.cur.saves.empty() ? std::wstring(T(L"Each build plays with its own saves."))
                                           : F(L"Every build of profile %1 now plays with the %2 save (%3). Takes effect at the next PLAY.", g_ui.cur.name,
                                               SaveHomeName(g_ui.cur.saves), Join(g_ui.cur.saves, L"data")));
        }
        FillSavePicker();
        RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return;
    }
    g_ui.filling = true;
    SendMessageW(cb, CB_SETCURSEL, static_cast<WPARAM>(pick - 1), 0);
    g_ui.filling = false;
    if (k == 0) {
        g_ui.cur = LoadProfile(v);
        IniSet(L"launcher", L"last", g_ui.cur.name);
        ProfileToUi();
    } else {
        if (k == 4) {
            g_ui.filling = true;
            SetWindowTextW(cb, v.c_str());
            g_ui.filling = false;
        }
        SaveCurrent();
    }
    RedrawWindow(g_ui.wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
// Sends one build's saves to another: everything is backed up first, then the files are copied over the target's.
void SendSaves(int i) {
    const SaveSpot& sp = g_ui.spots[static_cast<std::size_t>(i)];
    std::vector<std::wstring> found;
    for (const auto& x : g_ui.spots) found.push_back(x.path);
    auto targets = SaveTargets(found);
    targets.erase(std::remove_if(targets.begin(), targets.end(), [&](const auto& t) { return Lower(t.second) == Lower(sp.path); }), targets.end());
    if (targets.empty()) return;
    g_menuItems.clear();
    for (const auto& t : targets) g_menuItems.push_back(t.first);
    g_menuCurrent.clear();
    const RECT b = SaveSendBtn(SaveCard(i));
    POINT pt{b.left, b.bottom + g_ui.S(4)};
    ClientToScreen(g_ui.wnd, &pt);
    g_menuWidth = g_ui.S(320);
    HMENU m = CreatePopupMenu();
    MENUINFO mi{sizeof(mi)};
    mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = g_ui.menuBrush;
    SetMenuInfo(m, &mi);
    for (std::size_t k = 0; k < g_menuItems.size(); ++k) AppendMenuW(m, MF_OWNERDRAW, k + 1, reinterpret_cast<LPCWSTR>(k));
    const int pick = static_cast<int>(TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_NONOTIFY, pt.x, pt.y, 0, g_ui.wnd, nullptr));
    DestroyMenu(m);
    if (pick <= 0 || pick > static_cast<int>(targets.size())) return;
    const auto& [name, dest] = targets[static_cast<std::size_t>(pick - 1)];
    if (Installer::GameRunning()) {
        SaveMsg(false, T(L"Close the game first, so no save is half written while it is copied."));
        return;
    }
    const SaveSpot there = LookAtSaves(dest);
    std::wstring ask = F(L"Send the saves of %1 (%2 files, last saved %3) to %4?", sp.owner, std::to_wstring(sp.count), WhenText(sp.newest), name) + L"\n\n" +
                       sp.path + L"\n  \x2192  " + dest + L"\n\n";
    if (there.count) ask += F(L"It has %1 files (last saved %2): files with the same name are replaced.", std::to_wstring(there.count), WhenText(there.newest)) + L" ";
    ask += T(L"All your saves are backed up first (Documents\\Chiev VI\\Save backups), so you can put them back from this page.");
    if (MsgBox(g_ui.wnd, ask, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    int failedBackup = 0;
    const std::wstring before = BackupSaves(&failedBackup);
    if (failedBackup) {
        SaveMsg(false, F(L"The backup missed %1 files, so nothing was copied. Close the game and try again.", std::to_wstring(failedBackup)));
        return;
    }
    const int failed = CopyTree(sp.path, dest);
    SaveMsg(failed == 0, failed ? F(L"Saves sent to %1, but %2 files could not be copied. Backup first: %3", name, std::to_wstring(failed), before)
                                : F(L"Saves sent to %1. Backup first: %2", name, before));
    PlayLog(F(L"Saves of %1 copied to %2 (backup: %3)", sp.owner, dest, before));
    RefreshSaves();
}
void MeasureMenu(MEASUREITEMSTRUCT* m) {
    m->itemHeight = g_ui.S(34);
    m->itemWidth = std::max(g_menuWidth - GetSystemMetrics(SM_CXMENUCHECK) - g_ui.S(8), g_ui.S(120));
}
void DrawMenuItem(const DRAWITEMSTRUCT* d) {
    const std::size_t i = static_cast<std::size_t>(d->itemData);
    if (i >= g_menuItems.size()) return;
    HDC dc = d->hDC;
    const RECT r = d->rcItem;
    const bool sel = d->itemState & ODS_SELECTED, cur = g_menuItems[i] == g_menuCurrent;
    const float x = static_cast<float>(r.left), y = static_cast<float>(r.top), w = static_cast<float>(r.right - r.left), h = static_cast<float>(r.bottom - r.top);
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::SolidBrush bg(Gc(RGB(0x16, 0x11, 0x22)));
        g.FillRectangle(&bg, x, y, w, h);
        if (sel) {
            Gdiplus::GraphicsPath p;
            Rounded(p, x + Sf(4), y + Sf(2), w - Sf(8), h - Sf(4), Sf(8));
            Gdiplus::LinearGradientBrush hb(Gdiplus::RectF(x, y, w + 1, h), Gc(kPink, 90), Gc(kOrange, 50), Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&hb, &p);
        }
        if (cur) {
            Gdiplus::SolidBrush dot(Gc(kPink));
            g.FillEllipse(&dot, x + w - Sf(22), y + h / 2 - Sf(4), Sf(8), Sf(8));
        }
    }
    RECT tr{r.left + g_ui.S(14), r.top, r.right - g_ui.S(30), r.bottom};
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, cur ? g_ui.bold : g_ui.font);
    SetTextColor(dc, sel || cur ? kText : RGB(0xC8, 0xC4, 0xD8));
    DrawTextW(dc, g_menuItems[i].c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | (Rtl() ? DT_RTLREADING : 0));
}

void DrawButton(const DRAWITEMSTRUCT* d) {
    HDC dc = d->hDC;
    const RECT r = d->rcItem;
    const int id = static_cast<int>(d->CtlID);
    const bool down = d->itemState & ODS_SELECTED, dis = d->itemState & ODS_DISABLED, focus = d->itemState & ODS_FOCUS;
    wchar_t t[160] = {};
    GetWindowTextW(d->hwndItem, t, 160);
    Backdrop(d->hwndItem, dc, r);
    const float x = static_cast<float>(r.left), y = static_cast<float>(r.top), w = static_cast<float>(r.right - r.left), h = static_cast<float>(r.bottom - r.top);
    const bool nav = (id >= IDC_NAV && id < IDC_NAV + kNavCount) || id == IDC_LOGBAR;
    const bool hostBtn = id >= IDC_HOSTBTN && id < IDC_HOSTBTN + kHostCount;
    RECT tr = r;
    UINT align = DT_CENTER;
    HFONT font = g_ui.font;
    COLORREF color = dis ? kDim : kText;
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        if (id >= IDC_SEL && id < IDC_SEL + kPickers) {
            Glass(g, x + 1, y + 1, w - 2, h - 2, Sf(10), down ? 170 : 130, kBlack);
            if (focus || down) {
                Gdiplus::GraphicsPath p;
                Rounded(p, x + 1, y + 1, w - 2, h - 2, Sf(10));
                Gdiplus::Pen pen(Gc(kPink, 210), 1.2f);
                g.DrawPath(&pen, &p);
            }
            Gdiplus::Pen chev(Gc(kText, 200), 1.6f);
            chev.SetStartCap(Gdiplus::LineCapRound);
            chev.SetEndCap(Gdiplus::LineCapRound);
            const float cx = x + w - Sf(20), cy = y + h / 2;
            g.DrawLine(&chev, cx - Sf(5), cy - Sf(2), cx, cy + Sf(3));
            g.DrawLine(&chev, cx, cy + Sf(3), cx + Sf(5), cy - Sf(2));
            std::wstring v = ComboText(PickerCombo(id - IDC_SEL));
            if (id - IDC_SEL == 4) v = ResValue(v);  // the button shows only the size; the list shows the shape
            lstrcpynW(t, v.c_str(), 160);
            tr.left += g_ui.S(10);
            tr.right -= g_ui.S(28);
            align = DT_LEFT;
            font = g_ui.font;
            color = kText;
        } else if (nav) {
            const int n = id - IDC_NAV;
            const bool sel = id == IDC_LOGBAR ? g_ui.page == kLog
                           : n <= 1           ? g_ui.page == kPlay && g_ui.sixmTab == (n == 1)
                                              : g_ui.page == kNavPage[n];
            font = g_ui.nav;
            color = sel ? kText : kDim;
            if (sel) {
                Gdiplus::LinearGradientBrush u(Gdiplus::RectF(x + Sf(14), y + h - Sf(4), w - Sf(28) + 1, Sf(3)), Gc(kPink), Gc(kOrange),
                                               Gdiplus::LinearGradientModeHorizontal);
                Gdiplus::GraphicsPath up;
                Rounded(up, x + Sf(14), y + h - Sf(4), w - Sf(28), Sf(3), Sf(1));
                g.FillPath(&u, &up);
            }
        } else if (hostBtn) {
            const int i = id - IDC_HOSTBTN;
            const bool sel = i == g_ui.host;
            if (sel) Glass(g, x + 1, y + 1, w - 2, h - 2, Sf(10), 24);
            // the host's badge: its two first letters on its colour
            const float s = Sf(26), bx = x + Sf(12), by = y + (h - s) / 2;
            Gdiplus::GraphicsPath badge;
            Rounded(badge, bx, by, s, s, Sf(7));
            Gdiplus::LinearGradientBrush bb(Gdiplus::RectF(bx, by, s, s + 1), Gc(kHostColor[i % std::size(kHostColor)]),
                                            Gc(kHostColor[(i + 1) % std::size(kHostColor)], 200), Gdiplus::LinearGradientModeForwardDiagonal);
            g.FillPath(&bb, &badge);
            Gdiplus::Font bf(dc, g_ui.tiny);
            Gdiplus::StringFormat center;
            center.SetAlignment(Gdiplus::StringAlignmentCenter);
            center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush white(Gc(RGB(255, 255, 255)));
            g.DrawString(kHosts[i].badge, -1, &bf, Gdiplus::RectF(bx, by, s, s), &center, &white);
            const bool set = !ResolveLarp(HostExePath(i)).empty();
            if (!g_ui.newer[i].empty()) {  // a newer release was found: an orange dot at the right end
                Gdiplus::SolidBrush nd(Gc(kOrange));
                g.FillEllipse(&nd, x + w - Sf(18), y + h / 2 - Sf(4), Sf(8), Sf(8));
            }
            tr.left = static_cast<LONG>(bx + s + Sf(10));
            align = DT_LEFT;
            font = sel ? g_ui.bold : g_ui.font;
            color = sel ? kText : set ? RGB(0xC8, 0xC4, 0xD8) : kDim;
        } else if (id == IDC_PLAY && g_ui.sixmTab) {  // on the SIXM tab: Chiev's pink to orange
            Gdiplus::GraphicsPath p;
            Rounded(p, x + 1, y + 1, w - 2, h - 2, Sf(10));
            Gdiplus::LinearGradientBrush f(Gdiplus::RectF(x, y, w + 1, h), Gc(kPink, dis ? 90 : down ? 200 : 255), Gc(kOrange, dis ? 90 : down ? 200 : 255),
                                           Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&f, &p);
            font = g_ui.big;
        } else if (id == IDC_PLAY || id == IDC_DOWNLOAD) {
            Gdiplus::GraphicsPath p;
            Rounded(p, x + 1, y + 1, w - 2, h - 2, Sf(10));
            Gdiplus::SolidBrush f(dis ? Gc(RGB(255, 255, 255), 60) : Gc(down ? RGB(0xD8, 0xD6, 0xE2) : RGB(0xF7, 0xF6, 0xFB)));
            g.FillPath(&f, &p);
            font = g_ui.big;
            color = dis ? kText : kBlack;
        } else if (id == IDC_INSTALL) {
            Gdiplus::GraphicsPath p;
            Rounded(p, x + 1, y + 1, w - 2, h - 2, Sf(8));
            Gdiplus::LinearGradientBrush f(Gdiplus::RectF(x, y, w + 1, h), Gc(kPink, dis ? 90 : 255), Gc(kOrange, dis ? 90 : 255), Gdiplus::LinearGradientModeHorizontal);
            g.FillPath(&f, &p);
            font = g_ui.bold;
        } else {
            Glass(g, x + 1, y + 1, w - 2, h - 2, Sf(8), down ? 46 : 26);
            if (focus) {
                Gdiplus::GraphicsPath p;
                Rounded(p, x + 1, y + 1, w - 2, h - 2, Sf(8));
                Gdiplus::Pen pen(Gc(kPink, 200), 1.f);
                g.DrawPath(&pen, &p);
            }
            if (id == IDC_GOSETTINGS || id == IDC_STOP || id == IDC_HAVEIT || id == IDC_PREP) font = g_ui.bold;
        }
    }
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, font);
    SetTextColor(dc, color);
    DrawTextW(dc, t, -1, &tr, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | (Rtl() ? DT_RTLREADING : 0));
}

// ------------------------------------------------------------------ building the pages
// The lists whose items are words (display mode, upscaler), in the language picked.
void FillFixedLists() {
    for (const auto& [cb, values, n] : {std::tuple{g_ui.display, kDisplays, std::size(kDisplays)}, std::tuple{g_ui.upscale, kUpscales, std::size(kUpscales)}}) {
        const bool was = g_ui.filling;
        g_ui.filling = true;
        SendMessageW(cb, CB_RESETCONTENT, 0, 0);
        for (std::size_t i = 0; i < n; ++i) SendMessageW(cb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T(values[i])));
        g_ui.filling = was;
    }
}
// The page tabs along the top, each as wide as its name, ending at the right edge.
void LayoutNav() {
    HDC dc = GetDC(g_ui.wnd);
    HGDIOBJ old = SelectObject(dc, g_ui.nav);
    int w[kNavCount], x = g_ui.S(kW - 24);
    for (int i = 0; i < kNavCount; ++i) {
        SIZE sz{};
        const wchar_t* t = T(kNavTitle[i]);
        GetTextExtentPoint32W(dc, t, lstrlenW(t), &sz);
        w[i] = std::max<int>(sz.cx + g_ui.S(28), g_ui.S(56));
        x -= w[i];
    }
    SelectObject(dc, old);
    ReleaseDC(g_ui.wnd, dc);
    x = std::max<int>(x, g_ui.S(kSideW + 260));
    for (int i = 0; i < kNavCount; ++i) {
        SetWindowPos(GetDlgItem(g_ui.wnd, IDC_NAV + i), nullptr, x, g_ui.S(8), w[i], g_ui.S(36), SWP_NOZORDER | SWP_NOACTIVATE);
        x += w[i];
    }
}
void UpdateStatus();
void SaveMsg(bool ok, const std::wstring& t);
// Puts every text of the window in another language and draws it again.
void ApplyLanguage(int lang) {
    SetLanguage(lang);
    for (const UiText& u : g_uiTexts) {
        if (!u.en.empty()) SetWindowTextW(u.wnd, T(u.en.c_str()));
        Direction(u);
    }
    FillFixedLists();
    LayoutNav();
    UpdateStatus();
    ProfileToUi();
    SaveMsg(true, T(L"Nothing changes until you press a button. Every copy backs up all your saves first."));
    ShowPage(g_ui.page);
    PlayLog(F(L"Language: %1", kLanguages[g_lang].name));
}
void BuildPages() {
    // Top navigation and the sidebar's hosts: always there.
    g_page = -1;
    g_dx = g_dy = 0;
    const int navW[kNavCount] = {64, 56, 88, 70, 92, 64, 80};
    int x = kW - 24;
    for (int i = kNavCount - 1; i >= 0; --i) x -= navW[i];
    for (int i = 0; i < kNavCount; ++i) {
        Make(L"BUTTON", kNavTitle[i], BS_PUSHBUTTON | WS_TABSTOP, x, 8, navW[i], 36, IDC_NAV + i);
        x += navW[i];
    }
    for (int i = 0; i < kHostCount; ++i) Make(L"BUTTON", kHosts[i].label, BS_PUSHBUTTON | WS_TABSTOP, 8, 106 + i * 42, 184, 38, IDC_HOSTBTN + i);
    Make(L"BUTTON", L"LOG", BS_PUSHBUTTON | WS_TABSTOP, kSideW + 12, kH - kBarH + 4, 100, kBarH - 8, IDC_LOGBAR);

    // PLAY
    g_page = kPlay;
    g_ui.profile = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 240, 448, 180, 300, IDC_PROFILE);
    g_ui.console = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 430, 448, 160, 200, IDC_CONSOLE);
    for (const wchar_t* c : {L"Series X", L"Series S"}) SendMessageW(g_ui.console, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c));
    g_ui.verPick = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 340, 448, 150, 300, IDC_VERPICK);
    g_ui.savePick = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 816, 448, 110, 300, IDC_SAVEPICK);
    g_ui.upscale = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 600, 448, 160, 200, IDC_UPSCALE);
    g_ui.res = Make(L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP, 770, 448, 150, 300, IDC_RES);
    {
        // This screen's own size first (marked), then every choice with its shape.
        const std::wstring mine = std::to_wstring(GetSystemMetrics(SM_CXSCREEN)) + L"x" + std::to_wstring(GetSystemMetrics(SM_CYSCREEN));
        auto add = [](const std::wstring& r, const std::wstring& extra) {
            std::wstring shape = T(ResShape(r));
            if (!extra.empty()) shape = shape.empty() ? extra : shape + L", " + extra;
            const std::wstring label = shape.empty() ? r : r + L"  \x00B7  " + shape;
            SendMessageW(g_ui.res, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        };
        add(mine, T(L"this screen"));
        for (const wchar_t* c : kResolutions)
            if (mine != c) add(c, L"");
    }
    for (HWND cb : {g_ui.profile, g_ui.verPick, g_ui.console, g_ui.upscale, g_ui.res, g_ui.savePick}) {
        g_ui.pages[kPlay].erase(std::remove(g_ui.pages[kPlay].begin(), g_ui.pages[kPlay].end(), cb), g_ui.pages[kPlay].end());
        ShowWindow(cb, SW_HIDE);
    }
    {
        const int px[kPickers] = {236, 340, 494, 598, 712, 816}, pw[kPickers] = {100, 150, 100, 110, 100, 110};
        for (int k = 0; k < kPickers; ++k) Make(L"BUTTON", L"", BS_PUSHBUTTON | WS_TABSTOP, px[k], 446, pw[k], 38, IDC_SEL + k);
    }
    Make(L"BUTTON", L"\x2B07  DOWNLOAD", BS_PUSHBUTTON | WS_TABSTOP, 240, 496, 200, 48, IDC_DOWNLOAD);
    Make(L"BUTTON", L"I HAVE IT", BS_PUSHBUTTON | WS_TABSTOP, 450, 496, 150, 48, IDC_HAVEIT);
    Make(L"BUTTON", L"PLAY", BS_DEFPUSHBUTTON | WS_TABSTOP, 240, 496, 200, 48, IDC_PLAY);
    Make(L"BUTTON", L"\x2699  SETTINGS", BS_PUSHBUTTON | WS_TABSTOP, 450, 496, 150, 48, IDC_GOSETTINGS);
    Make(L"BUTTON", L"STOP GAME", BS_PUSHBUTTON | WS_TABSTOP, 610, 496, 120, 48, IDC_STOP);
    Make(L"BUTTON", L"\x26A1  PREPARE SHADERS", BS_PUSHBUTTON | WS_TABSTOP, 610, 496, 190, 48, IDC_PREP);

    // MODS
    g_page = kMods;
    Make(L"STATIC",
         L"Switch on the mods this profile uses. When you press PLAY, the ones switched off are renamed to .off so nothing "
         L"loads them, and the others are put back.",
         0, 240, 104, 840, 36, -1);
    Make(L"BUTTON", L"Refresh", BS_PUSHBUTTON | WS_TABSTOP, 240, 562, 110, 32, IDC_MREFRESH);
    Make(L"BUTTON", L"All on", BS_PUSHBUTTON | WS_TABSTOP, 360, 562, 110, 32, IDC_MALLON);
    Make(L"BUTTON", L"Open its folder", BS_PUSHBUTTON | WS_TABSTOP, 480, 562, 140, 32, IDC_MOPEN);

    // SETTINGS
    g_page = kSettings;
    Make(L"STATIC", L"Language:", SS_RIGHT, 700, 66, 190, 20, -1, 0, g_ui.bold);
    g_ui.langPick = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 900, 62, 190, 300, IDC_LANG);
    for (const Language& l : kLanguages) SendMessageW(g_ui.langPick, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(l.name));
    SendMessageW(g_ui.langPick, CB_SETCURSEL, static_cast<WPARAM>(g_lang), 0);
    Make(L"STATIC", L"Profile name:", 0, 240, 108, 120, 20, -1, 0, g_ui.bold);
    g_ui.pname = Make(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 360, 104, 220, 26, IDC_PNAME, WS_EX_CLIENTEDGE);
    Make(L"BUTTON", L"New profile", BS_PUSHBUTTON | WS_TABSTOP, 590, 103, 120, 28, IDC_PNEW);
    Make(L"BUTTON", L"Delete profile", BS_PUSHBUTTON | WS_TABSTOP, 720, 103, 120, 28, IDC_PDELETE);
    Make(L"STATIC", L"Settings below belong to the profile picked on the Play page. To make another one, type a name and press New profile.",
         0, 240, 136, 840, 20, -1);
    g_ui.hostLabel = Make(L"STATIC", L"", 0, 240, 172, 840, 20, IDC_HOSTLABEL, 0, g_ui.bold);
    g_ui.hostExe = Make(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 240, 194, 640, 26, IDC_HOSTEXE, WS_EX_CLIENTEDGE);
    Make(L"BUTTON", L"Pick...", BS_PUSHBUTTON | WS_TABSTOP, 890, 193, 100, 28, IDC_HOSTPICK);
    Make(L"STATIC", L"Installed:", 0, 240, 238, 80, 20, -1, 0, g_ui.bold);
    g_ui.hostVer = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 320, 234, 360, 300, IDC_HOSTVER);
    Make(L"BUTTON", L"Check for updates", BS_PUSHBUTTON | WS_TABSTOP, 690, 233, 170, 28, IDC_HOSTUPD);
    Make(L"BUTTON", L"\x2B07  Get it", BS_PUSHBUTTON | WS_TABSTOP, 870, 233, 120, 28, IDC_HOSTGET);
    g_ui.hostUpdNote = Make(L"STATIC", L"", SS_ENDELLIPSIS, 240, 266, 520, 20, IDC_HOSTUPDNOTE);
    Make(L"BUTTON", L"Tell me about new versions (launcher, menu, hosts)", BS_AUTOCHECKBOX | WS_TABSTOP, 770, 264, 330, 24, IDC_AUTOCHECK);
    Make(L"BUTTON", L"Install launcher updates by itself", BS_AUTOCHECKBOX | WS_TABSTOP, 770, 288, 330, 24, IDC_AUTOUPD);
    Make(L"STATIC", L"Display mode:", 0, 240, 296, 200, 20, -1, 0, g_ui.bold);
    g_ui.display = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 240, 318, 200, 200, IDC_DISPLAY);
    Make(L"BUTTON", L"\x2328  Change keys (mouse and keyboard)...", BS_PUSHBUTTON | WS_TABSTOP, 470, 314, 300, 30, IDC_KEYS);
    g_ui.hdr = Make(L"BUTTON", L"HDR10", BS_AUTOCHECKBOX | WS_TABSTOP, 792, 318, 74, 24, IDC_HDR);
    Make(L"STATIC", L"Text nits", 0, 870, 321, 62, 20, -1);
    g_ui.paper = Make(L"EDIT", L"150", ES_NUMBER | WS_TABSTOP, 932, 318, 46, 24, IDC_PAPER, WS_EX_CLIENTEDGE);
    Make(L"STATIC", L"Peak", 0, 986, 321, 38, 20, -1);
    g_ui.nits = Make(L"EDIT", L"", ES_NUMBER | WS_TABSTOP, 1024, 318, 56, 24, IDC_NITS, WS_EX_CLIENTEDGE);
    Make(L"STATIC", L"Texture streaming budget:", 0, 240, 362, 300, 20, -1, 0, g_ui.bold);
    g_ui.budget = Make(L"EDIT", L"", ES_NUMBER | WS_TABSTOP, 240, 384, 90, 26, IDC_BUDGET, WS_EX_CLIENTEDGE);
    g_ui.budgetNote = Make(L"STATIC", L"", 0, 340, 388, 740, 20, IDC_BUDGETNOTE);
    g_ui.exper = Make(L"BUTTON", L"Turn on Chiev VI's test features (Become someone, item spawns): they can crash the game",
                      BS_AUTOCHECKBOX | WS_TABSTOP, 240, 424, 760, 24, IDC_EXPER);
    Make(L"STATIC", L"More host settings (NAME=value; NAME=value):", 0, 240, 460, 400, 20, -1, 0, g_ui.bold);
    g_ui.extra = Make(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 240, 482, 750, 26, IDC_EXTRA, WS_EX_CLIENTEDGE);
    Make(L"STATIC", L"Picture behind the Play page (any picture on your PC; nothing is shared):", 0, 240, 526, 700, 20, -1, 0, g_ui.bold);
    g_ui.bgPath = Make(L"EDIT", L"", ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, 240, 548, 540, 26, IDC_BGPATH, WS_EX_CLIENTEDGE);
    Make(L"BUTTON", L"Pick...", BS_PUSHBUTTON | WS_TABSTOP, 790, 547, 100, 28, IDC_BGPICK);
    Make(L"BUTTON", L"Clear", BS_PUSHBUTTON | WS_TABSTOP, 900, 547, 90, 28, IDC_BGCLEAR);
    g_ui.gameNote = Make(L"STATIC", L"", SS_PATHELLIPSIS, 240, 596, 840, 20, IDC_GAMENOTE);

    // SAVES
    g_page = kSaves;
    Make(L"BUTTON", L"Back up all now", BS_PUSHBUTTON | WS_TABSTOP, 240, 448, 160, 32, IDC_BACKUP);
    Make(L"BUTTON", L"Open backups folder", BS_PUSHBUTTON | WS_TABSTOP, 410, 448, 180, 32, IDC_SOPEN);
    g_ui.backups = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 240, 512, 300, 300, IDC_BACKUPS);
    Make(L"BUTTON", L"Put this backup back", BS_PUSHBUTTON | WS_TABSTOP, 550, 510, 180, 30, IDC_RESTORE);
    g_ui.saveMsg = Make(L"STATIC", L"Nothing changes until you press a button. Every copy backs up all your saves first.",
                        0, 240, 556, 850, 40, IDC_SAVEMSG);

    // LOG
    g_page = kLog;
    g_ui.playLog = Make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, 240, 104, 856, 500, IDC_PLAYLOG, WS_EX_CLIENTEDGE);

    // INSTALL (the installer as it was, moved into the launcher)
    g_page = kInstall;
    g_dx = 224;
    g_dy = 44;
    Make(L"STATIC", L"Chiev VI " CHIEV_VERSION_W, 0, 16, 12, 560, 34, -1, 0, g_ui.title);
    Make(L"STATIC",
         L"Free mod menu for GTA VI story mode, for larp 1.1.8 or newer. Point this installer at your game and at your larp; "
         L"it puts the menu in the right places. It only goes online when you press Check for updates.",
         0, 16, 50, 568, 36, -1);
    Make(L"STATIC", L"1.  Your game folder (the one with game_scarlett_master.exe in it):", 0, 16, 96, 568, 18, -1, 0, g_ui.bold);
    g_ui.game = Make(L"COMBOBOX", L"", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, 16, 116, 466, 200, IDC_GAME);
    Make(L"BUTTON", L"Browse...", BS_PUSHBUTTON | WS_TABSTOP, 490, 115, 94, 26, IDC_BROWSE);
    g_ui.status = Make(L"STATIC", L"Looking for your game...", SS_PATHELLIPSIS, 16, 146, 568, 18, IDC_STATUS);
    Make(L"STATIC", L"2.  Your larp: pick larp.exe, or your larp folder (release or source build):", 0, 16, 178, 568, 18, -1, 0, g_ui.bold);
    g_ui.larp = Make(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 16, 198, 356, 24, IDC_LARP, WS_EX_CLIENTEDGE);
    Make(L"BUTTON", L"Pick larp.exe...", BS_PUSHBUTTON | WS_TABSTOP, 380, 197, 102, 26, IDC_LARPEXE);
    Make(L"BUTTON", L"Pick folder...", BS_PUSHBUTTON | WS_TABSTOP, 490, 197, 94, 26, IDC_LARPDIR);
    g_ui.larpStatus = Make(L"STATIC", L"", SS_PATHELLIPSIS, 16, 228, 568, 18, IDC_LARPSTATUS);
    HWND mm = Make(L"BUTTON", L"Also install Modmee Character Editor (by Modmee, free, GPL): opens from Appearance in the menu",
                   BS_AUTOCHECKBOX | WS_TABSTOP, 16, 254, 568, 22, IDC_MODMEE);
    if (true) SendMessageW(mm, BM_SETCHECK, BST_CHECKED, 0);
    else EnableWindow(mm, FALSE);
    Make(L"STATIC", L"3.", 0, 16, 292, 20, 18, -1, 0, g_ui.bold);
    Make(L"BUTTON", L"Install", BS_DEFPUSHBUTTON | WS_TABSTOP, 40, 284, 150, 34, IDC_INSTALL, 0, g_ui.bold);
    Make(L"BUTTON", L"Uninstall", BS_PUSHBUTTON | WS_TABSTOP, 200, 284, 110, 34, IDC_UNINSTALL);
    Make(L"BUTTON", L"Check", BS_PUSHBUTTON | WS_TABSTOP, 320, 284, 110, 34, IDC_CHECK);
    Make(L"BUTTON", L"Check for updates", BS_PUSHBUTTON | WS_TABSTOP, 440, 284, 144, 34, IDC_UPDATE);
    g_ui.log = Make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, 16, 330, 568, 220, IDC_LOG, WS_EX_CLIENTEDGE);
    g_page = -1;
    g_dx = g_dy = 0;
    for (const UiText& u : g_uiTexts) Direction(u);  // now that every box is there
    FillFixedLists();
    LayoutNav();
}

#include "keys.inc"
#include "welcome.inc"
LRESULT CALLBACK WndProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_ui.wnd = wnd;
        HDC dc = GetDC(wnd);
        g_ui.dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(wnd, dc);
        const BOOL dark = TRUE;
        DwmSetWindowAttribute(wnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        auto mk = [](int pt, int weight) {
            return CreateFontW(-MulDiv(pt, g_ui.dpi, 72), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        };
        g_ui.font = mk(9, FW_NORMAL);
        g_ui.bold = mk(9, FW_SEMIBOLD);
        g_ui.big = mk(12, FW_BOLD);
        g_ui.title = mk(18, FW_BOLD);
        g_ui.nav = mk(9, FW_BOLD);
        g_ui.tiny = mk(7, FW_BOLD);
        g_ui.huge = mk(26, FW_BOLD);
        g_ui.bgBrush = CreateSolidBrush(kBg);
        g_ui.fieldBrush = CreateSolidBrush(kField);
        g_ui.menuBrush = CreateSolidBrush(RGB(0x16, 0x11, 0x22));
        g_ui.vram = VideoMemoryMB();
        const void* logo = nullptr;
        std::size_t logoSize = 0;
        if (Resource(IDR_LOGO, &logo, &logoSize))
            if (IStream* s = SHCreateMemStream(static_cast<const BYTE*>(logo), static_cast<UINT>(logoSize))) {
                g_ui.logo = Gdiplus::Bitmap::FromStream(s);
                s->Release();
            }
        LoadPicture();
        BuildPages();
        SetWindowTextW(g_ui.bgPath, IniGet(L"launcher", L"picture").c_str());
        g_ui.ins.sink = &AppendLog;
        AppendLog(Kind::Info, T(L"After installing: go to PLAY, pick your host on the left, press PLAY. In the game press F4."), nullptr);
        AppendLog(Kind::Info, T(L"Not working? Start the game once, come back here and press Check."), nullptr);
        if (g_ui.updated)
            AppendLog(Kind::Ok, F(L"Updated to Chiev VI %1. Close the game if it runs, then press Install to put this version in it.", CHIEV_VERSION_W), nullptr);
        PlayLog(F(L"Chiev VI launcher %1 ready.", CHIEV_VERSION_W) + L" " + T(IniGet(L"launcher", L"check_at_start", L"1") == L"1"
                    ? L"It asks GitHub for new versions now and every 6 hours (switch that off in Settings)."
                    : L"It only goes online when you press Download, Install or Check for updates."));
        if (const std::wstring put = EnsureCore(g_ui.ins, InstalledVodka(), CurrentGame()); !put.empty()) PlayLog(put);  // VODKA's setup folder
        ShowPage(g_ui.updated ? kInstall : kPlay);
        PostMessageW(wnd, WM_APP_SEARCH, 0, 0);
        SetTimer(wnd, kUpdTimer, 6 * 60 * 60 * 1000, nullptr);
        if (IniGet(L"launcher", L"auto_install") == L"1") SendMessageW(GetDlgItem(wnd, IDC_AUTOUPD), BM_SETCHECK, BST_CHECKED, 0);
        // The first start (no host on this PC yet): the three-step welcome. Players who have a host never see it.
        if (g_showWelcome) OpenWelcome();
        else if (IniGet(L"launcher", L"setup_done").empty()) {
            if (AnyHostHere()) IniSet(L"launcher", L"setup_done", L"1");
            else OpenWelcome();
        }
        if (IniGet(L"launcher", L"check_at_start", L"1") == L"1") {
            SendMessageW(GetDlgItem(wnd, IDC_AUTOCHECK), BM_SETCHECK, BST_CHECKED, 0);
            StartUpdateCheck();
        }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd, &ps);
        Paint(dc);
        EndPaint(wnd, &ps);
        return 0;
    }
    case WM_MEASUREITEM: {
        auto* m = reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if (m->CtlType == ODT_MENU) {
            MeasureMenu(m);
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        const auto* d = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if (d->CtlType == ODT_BUTTON) {
            DrawButton(d);
            return TRUE;
        }
        if (d->CtlType == ODT_MENU) {
            DrawMenuItem(d);
            return TRUE;
        }
        break;
    }
    case WM_RBUTTONUP: {
        const POINT pt{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        if (g_ui.page != kMods || pt.y < g_ui.S(kModTop) || pt.y >= g_ui.S(kModBottom)) return 0;
        for (const Slot& sl : ModLayout())
            if (sl.mod >= 0 && PtInRect(&sl.r, pt)) {
                const Mod m = g_ui.mods[static_cast<std::size_t>(sl.mod)];
                HMENU menu = CreatePopupMenu();
                AppendMenuW(menu, MF_STRING, 1, (F(L"Remove %1?", m.name)).c_str());
                AppendMenuW(menu, MF_STRING, 2, T(L"Open its folder"));
                POINT sp = pt;
                ClientToScreen(wnd, &sp);
                const int pick = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, sp.x, sp.y, 0, wnd, nullptr);
                DestroyMenu(menu);
                if (pick == 1) AskRemoveMod(m);
                else if (pick == 2) ShellExecuteW(wnd, L"explore", m.where.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                break;
            }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const POINT pt{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        const auto redraw = [&] { RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW); };
        if (g_ui.page == kMods && pt.y >= g_ui.S(kModTop) && pt.y < g_ui.S(kModBottom)) {
            for (const Slot& sl : ModLayout())
                if (sl.mod >= 0 && PtInRect(&sl.r, pt)) {
                    const Mod& m = g_ui.mods[static_cast<std::size_t>(sl.mod)];
                    const bool turnOn = IsOff(g_ui.cur, m.path);
                    SetOff(g_ui.cur, m.path, !turnOn);
                    g_ui.modNotice.clear();
                    if (turnOn && IsModMenu(m))
                        for (const Mod& o : g_ui.mods)
                            if (&o != &m && IsModMenu(o) && !IsOff(g_ui.cur, o.path)) {
                                SetOff(g_ui.cur, o.path, true);
                                g_ui.modNotice = F(L"%1 and %2 can't run together (both are mod menus): %2 is now off.", m.name, o.name);
                                PlayLog(g_ui.modNotice);
                            }
                    SaveProfile(g_ui.cur);
                    redraw();
                }
        } else if (g_ui.page == kSaves) {
            for (int i = 0; i < static_cast<int>(g_ui.spots.size()) && i < kSaveMax; ++i) {
                const RECT c = SaveCard(i), sb = SaveSendBtn(c), ob = SaveOpenBtn(c);
                if (PtInRect(&sb, pt)) SendSaves(i);
                else if (PtInRect(&ob, pt)) ShellExecuteW(wnd, L"explore", g_ui.spots[static_cast<std::size_t>(i)].path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
        } else if (g_ui.page == kStore) {
            const auto chips = StoreChips();
            for (int c = 0; c < static_cast<int>(chips.size()); ++c)
                if (PtInRect(&chips[static_cast<std::size_t>(c)], pt)) {
                    g_ui.storeCat = c - 1;
                    g_ui.storeScroll = 0;
                    redraw();
                    return 0;
                }
            if (pt.y >= g_ui.S(kStoreTop) && pt.y < g_ui.S(kStoreBottom))
                for (const auto& [i, r] : StoreLayout()) {
                    if (!PtInRect(&r, pt)) continue;
                    const StoreItem& it = kStoreItems[i];
                    const RECT btn = StoreButton(r), rem = StoreRemoveButton(r);
                    if (!StoreInstalled(i).empty() && g_job.item != i && PtInRect(&rem, pt)) {
                        AskRemoveStoreMod(i);
                        return 0;
                    }
                    if (!PtInRect(&btn, pt) || !it.asset[0]) {
                        ShellExecuteW(wnd, L"open", it.url, nullptr, nullptr, SW_SHOWNORMAL);
                        return 0;
                    }
                    if (g_job.item >= 0) return 0;
                    g_job.exe = CurrentHostExe();
                    if (g_job.exe.empty()) {
                        g_ui.modNotice = F(L"%1 isn't on this PC: get it on the Play page first.", HostLabel(g_ui.host));
                        redraw();
                        return 0;
                    }
                    g_job.item = i;
                    g_ui.modNotice = F(L"Asking GitHub for %1's latest release ...", it.name);
                    RunThread(ModRelThread, nullptr);
                    redraw();
                }
            if (g_ui.storeCat <= 0) {
                const RECT f = FeaturedRect();
                if (PtInRect(&f, pt)) ShowPage(IsFile(Join(CurrentGame(), L"shvi\\plugins\\trainer.asi")) ? kMods : kInstall);
            }
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        const int step = -GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * 80;
        int total = 0;
        if (g_ui.page == kMods) {
            ModLayout(&total);
            g_ui.modScroll = std::clamp(g_ui.modScroll + step, 0, std::max(0, total - (kModBottom - kModTop)));
        } else if (g_ui.page == kStore) {
            StoreLayout(&total);
            g_ui.storeScroll = std::clamp(g_ui.storeScroll + step, 0, std::max(0, total - (kStoreBottom - kStoreTop)));
        } else return 0;
        RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return 0;
    }
    case WM_APP_HOSTREL: {
        std::unique_ptr<HostRelease> rel(reinterpret_cast<HostRelease*>(lp));
        const HostKind& h = kHosts[g_dl.host];
        const HostSource* src = SourceOf(h.id);
        if (!rel->error.empty() || !src) {
            PlayLog(F(L"Can't get %1: %2", T(h.label), rel->error));
            g_dl.active = false;
            RefreshPlay();
            return 0;
        }
        wchar_t mb[32];
        swprintf_s(mb, L"%.0f MB", static_cast<double>(rel->size) / 1048576.0);
        const std::wstring ask = F(L"Download %1 %2 (%3, %4) from github.com/%5?\n\nIt is checked against the SHA-256 GitHub publishes, unpacked into "
                                   L"%LOCALAPPDATA%\\Chiev VI\\hosts, and Chiev VI is put in it. It has no game files: you need your own game.",
                                   T(h.label), Widen(rel->tag), Widen(rel->name), mb, Widen(src->repo));
        if (MsgBox(wnd, ask, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            g_dl.active = false;
            RefreshPlay();
            return 0;
        }
        g_dl.rel = *rel;
        PlayLog(F(L"Downloading %1 (%2) ...", Widen(rel->name), mb));
        SetTimer(wnd, kDlTimer, 300, nullptr);
        RunThread(HostGetThread, nullptr);
        RefreshPlay();
        return 0;
    }
    case WM_APP_MODREL: {
        std::unique_ptr<HostRelease> rel(reinterpret_cast<HostRelease*>(lp));
        const StoreItem& it = kStoreItems[g_job.item];
        if (!rel->error.empty()) {
            g_ui.modNotice = F(L"Can't install %1: %2", it.name, rel->error);
            PlayLog(g_ui.modNotice);
            g_job.item = -1;
            RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            return 0;
        }
        wchar_t mb[32];
        swprintf_s(mb, L"%.1f MB", static_cast<double>(rel->size) / 1048576.0);
        std::wstring ask = F(L"Install %1 %2 by %3 into %4?", it.name, Widen(rel->tag), it.author, HostLabel(g_ui.host)) + L"\n\n" +
                           F(L"%1 (%2) from github.com/%3, checked against the SHA-256 GitHub publishes. Licence: %4.", Widen(rel->name), mb, Widen(it.repo), it.licence);
        const std::wstring recipe = Recipe(it.asset);
        if (recipe.rfind(L"run:", 0) == 0)
            ask += L"\n\n" + F(L"It has its own installer or program: Chiev VI unpacks it in %LOCALAPPDATA%\\Chiev VI\\apps and starts %1 (by %2). Follow its window from there.",
                                recipe.substr(4), it.author);
        else if (recipe == L"unpack")
            ask += L"\n\n" + std::wstring(T(L"Its files need setting up by hand: Chiev VI unpacks them in %LOCALAPPDATA%\\Chiev VI\\apps and opens the folder and its guide."));
        if (it.cat == 0)
            ask += L"\n\n" + std::wstring(T(L"It's a mod menu. Mod menus use the same keys (F4 for most) and draw over the game, so only one can be on: "
                                             L"the other menus (the Chiev VI menu too) will be switched off. Switch back any time in My Mods."));
        if (!wcscmp(it.name, L"Kerosene") && IsFile(Join(Parent(g_job.exe), L"vise_core.dll")))
            ask += L"\n\n" + std::wstring(T(L"Kerosene puts its own loader (xinput1_4.dll) where VISE's is, so Modmee and VISE plugins stop loading "
                                             L"while it's there. VISE's file is kept as xinput1_4.dll.chiev-backup."));
        if (MsgBox(wnd, ask, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            g_job.item = -1;
            RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            return 0;
        }
        g_job.rel = *rel;
        g_job.got = 0;
        PlayLog(F(L"Downloading %1 (%2) ...", it.name, mb));
        SetTimer(wnd, kDlTimer, 300, nullptr);
        RunThread(ModGetThread, nullptr);
        return 0;
    }
    case WM_APP_MODDONE: {
        std::unique_ptr<ModDone> d(reinterpret_cast<ModDone*>(lp));
        KillTimer(wnd, kDlTimer);
        const StoreItem& it = kStoreItems[g_job.item];
        if (d->placed.empty()) g_ui.modNotice = F(L"Can't install %1: %2", it.name, d->error);
        else if (!d->open.empty()) {
            IniSet(L"store", it.name, Widen(g_job.rel.tag));
            SaveStoreList(it.name, {IsDir(d->open) ? d->open : Parent(d->open)});
            g_ui.modNotice = F(L"%1 %2 is in %3.", it.name, Widen(g_job.rel.tag), IsDir(d->open) ? d->open : Parent(d->open));
            ShellExecuteW(wnd, L"open", d->open.c_str(), nullptr, IsDir(d->open) ? nullptr : Parent(d->open).c_str(), SW_SHOWNORMAL);
        } else {
            IniSet(L"store", it.name, Widen(g_job.rel.tag));
            SaveStoreList(it.name, d->placed);
            g_ui.modNotice = F(L"%1 %2 is installed (%3 files).", it.name, Widen(g_job.rel.tag), std::to_wstring(d->placed.size()));
            RefreshMods();
            if (it.cat == 0)  // the new menu stays on, the others go off
                for (const Mod& m : g_ui.mods) {
                    bool mine = false;
                    for (const auto& f : d->placed) mine = mine || Lower(f) == Lower(m.path);
                    if (!mine && IsModMenu(m) && !IsOff(g_ui.cur, m.path)) {
                        SetOff(g_ui.cur, m.path, true);
                        g_ui.modNotice += L" " + F(L"%1 is now off (one menu at a time).", m.name);
                    }
                }
            SaveProfile(g_ui.cur);
        }
        PlayLog(g_ui.modNotice);
        g_job.item = -1;
        RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return 0;
    }
    case WM_APP_PREVIEW: {
        const std::size_t i = wp;
        if (i >= g_ui.previews.size() || g_ui.previews[i]) return 0;
        std::unique_ptr<Gdiplus::Bitmap> b(Gdiplus::Bitmap::FromFile(PreviewFile(i).c_str()));
        if (!b || b->GetLastStatus() != Gdiplus::Ok || !b->GetWidth() || !b->GetHeight()) return 0;
        const float W = Sf(kStoreCardW), H = Sf(kStoreBanner);
        const float pw = static_cast<float>(b->GetWidth()), ph = static_cast<float>(b->GetHeight());
        const float k = std::max(W / pw, H / ph);
        auto* fit = new Gdiplus::Bitmap(static_cast<INT>(W), static_cast<INT>(H), PixelFormat32bppARGB);
        {
            Gdiplus::Graphics g(fit);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
            g.DrawImage(b.get(), (W - pw * k) / 2, (H - ph * k) / 2, pw * k, ph * k);
        }
        g_ui.previews[i] = fit;
        if (g_ui.page == kStore) RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return 0;
    }
    case WM_TIMER:
        if (wp == kUpdTimer) {
            if (IniGet(L"launcher", L"check_at_start", L"1") == L"1" && !g_ui.run.proc) StartUpdateCheck();
            return 0;
        }
        if (wp == kDlTimer && g_ui.page == kPlay) RefreshPlay();
        if (wp == kDlTimer && g_ui.page == kStore && g_job.item >= 0) RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        return 0;
    case WM_APP_HOSTCHECK: {
        std::unique_ptr<HostRelease> rel(reinterpret_cast<HostRelease*>(lp));
        const int h = static_cast<int>(wp);
        if (g_ui.checking > 0) --g_ui.checking;
        const std::wstring label = HostLabel(h);
        if (rel->tag.empty()) {
            PlayLog(F(L"Could not check %1: %2", label, rel->error.empty() ? std::wstring(T(L"no answer")) : rel->error));
        } else {
            // The newest installed version whose number is known; builds with no number in their name can't be compared.
            std::string best;
            for (const auto& bd : HostBuilds(h))
                if (!bd.version.empty() && (best.empty() || NewerVersion(Narrow(bd.version), best))) best = Narrow(bd.version);
            g_ui.newer[h].clear();
            if ((best.empty() || NewerVersion(rel->tag, best)) && !rel->url.empty()) {
                g_ui.newer[h] = rel->tag;
                g_ui.checkFound.push_back(label + L" " + Widen(rel->tag) + (best.empty() ? L"" : L" " + F(L"(you have %1)", Widen(best))));
            }
            if (h == g_ui.host)
                SetUpdNote(g_ui.newer[h].empty() ? F(L"Up to date: %1 is the newest %2 release.", Widen(rel->tag), label) + (best.empty() ? L"" : L" " + F(L"You have %1.", Widen(best)))
                                                 : (best.empty() ? F(L"%1 %2 is out. Press Get it, or pick it in the Version menu on the Play page.", label, Widen(rel->tag))
                                                                 : F(L"%1 %2 is out (newest here: %3). Press Get it, or pick it in the Version menu on the Play page.", label, Widen(rel->tag), Widen(best))),
                           g_ui.newer[h].empty() ? kGreen : kOrange);
        }
        if (!g_ui.checking) {
            EnableWindow(GetDlgItem(wnd, IDC_HOSTUPD), TRUE);
            if (g_ui.checkFound.empty()) PlayLog(T(L"Everything is up to date."));
            else {
                PlayLog(F(L"New versions: %1. Pick them in the Version menu.", [] { std::wstring j; for (const auto& x : g_ui.checkFound) j += (j.empty() ? L"" : L", ") + x; return j; }()));
                if (!g_ui.run.proc && !Installer::GameRunning())  // no pop-up over the game: the log line above says it
                    MsgBox(wnd, F(L"New versions are out:\n\n%1\n\nPick a host, then Get it from the Version menu on the Play page.", JoinList(g_ui.checkFound, L'\n')),
                           MB_OK | MB_ICONINFORMATION);
            }
            FillHostBuilds();
        }
        FillVersionPicker();
        for (int i = 0; i < kHostCount; ++i) InvalidateRect(GetDlgItem(wnd, IDC_HOSTBTN + i), nullptr, FALSE);
        RefreshPlay();
        return 0;
    }
    case WM_APP_HOSTDONE: {
        std::unique_ptr<HostDone> done(reinterpret_cast<HostDone*>(lp));
        KillTimer(wnd, kDlTimer);
        g_dl.active = false;
        const HostKind& h = kHosts[g_dl.host];
        if (done->exe.empty()) {
            PlayLog(F(L"Download of %1 stopped: %2", T(h.label), done->error));
            if (g_dl.host == g_ui.host) SetUpdNote(F(L"Download stopped: %1", done->error), kCoral);
        }
        else {
            // The version played until now: this host's, else the host picked (mods made for Chiev's SDK run on each).
            std::wstring before = HostExe(h.id);
            if (before.empty() || !IsFile(before)) before = CurrentHostExe();
            SetHostExe(h.id, done->exe);
            g_ui.newer[g_dl.host].clear();
            if (g_dl.host == g_ui.host) SetUpdNote(F(L"%1 %2 is installed and picked. Your other versions stay in the list.", T(h.label), Widen(g_dl.rel.tag)), kGreen);
            PlayLog(F(L"%1 %2 is ready: %3", T(h.label), Widen(g_dl.rel.tag), done->exe));
            if (done->fetchedAgility) PlayLog(T(L"Microsoft's D3D12 runtime (D3D12Core.dll), which it needs, is in it too."));
            else if (!done->agility.empty()) PlayLog(F(L"It needs Microsoft's D3D12 runtime, but %1. PLAY tries again.", done->agility));
            const std::wstring game = CurrentGame();
            if (IsGameDir(game)) {
                SetWindowTextW(g_ui.log, L"");
                g_ui.ins.modmee = true;
                if (g_ui.ins.Install(game, done->exe)) {
                    RememberMenu();
                    PlayLog(T(L"Chiev VI is in it. Press PLAY."));
                }
                else PlayLog(T(L"Chiev VI couldn't be put in it: the Install page says why."));
            } else PlayLog(T(L"Pick your game folder on the Install page, then press Install there."));
            AskCarryMods(before, done->exe, T(h.label) + (L" " + Widen(g_dl.rel.tag)));
        }
        ProfileToUi();
        return 0;
    }
    case WM_APP_APPCHECK: {
        std::unique_ptr<AppCheck> c(reinterpret_cast<AppCheck*>(lp));
        g_appChecking = false;
        // the launcher: the same question as its Check for updates button; No means not again for that version
        // While the game runs nothing pops up (it would take the game's focus): the log says it, the next check asks.
        const bool playing = g_ui.run.proc || Installer::GameRunning();
        if (c->launcher.error.empty() && c->launcher.newer && IniGet(L"launcher", L"auto_install") == L"1") {
            if (playing || g_prep.active || g_dl.active || g_keys.wnd) {
                PlayLog(F(L"Chiev Launcher %1 is out: it installs itself when the game is closed.", Widen(c->launcher.version)));
            } else {
                PlayLog(F(L"Chiev Launcher %1 is out: installing it (Settings: Install launcher updates by itself) ...", Widen(c->launcher.version)));
                auto* f = new Fetch;
                f->rel = c->launcher;
                RunThread(FetchThread, f);
            }
        } else if (c->launcher.error.empty() && c->launcher.newer && playing) {
            PlayLog(F(L"Chiev Launcher %1 is out (you have %2). Check for updates on the Install page installs it.", Widen(c->launcher.version), CHIEV_VERSION_W));
        } else if (c->launcher.error.empty() && c->launcher.newer) {
            if (IniGet(L"launcher", L"skip") != Widen(c->launcher.version)) {
                PlayLog(F(L"Chiev Launcher %1 is out (you have %2).", Widen(c->launcher.version), CHIEV_VERSION_W));
                IniSet(L"launcher", L"skip", Widen(c->launcher.version));  // asked once; Yes replaces this launcher anyway
                PostMessageW(wnd, WM_APP_RELEASE, 0, reinterpret_cast<LPARAM>(new Release(c->launcher)));
            }
        } else if (!c->launcher.error.empty()) PlayLog(F(L"Could not check for a new launcher: %1", c->launcher.error));
        // the menu in the game
        const std::wstring game = CurrentGame(), have = InstalledMenu();
        if (c->menu.error.empty() && IsGameDir(game) && IsFile(Join(game, L"shvi\\plugins\\trainer.asi")) &&
            (have.empty() || NewerVersion(c->menu.tag, Narrow(have))) && IniGet(L"menu", L"skip") != Widen(c->menu.tag) && !playing) {
            const std::wstring tag = Widen(c->menu.tag);
            const std::wstring out = have.empty() ? F(L"Chiev VI menu %1 is out.", tag) : F(L"Chiev VI menu %1 is out (you have %2).", tag, have);
            PlayLog(out);
            const std::wstring q = out + L"\n\n" + T(L"Update the menu in your game now? It's checked against the SHA-256 GitHub publishes.");
            if (MsgBox(wnd, q, MB_YESNO | MB_ICONQUESTION) != IDYES) {
                IniSet(L"menu", L"skip", tag);
                PlayLog(T(L"Menu update skipped. The Install page's Install button puts it in whenever you want."));
            } else if (Installer::GameRunning()) {
                PlayLog(T(L"Close the game first, then press Install on the Install page to update the menu."));
            } else {
                HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
                g_ui.ins.modmee = SendMessageW(GetDlgItem(wnd, IDC_MODMEE), BM_GETCHECK, 0, 0) == BST_CHECKED;
                const bool ok = g_ui.ins.Install(game, CurrentHostExe());
                SetCursor(old);
                if (ok) {
                    RememberMenu();
                    PlayLog(F(L"Chiev VI menu %1 is in your game. Press PLAY.", g_menuVersion));
                } else PlayLog(T(L"The menu update stopped: the Install page says why."));
            }
        }
        return 0;
    }
    case WM_APP_PREP:
        g_prep.done = static_cast<unsigned>(wp);
        g_prep.total = static_cast<unsigned>(lp);
        RefreshPlay();
        return 0;
    case WM_APP_PREPDONE: {
        std::unique_ptr<std::wstring> err(reinterpret_cast<std::wstring*>(lp));
        const int code = static_cast<int>(wp);
        const bool cancelled = g_prep.cancel;
        g_prep.active = false;
        const std::wstring who = g_prep.host >= 0 ? HostLabel(g_prep.host) : L"";
        if (!err->empty()) PlayLog(F(L"Prepare shaders: %1", *err));
        else if (g_prep.unknown) PlayLog(F(L"%1 has no Prepare shaders of its own: it builds them while you play, the first time each is needed.", who));
        else if (cancelled) PlayLog(T(L"Stopped. The shaders prepared so far are kept; press Prepare shaders again to go on."));
        else if (code == 0) PlayLog(F(L"Shaders of %1 ready (%2). The game starts without stopping to build them.", who, std::to_wstring(g_prep.total)));
        else PlayLog(F(L"Prepare shaders stopped with code %1: %2 (see chiev-prepare.log beside the host).", std::to_wstring(code), Widen(g_prep.lastLine)));
        RefreshPlay();
        return 0;
    }
    case WM_APP_AGILITY: {
        std::unique_ptr<std::wstring> res(reinterpret_cast<std::wstring*>(lp));
        g_agilityBusy = false;
        if (res->empty()) {
            PlayLog(T(L"Microsoft's D3D12 runtime is in. Starting ..."));
            Play();
        } else PlayLog(F(L"Couldn't start: %1.", *res));
        return 0;
    }
    case WM_APP_EXITED:
        GameExited(static_cast<DWORD>(wp));
        return 0;
    case WM_APP_RELEASE: {
        std::unique_ptr<Release> rel(reinterpret_cast<Release*>(lp));
        if (!rel->error.empty()) {
            AppendLog(Kind::Error, F(L"Could not check for updates: %1", rel->error), nullptr);
            EnableWindow(GetDlgItem(wnd, IDC_UPDATE), TRUE);
            return 0;
        }
        if (!rel->newer) {
            AppendLog(Kind::Ok, F(L"You have the latest version (%1; GitHub's latest is %2).", CHIEV_VERSION_W, Widen(rel->version)), nullptr);
            EnableWindow(GetDlgItem(wnd, IDC_UPDATE), TRUE);
            return 0;
        }
        AppendLog(Kind::Note, F(L"Chiev Launcher %1 is out (you have %2).", Widen(rel->version), CHIEV_VERSION_W), nullptr);
        const std::wstring ask = F(L"Chiev Launcher %1 is out (you have %2).", Widen(rel->version), CHIEV_VERSION_W) + L"\n\n" +
                                 T(L"Download it from GitHub and restart this launcher with it?\nThe file is checked against the SHA-256 published with the release.");
        if (MsgBox(wnd, ask, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            EnableWindow(GetDlgItem(wnd, IDC_UPDATE), TRUE);
            return 0;
        }
        AppendLog(Kind::Info, F(L"Downloading %1 ...", L"Chiev-Launcher.exe " + Widen(rel->version)), nullptr);
        auto* f = new Fetch;
        f->rel = *rel;
        RunThread(FetchThread, f);
        return 0;
    }
    case WM_APP_FETCHED: {
        std::unique_ptr<Fetch> f(reinterpret_cast<Fetch*>(lp));
        EnableWindow(GetDlgItem(wnd, IDC_UPDATE), TRUE);
        if (!f->ok) {
            AppendLog(Kind::Error, F(L"Update stopped: %1", f->error), nullptr);
            return 0;
        }
        AppendLog(Kind::Ok, T(L"Downloaded; its SHA-256 matches the release."), nullptr);
        std::wstring err;
        const std::wstring exe = PlaceSetup(f->bytes, f->rel.version, &err);
        if (exe.empty()) {
            AppendLog(Kind::Error, F(L"Update stopped: %1", err), nullptr);
            return 0;
        }
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", exe.c_str(), L"--updated", nullptr, SW_SHOWNORMAL)) <= 32) {
            AppendLog(Kind::Error, F(L"The new launcher is saved but could not start: open it yourself: %1", exe), nullptr);
            return 0;
        }
        DestroyWindow(wnd);
        return 0;
    }
    case WM_APP_SEARCH: {
        HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        // What the last install used comes first; then a search for the game. larp is never guessed: the user picks it.
        const std::wstring knownGame = g_ui.ins.KnownGame();
        const std::wstring knownLarp = g_ui.ins.KnownLarp(knownGame);
        std::vector<std::wstring> dirs = g_ui.ins.FindGameDirs(knownLarp);
        if (IsGameDir(knownGame)) {
            dirs.erase(std::remove_if(dirs.begin(), dirs.end(), [&](const std::wstring& d) { return Lower(d) == Lower(knownGame); }), dirs.end());
            dirs.insert(dirs.begin(), knownGame);
        }
        for (const auto& d : dirs) SendMessageW(g_ui.game, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(d.c_str()));
        if (!dirs.empty()) SendMessageW(g_ui.game, CB_SETCURSEL, 0, 0);
        if (IsFile(knownLarp)) SetWindowTextW(g_ui.larp, knownLarp.c_str());
        SetCursor(old);
        UpdateStatus();
        if (dirs.size() > 1 && g_ui.gameOk) SetWindowTextW(g_ui.status, (std::wstring(L"\x2714  ") + T(L"Found more than one game folder: check the one above (click the arrow to change it).")).c_str());
        // The profile used last time.
        const auto names = ProfileNames();
        std::wstring last = IniGet(L"launcher", L"last");
        if (std::find(names.begin(), names.end(), last) == names.end()) last = names.front();
        g_ui.cur = LoadProfile(last);
        FillProfiles();
        ProfileToUi();
        g_ui.sixmTab = IniGet(L"launcher", L"tab") == L"sixm";  // the tab used last time
        const std::wstring game = CurrentGame();
        const bool installed = IsGameDir(game) && (IsFile(Join(game, L"shvi\\plugins\\trainer.asi")) || IsFile(Join(game, L"shvi\\plugins\\trainer.asi.off")));
        if (!g_ui.updated) ShowPage(installed ? kPlay : kInstall);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HWND c = reinterpret_cast<HWND>(lp);
        HDC dc = reinterpret_cast<HDC>(wp);
        if (c == g_ui.log || c == g_ui.playLog || c == g_ui.saveList || c == g_ui.bgPath) {
            SetTextColor(dc, kText);
            SetBkColor(dc, kField);
            return reinterpret_cast<LRESULT>(g_ui.fieldBrush);
        }
        SetBkMode(dc, TRANSPARENT);
        SetBkColor(dc, kBg);
        POINT pt{0, 0};
        MapWindowPoints(c, wnd, &pt, 1);
        SetBrushOrgEx(dc, -pt.x, -pt.y, nullptr);
        COLORREF col = kText;
        if (c == g_ui.status) col = g_ui.gameOk ? kCyan : kCoral;
        else if (c == g_ui.larpStatus) col = g_ui.larpOk ? kCyan : kCoral;
        else if (c == g_ui.budgetNote) col = g_ui.budgetOver ? kCoral : kDim;
        else if (c == g_ui.saveMsg) col = g_ui.saveOk ? kCyan : kCoral;
        else if (c == g_ui.gameNote) col = kDim;
        else if (c == g_ui.hostUpdNote) col = g_ui.updColor;
        SetTextColor(dc, col);
        return reinterpret_cast<LRESULT>(g_ui.glassBrush ? g_ui.glassBrush : g_ui.bgBrush);
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, kText);
        SetBkColor(dc, kField);
        return reinterpret_cast<LRESULT>(g_ui.fieldBrush);
    }
    case WM_NOTIFY: {
        const auto* h = reinterpret_cast<const NMHDR*>(lp);
        if (h->idFrom == IDC_MODLIST && h->code == LVN_ITEMCHANGED && !g_ui.filling) {
            const auto* v = reinterpret_cast<const NMLISTVIEW*>(lp);
            if ((v->uChanged & LVIF_STATE) && ((v->uNewState ^ v->uOldState) & LVIS_STATEIMAGEMASK) && v->iItem >= 0 &&
                v->iItem < static_cast<int>(g_ui.mods.size())) {
                const bool on = ListView_GetCheckState(g_ui.modList, v->iItem) != 0;
                SetOff(g_ui.cur, g_ui.mods[static_cast<std::size_t>(v->iItem)].path, !on);
                SaveProfile(g_ui.cur);
            }
        }
        break;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        const int code = HIWORD(wp);
        if (id >= IDC_SEL && id < IDC_SEL + kPickers) {
            OpenPicker(id - IDC_SEL);
        } else if (id >= IDC_NAV && id < IDC_NAV + kNavCount) {
            const int n = id - IDC_NAV;
            if (n <= 1) PickPlayTab(n == 1);
            else ShowPage(kNavPage[n]);
        } else if (id == IDC_LOGBAR) {
            ShowPage(kLog);
        } else if (id >= IDC_HOSTBTN && id < IDC_HOSTBTN + kHostCount) {
            g_ui.host = id - IDC_HOSTBTN;
            g_ui.cur.host = kHosts[g_ui.host].id;
            SaveProfile(g_ui.cur);
            ProfileToUi();
        } else if (id == IDC_PLAY) {
            PlayAs(g_ui.sixmTab);
        } else if (id == IDC_HAVEIT) {
            ShowPage(kSettings);
            SetFocus(g_ui.hostExe);
        } else if (id == IDC_DOWNLOAD || id == IDC_HOSTGET) {
            if (!g_dl.active) {
                g_dl.active = true;
                g_dl.host = g_ui.host;
                g_dl.got = 0;
                g_dl.rel = HostRelease{};
                PlayLog(F(L"Asking GitHub for the latest %1 release ...", HostLabel(g_ui.host)));
                RunThread(HostRelThread, nullptr);
                ShowWindow(GetDlgItem(wnd, IDC_HOSTGET), SW_HIDE);
                if (id == IDC_HOSTGET) SetUpdNote(T(L"Downloading: the log bar at the bottom shows how far it is."), kCyan);
                RefreshPlay();
            }
        } else if (id == IDC_HOSTUPD) {
            StartUpdateCheck();
        } else if (id == IDC_LANG && code == CBN_SELCHANGE) {
            const LRESULT i = SendMessageW(g_ui.langPick, CB_GETCURSEL, 0, 0);
            if (i >= 0 && i < kLanguageCount && i != g_lang) {
                IniSet(L"launcher", L"language", kLanguages[i].code);
                ApplyLanguage(static_cast<int>(i));
            }
        } else if (id == IDC_AUTOUPD && code == BN_CLICKED) {
            const bool on = SendMessageW(GetDlgItem(wnd, IDC_AUTOUPD), BM_GETCHECK, 0, 0) == BST_CHECKED;
            IniSet(L"launcher", L"auto_install", on ? L"1" : L"0");
            if (on && IniGet(L"launcher", L"check_at_start", L"1") != L"1") {
                IniSet(L"launcher", L"check_at_start", L"1");  // it needs the check to find them
                SendMessageW(GetDlgItem(wnd, IDC_AUTOCHECK), BM_SETCHECK, BST_CHECKED, 0);
            }
        } else if (id == IDC_AUTOCHECK && code == BN_CLICKED) {
            IniSet(L"launcher", L"check_at_start", SendMessageW(GetDlgItem(wnd, IDC_AUTOCHECK), BM_GETCHECK, 0, 0) == BST_CHECKED ? L"1" : L"0");
        } else if (id == IDC_HOSTVER && code == CBN_SELCHANGE && !g_ui.filling) {
            const LRESULT i = SendMessageW(g_ui.hostVer, CB_GETCURSEL, 0, 0);
            if (i >= 0 && static_cast<std::size_t>(i) < g_builds.size()) {
                const HostBuild b = g_builds[static_cast<std::size_t>(i)];
                SetHostExe(kHosts[g_ui.host].id, b.exe);
                g_ui.filling = true;
                SetWindowTextW(g_ui.hostExe, b.exe.c_str());
                g_ui.filling = false;
                PlayLog(F(L"%1 now starts %2: %3", HostLabel(g_ui.host), b.label.substr(0, b.label.find(L"  (")), b.exe));
                RefreshMods();
                RefreshPlay();
                InvalidateRect(GetDlgItem(wnd, IDC_HOSTBTN + g_ui.host), nullptr, FALSE);
            }
        } else if (id == IDC_STOP) {
            if (g_ui.run.proc && MsgBox(wnd, T(L"Close the game now? Anything not saved in the game is lost."), MB_YESNO | MB_ICONWARNING) == IDYES)
                TerminateProcess(g_ui.run.proc, 1);
        } else if (id == IDC_GOSETTINGS) {
            ShowPage(kSettings);
        } else if (id == IDC_PROFILE && code == CBN_SELCHANGE && !g_ui.filling) {
            g_ui.cur = LoadProfile(ComboText(g_ui.profile));
            IniSet(L"launcher", L"last", g_ui.cur.name);
            ProfileToUi();
        } else if ((id == IDC_CONSOLE || id == IDC_UPSCALE || id == IDC_DISPLAY) && code == CBN_SELCHANGE && !g_ui.filling) {
            SaveCurrent();
        } else if (id == IDC_RES && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE) && !g_ui.filling) {
            if (code == CBN_SELCHANGE) {
                const LRESULT i = SendMessageW(g_ui.res, CB_GETCURSEL, 0, 0);
                wchar_t buf[64] = {};
                if (i != CB_ERR) SendMessageW(g_ui.res, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(buf));
                g_ui.filling = true;
                SetWindowTextW(g_ui.res, buf);
                g_ui.filling = false;
            }
            SaveCurrent();
        } else if ((id == IDC_BUDGET || id == IDC_EXTRA) && code == EN_CHANGE && !g_ui.filling) {
            if (id == IDC_BUDGET) UpdateBudgetNote();
            SaveCurrent();
        } else if (id == IDC_EXPER && code == BN_CLICKED) {
            SaveCurrent();
        } else if (id == IDC_HDR && code == BN_CLICKED) {
            SaveCurrent();
            EnableWindow(g_ui.paper, g_ui.cur.s.hdr);
            EnableWindow(g_ui.nits, g_ui.cur.s.hdr);
        } else if ((id == IDC_PAPER || id == IDC_NITS) && code == EN_CHANGE && !g_ui.filling) {
            SaveCurrent();
        } else if (id == IDC_HOSTEXE && code == EN_CHANGE && !g_ui.filling) {
            SetHostExe(kHosts[g_ui.host].id, Text(g_ui.hostExe));
            if (const std::wstring exe = ResolveLarp(Text(g_ui.hostExe)); !exe.empty()) {
                RememberHostBuild(kHosts[g_ui.host].id, exe);
                FillHostBuilds();
            }
            RefreshMods();
            RefreshPlay();
            InvalidateRect(GetDlgItem(wnd, IDC_HOSTBTN + g_ui.host), nullptr, FALSE);
        } else if (id == IDC_HOSTPICK) {
            const std::wstring p = PickPath(PickKind::Host, F(L"Pick the program of %1", HostLabel(g_ui.host)).c_str());
            if (!p.empty()) SetWindowTextW(g_ui.hostExe, p.c_str());
        } else if (id == IDC_PNEW) {
            const std::wstring name = CleanDir(RawText(g_ui.pname));
            const auto names = ProfileNames();
            bool taken = false;
            for (const auto& n : names) taken = taken || Lower(n) == Lower(name);
            if (name.empty() || name.find_first_of(L"|[]=") != std::wstring::npos)
                MsgBox(wnd, F(L"Type a name for the new profile first (no %1).", L"| [ ] =").c_str(), MB_OK | MB_ICONINFORMATION);
            else if (taken) MsgBox(wnd, T(L"There is already a profile with that name."), MB_OK | MB_ICONINFORMATION);
            else {
                UiToProfile();
                g_ui.cur.name = name;
                SaveProfile(g_ui.cur);
                FillProfiles();
                PlayLog(F(L"New profile: %1 (a copy of the settings you had).", name));
            }
        } else if (id == IDC_PDELETE) {
            if (ProfileNames().size() < 2) MsgBox(wnd, T(L"This is the only profile: it can't be deleted."), MB_OK | MB_ICONINFORMATION);
            else if (MsgBox(wnd, F(L"Delete the profile %1?", g_ui.cur.name), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                DeleteProfile(g_ui.cur.name);
                g_ui.cur = LoadProfile(ProfileNames().front());
                IniSet(L"launcher", L"last", g_ui.cur.name);
                FillProfiles();
                ProfileToUi();
            }
        } else if (id == IDC_BGPICK) {
            const std::wstring p = PickPath(PickKind::Picture, N(L"Pick a picture for the Play page"));
            if (!p.empty()) {
                IniSet(L"launcher", L"picture", p);
                SetWindowTextW(g_ui.bgPath, p.c_str());
                LoadPicture();
            }
        } else if (id == IDC_BGCLEAR) {
            IniSet(L"launcher", L"picture", L"");
            SetWindowTextW(g_ui.bgPath, L"");
            LoadPicture();
        } else if (id == IDC_PREP) {
            StartPrep();
        } else if (id == IDC_KEYS) {
            OpenKeys();
        } else if (id == IDC_MREFRESH) {
            RefreshMods();
        } else if (id == IDC_MALLON) {
            g_ui.cur.off.clear();
            SaveProfile(g_ui.cur);
            RefreshMods();
        } else if (id == IDC_MOPEN) {
            const int i = -1;
            const std::wstring dir = i >= 0 && i < static_cast<int>(g_ui.mods.size()) ? g_ui.mods[static_cast<std::size_t>(i)].where : Parent(CurrentHostExe());
            if (!dir.empty()) ShellExecuteW(wnd, L"explore", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == IDC_BACKUP) {
            if (Installer::GameRunning()) SaveMsg(false, T(L"Close the game first, so no save is half written while it is copied."));
            else {
                int failed = 0;
                const std::wstring dest = BackupSaves(&failed);
                if (dest.empty()) SaveMsg(false, T(L"No saves found to back up."));
                else SaveMsg(failed == 0, F(L"Backed up to %1", dest) + (failed ? L" " + F(L"(%1 files could not be copied)", std::to_wstring(failed)) : L""));
                RefreshSaves();
            }
        } else if (id == IDC_SOPEN) {
            MakeDirs(BackupRoot());
            ShellExecuteW(wnd, L"explore", BackupRoot().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == IDC_RESTORE) {
            const std::wstring name = ComboText(g_ui.backups);
            if (name.empty()) SaveMsg(false, T(L"There is no backup yet."));
            else if (Installer::GameRunning()) SaveMsg(false, T(L"Close the game first."));
            else if (MsgBox(wnd, F(L"Put the saves from the backup of %1 back?\n\nThe saves you have now are backed up first, so you can undo this.", name),
                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
                int failedNow = 0;
                const std::wstring before = BackupSaves(&failedNow);
                const int failed = RestoreSaves(Join(BackupRoot(), name));
                if (failed < 0) SaveMsg(false, T(L"That backup has no list of where its saves came from (from.txt): nothing was changed."));
                else SaveMsg(failed == 0, F(L"Saves from %1 are back.", name) + (before.empty() ? L"" : L" " + F(L"The ones you had are in %1", before)) +
                                              (failed ? L" " + F(L"(%1 files could not be copied)", std::to_wstring(failed)) : L""));
                RefreshSaves();
            }
        } else if (id == IDC_GAME && (code == CBN_EDITCHANGE || code == CBN_SELCHANGE)) {
            if (code == CBN_SELCHANGE) {
                const LRESULT i = SendMessageW(g_ui.game, CB_GETCURSEL, 0, 0);
                if (i != CB_ERR) {
                    wchar_t buf[MAX_PATH * 2] = {};
                    SendMessageW(g_ui.game, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(buf));
                    SetWindowTextW(g_ui.game, buf);
                }
            }
            UpdateStatus();
        } else if (id == IDC_LARP && code == EN_CHANGE) {
            UpdateStatus();
        } else if (id == IDC_BROWSE) {
            const std::wstring p = PickPath(PickKind::Folder, N(L"Pick your GTA VI folder (the one with game_scarlett_master.exe in it)"));
            if (!p.empty()) SetWindowTextW(g_ui.game, p.c_str());
            UpdateStatus();
        } else if (id == IDC_LARPEXE) {
            const std::wstring p = PickPath(PickKind::Host, N(L"Pick your larp.exe"));
            if (!p.empty()) SetWindowTextW(g_ui.larp, p.c_str());
        } else if (id == IDC_LARPDIR) {
            const std::wstring p = PickPath(PickKind::Folder, N(L"Pick your larp folder (the release's Larp folder, or your larp source build)"));
            if (!p.empty()) SetWindowTextW(g_ui.larp, p.c_str());
        } else if (id == IDC_INSTALL) {
            SetWindowTextW(g_ui.log, L"");
            HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
            g_ui.ins.modmee = SendMessageW(GetDlgItem(wnd, IDC_MODMEE), BM_GETCHECK, 0, 0) == BST_CHECKED;
            const bool ok = g_ui.ins.Install(Text(g_ui.game), Text(g_ui.larp));
            if (ok) RememberMenu();
            SetCursor(old);
            if (ok && HostExe(L"larp").empty()) SetHostExe(L"larp", ResolveLarp(Text(g_ui.larp)));
            ProfileToUi();
            if (ok)
                MsgBox(wnd,
                       T(L"Chiev VI is installed!\n\n1. Go to PLAY and press PLAY (or start larp the way you always do).\n2. Load your story save.\n"
                         L"3. Press F4 (controller: RB + D-pad left) for the menu.\n\nNot working? Start the game once, then come back "
                         L"here and press Check."),
                       MB_OK | MB_ICONINFORMATION);
            else MsgBox(wnd, F(L"Something went wrong: read the lines marked %1 in the box below.", L"\x2716"), MB_OK | MB_ICONWARNING);
        } else if (id == IDC_UNINSTALL) {
            if (MsgBox(wnd, T(L"Take Chiev VI out? Your settings and logs are kept."), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                SetWindowTextW(g_ui.log, L"");
                g_ui.ins.Uninstall(Text(g_ui.game), Text(g_ui.larp));
            }
        } else if (id == IDC_CHECK) {
            SetWindowTextW(g_ui.log, L"");
            std::wstring g = Text(g_ui.game);
            if (!IsGameDir(g)) g = g_ui.ins.KnownGame();
            g_ui.ins.Check(g, Text(g_ui.larp));
        } else if (id == IDC_UPDATE) {
            EnableWindow(GetDlgItem(wnd, IDC_UPDATE), FALSE);
            AppendLog(Kind::Head, T(L"Asking GitHub for the latest Chiev Launcher release ..."), nullptr);
            RunThread(CheckThread, wnd);
        }
        return 0;
    }
    case WM_CLOSE:
        if (g_ui.run.proc)
            MsgBox(wnd, T(L"The game keeps running after this launcher closes."), MB_OK | MB_ICONINFORMATION);
        DestroyWindow(wnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(wnd, msg, wp, lp);
}

int RunWindow(HINSTANCE inst, int show, bool updated) {
    g_ui.updated = updated;
    // What an update left: the old installer, renamed. It may still be closing, so try for a moment.
    const std::wstring old = SelfPath() + L".old";
    for (int i = 0; i < 20 && IsFile(old) && !DeleteFileW(old.c_str()); ++i) Sleep(100);
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icc);
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR gdip = 0;
    Gdiplus::GdiplusStartup(&gdip, &gsi, nullptr);
    g_ui.ins.Init(L"");
    {
        const int saved = LanguageIndex(IniGet(L"launcher", L"language"));
        SetLanguage(saved >= 0 ? saved : SystemLanguage());
    }
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_CHIEV));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"ChievViLauncher";
    RegisterClassExW(&wc);
    HDC dc = GetDC(nullptr);
    const int dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    RECT r{0, 0, MulDiv(kW, dpi, 96), MulDiv(kH, dpi, 96)};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRect(&r, style, FALSE);
    const int w = r.right - r.left, h = r.bottom - r.top;
    HWND wnd = CreateWindowExW(0, wc.lpszClassName, kTitle, style, std::max(0, (GetSystemMetrics(SM_CXSCREEN) - w) / 2),
                               std::max(0, (GetSystemMetrics(SM_CYSCREEN) - h) / 2), w, h, nullptr, nullptr, inst, nullptr);
    ShowWindow(wnd, show);
    UpdateWindow(wnd);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (IsDialogMessageW(wnd, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    delete g_ui.logo;
    delete g_ui.picture;
    g_ui.logo = g_ui.picture = nullptr;
    Gdiplus::GdiplusShutdown(gdip);
    return 0;
}
