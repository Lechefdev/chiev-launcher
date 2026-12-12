// ------------------------------------------------------------------ languages (included by setup.cpp)
// Every text the player sees goes through T() (a fixed text) or F() (a text with %1, %2 ... filled in). The English
// text is the key. lang/translations.txt is built into the exe (nothing is fetched): one text a line,
//   English|Français|Español|Português (Brasil)|Deutsch|Türkçe|简体中文|العربية
// with \n for a line break. A text that has no line there, or an empty column, stays in English. The headless test
// actions (--action ...) always speak English; the window uses the language picked in Settings, saved as
// [launcher] language in launcher.ini, else the Windows display language when there is a translation for it.
// Marks a text for translation where T() can't run (tables built at compile time); T() is called where it is shown.
constexpr const wchar_t* N(const wchar_t* en) { return en; }
struct Language {
    const wchar_t* code;  // the same codes as the Chiev VI menu's shvi\lang\<code>.txt
    const wchar_t* name;  // in its own language
    bool rtl;             // written right to left
};
constexpr Language kLanguages[] = {
    {L"en", L"English", false},  {L"fr", L"Français", false},          {L"es", L"Español", false},
    {L"pt", L"Português (Brasil)", false}, {L"de", L"Deutsch", false}, {L"tr", L"Türkçe", false},
    {L"zh", L"简体中文", false}, {L"ar", L"العربية", true},
};
constexpr int kLanguageCount = static_cast<int>(std::size(kLanguages));
int g_lang = 0;
std::vector<std::pair<std::wstring, std::wstring>> g_tr;  // sorted by the English text

bool Rtl() { return kLanguages[g_lang].rtl; }
int LanguageIndex(const std::wstring& code) {
    for (int i = 0; i < kLanguageCount; ++i)
        if (Lower(code) == kLanguages[i].code) return i;
    return -1;
}
// The Windows display language, when there is a translation for it; else English.
int SystemLanguage() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_FRENCH: return LanguageIndex(L"fr");
    case LANG_SPANISH: return LanguageIndex(L"es");
    case LANG_PORTUGUESE: return LanguageIndex(L"pt");
    case LANG_GERMAN: return LanguageIndex(L"de");
    case LANG_TURKISH: return LanguageIndex(L"tr");
    case LANG_CHINESE: return LanguageIndex(L"zh");
    case LANG_ARABIC: return LanguageIndex(L"ar");
    default: return 0;
    }
}
std::wstring Unescape(const std::wstring& s) {
    std::wstring out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\\' && i + 1 < s.size() && s[i + 1] == L'n') { out += L'\n'; ++i; }
        else out += s[i];
    }
    return out;
}
void SetLanguage(int lang) {
    g_lang = lang >= 0 && lang < kLanguageCount ? lang : 0;
    g_tr.clear();
    const void* data = nullptr;
    std::size_t size = 0;
    if (g_lang == 0 || !Resource(IDR_TRANSLATIONS, &data, &size)) return;
    const std::wstring all = Widen(std::string(static_cast<const char*>(data), size));
    std::size_t at = 0;
    while (at < all.size()) {
        std::size_t end = all.find(L'\n', at);
        if (end == std::wstring::npos) end = all.size();
        std::wstring line = all.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (!line.empty() && line[0] == 0xFEFF) line.erase(0, 1);
        if (line.empty() || line[0] == L'#') continue;
        std::vector<std::wstring> cols;
        for (std::size_t p = 0;;) {
            const std::size_t bar = line.find(L'|', p);
            cols.push_back(line.substr(p, bar == std::wstring::npos ? std::wstring::npos : bar - p));
            if (bar == std::wstring::npos) break;
            p = bar + 1;
        }
        if (cols.size() != static_cast<std::size_t>(kLanguageCount) || cols[static_cast<std::size_t>(g_lang)].empty()) continue;
        g_tr.emplace_back(Unescape(cols[0]), Unescape(cols[static_cast<std::size_t>(g_lang)]));
    }
    std::sort(g_tr.begin(), g_tr.end());
}
// The text in the language picked (the pointer stays good until the language changes).
const wchar_t* T(const wchar_t* en) {
    if (g_tr.empty() || !en) return en;
    const auto it = std::lower_bound(g_tr.begin(), g_tr.end(), en, [](const auto& e, const wchar_t* k) { return e.first.compare(k) < 0; });
    return it != g_tr.end() && it->first == en ? it->second.c_str() : en;
}
std::wstring T(const std::wstring& en) { return T(en.c_str()); }
// The text in the language picked, with %1 ... %9 replaced by the values given (in the order the translation puts them).
std::wstring Fill(const std::wstring& pattern, const std::wstring* v, std::size_t n) {
    std::wstring out;
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        if (pattern[i] == L'%' && i + 1 < pattern.size() && pattern[i + 1] >= L'1' && pattern[i + 1] <= L'9' &&
            static_cast<std::size_t>(pattern[i + 1] - L'1') < n) {
            out += v[pattern[i + 1] - L'1'];
            ++i;
        } else out += pattern[i];
    }
    return out;
}
template <class... A>
std::wstring F(const wchar_t* en, const A&... a) {
    const std::wstring v[] = {std::wstring(a)...};
    return Fill(T(en), v, sizeof...(a));
}
