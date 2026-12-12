// ------------------------------------------------------------------ welcome (included by window.inc)
// The first start: three steps in one small window (game folder, a host for this graphics card, the mod menu), each
// with the button that does it. Shown once, when no host is on this PC yet; "Done" (or closing it) does not show it again.
bool g_showWelcome = false;  // --welcome: the first-start window again
struct WelcomeUi {
    HWND wnd = nullptr;
    HWND status[3] = {};
    int host = -1;  // the host suggested for this card
} g_welcome;
enum { IDW_GAME = 1, IDW_HOST, IDW_MENU, IDW_DONE };

int SuggestedHost() { return HostIndex(g_gpuVendor == 0x1002 ? L"larpamd" : L"vodka"); }
bool AnyHostHere() {
    for (int h = 0; h < kHostCount; ++h)
        if (!HostBuilds(h).empty()) return true;
    return false;
}
void WelcomeRefresh() {
    if (!g_welcome.wnd) return;
    const std::wstring game = CurrentGame();
    SetWindowTextW(g_welcome.status[0], IsGameDir(game) ? F(L"\x2713 Found: %1", game).c_str() : T(L"Not found yet: pick the folder that has the game's program."));
    const bool hostHere = AnyHostHere();
    SetWindowTextW(g_welcome.status[1], hostHere ? T(L"\x2713 A host is on this PC.")
                                                 : F(L"Suggested for your card: %1 (the build for your card is picked for you).", HostLabel(g_welcome.host)).c_str());
    SetWindowTextW(g_welcome.status[2], IsGameDir(game) && IsFile(Join(game, L"shvi\\plugins\\trainer.asi"))
                                            ? T(L"\x2713 The Chiev VI menu is in your game: F4 opens it.")
                                            : T(L"Optional: the Chiev VI mod menu (F4 in the game). The Store has more mods."));
}
LRESULT CALLBACK WelcomeProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        auto leave = [&](int page) {
            IniSet(L"launcher", L"setup_done", L"1");
            DestroyWindow(wnd);
            if (page >= 0) ShowPage(static_cast<Page>(page));
        };
        if (id == IDW_GAME) leave(kInstall);
        else if (id == IDW_HOST) {
            const int h = g_welcome.host;
            leave(kPlay);
            SendMessageW(g_ui.wnd, WM_COMMAND, MAKEWPARAM(IDC_HOSTBTN + h, BN_CLICKED), 0);
            if (HostBuilds(h).empty()) SendMessageW(g_ui.wnd, WM_COMMAND, MAKEWPARAM(IDC_DOWNLOAD, BN_CLICKED), 0);
        } else if (id == IDW_MENU) leave(kInstall);
        else if (id == IDW_DONE || id == IDCANCEL) leave(-1);
        return 0;
    }
    case WM_CLOSE:
        IniSet(L"launcher", L"setup_done", L"1");
        DestroyWindow(wnd);
        return 0;
    case WM_DESTROY:
        g_welcome.wnd = nullptr;
        return 0;
    case WM_CTLCOLORSTATIC:
        SetTextColor(reinterpret_cast<HDC>(wp), RGB(0xE8, 0xE4, 0xF0));
        SetBkColor(reinterpret_cast<HDC>(wp), RGB(0x12, 0x0E, 0x1C));
        return reinterpret_cast<LRESULT>(g_ui.bgBrush);
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(wnd, &r);
        FillRect(reinterpret_cast<HDC>(wp), &r, g_ui.bgBrush);
        return 1;
    }
    }
    return DefWindowProcW(wnd, msg, wp, lp);
}
void OpenWelcome() {
    if (g_welcome.wnd) return;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)};
        wc.lpfnWndProc = WelcomeProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_CHIEV));
        wc.lpszClassName = L"ChievWelcome";
        RegisterClassExW(&wc);
        registered = true;
    }
    g_welcome = WelcomeUi{};
    g_welcome.host = SuggestedHost();
    const int w = g_ui.S(600), h = g_ui.S(420);
    RECT pr;
    GetWindowRect(g_ui.wnd, &pr);
    g_welcome.wnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"ChievWelcome", T(L"Welcome to Chiev Launcher"), WS_POPUP | WS_CAPTION | WS_SYSMENU,
                                    pr.left + ((pr.right - pr.left) - w) / 2, pr.top + ((pr.bottom - pr.top) - h) / 2, w, h, g_ui.wnd,
                                    nullptr, inst, nullptr);
    auto mk = [&](const wchar_t* cls, const std::wstring& text, DWORD style, int x, int y, int cw, int ch, int id, HFONT font) {
        HWND c = CreateWindowExW(0, cls, text.c_str(), WS_CHILD | WS_VISIBLE | style, g_ui.S(x), g_ui.S(y), g_ui.S(cw), g_ui.S(ch),
                                 g_welcome.wnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), inst, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return c;
    };
    mk(L"STATIC", T(L"Three steps and you can play. Each button does its step; you can come back to any of them later."), 0, 20, 14, 560, 40, -1, g_ui.font);
    const wchar_t* titles[3] = {N(L"1.  Your game folder"), N(L"2.  A host to run it"), N(L"3.  The mod menu")};
    const wchar_t* buttons[3] = {N(L"Pick it"), N(L"Get it"), N(L"Install page")};
    for (int i = 0; i < 3; ++i) {
        const int y = 66 + i * 92;
        mk(L"STATIC", T(titles[i]), 0, 20, y, 400, 22, -1, g_ui.bold);
        g_welcome.status[i] = mk(L"STATIC", L"", 0, 40, y + 26, 400, 44, -1, g_ui.font);
        mk(L"BUTTON", T(buttons[i]), BS_PUSHBUTTON | WS_TABSTOP, 450, y + 18, 130, 34, IDW_GAME + i, g_ui.font);
    }
    mk(L"BUTTON", T(L"Done"), BS_DEFPUSHBUTTON | WS_TABSTOP, 450, 340, 130, 34, IDW_DONE, g_ui.font);
    WelcomeRefresh();
    ShowWindow(g_welcome.wnd, SW_SHOW);
}
