// ------------------------------------------------------------------ keys (included by window.inc)
// Change the host's mouse and keyboard keys without opening a text file. Every larp-based host reads its keys from a
// small text file: VODKA from bindings.ini, larp (and builds made from it) from controls.ini. Each key line is
// "Name = Key, Key". This window lists those lines, lets the player press a new key or mouse button for one, and
// writes the file back with every other line (comments, settings) left as it was. A copy of the file as it was is
// kept beside it (.chiev-backup) the first time it is changed. VODKA reloads the file while the game runs.

// Key names the hosts read (larp mouse.rs / VODKA mnk.rs: vk_name and the names they accept).
struct KeyName {
    int vk;
    const wchar_t* name;
};
constexpr KeyName kKeyNames[] = {
    {1, L"Mouse1"},       {2, L"Mouse2"},      {4, L"Mouse3"},     {5, L"Mouse4"},        {6, L"Mouse5"},
    {8, L"Backspace"},    {9, L"Tab"},         {13, L"Enter"},     {16, L"Shift"},        {17, L"Ctrl"},
    {18, L"Alt"},         {0x14, L"CapsLock"}, {27, L"Esc"},       {32, L"Space"},        {0x21, L"PageUp"},
    {0x22, L"PageDown"},  {0x23, L"End"},      {0x24, L"Home"},    {37, L"Left"},         {38, L"Up"},
    {39, L"Right"},       {40, L"Down"},       {0x2D, L"Insert"},  {0x2E, L"Delete"},     {0x6A, L"NumMultiply"},
    {0x6B, L"NumAdd"},    {0x6D, L"NumSubtract"}, {0x6E, L"NumDecimal"}, {0x6F, L"NumDivide"}, {0xBA, L"Semicolon"},
    {0xBB, L"Equals"},    {0xBC, L"Comma"},    {0xBD, L"Minus"},   {0xBE, L"Period"},     {0xBF, L"Slash"},
    {0xC0, L"Grave"},     {0xDB, L"LBracket"}, {0xDC, L"Backslash"}, {0xDD, L"RBracket"}, {0xDE, L"Quote"},
};
std::wstring KeyNameOf(int vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::wstring(1, static_cast<wchar_t>(vk));
    if (vk >= 0x60 && vk <= 0x69) return L"Num" + std::to_wstring(vk - 0x60);
    if (vk >= 0x70 && vk <= 0x7B) return L"F" + std::to_wstring(vk - 0x6F);
    for (const KeyName& k : kKeyNames)
        if (k.vk == vk) return k.name;
    return L"";
}
std::wstring Upper(std::wstring s) {
    for (wchar_t& c : s) c = static_cast<wchar_t>(towupper(c));
    return s;
}
std::wstring TrimWs(const std::wstring& s) {
    const std::size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    return s.substr(a, s.find_last_not_of(L" \t\r\n") - a + 1);
}
// A name the hosts accept as a key (any case, with their other spellings).
bool IsKeyWord(const std::wstring& w) {
    const std::wstring u = Upper(TrimWs(w));
    if (u.empty()) return false;
    if (u == L"NONE" || u == L"WHEELUP" || u == L"WHEELDOWN") return true;
    if (u.size() == 1 && ((u[0] >= L'A' && u[0] <= L'Z') || (u[0] >= L'0' && u[0] <= L'9'))) return true;
    if (u.size() >= 2 && u[0] == L'F' && _wtoi(u.c_str() + 1) >= 1 && _wtoi(u.c_str() + 1) <= 12) return true;
    if ((u.rfind(L"NUM", 0) == 0 || u.rfind(L"NUMPAD", 0) == 0) && u.size() <= 14) return true;
    static const wchar_t* const more[] = {L"LMB", L"RMB", L"MMB", L"XBUTTON1", L"XBUTTON2", L"LEFTMOUSE", L"RIGHTMOUSE", L"BACK",
                                          L"RETURN", L"LSHIFT", L"RSHIFT", L"CONTROL", L"LCTRL", L"RCTRL", L"MENU", L"LALT", L"RALT",
                                          L"CAPS", L"ESCAPE", L"SPACEBAR", L"PGUP", L"PGDN", L"INS", L"DEL", L"PLUS", L"DOT", L"TILDE",
                                          L"APOSTROPHE", L"ARROW_UP", L"ARROW_DOWN", L"ARROW_LEFT", L"ARROW_RIGHT"};
    for (const wchar_t* m : more)
        if (u == m) return true;
    for (const KeyName& k : kKeyNames)
        if (u == Upper(k.name)) return true;
    return false;
}
// The host's key file: bindings.ini (VODKA) or controls.ini (larp and the builds made from it). Empty when none is there.
struct KeyFile {
    std::wstring path;
    bool vodka = false;
    bool exists = false;
};
KeyFile FindKeyFile(const std::wstring& hostExe) {
    KeyFile f;
    if (hostExe.empty()) return f;
    f.vodka = Lower(Leaf(hostExe)) == L"vodka.exe";
    const wchar_t* name = f.vodka ? L"bindings.ini" : L"controls.ini";
    const std::wstring dir = Parent(hostExe), up = Parent(dir);
    for (const std::wstring& d : {dir, up})
        if (IsFile(Join(d, name))) {
            f.path = Join(d, name);
            f.exists = true;
            return f;
        }
    // Not made yet: larp looks beside its options.ini first, then beside larp.exe.
    f.path = Join(IsFile(Join(up, L"options.ini")) && !IsFile(Join(dir, L"options.ini")) ? up : dir, name);
    return f;
}
// larp's Classic PC keys (docs/controls.example.ini of larp, GPL-3.0), for a controls.ini that is not there yet.
constexpr const char kLarpControls[] =
    "; Mouse & Keyboard keys for larp, made by Chiev Launcher (the Classic PC keys of larp's controls.example.ini).\r\n"
    "; F10 -> Controls in the game, or Chiev Launcher -> Settings -> Change keys, edits it.\r\n"
    "profile = custom\r\n"
    "move_up = W\r\nmove_down = S\r\nmove_left = A\r\nmove_right = D\r\n"
    "sprint = SPACE\r\nconfirm = ENTER\r\njump = B\r\nreload = CTRL\r\ncancel = BACKSPACE\r\nenter_vehicle = F, E\r\n"
    "weapon_wheel = TAB\r\ncover = Q, MOUSE3\r\ncrouch = SHIFT\r\nlook_behind = C\r\nfocus = CAPSLOCK\r\nview = V, M\r\n"
    "menu = ESC\r\npause = P\r\nright_stick_mouse = ALT\r\nhandbrake = SPACE\r\naim_key = Z\r\nshoot_key = X\r\n"
    "dpad_up = UP, T\r\ndpad_down = DOWN\r\ndpad_left = LEFT\r\ndpad_right = RIGHT\r\n"
    "horn = G\r\nradio_wheel = Q\r\nheadlights = H\r\nwalk = G\r\nleft_stick_drag = MOUSE4\r\nright_stick_drag = R, MOUSE5\r\n";

// A readable name for a key line: "move_up" -> "Move up", "DpadLeft" -> "D-pad left", "RT" -> "Right trigger (shoot, gas)".
std::wstring KeyActionLabel(const std::wstring& name) {
    static const std::pair<const wchar_t*, const wchar_t*> pad[] = {
        {L"RT", N(L"Right trigger (shoot, gas)")}, {L"LT", N(L"Left trigger (aim, brake)")}, {L"A", N(L"A button")},
        {L"B", N(L"B button")}, {L"X", N(L"X button")}, {L"Y", N(L"Y button")}, {L"LB", N(L"Left bumper")},
        {L"RB", N(L"Right bumper")}, {L"LS", N(L"Left stick click")}, {L"RS", N(L"Right stick click")},
        {L"Menu", N(L"Menu button")}, {L"View", N(L"View button")}};
    for (const auto& [k, v] : pad)
        if (name == k) return T(v);
    std::wstring out;
    for (std::size_t i = 0; i < name.size(); ++i) {
        const wchar_t c = name[i];
        if (c == L'_') {
            out += L' ';
            continue;
        }
        if (i > 0 && iswupper(c) && iswlower(name[i - 1])) out += L' ';
        out += out.empty() ? static_cast<wchar_t>(towupper(c)) : static_cast<wchar_t>(towlower(c));
    }
    for (const auto& [a, b] : {std::pair<const wchar_t*, const wchar_t*>{L"Dpad", L"D-pad"}, {L"dpad", L"D-pad"}}) {
        const std::size_t p = out.find(a);
        if (p != std::wstring::npos) out.replace(p, wcslen(a), b);
    }
    return out;
}

struct KeyLine {
    int line = 0;          // index in the file's lines
    std::wstring name, keys;
};
struct KeysUi {
    HWND wnd = nullptr, list = nullptr, note = nullptr;
    KeyFile file;
    std::vector<std::wstring> lines;
    std::vector<KeyLine> rows;
    bool dirty = false;
    int capture = 0;       // 0 no, 1 replace, 2 add
    int captureRow = -1;
    bool waitRelease = false;
    std::wstring host;
} g_keys;
enum { IDK_LIST = 1, IDK_CHANGE, IDK_ADD, IDK_CLEAR, IDK_SAVE, IDK_UNDO, IDK_OPEN, IDK_CLOSE, IDK_NOTE, IDK_TIMER = 77 };

void KeysLoad() {
    g_keys.lines.clear();
    g_keys.rows.clear();
    std::string bytes;
    if (g_keys.file.exists && ReadAll(g_keys.file.path, bytes)) {
        if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF) bytes.erase(0, 3);
        std::wstring text = Widen(bytes), cur;
        for (wchar_t c : text) {
            if (c == L'\n') {
                if (!cur.empty() && cur.back() == L'\r') cur.pop_back();
                g_keys.lines.push_back(cur);
                cur.clear();
            } else cur += c;
        }
        if (!cur.empty()) g_keys.lines.push_back(cur);
    }
    for (int i = 0; i < static_cast<int>(g_keys.lines.size()); ++i) {
        const std::wstring& l = g_keys.lines[static_cast<std::size_t>(i)];
        const std::wstring t = TrimWs(l);
        if (t.empty() || t[0] == L';' || t[0] == L'#' || t[0] == L'[') continue;
        const std::size_t eq = t.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring name = TrimWs(t.substr(0, eq)), val = t.substr(eq + 1);
        const std::size_t cm = val.find_first_of(L";#");
        if (cm != std::wstring::npos) val = val.substr(0, cm);
        val = TrimWs(val);
        if (name.empty() || val.empty()) continue;
        // On/off settings (NativeAim = 1, invert_y = 0) are not keys, though 0 and 1 are key names too.
        if (val == L"0" || val == L"1") continue;
        bool keys = true;
        for (const std::wstring& w : Split(val, L','))
            if (!IsKeyWord(w)) keys = false;
        if (keys) g_keys.rows.push_back({i, name, val});
    }
    g_keys.dirty = false;
}
void KeysFill() {
    const int sel = static_cast<int>(SendMessageW(g_keys.list, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED));
    ListView_DeleteAllItems(g_keys.list);
    for (int i = 0; i < static_cast<int>(g_keys.rows.size()); ++i) {
        const KeyLine& r = g_keys.rows[static_cast<std::size_t>(i)];
        std::wstring label = KeyActionLabel(r.name);
        LVITEMW it{};
        it.mask = LVIF_TEXT;
        it.iItem = i;
        it.pszText = label.data();
        ListView_InsertItem(g_keys.list, &it);
        std::wstring k = r.keys;
        ListView_SetItemText(g_keys.list, i, 1, k.data());
        ListView_SetItemText(g_keys.list, i, 2, const_cast<wchar_t*>(r.name.c_str()));
    }
    if (sel >= 0 && sel < static_cast<int>(g_keys.rows.size())) {
        ListView_SetItemState(g_keys.list, sel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_keys.list, sel, FALSE);
    }
}
void KeysNote(const std::wstring& s) { SetWindowTextW(g_keys.note, s.c_str()); }
int KeysSelected() { return static_cast<int>(SendMessageW(g_keys.list, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED)); }
void KeysSet(int row, const std::wstring& keys) {
    KeyLine& r = g_keys.rows[static_cast<std::size_t>(row)];
    r.keys = keys;
    // Rewrite only the value: keep the line's own spacing and any comment after it.
    std::wstring& l = g_keys.lines[static_cast<std::size_t>(r.line)];
    const std::size_t eq = l.find(L'=');
    std::wstring tail;
    const std::size_t cm = l.find_first_of(L";#", eq);
    if (cm != std::wstring::npos) tail = L"  " + l.substr(cm);
    l = l.substr(0, eq + 1) + L" " + keys + tail;
    g_keys.dirty = true;
    KeysFill();
}
bool KeysSave() {
    if (!g_keys.dirty) return true;
    const std::wstring backup = g_keys.file.path + L".chiev-backup";
    if (g_keys.file.exists && !IsFile(backup)) CopyFileW(g_keys.file.path.c_str(), backup.c_str(), TRUE);
    std::wstring text;
    for (std::size_t i = 0; i < g_keys.lines.size(); ++i) text += g_keys.lines[i] + (i + 1 < g_keys.lines.size() ? L"\r\n" : L"");
    if (const DWORD e = WriteText(g_keys.file.path, text)) {
        MsgBox(g_keys.wnd, F(L"Could not save %1 (error %2).", g_keys.file.path, std::to_wstring(e)), MB_OK | MB_ICONWARNING);
        return false;
    }
    g_keys.file.exists = true;
    g_keys.dirty = false;
    KeysNote(g_keys.file.vodka ? T(L"Saved. VODKA takes the new keys right away, even while you play.")
                               : T(L"Saved. larp takes the new keys the next time the game starts."));
    return true;
}
void KeysStartCapture(int mode) {
    const int row = KeysSelected();
    if (row < 0) {
        KeysNote(T(L"Pick an action in the list first."));
        return;
    }
    g_keys.capture = mode;
    g_keys.captureRow = row;
    g_keys.waitRelease = true;
    KeysNote(F(L"Press a key or a mouse button for \"%1\". Esc cancels.", KeyActionLabel(g_keys.rows[static_cast<std::size_t>(row)].name)));
    SetTimer(g_keys.wnd, IDK_TIMER, 25, nullptr);
}
void KeysPoll() {
    // Waits for every key to be let go (the click on the button included), then takes the first key pressed.
    int down = 0;
    for (int vk = 1; vk < 255; ++vk) {
        if (vk >= 0xA0 && vk <= 0xA5) continue;  // left/right Shift, Ctrl, Alt: the plain ones stand for them
        if (vk == 3 || vk == 7 || vk == 0x15 || vk == 0x19 || vk == 0x5B || vk == 0x5C) continue;
        if (GetAsyncKeyState(vk) & 0x8000) {
            down = vk;
            break;
        }
    }
    if (g_keys.waitRelease) {
        if (!down) g_keys.waitRelease = false;
        return;
    }
    if (!down) return;
    KillTimer(g_keys.wnd, IDK_TIMER);
    const int mode = g_keys.capture, row = g_keys.captureRow;
    g_keys.capture = 0;
    if (down == VK_ESCAPE) {
        KeysNote(T(L"Nothing changed."));
        return;
    }
    const std::wstring name = KeyNameOf(down);
    if (name.empty()) {
        KeysNote(T(L"The game can't use that key. Try another one."));
        return;
    }
    if (row < 0 || row >= static_cast<int>(g_keys.rows.size())) return;
    std::wstring keys = name;
    if (mode == 2) {
        const std::wstring cur = g_keys.rows[static_cast<std::size_t>(row)].keys;
        if (Upper(cur) != L"NONE") {
            for (const std::wstring& w : Split(cur, L','))
                if (Upper(TrimWs(w)) == Upper(name)) keys.clear();
            keys = keys.empty() ? cur : cur + L", " + name;
        }
    }
    KeysSet(row, keys);
    // The same key on another action: say so (both then press together, which some players want).
    std::wstring also;
    for (std::size_t i = 0; i < g_keys.rows.size(); ++i) {
        if (static_cast<int>(i) == row) continue;
        for (const std::wstring& w : Split(g_keys.rows[i].keys, L','))
            if (Upper(TrimWs(w)) == Upper(name)) also += (also.empty() ? L"" : L", ") + KeyActionLabel(g_keys.rows[i].name);
    }
    KeysNote(also.empty() ? F(L"%1 set. Press Save to keep it.", name)
                          : F(L"%1 set. It is also on: %2. Press Save to keep it.", name, also));
}
LRESULT CALLBACK KeysProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_TIMER:
        if (wp == IDK_TIMER) KeysPoll();
        return 0;
    case WM_NOTIFY: {
        const NMHDR* h = reinterpret_cast<const NMHDR*>(lp);
        if (h->idFrom == IDK_LIST && h->code == NM_DBLCLK) KeysStartCapture(1);
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        if (id == IDK_CHANGE) KeysStartCapture(1);
        else if (id == IDK_ADD) KeysStartCapture(2);
        else if (id == IDK_CLEAR) {
            const int row = KeysSelected();
            if (row >= 0) {
                KeysSet(row, L"none");
                KeysNote(T(L"No key on it now. Press Save to keep it."));
            }
        } else if (id == IDK_SAVE) KeysSave();
        else if (id == IDK_UNDO) {
            KeysLoad();
            KeysFill();
            KeysNote(T(L"Back to what the file has."));
        } else if (id == IDK_OPEN) {
            if (g_keys.file.exists) ShellExecuteW(wnd, L"open", L"notepad.exe", (L"\"" + g_keys.file.path + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
        } else if (id == IDK_CLOSE || id == IDCANCEL) SendMessageW(wnd, WM_CLOSE, 0, 0);
        return 0;
    }
    case WM_CLOSE:
        if (g_keys.dirty) {
            const int a = MsgBox(wnd, T(L"Save the keys you changed?"), MB_YESNOCANCEL | MB_ICONQUESTION);
            if (a == IDCANCEL) return 0;
            if (a == IDYES && !KeysSave()) return 0;
        }
        KillTimer(wnd, IDK_TIMER);
        EnableWindow(g_ui.wnd, TRUE);
        DestroyWindow(wnd);
        SetForegroundWindow(g_ui.wnd);
        return 0;
    case WM_DESTROY:
        g_keys.wnd = nullptr;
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
// Settings -> Change keys: the key window for the host picked on the left.
void OpenKeys() {
    if (g_keys.wnd) {
        SetForegroundWindow(g_keys.wnd);
        return;
    }
    const std::wstring exe = HostExePath(g_ui.host);
    if (exe.empty() || !IsFile(exe)) {
        MsgBox(g_ui.wnd, F(L"Download or pick %1 first: its keys live beside its program.", HostLabel(g_ui.host)), MB_OK | MB_ICONINFORMATION);
        return;
    }
    g_keys = KeysUi{};
    g_keys.file = FindKeyFile(exe);
    g_keys.host = HostLabel(g_ui.host);
    if (!g_keys.file.exists) {
        if (g_keys.file.vodka) {
            MsgBox(g_ui.wnd, T(L"VODKA makes its key file (bindings.ini) the first time the game starts. Start it once, then come back here."),
                   MB_OK | MB_ICONINFORMATION);
            return;
        }
        if (MsgBox(g_ui.wnd, F(L"%1 has no controls.ini yet, so it uses its built-in keys. Make one with larp's Classic PC keys, to change them here?", g_keys.host),
                   MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        if (const DWORD e = WriteAll(g_keys.file.path, kLarpControls, sizeof(kLarpControls) - 1)) {
            MsgBox(g_ui.wnd, F(L"Could not make %1 (error %2).", g_keys.file.path, std::to_wstring(e)), MB_OK | MB_ICONWARNING);
            return;
        }
        g_keys.file.exists = true;
    }
    static bool registered = false;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)};
        wc.lpfnWndProc = KeysProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_CHIEV));
        wc.lpszClassName = L"ChievKeys";
        RegisterClassExW(&wc);
        registered = true;
    }
    const int w = g_ui.S(640), h = g_ui.S(600);
    RECT pr;
    GetWindowRect(g_ui.wnd, &pr);
    g_keys.wnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"ChievKeys", F(L"Keys: %1", g_keys.host).c_str(),
                                 WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, pr.left + ((pr.right - pr.left) - w) / 2,
                                 pr.top + ((pr.bottom - pr.top) - h) / 2, w, h, g_ui.wnd, nullptr, inst, nullptr);
    auto mk = [&](const wchar_t* cls, const std::wstring& text, DWORD style, int x, int y, int cw, int ch, int id, DWORD ex = 0) {
        HWND c = CreateWindowExW(ex, cls, text.c_str(), WS_CHILD | WS_VISIBLE | style, g_ui.S(x), g_ui.S(y), g_ui.S(cw), g_ui.S(ch),
                                 g_keys.wnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), inst, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g_ui.font), TRUE);
        return c;
    };
    mk(L"STATIC", F(L"Mouse and keyboard keys of %1. Pick an action, press Change (or double-click it), then press the new key or mouse button. Add key gives it one more.", g_keys.host),
       0, 16, 12, 600, 40, -1);
    g_keys.list = mk(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP | WS_BORDER, 16, 58, 600, 380, IDK_LIST);
    ListView_SetExtendedListViewStyle(g_keys.list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(g_keys.list, RGB(0x1E, 0x14, 0x2E));
    ListView_SetTextBkColor(g_keys.list, RGB(0x1E, 0x14, 0x2E));
    ListView_SetTextColor(g_keys.list, RGB(0xE8, 0xE4, 0xF0));
    const std::pair<const wchar_t*, int> cols[] = {{N(L"Action"), 270}, {N(L"Keys"), 190}, {N(L"In the file"), 120}};
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW c{};
        c.mask = LVCF_TEXT | LVCF_WIDTH;
        std::wstring t = T(cols[i].first);
        c.pszText = t.data();
        c.cx = g_ui.S(cols[i].second);
        ListView_InsertColumn(g_keys.list, i, &c);
    }
    mk(L"BUTTON", T(L"Change"), BS_PUSHBUTTON | WS_TABSTOP, 16, 448, 110, 32, IDK_CHANGE);
    mk(L"BUTTON", T(L"Add key"), BS_PUSHBUTTON | WS_TABSTOP, 134, 448, 110, 32, IDK_ADD);
    mk(L"BUTTON", T(L"No key"), BS_PUSHBUTTON | WS_TABSTOP, 252, 448, 110, 32, IDK_CLEAR);
    mk(L"BUTTON", T(L"Undo changes"), BS_PUSHBUTTON | WS_TABSTOP, 370, 448, 120, 32, IDK_UNDO);
    mk(L"BUTTON", T(L"Open the file"), BS_PUSHBUTTON | WS_TABSTOP, 498, 448, 118, 32, IDK_OPEN);
    g_keys.note = mk(L"STATIC", g_keys.file.path, 0, 16, 492, 600, 40, IDK_NOTE);
    mk(L"BUTTON", T(L"Save"), BS_DEFPUSHBUTTON | WS_TABSTOP, 388, 532, 110, 34, IDK_SAVE);
    mk(L"BUTTON", T(L"Close"), BS_PUSHBUTTON | WS_TABSTOP, 506, 532, 110, 34, IDK_CLOSE);
    KeysLoad();
    KeysFill();
    if (g_keys.rows.empty()) KeysNote(T(L"No key lines in this file."));
    EnableWindow(g_ui.wnd, FALSE);
    ShowWindow(g_keys.wnd, SW_SHOW);
}
