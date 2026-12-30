<div align="center">
  <img src="./resources/mpaste.png" width="112" alt="MyPaste">
  <h1>MyPaste</h1>
  <p>A modern clipboard manager for Windows and Linux, built with Qt 6 and Qt Quick, inspired by Paste for macOS.</p>
  <p>
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPLv3"></a>
    <img src="https://img.shields.io/badge/Qt-6.11-41CD52.svg" alt="Qt 6">
    <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg" alt="Platform">
  </p>
  <p><a href="README.md">简体中文</a> | <strong>English</strong></p>
</div>

---

> MyPaste is an independently evolved fork of [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste) (GPL-3.0), focusing on Windows desktop polish, an optional Qt Quick panel host (`--ui=quick`), custom pinboards, Paste Stack, and local OCR. MyPaste has no affiliation with Paste for Mac.

## Features

- **Qt Quick Horizontal Card Panel (`--ui=quick`)**: Light and dark themes with five card styles (**Still**, **Aurora**, **Glow**, **Borealis**, and **Poster**), native high-DPI Windows EXE source icons, smooth wheel/trackpad horizontal scrolling, and reduced-motion support. The classic Qt Widgets host (`--ui=widgets`) remains available.
- **Custom Pinboards & Archiving**: Create, color-code, rename, archive, and restore custom pinboards alongside clipboard history and favorites, with drag-and-drop organization and pinning.
- **Paste Stack**: Collect multiple items, paste sequentially or in reverse, undo the last consumption, switch between plain-text and rich-format modes, or detach into a compact floating stack beside the caret.
- **Expanded Preview & Inline Editors**: Press `Space` to preview text, images (with zoom), and OpenGraph link cards; edit plain/rich text or colors inline; paste or copy image items directly as standalone PNG files.
- **Local OCR & Multi-Facet Search**: Offline OCR text recognition with word highlights, plus combined filtering by keyword, content type, source application, and time range.
- **Privacy & Local Persistence**: Automatically skips password-manager secrets, supports app exclusion lists and Windows screen-capture exclusion (`SetWindowDisplayAffinity`), and stores history locally in `.mpaste` v7 (backward-compatible with v4–v6) with configurable retention.

## Download & Run

Get the latest build from [GitHub Releases](https://github.com/VicissitudeYW/MyPaste/releases):

- **Windows**: Extract `MPaste-<version>-win64.zip` and run:
  - `MPaste.exe --ui=quick --show` (Qt Quick panel)
  - `MPaste.exe --show` (Qt Widgets panel)
- **Ubuntu 26.10**: Install `mpaste_<version>_amd64.deb` via `sudo apt install ./mpaste_<version>_amd64.deb`, then enable the GNOME Wayland companion with `gnome-extensions enable mpaste@mpaste.local` and log out and back in.

### Configuration & Data Paths

- **Windows settings**: `HKEY_CURRENT_USER\Software\MPaste\MPaste`
- **Linux settings**: `~/.config/MPaste/MPaste.conf`
- **History folder**: `~/.MPaste` by default (configurable in Settings)

## Keyboard Shortcuts

### Main Panel

| Shortcut | Action |
|---|---|
| `Alt + Q` | Toggle panel (default) |
| `Alt + [1-9, 0]` | Quick select and paste |
| `Alt + Shift + [1-9, 0]` | Quick paste as plain text |
| `Ctrl + Enter` | Paste current selection as plain text |
| `Space` | Open / close expanded preview |
| `Left` / `Right` / `Home` / `End` | Navigate cards |
| `Tab` | Switch boards |
| Any printable character | Start searching |

### Floating Paste Stack

| Shortcut | Action |
|---|---|
| `1`–`9` | Paste item |
| `Shift + [1-9]` / `Shift + Enter` | Paste as plain text |
| `Up` / `Down`, `Enter` | Select and paste |
| `Tab` | Open full panel |
| `Esc` | Close |

## Repository Layout

| Directory | Responsibility |
|---|---|
| [app/](app/README.md) | Shared application layer (sessions, paste controller, Paste Stack, UI contracts) |
| [data/](data/README.md) | Data models, `.mpaste` persistence, and content decoders |
| [quick/](quick/README.md) | Qt Quick panel host, tray management, and C++/QML bridge |
| [qml/](qml/README.md) | Qt Quick UI components and dialogs |
| `widget/` | Classic Qt Widgets UI, settings, and about dialogs |
| [utils/](utils/README.md) | Clipboard monitor, OCR service, platform helpers, and runtime profiles |
| [tools/windows/](tools/windows/README.md) | Windows toolchain bootstrap, packaging, install, and verification scripts |

## Build from Source

### Windows (MinGW + Qt 6.11)

1. Build a portable package with PowerShell 7:

```powershell
./tools/windows/package.ps1
```

2. Or configure and build with CMake directly:

```sh
cmake -B build -DMPASTE_QT_ROOT=C:/Qt/6.11.2/mingw_64 -DMPASTE_ENABLE_QUICK_UI=ON
cmake --build build --parallel 1
```

### Linux

```sh
git clone https://github.com/VicissitudeYW/MyPaste
cd MyPaste
cmake -B build
cmake --build build -j8
```

## Credits & License

- Upstream project: [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste)
- [KDSingleApplication](https://github.com/KDAB/KDSingleApplication)
- Sound effects from [Zapsplat](https://www.zapsplat.com/) · Icons by [Pixel Perfect](https://www.flaticon.com/authors/pixel-perfect) from [Flaticon](https://www.flaticon.com/)

Licensed under [GPL-3.0](LICENSE). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for third-party notices.
