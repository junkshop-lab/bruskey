![Bruskey](bruskey-logo.png)

# Bruskey

A brusque text editor for Windows. Recent Notepad has grown tabs, session
restore, and menus that ask questions when you only want to paste. Bruskey
does none of that. It opens instantly, you write, you save. That is all.
The whole program is a single executable under 100 KB, and more than half
of that is the icon.

- Native Win32 (C++), a single executable under 100 KB (no C runtime, no STL)
- Opens and saves UTF-8, UTF-8 with BOM, UTF-16 LE, and Shift_JIS
- Keeps the file's encoding and line endings (CRLF / LF)
- Find and replace, word wrap toggle, font choice
- Drag and drop a file to open it
- Settings kept to a minimum: font, word wrap, window placement
- Two builds from one source: `Bruskey.exe` (English UI) and
  `Bruskey-ja.exe` (Japanese UI). No language toggle; pick the one you like
- Releases also include a ZIP containing both builds. If your security
  software deletes the bare executable on download, take the ZIP instead
  and extract it where you keep Bruskey

## Build

Built with GitHub Actions on Windows (MSVC). Pushes produce a `Bruskey.exe`
artifact. To build locally with the MSVC developer prompt:

```
rc bruskey.rc
cl /O1 /EHs-c- /GR- /GS- /Gy /std:c++17 /DUNICODE /D_UNICODE /utf-8 main.cpp bruskey.res /Fe:Bruskey.exe /link /SUBSYSTEM:WINDOWS /ENTRY:BruskeyEntry /NODEFAULTLIB /OPT:REF /OPT:ICF kernel32.lib user32.lib gdi32.lib comdlg32.lib comctl32.lib shell32.lib advapi32.lib
```

## License

MIT. Free to use, no warranty.

---

# Bruskey（日本語）

Windows用の、素っ気ないテキストエディタ。最近のメモ帳はタブやセッション
復元が付き、貼り付けるだけなのに大げさなメニューが出ます。Bruskeyは
そういうことをしません。すぐ開いて、書いて、保存する。それだけです。
プログラム全体で100KB以下の単体exeで、その半分以上はアイコンです。

- Win32ネイティブ（C++）の100KB以下の単体exe（Cランタイム・STLなし）
- UTF-8／UTF-8（BOM付き）／UTF-16 LE／Shift_JISの読み書き
- ファイルの文字コードと改行（CRLF／LF）はそのまま維持
- 検索・置換、折り返し切り替え、フォント選択
- ファイルのドラッグ＆ドロップで開く
- 設定は最小限（フォント、折り返し、ウィンドウ位置のみ）
- ソースは1つで、英語版 `Bruskey.exe` と日本語版 `Bruskey-ja.exe` の
  2種類をビルド。言語トグルはないので、好きな方を選んでください
- リリースには両方入りのZIPも付けます。セキュリティソフトが単体の
  exeをダウンロード時に削除する場合は、ZIPの方を落として、Bruskeyの
  置き場で展開してください

MITライセンス。自由に使ってください。無保証です。
