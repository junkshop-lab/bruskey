# Bruskey

A plain, light text editor for Windows. No tabs, no session restore, no AI,
no telemetry. It opens, you write, you save. That is all.

- Native Win32 (C++), a single executable under 100 KB (no C runtime, no STL)
- Opens and saves UTF-8, UTF-8 with BOM, UTF-16 LE, and Shift_JIS
- Keeps the file's encoding and line endings (CRLF / LF)
- Find and replace, word wrap toggle, font choice
- Drag and drop a file to open it
- Settings kept to a minimum: font, word wrap, window placement

## Build

Built with GitHub Actions on Windows (MSVC). Pushes produce a `Bruskey.exe`
artifact. To build locally with the MSVC developer prompt:

```
cl /O1 /EHs-c- /GR- /GS- /Gy /std:c++17 /DUNICODE /D_UNICODE /utf-8 main.cpp /Fe:Bruskey.exe /link /SUBSYSTEM:WINDOWS /ENTRY:BruskeyEntry /NODEFAULTLIB /OPT:REF /OPT:ICF kernel32.lib user32.lib gdi32.lib comdlg32.lib comctl32.lib shell32.lib advapi32.lib
```

## License

MIT. Free to use, no warranty.

---

# Bruskey（日本語）

Windows用の、素っ気ないテキストエディタ。タブなし、セッション復元なし、
AIなし。開いて、書いて、保存する。それだけです。

- Win32ネイティブ（C++）の100KB以下の単体exe（Cランタイム・STLなし）
- UTF-8／UTF-8（BOM付き）／UTF-16 LE／Shift_JISの読み書き
- ファイルの文字コードと改行（CRLF／LF）はそのまま維持
- 検索・置換、折り返し切り替え、フォント選択
- ファイルのドラッグ＆ドロップで開く
- 設定は最小限（フォント、折り返し、ウィンドウ位置のみ）

MITライセンス。自由に使ってください。無保証です。
