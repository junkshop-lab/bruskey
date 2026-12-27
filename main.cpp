// Bruskey - a plain, light text editor for Windows.
// No tabs, no session restore, no AI, no telemetry. It just opens, edits, saves.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cwctype>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

namespace {

constexpr wchar_t kClassName[] = L"BruskeyMainWindow";
constexpr wchar_t kAppName[] = L"Bruskey";
constexpr wchar_t kRegKey[] = L"Software\\junkshop-lab\\Bruskey";

enum MenuId {
    ID_FILE_NEW = 1001, ID_FILE_OPEN, ID_FILE_SAVE, ID_FILE_SAVE_AS, ID_FILE_EXIT,
    ID_EDIT_UNDO, ID_EDIT_CUT, ID_EDIT_COPY, ID_EDIT_PASTE, ID_EDIT_DELETE,
    ID_EDIT_SELECT_ALL, ID_EDIT_FIND, ID_EDIT_FIND_NEXT, ID_EDIT_REPLACE,
    ID_FORMAT_WRAP, ID_FORMAT_FONT,
    ID_HELP_ABOUT
};

enum class Encoding { Utf8, Utf8Bom, Utf16Le, ShiftJis };
enum class Newline { CrLf, Lf };

HWND g_hwnd = nullptr;
HWND g_edit = nullptr;
HWND g_status = nullptr;
HFONT g_font = nullptr;
LOGFONTW g_logFont{};
bool g_wrap = true;
std::wstring g_path;
Encoding g_encoding = Encoding::Utf8;
Newline g_newline = Newline::CrLf;
UINT g_findMsg = 0;
FINDREPLACEW g_fr{};
wchar_t g_findText[256] = L"";
wchar_t g_replaceText[256] = L"";
HWND g_findDlg = nullptr;

std::wstring GetEditText() {
    int len = GetWindowTextLengthW(g_edit);
    std::wstring s(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(g_edit, s.data(), len + 1);
    s.resize(static_cast<size_t>(len));
    return s;
}

bool IsModified() { return SendMessageW(g_edit, EM_GETMODIFY, 0, 0) != 0; }

const wchar_t* EncodingName(Encoding e) {
    switch (e) {
        case Encoding::Utf8: return L"UTF-8";
        case Encoding::Utf8Bom: return L"UTF-8 (BOM)";
        case Encoding::Utf16Le: return L"UTF-16 LE";
        case Encoding::ShiftJis: return L"Shift_JIS";
    }
    return L"";
}

void UpdateTitle() {
    std::wstring name = g_path.empty() ? L"無題" : g_path.substr(g_path.find_last_of(L"\\/") + 1);
    std::wstring title = (IsModified() ? L"* " : L"") + name + L" - " + kAppName;
    SetWindowTextW(g_hwnd, title.c_str());
}

void UpdateStatus() {
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart), reinterpret_cast<LPARAM>(&selEnd));
    int line = static_cast<int>(SendMessageW(g_edit, EM_LINEFROMCHAR, selStart, 0));
    int lineStart = static_cast<int>(SendMessageW(g_edit, EM_LINEINDEX, line, 0));
    wchar_t buf[128];
    wsprintfW(buf, L"行 %d、列 %d", line + 1, static_cast<int>(selStart) - lineStart + 1);
    SendMessageW(g_status, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(buf));
    SendMessageW(g_status, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(EncodingName(g_encoding)));
    SendMessageW(g_status, SB_SETTEXTW, 2,
                 reinterpret_cast<LPARAM>(g_newline == Newline::CrLf ? L"CRLF" : L"LF"));
    wsprintfW(buf, L"%d 文字", GetWindowTextLengthW(g_edit));
    SendMessageW(g_status, SB_SETTEXTW, 3, reinterpret_cast<LPARAM>(buf));
}

// ---- encoding helpers ----

bool IsValidUtf8(const std::string& s) {
    if (s.empty()) return true;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(),
                                static_cast<int>(s.size()), nullptr, 0) > 0;
}

std::wstring Decode(const std::string& bytes, Encoding& enc) {
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF) {
        enc = Encoding::Utf8Bom;
        std::string body = bytes.substr(3);
        int n = MultiByteToWideChar(CP_UTF8, 0, body.data(), static_cast<int>(body.size()), nullptr, 0);
        std::wstring w(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, body.data(), static_cast<int>(body.size()), w.data(), n);
        return w;
    }
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF &&
        static_cast<unsigned char>(bytes[1]) == 0xFE) {
        enc = Encoding::Utf16Le;
        size_t chars = (bytes.size() - 2) / 2;
        std::wstring w(chars, L'\0');
        memcpy(w.data(), bytes.data() + 2, chars * 2);
        return w;
    }
    UINT cp;
    if (IsValidUtf8(bytes)) { enc = Encoding::Utf8; cp = CP_UTF8; }
    else { enc = Encoding::ShiftJis; cp = 932; }
    int n = MultiByteToWideChar(cp, 0, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(cp, 0, bytes.data(), static_cast<int>(bytes.size()), w.data(), n);
    return w;
}

bool Encode(const std::wstring& text, Encoding enc, std::string& out) {
    out.clear();
    if (enc == Encoding::Utf16Le) {
        out += "\xFF\xFE";
        out.append(reinterpret_cast<const char*>(text.data()), text.size() * 2);
        return true;
    }
    UINT cp = (enc == Encoding::ShiftJis) ? 932 : CP_UTF8;
    if (enc == Encoding::Utf8Bom) out += "\xEF\xBB\xBF";
    BOOL usedDefault = FALSE;
    DWORD flags = (cp == 932) ? WC_NO_BEST_FIT_CHARS : 0;
    int n = WideCharToMultiByte(cp, flags, text.data(), static_cast<int>(text.size()),
                                nullptr, 0, nullptr, cp == 932 ? &usedDefault : nullptr);
    if (n <= 0 && !text.empty()) return false;
    std::string body(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(cp, flags, text.data(), static_cast<int>(text.size()),
                        body.data(), n, nullptr, cp == 932 ? &usedDefault : nullptr);
    if (usedDefault) return false;  // characters that Shift_JIS cannot represent
    out += body;
    return true;
}

std::wstring NormalizeToCrLf(const std::wstring& s, Newline& detected) {
    detected = Newline::CrLf;
    bool seen = false;
    std::wstring out;
    out.reserve(s.size() + 16);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\r') {
            if (i + 1 < s.size() && s[i + 1] == L'\n') ++i;
            if (!seen) { detected = Newline::CrLf; seen = true; }
            out += L"\r\n";
        } else if (s[i] == L'\n') {
            if (!seen) { detected = Newline::Lf; seen = true; }
            out += L"\r\n";
        } else {
            out += s[i];
        }
    }
    return out;
}

std::wstring ConvertNewline(const std::wstring& s, Newline nl) {
    if (nl == Newline::CrLf) return s;
    std::wstring out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\r' && i + 1 < s.size() && s[i + 1] == L'\n') continue;
        out += s[i];
    }
    return out;
}

// ---- settings (font, wrap, window placement only) ----

void LoadSettings() {
    g_logFont.lfHeight = -16;
    g_logFont.lfWeight = FW_NORMAL;
    g_logFont.lfCharSet = DEFAULT_CHARSET;
    wcscpy_s(g_logFont.lfFaceName, L"Yu Gothic UI");
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegKey, 0, KEY_READ, &key) == ERROR_SUCCESS) {
        DWORD size = sizeof(g_logFont), type = 0;
        RegQueryValueExW(key, L"Font", nullptr, &type,
                         reinterpret_cast<BYTE*>(&g_logFont), &size);
        DWORD wrap = 1; size = sizeof(wrap);
        if (RegQueryValueExW(key, L"Wrap", nullptr, &type,
                             reinterpret_cast<BYTE*>(&wrap), &size) == ERROR_SUCCESS)
            g_wrap = wrap != 0;
        RegCloseKey(key);
    }
}

void SaveSettings() {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRegKey, 0, nullptr, 0, KEY_WRITE,
                        nullptr, &key, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(key, L"Font", 0, REG_BINARY,
                       reinterpret_cast<const BYTE*>(&g_logFont), sizeof(g_logFont));
        DWORD wrap = g_wrap ? 1 : 0;
        RegSetValueExW(key, L"Wrap", 0, REG_DWORD,
                       reinterpret_cast<const BYTE*>(&wrap), sizeof(wrap));
        WINDOWPLACEMENT wp{sizeof(wp)};
        if (GetWindowPlacement(g_hwnd, &wp))
            RegSetValueExW(key, L"Placement", 0, REG_BINARY,
                           reinterpret_cast<const BYTE*>(&wp), sizeof(wp));
        RegCloseKey(key);
    }
}

bool LoadPlacement(WINDOWPLACEMENT& wp) {
    HKEY key;
    bool ok = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegKey, 0, KEY_READ, &key) == ERROR_SUCCESS) {
        DWORD size = sizeof(wp), type = 0;
        ok = RegQueryValueExW(key, L"Placement", nullptr, &type,
                              reinterpret_cast<BYTE*>(&wp), &size) == ERROR_SUCCESS &&
             size == sizeof(wp);
        RegCloseKey(key);
    }
    return ok;
}

// ---- file operations ----

bool SaveFile(bool saveAs);

bool ConfirmDiscard() {
    if (!IsModified()) return true;
    std::wstring name = g_path.empty() ? L"無題" : g_path;
    std::wstring msg = name + L" への変更を保存しますか？";
    int r = MessageBoxW(g_hwnd, msg.c_str(), kAppName, MB_YESNOCANCEL | MB_ICONQUESTION);
    if (r == IDCANCEL) return false;
    if (r == IDYES) return SaveFile(false);
    return true;
}

bool LoadFile(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxW(g_hwnd, L"ファイルを開けませんでした。", kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(h, &size);
    std::string bytes(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    bool ok = size.QuadPart == 0 ||
              ReadFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr);
    CloseHandle(h);
    if (!ok) {
        MessageBoxW(g_hwnd, L"ファイルを読み込めませんでした。", kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    bytes.resize(read);
    Encoding enc;
    std::wstring text = Decode(bytes, enc);
    Newline nl;
    text = NormalizeToCrLf(text, nl);
    g_encoding = enc;
    g_newline = nl;
    g_path = path;
    SetWindowTextW(g_edit, text.c_str());
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    SendMessageW(g_edit, EM_SETSEL, 0, 0);
    UpdateTitle();
    UpdateStatus();
    return true;
}

bool SaveToPath(const std::wstring& path) {
    std::wstring text = ConvertNewline(GetEditText(), g_newline);
    std::string bytes;
    if (!Encode(text, g_encoding, bytes)) {
        MessageBoxW(g_hwnd,
                    L"Shift_JISで表せない文字が含まれているため保存できません。\n"
                    L"「名前を付けて保存」でUTF-8のファイルとして保存してください。",
                    kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxW(g_hwnd, L"ファイルに書き込めませんでした。", kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    DWORD written = 0;
    bool ok = bytes.empty() ||
              WriteFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    CloseHandle(h);
    if (!ok) {
        MessageBoxW(g_hwnd, L"ファイルに書き込めませんでした。", kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    g_path = path;
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    UpdateTitle();
    UpdateStatus();
    return true;
}

bool SaveFile(bool saveAs) {
    if (!saveAs && !g_path.empty()) return SaveToPath(g_path);
    wchar_t file[MAX_PATH] = L"";
    if (!g_path.empty()) wcscpy_s(file, g_path.c_str());
    OPENFILENAMEW ofn{sizeof(ofn)};
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"テキストファイル (*.txt)\0*.txt\0すべてのファイル (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"txt";
    if (!GetSaveFileNameW(&ofn)) return false;
    // A brand-new file is saved as UTF-8; an existing file keeps its encoding.
    if (g_path.empty()) g_encoding = Encoding::Utf8;
    return SaveToPath(file);
}

void OpenDialog() {
    if (!ConfirmDiscard()) return;
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn{sizeof(ofn)};
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"テキストファイル (*.txt)\0*.txt\0すべてのファイル (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) LoadFile(file);
}

void NewFile() {
    if (!ConfirmDiscard()) return;
    g_path.clear();
    g_encoding = Encoding::Utf8;
    g_newline = Newline::CrLf;
    SetWindowTextW(g_edit, L"");
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    UpdateTitle();
    UpdateStatus();
}

// ---- find / replace ----

bool FindNext(bool fromDialog) {
    std::wstring needle = g_findText;
    if (needle.empty()) return false;
    std::wstring text = GetEditText();
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    bool down = (g_fr.Flags & FR_DOWN) != 0 || !fromDialog;
    bool matchCase = (g_fr.Flags & FR_MATCHCASE) != 0;
    auto equalAt = [&](size_t pos) {
        if (pos + needle.size() > text.size()) return false;
        if (matchCase) return text.compare(pos, needle.size(), needle) == 0;
        return _wcsnicmp(text.c_str() + pos, needle.c_str(), needle.size()) == 0;
    };
    auto wholeWordOk = [&](size_t pos) {
        if (!(g_fr.Flags & FR_WHOLEWORD)) return true;
        auto isWord = [](wchar_t c) { return iswalnum(c) || c == L'_'; };
        bool before = pos == 0 || !isWord(text[pos - 1]);
        size_t after = pos + needle.size();
        bool afterOk = after >= text.size() || !isWord(text[after]);
        return before && afterOk;
    };
    long found = -1;
    if (down) {
        size_t start = selEnd;
        for (size_t i = start; i + needle.size() <= text.size(); ++i)
            if (equalAt(i) && wholeWordOk(i)) { found = static_cast<long>(i); break; }
        if (found < 0)
            for (size_t i = 0; i < start && i + needle.size() <= text.size(); ++i)
                if (equalAt(i) && wholeWordOk(i)) { found = static_cast<long>(i); break; }
    } else {
        long start = static_cast<long>(selStart) - 1;
        for (long i = start; i >= 0; --i)
            if (equalAt(static_cast<size_t>(i)) && wholeWordOk(static_cast<size_t>(i))) { found = i; break; }
        if (found < 0)
            for (long i = static_cast<long>(text.size() - needle.size()); i > start; --i)
                if (equalAt(static_cast<size_t>(i)) && wholeWordOk(static_cast<size_t>(i))) { found = i; break; }
    }
    if (found < 0) {
        MessageBoxW(g_hwnd, L"見つかりませんでした。", kAppName, MB_OK | MB_ICONINFORMATION);
        return false;
    }
    SendMessageW(g_edit, EM_SETSEL, found, found + static_cast<long>(needle.size()));
    SendMessageW(g_edit, EM_SCROLLCARET, 0, 0);
    return true;
}

void ReplaceOne() {
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    std::wstring text = GetEditText();
    std::wstring needle = g_findText;
    bool selected = selEnd > selStart &&
        (g_fr.Flags & FR_MATCHCASE
             ? text.compare(selStart, needle.size(), needle) == 0
             : _wcsnicmp(text.c_str() + selStart, needle.c_str(), needle.size()) == 0) &&
        selEnd - selStart == needle.size();
    if (selected) {
        SendMessageW(g_edit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(g_replaceText));
    }
    FindNext(true);
}

void ReplaceAll() {
    std::wstring needle = g_findText;
    if (needle.empty()) return;
    std::wstring text = GetEditText();
    std::wstring replacement = g_replaceText;
    bool matchCase = (g_fr.Flags & FR_MATCHCASE) != 0;
    std::wstring out;
    size_t count = 0;
    for (size_t i = 0; i < text.size();) {
        bool match = i + needle.size() <= text.size() &&
            (matchCase ? text.compare(i, needle.size(), needle) == 0
                       : _wcsnicmp(text.c_str() + i, needle.c_str(), needle.size()) == 0);
        if (match) {
            out += replacement;
            i += needle.size();
            ++count;
        } else {
            out += text[i++];
        }
    }
    if (count == 0) {
        MessageBoxW(g_hwnd, L"見つかりませんでした。", kAppName, MB_OK | MB_ICONINFORMATION);
        return;
    }
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    SetWindowTextW(g_edit, out.c_str());
    SendMessageW(g_edit, EM_SETMODIFY, TRUE, 0);
    SendMessageW(g_edit, EM_SETSEL, selStart, selStart);
    wchar_t buf[64];
    wsprintfW(buf, L"%d 件置換しました。", static_cast<int>(count));
    MessageBoxW(g_hwnd, buf, kAppName, MB_OK | MB_ICONINFORMATION);
    UpdateTitle();
    UpdateStatus();
}

void ShowFindDialog(bool replace) {
    if (g_findDlg) { SetForegroundWindow(g_findDlg); return; }
    ZeroMemory(&g_fr, sizeof(g_fr));
    g_fr.lStructSize = sizeof(g_fr);
    g_fr.hwndOwner = g_hwnd;
    g_fr.lpstrFindWhat = g_findText;
    g_fr.wFindWhatLen = ARRAYSIZE(g_findText);
    g_fr.lpstrReplaceWith = g_replaceText;
    g_fr.wReplaceWithLen = ARRAYSIZE(g_replaceText);
    g_fr.Flags = FR_DOWN;
    g_findDlg = replace ? ReplaceTextW(&g_fr) : FindTextW(&g_fr);
}

// ---- edit control ----

LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                  UINT_PTR, DWORD_PTR) {
    LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    if (msg == WM_KEYUP || msg == WM_LBUTTONUP || msg == WM_SETFOCUS)
        UpdateStatus();
    return r;
}

HWND CreateEdit(HWND parent) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL |
                  ES_WANTRETURN | ES_NOHIDESEL;
    if (!g_wrap) style |= WS_HSCROLL | ES_AUTOHSCROLL;
    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", style,
                                0, 0, 0, 0, parent, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
    SendMessageW(edit, EM_SETLIMITTEXT, 0, 0);
    SetWindowSubclass(edit, EditSubclassProc, 1, 0);
    if (g_font) SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    return edit;
}

void RecreateEdit() {
    std::wstring text = GetEditText();
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    bool modified = IsModified();
    DestroyWindow(g_edit);
    g_edit = CreateEdit(g_hwnd);
    SetWindowTextW(g_edit, text.c_str());
    SendMessageW(g_edit, EM_SETMODIFY, modified, 0);
    SendMessageW(g_edit, EM_SETSEL, selStart, selEnd);
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    SendMessageW(g_hwnd, WM_SIZE, 0, MAKELPARAM(rc.right, rc.bottom));
    SetFocus(g_edit);
}

void ApplyFont() {
    HFONT font = CreateFontIndirectW(&g_logFont);
    if (!font) return;
    if (g_font) DeleteObject(g_font);
    g_font = font;
    SendMessageW(g_edit, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    InvalidateRect(g_edit, nullptr, TRUE);
}

HMENU BuildMenu() {
    HMENU menu = CreateMenu();
    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, ID_FILE_NEW, L"新規(&N)\tCtrl+N");
    AppendMenuW(file, MF_STRING, ID_FILE_OPEN, L"開く(&O)...\tCtrl+O");
    AppendMenuW(file, MF_STRING, ID_FILE_SAVE, L"上書き保存(&S)\tCtrl+S");
    AppendMenuW(file, MF_STRING, ID_FILE_SAVE_AS, L"名前を付けて保存(&A)...");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"終了(&X)");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"ファイル(&F)");

    HMENU edit = CreatePopupMenu();
    AppendMenuW(edit, MF_STRING, ID_EDIT_UNDO, L"元に戻す(&U)\tCtrl+Z");
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_CUT, L"切り取り(&T)\tCtrl+X");
    AppendMenuW(edit, MF_STRING, ID_EDIT_COPY, L"コピー(&C)\tCtrl+C");
    AppendMenuW(edit, MF_STRING, ID_EDIT_PASTE, L"貼り付け(&P)\tCtrl+V");
    AppendMenuW(edit, MF_STRING, ID_EDIT_DELETE, L"削除(&L)\tDel");
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_FIND, L"検索(&F)...\tCtrl+F");
    AppendMenuW(edit, MF_STRING, ID_EDIT_FIND_NEXT, L"次を検索(&N)\tF3");
    AppendMenuW(edit, MF_STRING, ID_EDIT_REPLACE, L"置換(&R)...\tCtrl+H");
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_SELECT_ALL, L"すべて選択(&A)\tCtrl+A");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(edit), L"編集(&E)");

    HMENU format = CreatePopupMenu();
    AppendMenuW(format, MF_STRING | (g_wrap ? MF_CHECKED : MF_UNCHECKED),
                ID_FORMAT_WRAP, L"右端で折り返す(&W)");
    AppendMenuW(format, MF_STRING, ID_FORMAT_FONT, L"フォント(&F)...");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(format), L"書式(&O)");

    HMENU help = CreatePopupMenu();
    AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, L"Bruskey について(&A)");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"ヘルプ(&H)");
    return menu;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == g_findMsg && g_findMsg != 0) {
        auto* fr = reinterpret_cast<FINDREPLACEW*>(lParam);
        if (fr->Flags & FR_DIALOGTERM) g_findDlg = nullptr;
        else if (fr->Flags & FR_FINDNEXT) FindNext(true);
        else if (fr->Flags & FR_REPLACE) ReplaceOne();
        else if (fr->Flags & FR_REPLACEALL) ReplaceAll();
        return 0;
    }
    switch (msg) {
        case WM_CREATE: {
            g_hwnd = hwnd;
            g_status = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr,
                                       WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                       0, 0, 0, 0, hwnd, nullptr,
                                       GetModuleHandleW(nullptr), nullptr);
            int parts[] = {160, 300, 380, -1};
            SendMessageW(g_status, SB_SETPARTS, 4, reinterpret_cast<LPARAM>(parts));
            g_font = CreateFontIndirectW(&g_logFont);
            g_edit = CreateEdit(hwnd);
            DragAcceptFiles(hwnd, TRUE);
            return 0;
        }
        case WM_SIZE: {
            int w = LOWORD(lParam), h = HIWORD(lParam);
            SendMessageW(g_status, WM_SIZE, 0, 0);
            RECT sr;
            GetWindowRect(g_status, &sr);
            int statusH = sr.bottom - sr.top;
            MoveWindow(g_edit, 0, 0, w, h - statusH, TRUE);
            return 0;
        }
        case WM_SETFOCUS:
            SetFocus(g_edit);
            return 0;
        case WM_DROPFILES: {
            HDROP drop = reinterpret_cast<HDROP>(wParam);
            wchar_t path[MAX_PATH];
            if (DragQueryFileW(drop, 0, path, MAX_PATH) && ConfirmDiscard())
                LoadFile(path);
            DragFinish(drop);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (reinterpret_cast<HWND>(lParam) == g_edit && HIWORD(wParam) == EN_CHANGE) {
                UpdateTitle();
                UpdateStatus();
                return 0;
            }
            switch (id) {
                case ID_FILE_NEW: NewFile(); break;
                case ID_FILE_OPEN: OpenDialog(); break;
                case ID_FILE_SAVE: SaveFile(false); break;
                case ID_FILE_SAVE_AS: SaveFile(true); break;
                case ID_FILE_EXIT: PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
                case ID_EDIT_UNDO: SendMessageW(g_edit, EM_UNDO, 0, 0); break;
                case ID_EDIT_CUT: SendMessageW(g_edit, WM_CUT, 0, 0); break;
                case ID_EDIT_COPY: SendMessageW(g_edit, WM_COPY, 0, 0); break;
                case ID_EDIT_PASTE: SendMessageW(g_edit, WM_PASTE, 0, 0); break;
                case ID_EDIT_DELETE: SendMessageW(g_edit, WM_CLEAR, 0, 0); break;
                case ID_EDIT_SELECT_ALL: SendMessageW(g_edit, EM_SETSEL, 0, -1); break;
                case ID_EDIT_FIND: ShowFindDialog(false); break;
                case ID_EDIT_FIND_NEXT:
                    if (g_findText[0]) FindNext(false);
                    else ShowFindDialog(false);
                    break;
                case ID_EDIT_REPLACE: ShowFindDialog(true); break;
                case ID_FORMAT_WRAP: {
                    g_wrap = !g_wrap;
                    CheckMenuItem(GetMenu(hwnd), ID_FORMAT_WRAP,
                                  MF_BYCOMMAND | (g_wrap ? MF_CHECKED : MF_UNCHECKED));
                    RecreateEdit();
                    break;
                }
                case ID_FORMAT_FONT: {
                    CHOOSEFONTW cf{sizeof(cf)};
                    cf.hwndOwner = hwnd;
                    cf.lpLogFont = &g_logFont;
                    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
                    if (ChooseFontW(&cf)) ApplyFont();
                    break;
                }
                case ID_HELP_ABOUT:
                    MessageBoxW(hwnd,
                                L"Bruskey 0.1.1\n\n素っ気ないテキストエディタ。\n"
                                L"タブなし、セッション復元なし、AIなし。\n"
                                L"開いて、書いて、保存する。それだけです。",
                                kAppName, MB_OK | MB_ICONINFORMATION);
                    break;
            }
            SetFocus(g_edit);
            return 0;
        }
        case WM_CLOSE:
            if (!ConfirmDiscard()) return 0;
            SaveSettings();
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int showCmd) {
    // Per-monitor DPI awareness when available; harmless on older Windows.
    if (auto setCtx = reinterpret_cast<BOOL(WINAPI*)(HANDLE)>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext")))
        setCtx(reinterpret_cast<HANDLE>(-4));  // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);
    g_findMsg = RegisterWindowMessageW(FINDMSGSTRINGW);
    LoadSettings();

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, kClassName, kAppName,
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                900, 640, nullptr, BuildMenu(), hInst, nullptr);
    if (!hwnd) return 1;

    WINDOWPLACEMENT wp{sizeof(wp)};
    if (LoadPlacement(wp)) SetWindowPlacement(hwnd, &wp);
    ShowWindow(hwnd, showCmd);
    UpdateWindow(hwnd);

    // Optional file argument: strip surrounding quotes.
    std::wstring arg = cmdLine ? cmdLine : L"";
    size_t b = arg.find_first_not_of(L" \t");
    if (b != std::wstring::npos) {
        arg = arg.substr(b);
        if (!arg.empty() && arg.front() == L'"') {
            size_t e = arg.find(L'"', 1);
            arg = arg.substr(1, e == std::wstring::npos ? std::wstring::npos : e - 1);
        } else {
            size_t e = arg.find_first_of(L" \t");
            if (e != std::wstring::npos) arg = arg.substr(0, e);
        }
        if (!arg.empty()) LoadFile(arg);
    }
    UpdateTitle();
    UpdateStatus();
    SetFocus(g_edit);

    ACCEL accels[] = {
        {FCONTROL | FVIRTKEY, 'N', ID_FILE_NEW},
        {FCONTROL | FVIRTKEY, 'O', ID_FILE_OPEN},
        {FCONTROL | FVIRTKEY, 'S', ID_FILE_SAVE},
        {FCONTROL | FVIRTKEY, 'F', ID_EDIT_FIND},
        {FCONTROL | FVIRTKEY, 'H', ID_EDIT_REPLACE},
        {FCONTROL | FVIRTKEY, 'A', ID_EDIT_SELECT_ALL},
        {FVIRTKEY, VK_F3, ID_EDIT_FIND_NEXT},
    };
    HACCEL accel = CreateAcceleratorTableW(accels, ARRAYSIZE(accels));

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (g_findDlg && IsDialogMessageW(g_findDlg, &msg)) continue;
        if (!TranslateAcceleratorW(hwnd, accel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
