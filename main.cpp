// Bruskey - a brusque, plain text editor for Windows.
// No tabs, no session restore, no AI, no telemetry. It just opens, edits, saves.
// Written without the C runtime or STL to keep the executable under 100 KB.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

// The compiler may emit calls to these; provide them ourselves.
extern "C" void* __cdecl memset(void* dst, int v, size_t n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    while (n--) *d++ = static_cast<unsigned char>(v);
    return dst;
}
extern "C" void* __cdecl memcpy(void* dst, const void* src, size_t n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    const unsigned char* s = static_cast<const unsigned char*>(src);
    while (n--) *d++ = *s++;
    return dst;
}
extern "C" void* __cdecl memmove(void* dst, const void* src, size_t n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    const unsigned char* s = static_cast<const unsigned char*>(src);
    if (d < s) { while (n--) *d++ = *s++; }
    else { d += n; s += n; while (n--) *--d = *--s; }
    return dst;
}

// UI language is chosen at build time: define BRUSKEY_JA for Japanese,
// otherwise English. Two executables are built from this one source.
#ifdef BRUSKEY_JA
#define S_UNTITLED L"無題"
#define S_LINE_COL L"行 %d、列 %d"
#define S_CHARS L"%d 文字"
#define S_SAVE_CHANGES L"%s への変更を保存しますか？"
#define S_CANNOT_OPEN L"ファイルを開けませんでした。"
#define S_CANNOT_READ L"ファイルを読み込めませんでした。"
#define S_SJIS_LINE1 L"Shift_JISで表せない文字が含まれているため保存できません。\n"
#define S_SJIS_LINE2 L"「名前を付けて保存」でUTF-8のファイルとして保存してください。"
#define S_CANNOT_WRITE L"ファイルに書き込めませんでした。"
#define S_FILTER L"テキストファイル (*.txt)\0*.txt\0すべてのファイル (*.*)\0*.*\0"
#define S_NOT_FOUND L"見つかりませんでした。"
#define S_REPLACED L"%d 件置換しました。"
#define S_NEW L"新規(&N)\tCtrl+N"
#define S_OPEN L"開く(&O)...\tCtrl+O"
#define S_SAVE L"上書き保存(&S)\tCtrl+S"
#define S_SAVE_AS L"名前を付けて保存(&A)..."
#define S_EXIT L"終了(&X)"
#define S_FILE L"ファイル(&F)"
#define S_UNDO L"元に戻す(&U)\tCtrl+Z"
#define S_CUT L"切り取り(&T)\tCtrl+X"
#define S_COPY L"コピー(&C)\tCtrl+C"
#define S_PASTE L"貼り付け(&P)\tCtrl+V"
#define S_DELETE L"削除(&L)\tDel"
#define S_FIND L"検索(&F)...\tCtrl+F"
#define S_FIND_NEXT L"次を検索(&N)\tF3"
#define S_REPLACE L"置換(&R)...\tCtrl+H"
#define S_SELECT_ALL L"すべて選択(&A)\tCtrl+A"
#define S_EDIT L"編集(&E)"
#define S_WRAP L"右端で折り返す(&W)"
#define S_FONT L"フォント(&F)..."
#define S_FORMAT L"書式(&O)"
#define S_ABOUT_MENU L"Bruskey について(&A)"
#define S_HELP L"ヘルプ(&H)"
#define S_ABOUT1 L"素っ気ないテキストエディタ。\n"
#define S_ABOUT2 L"タブなし、セッション復元なし、AIなし。\n"
#define S_ABOUT3 L"開いて、書いて、保存する。それだけです。"
#else
#define S_UNTITLED L"Untitled"
#define S_LINE_COL L"Line %d, Column %d"
#define S_CHARS L"%d characters"
#define S_SAVE_CHANGES L"Save changes to %s?"
#define S_CANNOT_OPEN L"Could not open the file."
#define S_CANNOT_READ L"Could not read the file."
#define S_SJIS_LINE1 L"The text contains characters that cannot be represented in Shift_JIS.\n"
#define S_SJIS_LINE2 L"Use Save As to save it as a UTF-8 file."
#define S_CANNOT_WRITE L"Could not write to the file."
#define S_FILTER L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0"
#define S_NOT_FOUND L"Not found."
#define S_REPLACED L"Replaced %d occurrence(s)."
#define S_NEW L"New(&N)\tCtrl+N"
#define S_OPEN L"Open(&O)...\tCtrl+O"
#define S_SAVE L"Save(&S)\tCtrl+S"
#define S_SAVE_AS L"Save As(&A)..."
#define S_EXIT L"Exit(&X)"
#define S_FILE L"File(&F)"
#define S_UNDO L"Undo(&U)\tCtrl+Z"
#define S_CUT L"Cut(&T)\tCtrl+X"
#define S_COPY L"Copy(&C)\tCtrl+C"
#define S_PASTE L"Paste(&P)\tCtrl+V"
#define S_DELETE L"Delete(&L)\tDel"
#define S_FIND L"Find(&F)...\tCtrl+F"
#define S_FIND_NEXT L"Find Next(&N)\tF3"
#define S_REPLACE L"Replace(&R)...\tCtrl+H"
#define S_SELECT_ALL L"Select All(&A)\tCtrl+A"
#define S_EDIT L"Edit(&E)"
#define S_WRAP L"Word Wrap(&W)"
#define S_FONT L"Font(&F)..."
#define S_FORMAT L"Format(&O)"
#define S_ABOUT_MENU L"About Bruskey(&A)"
#define S_HELP L"Help(&H)"
#define S_ABOUT1 L"A brusque text editor.\n"
#define S_ABOUT2 L"No tabs, no session restore, no AI.\n"
#define S_ABOUT3 L"It opens, you write, you save. That is all."
#endif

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

enum Encoding { ENC_UTF8, ENC_UTF8_BOM, ENC_UTF16LE, ENC_SHIFTJIS };
enum Newline { NL_CRLF, NL_LF };

struct WBuf {
    wchar_t* p = nullptr;
    size_t len = 0;
    size_t cap = 0;
    void Free() { if (p) HeapFree(GetProcessHeap(), 0, p); p = nullptr; len = cap = 0; }
    bool Reserve(size_t need) {
        if (need <= cap) return true;
        size_t ncap = cap ? cap : 256;
        while (ncap < need) ncap *= 2;
        wchar_t* np = p ? static_cast<wchar_t*>(HeapReAlloc(GetProcessHeap(), 0, p, ncap * sizeof(wchar_t)))
                        : static_cast<wchar_t*>(HeapAlloc(GetProcessHeap(), 0, ncap * sizeof(wchar_t)));
        if (!np) return false;
        p = np; cap = ncap;
        return true;
    }
    bool Append(const wchar_t* s, size_t n) {
        if (!Reserve(len + n + 1)) return false;
        memcpy(p + len, s, n * sizeof(wchar_t));
        len += n;
        p[len] = L'\0';
        return true;
    }
    bool AppendStr(const wchar_t* s) { return Append(s, static_cast<size_t>(lstrlenW(s))); }
    bool AppendChar(wchar_t c) { return Append(&c, 1); }
    const wchar_t* CStr() const { return p ? p : L""; }
};

struct BBuf {
    char* p = nullptr;
    size_t len = 0;
    void Free() { if (p) HeapFree(GetProcessHeap(), 0, p); p = nullptr; len = 0; }
};

HWND g_hwnd = nullptr;
HWND g_edit = nullptr;
HWND g_status = nullptr;
HFONT g_font = nullptr;
LOGFONTW g_logFont{};
bool g_wrap = true;
wchar_t g_path[MAX_PATH] = L"";
Encoding g_encoding = ENC_UTF8;
Newline g_newline = NL_CRLF;
UINT g_findMsg = 0;
FINDREPLACEW g_fr{};
wchar_t g_findText[256] = L"";
wchar_t g_replaceText[256] = L"";
HWND g_findDlg = nullptr;

// Title/status refreshes are deferred out of key, click and EN_CHANGE
// handling, and held while an IME composition is in progress, so they
// never run in the middle of IME processing.
constexpr UINT kMsgRefresh = WM_APP + 1;
bool g_refreshPending = false;
bool g_composing = false;

void RequestRefresh() {
    if (!g_hwnd || g_refreshPending) return;
    g_refreshPending = true;
    PostMessageW(g_hwnd, kMsgRefresh, 0, 0);
}

bool GetEditText(WBuf& out) {
    int len = GetWindowTextLengthW(g_edit);
    if (!out.Reserve(static_cast<size_t>(len) + 1)) return false;
    GetWindowTextW(g_edit, out.p, len + 1);
    out.len = static_cast<size_t>(len);
    return true;
}

bool IsModified() { return SendMessageW(g_edit, EM_GETMODIFY, 0, 0) != 0; }

const wchar_t* EncodingName(Encoding e) {
    switch (e) {
        case ENC_UTF8: return L"UTF-8";
        case ENC_UTF8_BOM: return L"UTF-8 (BOM)";
        case ENC_UTF16LE: return L"UTF-16 LE";
        case ENC_SHIFTJIS: return L"Shift_JIS";
    }
    return L"";
}

const wchar_t* BaseName(const wchar_t* path) {
    const wchar_t* base = path;
    for (const wchar_t* s = path; *s; ++s)
        if (*s == L'\\' || *s == L'/') base = s + 1;
    return base;
}

void UpdateTitle() {
    wchar_t title[MAX_PATH + 32];
    wsprintfW(title, L"%s%s - %s", IsModified() ? L"* " : L"",
              g_path[0] ? BaseName(g_path) : S_UNTITLED, kAppName);
    static wchar_t lastTitle[MAX_PATH + 32] = L"";
    if (lstrcmpW(title, lastTitle) == 0) return;
    lstrcpyW(lastTitle, title);
    SetWindowTextW(g_hwnd, title);
}

void UpdateStatus() {
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    int line = static_cast<int>(SendMessageW(g_edit, EM_LINEFROMCHAR, selStart, 0));
    int lineStart = static_cast<int>(SendMessageW(g_edit, EM_LINEINDEX, line, 0));
    wchar_t parts[4][128];
    wsprintfW(parts[0], S_LINE_COL, line + 1,
              static_cast<int>(selStart) - lineStart + 1);
    lstrcpyW(parts[1], EncodingName(g_encoding));
    lstrcpyW(parts[2], g_newline == NL_CRLF ? L"CRLF" : L"LF");
    wsprintfW(parts[3], S_CHARS, GetWindowTextLengthW(g_edit));
    static wchar_t lastParts[4][128] = {};
    for (int i = 0; i < 4; ++i) {
        if (lstrcmpW(parts[i], lastParts[i]) == 0) continue;
        lstrcpyW(lastParts[i], parts[i]);
        SendMessageW(g_status, SB_SETTEXTW, i,
                     reinterpret_cast<LPARAM>(parts[i]));
    }
}

bool IsValidUtf8(const char* s, size_t n) {
    if (n == 0) return true;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s,
                                static_cast<int>(n), nullptr, 0) > 0;
}

bool Decode(const char* bytes, size_t size, WBuf& out, Encoding& enc) {
    const unsigned char* b = reinterpret_cast<const unsigned char*>(bytes);
    if (size >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) {
        enc = ENC_UTF8_BOM;
        int n = MultiByteToWideChar(CP_UTF8, 0, bytes + 3, static_cast<int>(size - 3), nullptr, 0);
        if (!out.Reserve(static_cast<size_t>(n) + 1)) return false;
        MultiByteToWideChar(CP_UTF8, 0, bytes + 3, static_cast<int>(size - 3), out.p, n);
        out.len = static_cast<size_t>(n);
        out.p[out.len] = L'\0';
        return true;
    }
    if (size >= 2 && b[0] == 0xFF && b[1] == 0xFE) {
        enc = ENC_UTF16LE;
        size_t chars = (size - 2) / 2;
        if (!out.Reserve(chars + 1)) return false;
        memcpy(out.p, bytes + 2, chars * 2);
        out.len = chars;
        out.p[out.len] = L'\0';
        return true;
    }
    UINT cp;
    if (IsValidUtf8(bytes, size)) { enc = ENC_UTF8; cp = CP_UTF8; }
    else { enc = ENC_SHIFTJIS; cp = 932; }
    int n = MultiByteToWideChar(cp, 0, bytes, static_cast<int>(size), nullptr, 0);
    if (!out.Reserve(static_cast<size_t>(n) + 1)) return false;
    MultiByteToWideChar(cp, 0, bytes, static_cast<int>(size), out.p, n);
    out.len = static_cast<size_t>(n);
    out.p[out.len] = L'\0';
    return true;
}

bool Encode(const wchar_t* text, size_t len, Encoding enc, BBuf& out) {
    out.Free();
    if (enc == ENC_UTF16LE) {
        out.p = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, len * 2 + 2));
        if (!out.p) return false;
        out.p[0] = static_cast<char>(0xFF);
        out.p[1] = static_cast<char>(0xFE);
        memcpy(out.p + 2, text, len * 2);
        out.len = len * 2 + 2;
        return true;
    }
    UINT cp = (enc == ENC_SHIFTJIS) ? 932 : CP_UTF8;
    size_t bom = (enc == ENC_UTF8_BOM) ? 3 : 0;
    BOOL usedDefault = FALSE;
    DWORD flags = (cp == 932) ? WC_NO_BEST_FIT_CHARS : 0;
    int n = WideCharToMultiByte(cp, flags, text, static_cast<int>(len), nullptr, 0,
                                nullptr, cp == 932 ? &usedDefault : nullptr);
    if (n < 0) return false;
    out.p = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, bom + static_cast<size_t>(n) + 1));
    if (!out.p) return false;
    if (bom) { out.p[0] = static_cast<char>(0xEF); out.p[1] = static_cast<char>(0xBB); out.p[2] = static_cast<char>(0xBF); }
    WideCharToMultiByte(cp, flags, text, static_cast<int>(len), out.p + bom, n,
                        nullptr, cp == 932 ? &usedDefault : nullptr);
    if (usedDefault) { out.Free(); return false; }
    out.len = bom + static_cast<size_t>(n);
    return true;
}

bool NormalizeToCrLf(const WBuf& in, WBuf& out, Newline& detected) {
    detected = NL_CRLF;
    bool seen = false;
    for (size_t i = 0; i < in.len; ++i) {
        wchar_t c = in.p[i];
        if (c == L'\r' || c == L'\n') {
            bool crlf = c == L'\r' && i + 1 < in.len && in.p[i + 1] == L'\n';
            if (!seen) { detected = (c == L'\n') ? NL_LF : NL_CRLF; seen = true; }
            if (crlf) ++i;
            if (!out.AppendStr(L"\r\n")) return false;
        } else if (!out.AppendChar(c)) return false;
    }
    if (!out.p) {
        if (!out.Reserve(1)) return false;
        out.p[0] = L'\0';
    }
    return true;
}

void LoadSettings() {
    g_logFont.lfHeight = -16;
    g_logFont.lfWeight = FW_NORMAL;
    g_logFont.lfCharSet = DEFAULT_CHARSET;
    lstrcpyW(g_logFont.lfFaceName, L"Yu Gothic UI");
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
        WINDOWPLACEMENT wp{};
        wp.length = sizeof(wp);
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

bool SaveFile(bool saveAs);

bool ConfirmDiscard() {
    if (!IsModified()) return true;
    wchar_t msg[MAX_PATH + 64];
    wsprintfW(msg, S_SAVE_CHANGES, g_path[0] ? g_path : S_UNTITLED);
    int r = MessageBoxW(g_hwnd, msg, kAppName, MB_YESNOCANCEL | MB_ICONQUESTION);
    if (r == IDCANCEL) return false;
    if (r == IDYES) return SaveFile(false);
    return true;
}

bool LoadFile(const wchar_t* path) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxW(g_hwnd, S_CANNOT_OPEN, kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(h, &size);
    BBuf bytes;
    bytes.p = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0,
                                           static_cast<size_t>(size.QuadPart) + 1));
    DWORD read = 0;
    bool ok = bytes.p &&
              (size.QuadPart == 0 ||
               ReadFile(h, bytes.p, static_cast<DWORD>(size.QuadPart), &read, nullptr));
    CloseHandle(h);
    if (!ok) {
        bytes.Free();
        MessageBoxW(g_hwnd, S_CANNOT_READ, kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    WBuf decoded, normalized;
    Encoding enc;
    Newline nl;
    ok = Decode(bytes.p, read, decoded, enc) && NormalizeToCrLf(decoded, normalized, nl);
    bytes.Free();
    decoded.Free();
    if (!ok) {
        normalized.Free();
        MessageBoxW(g_hwnd, S_CANNOT_READ, kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    g_encoding = enc;
    g_newline = nl;
    lstrcpynW(g_path, path, MAX_PATH);
    SetWindowTextW(g_edit, normalized.CStr());
    normalized.Free();
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    SendMessageW(g_edit, EM_SETSEL, 0, 0);
    UpdateTitle();
    UpdateStatus();
    return true;
}

bool SaveToPath(const wchar_t* path) {
    WBuf text;
    if (!GetEditText(text)) return false;
    if (g_newline == NL_LF) {
        size_t w = 0;
        for (size_t i = 0; i < text.len; ++i) {
            if (text.p[i] == L'\r' && i + 1 < text.len && text.p[i + 1] == L'\n') continue;
            text.p[w++] = text.p[i];
        }
        text.len = w;
        if (text.p) text.p[w] = L'\0';
    }
    BBuf bytes;
    bool encoded = Encode(text.CStr(), text.len, g_encoding, bytes);
    text.Free();
    if (!encoded) {
        MessageBoxW(g_hwnd,
                    S_SJIS_LINE1
                    S_SJIS_LINE2,
                    kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        bytes.Free();
        MessageBoxW(g_hwnd, S_CANNOT_WRITE, kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    DWORD written = 0;
    bool ok = bytes.len == 0 ||
              WriteFile(h, bytes.p, static_cast<DWORD>(bytes.len), &written, nullptr);
    CloseHandle(h);
    bytes.Free();
    if (!ok) {
        MessageBoxW(g_hwnd, S_CANNOT_WRITE, kAppName, MB_OK | MB_ICONERROR);
        return false;
    }
    lstrcpynW(g_path, path, MAX_PATH);
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    UpdateTitle();
    UpdateStatus();
    return true;
}

bool SaveFile(bool saveAs) {
    if (!saveAs && g_path[0]) return SaveToPath(g_path);
    wchar_t file[MAX_PATH] = L"";
    if (g_path[0]) lstrcpyW(file, g_path);
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = S_FILTER;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"txt";
    if (!GetSaveFileNameW(&ofn)) return false;
    if (!g_path[0]) g_encoding = ENC_UTF8;
    return SaveToPath(file);
}

void OpenDialog() {
    if (!ConfirmDiscard()) return;
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = S_FILTER;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) LoadFile(file);
}

void NewFile() {
    if (!ConfirmDiscard()) return;
    g_path[0] = L'\0';
    g_encoding = ENC_UTF8;
    g_newline = NL_CRLF;
    SetWindowTextW(g_edit, L"");
    SendMessageW(g_edit, EM_SETMODIFY, FALSE, 0);
    UpdateTitle();
    UpdateStatus();
}

wchar_t LowerChar(wchar_t c) {
    return static_cast<wchar_t>(reinterpret_cast<UINT_PTR>(
        CharLowerW(reinterpret_cast<LPWSTR>(static_cast<UINT_PTR>(c)))));
}

bool EqualAt(const wchar_t* text, size_t pos, const wchar_t* needle, size_t nlen, bool matchCase) {
    for (size_t i = 0; i < nlen; ++i) {
        wchar_t a = text[pos + i], b = needle[i];
        if (!matchCase) { a = LowerChar(a); b = LowerChar(b); }
        if (a != b) return false;
    }
    return true;
}

bool IsWordChar(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           (c >= L'0' && c <= L'9') || c == L'_';
}

bool WholeWordOk(const WBuf& text, size_t pos, size_t nlen) {
    if (!(g_fr.Flags & FR_WHOLEWORD)) return true;
    bool before = pos == 0 || !IsWordChar(text.p[pos - 1]);
    size_t after = pos + nlen;
    bool afterOk = after >= text.len || !IsWordChar(text.p[after]);
    return before && afterOk;
}

bool FindNext(bool fromDialog) {
    size_t nlen = static_cast<size_t>(lstrlenW(g_findText));
    if (nlen == 0) return false;
    WBuf text;
    if (!GetEditText(text)) return false;
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    bool down = (g_fr.Flags & FR_DOWN) != 0 || !fromDialog;
    bool matchCase = (g_fr.Flags & FR_MATCHCASE) != 0;
    long found = -1;
    if (text.len >= nlen) {
        if (down) {
            for (size_t i = selEnd; i + nlen <= text.len; ++i)
                if (EqualAt(text.p, i, g_findText, nlen, matchCase) && WholeWordOk(text, i, nlen)) { found = static_cast<long>(i); break; }
            if (found < 0)
                for (size_t i = 0; i < selEnd && i + nlen <= text.len; ++i)
                    if (EqualAt(text.p, i, g_findText, nlen, matchCase) && WholeWordOk(text, i, nlen)) { found = static_cast<long>(i); break; }
        } else {
            for (long i = static_cast<long>(selStart) - 1; i >= 0; --i)
                if (EqualAt(text.p, static_cast<size_t>(i), g_findText, nlen, matchCase) &&
                    WholeWordOk(text, static_cast<size_t>(i), nlen)) { found = i; break; }
            if (found < 0)
                for (long i = static_cast<long>(text.len - nlen); i >= static_cast<long>(selStart); --i)
                    if (EqualAt(text.p, static_cast<size_t>(i), g_findText, nlen, matchCase) &&
                        WholeWordOk(text, static_cast<size_t>(i), nlen)) { found = i; break; }
        }
    }
    text.Free();
    if (found < 0) {
        MessageBoxW(g_hwnd, S_NOT_FOUND, kAppName, MB_OK | MB_ICONINFORMATION);
        return false;
    }
    SendMessageW(g_edit, EM_SETSEL, found, found + static_cast<long>(nlen));
    SendMessageW(g_edit, EM_SCROLLCARET, 0, 0);
    return true;
}

void ReplaceOne() {
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    size_t nlen = static_cast<size_t>(lstrlenW(g_findText));
    WBuf text;
    if (GetEditText(text) && selEnd - selStart == nlen && selStart + nlen <= text.len &&
        EqualAt(text.p, selStart, g_findText, nlen, (g_fr.Flags & FR_MATCHCASE) != 0))
        SendMessageW(g_edit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(g_replaceText));
    text.Free();
    FindNext(true);
}

void ReplaceAll() {
    size_t nlen = static_cast<size_t>(lstrlenW(g_findText));
    if (nlen == 0) return;
    WBuf text, out;
    if (!GetEditText(text)) return;
    bool matchCase = (g_fr.Flags & FR_MATCHCASE) != 0;
    size_t count = 0;
    for (size_t i = 0; i < text.len;) {
        if (i + nlen <= text.len && EqualAt(text.p, i, g_findText, nlen, matchCase)) {
            out.AppendStr(g_replaceText);
            i += nlen;
            ++count;
        } else {
            out.AppendChar(text.p[i++]);
        }
    }
    text.Free();
    if (count == 0) {
        out.Free();
        MessageBoxW(g_hwnd, S_NOT_FOUND, kAppName, MB_OK | MB_ICONINFORMATION);
        return;
    }
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    SetWindowTextW(g_edit, out.CStr());
    out.Free();
    SendMessageW(g_edit, EM_SETMODIFY, TRUE, 0);
    SendMessageW(g_edit, EM_SETSEL, selStart, selStart);
    wchar_t buf[64];
    wsprintfW(buf, S_REPLACED, static_cast<int>(count));
    MessageBoxW(g_hwnd, buf, kAppName, MB_OK | MB_ICONINFORMATION);
    UpdateTitle();
    UpdateStatus();
}

void ShowFindDialog(bool replace) {
    if (g_findDlg) { SetForegroundWindow(g_findDlg); return; }
    memset(&g_fr, 0, sizeof(g_fr));
    g_fr.lStructSize = sizeof(g_fr);
    g_fr.hwndOwner = g_hwnd;
    g_fr.lpstrFindWhat = g_findText;
    g_fr.wFindWhatLen = ARRAYSIZE(g_findText);
    g_fr.lpstrReplaceWith = g_replaceText;
    g_fr.wReplaceWithLen = ARRAYSIZE(g_replaceText);
    g_fr.Flags = FR_DOWN;
    g_findDlg = replace ? ReplaceTextW(&g_fr) : FindTextW(&g_fr);
}

LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                  UINT_PTR, DWORD_PTR) {
    if (msg == WM_IME_STARTCOMPOSITION) g_composing = true;
    LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    if (msg == WM_IME_ENDCOMPOSITION) {
        g_composing = false;
        if (g_refreshPending) {
            g_refreshPending = false;
            RequestRefresh();
        }
    } else if (msg == WM_KEYUP || msg == WM_LBUTTONUP || msg == WM_SETFOCUS) {
        RequestRefresh();
    }
    return r;
}

HWND CreateEdit(HWND parent) {
    g_composing = false;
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
    WBuf text;
    GetEditText(text);
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(g_edit, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart),
                 reinterpret_cast<LPARAM>(&selEnd));
    bool modified = IsModified();
    DestroyWindow(g_edit);
    g_edit = CreateEdit(g_hwnd);
    SetWindowTextW(g_edit, text.CStr());
    text.Free();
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
    AppendMenuW(file, MF_STRING, ID_FILE_NEW, S_NEW);
    AppendMenuW(file, MF_STRING, ID_FILE_OPEN, S_OPEN);
    AppendMenuW(file, MF_STRING, ID_FILE_SAVE, S_SAVE);
    AppendMenuW(file, MF_STRING, ID_FILE_SAVE_AS, S_SAVE_AS);
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, S_EXIT);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), S_FILE);

    HMENU edit = CreatePopupMenu();
    AppendMenuW(edit, MF_STRING, ID_EDIT_UNDO, S_UNDO);
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_CUT, S_CUT);
    AppendMenuW(edit, MF_STRING, ID_EDIT_COPY, S_COPY);
    AppendMenuW(edit, MF_STRING, ID_EDIT_PASTE, S_PASTE);
    AppendMenuW(edit, MF_STRING, ID_EDIT_DELETE, S_DELETE);
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_FIND, S_FIND);
    AppendMenuW(edit, MF_STRING, ID_EDIT_FIND_NEXT, S_FIND_NEXT);
    AppendMenuW(edit, MF_STRING, ID_EDIT_REPLACE, S_REPLACE);
    AppendMenuW(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(edit, MF_STRING, ID_EDIT_SELECT_ALL, S_SELECT_ALL);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(edit), S_EDIT);

    HMENU format = CreatePopupMenu();
    AppendMenuW(format, MF_STRING | (g_wrap ? MF_CHECKED : MF_UNCHECKED),
                ID_FORMAT_WRAP, S_WRAP);
    AppendMenuW(format, MF_STRING, ID_FORMAT_FONT, S_FONT);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(format), S_FORMAT);

    HMENU help = CreatePopupMenu();
    AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, S_ABOUT_MENU);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), S_HELP);
    return menu;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == g_findMsg && g_findMsg != 0) {
        FINDREPLACEW* fr = reinterpret_cast<FINDREPLACEW*>(lParam);
        if (fr->Flags & FR_DIALOGTERM) g_findDlg = nullptr;
        else if (fr->Flags & FR_FINDNEXT) FindNext(true);
        else if (fr->Flags & FR_REPLACE) ReplaceOne();
        else if (fr->Flags & FR_REPLACEALL) ReplaceAll();
        return 0;
    }
    switch (msg) {
        case kMsgRefresh:
            g_refreshPending = false;
            if (g_composing) {
                // Held until WM_IME_ENDCOMPOSITION re-posts it.
                g_refreshPending = true;
            } else {
                UpdateTitle();
                UpdateStatus();
            }
            return 0;
        case WM_CREATE: {
            g_hwnd = hwnd;
            HICON icon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
            SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
            SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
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
            MoveWindow(g_edit, 0, 0, w, h - (sr.bottom - sr.top), TRUE);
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
            // Notifications from the edit control (EN_SETFOCUS, EN_KILLFOCUS,
            // EN_UPDATE, ...) must not fall through to the SetFocus below:
            // yanking focus back to the edit control while it is losing
            // focus, or while the IME is activating, breaks IME input.
            if (reinterpret_cast<HWND>(lParam) == g_edit) {
                if (HIWORD(wParam) == EN_CHANGE) RequestRefresh();
                return 0;
            }
            int id = LOWORD(wParam);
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
                case ID_FORMAT_WRAP:
                    g_wrap = !g_wrap;
                    CheckMenuItem(GetMenu(hwnd), ID_FORMAT_WRAP,
                                  MF_BYCOMMAND | (g_wrap ? MF_CHECKED : MF_UNCHECKED));
                    RecreateEdit();
                    break;
                case ID_FORMAT_FONT: {
                    CHOOSEFONTW cf{};
                    cf.lStructSize = sizeof(cf);
                    cf.hwndOwner = hwnd;
                    cf.lpLogFont = &g_logFont;
                    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
                    if (ChooseFontW(&cf)) ApplyFont();
                    break;
                }
                case ID_HELP_ABOUT:
                    MessageBoxW(hwnd,
                                L"Bruskey 0.2.11\n\n" S_ABOUT1
                                S_ABOUT2
                                S_ABOUT3,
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

int Run() {
    typedef BOOL (WINAPI* SetCtxFn)(HANDLE);
    SetCtxFn setCtx = reinterpret_cast<SetCtxFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"));
    if (setCtx) setCtx(reinterpret_cast<HANDLE>(-4));

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);
    g_findMsg = RegisterWindowMessageW(FINDMSGSTRINGW);
    LoadSettings();

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    wc.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, kClassName, kAppName,
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                900, 640, nullptr, BuildMenu(),
                                GetModuleHandleW(nullptr), nullptr);
    if (!hwnd) return 1;

    WINDOWPLACEMENT wp{};
    wp.length = sizeof(wp);
    if (LoadPlacement(wp)) SetWindowPlacement(hwnd, &wp);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);

    const wchar_t* cmd = GetCommandLineW();
    if (*cmd == L'"') { ++cmd; while (*cmd && *cmd != L'"') ++cmd; if (*cmd) ++cmd; }
    else { while (*cmd && *cmd != L' ' && *cmd != L'\t') ++cmd; }
    while (*cmd == L' ' || *cmd == L'\t') ++cmd;
    if (*cmd) {
        wchar_t arg[MAX_PATH];
        size_t i = 0;
        if (*cmd == L'"') {
            ++cmd;
            while (*cmd && *cmd != L'"' && i < MAX_PATH - 1) arg[i++] = *cmd++;
        } else {
            while (*cmd && *cmd != L' ' && *cmd != L'\t' && i < MAX_PATH - 1) arg[i++] = *cmd++;
        }
        arg[i] = L'\0';
        if (i) LoadFile(arg);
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

}  // namespace

extern "C" void WINAPI BruskeyEntry() {
    ExitProcess(static_cast<UINT>(Run()));
}
