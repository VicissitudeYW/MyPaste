# MyPaste (MPaste)

A modern clipboard manager for Windows and Linux, inspired by [Paste](https://pasteapp.io/) for macOS.

> This repository is an independently evolved fork of [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste) (GPL-3.0), with enhanced Windows desktop support, an optional Qt Quick panel host (`--ui=quick`), local OCR, refined card styles, and privacy controls. MyPaste has no affiliation with Paste for Mac.

![MPaste on GNOME, dark theme, Still cards](./screenshot/panel-still-dark.png)

<table>
  <tr>
    <td><img src="./screenshot/panel-aurora-dark.png" alt="Aurora cards"></td>
    <td><img src="./screenshot/panel-still-light.png" alt="Light theme"></td>
  </tr>
  <tr>
    <td align="center">Aurora cards: the app's colour as a corner light</td>
    <td align="center">Light theme</td>
  </tr>
</table>

![Poster cards: each item set as a poster](./screenshot/panel-poster-dark.png)

| Preview (`Space`) | Quick paste stack beside the caret |
|---|---|
| ![Preview](./screenshot/preview.png) | ![Quick paste stack](./screenshot/quick-paste-stack.png) |

| Details | First-run guide |
|---|---|
| ![Details](./screenshot/details.png) | ![First-run guide](./screenshot/onboarding.png) |

![Settings, text recognition](./screenshot/settings.png)

<sub>Screenshots are taken in an isolated GNOME 51 session with made-up sample content, by `tools/screenshots/take.py`.</sub>

## Download

Get the latest build from [Releases](https://github.com/VicissitudeYW/MyPaste/releases):

- **Windows** — `MPaste-<version>-win64.zip`: unzip and run `MPaste.exe`.
- **Ubuntu 26.10** — `mpaste_<version>_amd64.deb`: `sudo apt install ./mpaste_<version>_amd64.deb`. On GNOME Wayland,
  enable the companion once with `gnome-extensions enable mpaste@mpaste.local` and log out and back in.

Other Linux setups can build from source (below).

## Features

- Clipboard history for text, links, rich text, images, files, colors, and Office clipboard payloads.
- Five card styles: **Still**, a neutral card with the content first; **Aurora**, the source app's colour as a light in the card's corner; **Glow**, that colour washed down from the card's top with its icon lit; **Borealis**, glass cards over northern lights across the panel; and **Poster**, where each item is set as a poster of its own between the same header and caption (code on a phosphor screen or in an editor, a number that fills the card, a key as a ticket stub, a link as a cover in its site's colour, rich text as a pull quote or an article, a file as a slab with its extension in giant letters, a folder as a manila folder, a colour as a printer's chip). Light and dark themes.
- Every item records the app it was copied from (name and icon) and when; the list marks where the day changes.
- Text cards recognise colours, single links and shell commands; long strips and tall pages are shown whole.
- Separate clipboard and favorites boards, with independent pinning and favoriting.
- A short first-run guide that has you press the hotkey and paste in a practice row; shown again from Settings → About.
- Keyword search and content-type filters.
- Paged and continuous history browsing modes.
- Quick paste shortcuts: `Alt+[1-9, 0]` to paste by visible position.
- Two activation layouts for the global hotkey: the bottom panel, or a compact stack of the nine most recent items beside the text caret (Settings → Shortcuts → Opens). In the stack, `1`–`9` paste, `Shift` pastes plain text, typing filters and `Tab` opens the full panel.
- Plain-text paste shortcuts: `Ctrl+Enter` for the current selection, or `Alt+Shift+[1-9, 0]` for quick slots.
- Preview window on `Space` that fits its content, with Paste, Copy, text recognition (OCR) and Save as; image zoom.
- Privacy: what a password manager marks as secret is never recorded, nor are copies from apps you list (Settings → Privacy, on by default). Windows can optionally exclude MPaste windows from supported screen-capture paths. [SetWindowDisplayAffinity documentation](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowdisplayaffinity)
- Detailed inspector dialog for viewing normalized content and raw MIME data.
- Alias rename, pin-to-top, multi-select, batch favorite/unfavorite, and batch delete actions.
- Export selected items to image, HTML, or text files when supported.
- Link preview fetching with OpenGraph metadata, preview images, and favicons.
- Persistent history stored in `.mpaste` files with embedded preview thumbnails.
- Current on-disk format is `.mpaste v7` (adds the source application's name); older v4–v6 files are still readable, but older MPaste builds cannot read v7.
- Configurable history retention, item scale, theme, card style, sound, and paste shortcut mode.
- Configurable global hotkey and optional auto-paste on selection.
- Configurable local history folder with file-change monitoring.

## Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `Alt+[1-9, 0]` | Quick select and paste |
| `Alt+Shift+[1-9, 0]` | Quick select and paste as plain text |
| `Ctrl+Enter` | Paste current selection as plain text |
| `Space` | Open or close preview |
| `Left` / `Right` | Move selection |
| `Home` / `End` | Jump to start or end |
| `Tab` | Switch boards |
| Any printable character | Start search |

Hold `Alt` to show shortcut hints on visible cards.

In the stack beside the caret:

| Shortcut | Action |
|---|---|
| `1`–`9` | Paste that item |
| `Shift+[1-9]` / `Shift+Enter` | Paste as plain text |
| `Up` / `Down`, `Enter` | Select, paste |
| Any other printable character | Filter the recent items |
| `Tab` | Open the full panel |
| `Esc` | Close |

The stack opens below the caret (above or beside it when there is no room). On GNOME Wayland the companion reads the caret from GNOME's input method or, for fcitx, from ubuntu-tools' kimpanel; on Windows from the Win32 caret. Otherwise it opens at the pointer.

## Platform Notes

### Windows

- Default global hotkey is `Alt+Q`, but it is configurable in settings.
- Alt-based hotkeys have extra handling to avoid ribbon keytip conflicts in Office and WPS.
- Paste injection supports multiple modes, including `Ctrl+V`, `Shift+Insert`, `Ctrl+Shift+V`, and `Alt+Insert`.
- Explorer integration can reveal copied files from the item context menu.
- Settings → Privacy can optionally exclude MPaste top-level windows from supported screen-capture paths. The effect depends on Windows composition and the capture application. [SetWindowDisplayAffinity documentation](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowdisplayaffinity)

### Linux

- Linux supports X11 and GNOME 51 Wayland (Ubuntu 26.10) with the bundled companion extension.
- X11 build/runtime integration depends on X11, `xcb-keysyms`, and `xdo` / `xdotool`; GNOME Wayland integration uses Qt DBus.
- On GNOME Wayland, install the companion after building: `python3 tools/install_gnome_wayland.py --autostart`, then log out and log back in. See [Wayland setup](extensions/README.md). Source-app icons are resolved through GNOME (unknown apps use a fallback); other Wayland desktops are not supported by this bridge.
- On GNOME, [Focus My Window](https://extensions.gnome.org/extension/1005/focus-my-window/) can improve focus restoration after the global hotkey.
- The `.deb` (from [Releases](https://github.com/SeptemberHX/MPaste/releases), or built as below) installs MPaste for every user, starts it at login and ships the GNOME companion; each user enables the companion once with `gnome-extensions enable mpaste@mpaste.local` and logs in again.

## Configuration

MPaste uses `QSettings` for application preferences.

- Linux typically stores settings in `~/.config/MPaste/MPaste.conf`.
- Windows typically stores settings under `HKEY_CURRENT_USER\Software\MPaste\MPaste`.
- Clipboard history is stored separately under the configured save folder, which defaults to `~/.MPaste`.

Default settings:

| Setting | Default |
|---|---|
| Retention policy | One calendar month for a new profile. Previously saved valid periods are preserved. |
| History save folder | `~/.MPaste` |
| Auto paste | `On` |
| Paste shortcut mode | `Auto` |
| Theme | `Dark` |
| Card style | Still |
| Skip password managers' secrets | `On` |
| History view mode | `Paged` |
| Item scale | `100%` |
| Copy sound | `On` |
| Global hotkey | `Alt+Q` |
| Hotkey opens | Bottom panel |

## Build from Source

### Requirements

- C++17 compiler
- CMake 3.16+
- Qt 6 with `Widgets`, `Network`, `Xml`, and `LinguistTools`

Linux builds also require:

- `pkg-config`
- X11 development headers/libraries
- `xcb-keysyms`
- `xdo` / `libxdo`
- Qt 6 DBus development files

Package names vary by distro. Install the Qt 6 development packages plus the libraries above before configuring the project.

### Linux

```sh
git clone https://github.com/SeptemberHX/MPaste
cd MPaste
cmake -B build
cmake --build build -j8
```

### Ubuntu 26.10 / GNOME Wayland

System build dependencies (if not already installed):

```sh
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-wayland libx11-dev libxcb-keysyms1-dev libxdo-dev libonnxruntime-dev
cmake -S . -B build
cmake --build build -j4
python3 tools/install_gnome_wayland.py --autostart
```

Log out and back in once to load the new extension. Alt+Q opens the panel;
selecting an item restores the original window and pastes it. `--show` opens the
panel on first launch. `MPASTE_LOG_DIR` optionally redirects application logs. The log records
the size of copied text, not the text; `MPASTE_LOG_CLIPBOARD_TEXT=1` adds a
short excerpt for debugging.
To run the isolated desktop regression, use `python3 tests/gnome-wayland/run.py`.

To build the Debian package instead of installing for one user:

```sh
cmake -S . -B build-deb -DCMAKE_BUILD_TYPE=Release
cmake --build build-deb -j4
(cd build-deb && cpack -G DEB)   # build-deb/mpaste_<version>_<arch>.deb
sudo apt install ./build-deb/mpaste_*.deb
```

The package depends on the distribution's Qt 6 (its libraries are read from the
binary by `dpkg-shlibdeps`), installs `/usr/bin/MPaste`, a menu entry, a login
autostart entry (`/etc/xdg/autostart`) and the companion under
`/usr/share/gnome-shell/extensions`. A per-user install from
`tools/install_gnome_wayland.py` takes precedence over it.

### Windows

For a current-source portable package with the optional Quick host, prepare the
Windows toolchain with Quick support and run `./tools/windows/package.ps1` in
PowerShell 7. Each run uses a new repository-local build directory and records
the source revision, dirty state and packaged binary/ZIP SHA-256 values in
`package-result.json`. Extract the complete ZIP, then run
`MPaste.exe --ui=quick --show` for Quick or `MPaste.exe --show` for the default
Widgets host. The package includes relative Qt paths, runtime
dependencies, application translations, GPL license and upstream credits. Every
Windows CMake `package` invocation also collects available original Qt 6.11.2
SBOM, complete `include/QtZlib/zlib.h` and `include/QtPng/png.h` headers, and
MinGW 13.1.0 license materials before creating the ZIP. It also copies three
checked-in QtBase GPLv2, GPLv3 and LGPLv3 originals and five libjpeg-turbo 3.2.0
license, copyright and attribution originals under `licenses/qt/qtbase-6.11.2/`.
The package additionally collects 83 QtBase originals for Core, Gui, Network
and Windows plugin dependencies, including HarfBuzz, FreeType, PCRE2/SLJIT,
compression, image and graphics component materials. Three additional
copyright-bearing originals cover the HarfBuzz configuration and COLRv1 code
and the smooth-scaling source file. The adjacent `SOURCES.tsv`
records the fixed official source commit, URLs, byte lengths and SHA-256 values
for all 94 originals and is checked against available files. Another 11
QtDeclarative and three QtSvg originals cover masm, Yoga and XSVG, including
license texts, attribution, REUSE mappings and selected copyright-bearing
headers and the masm YarrErrorCode.cpp notice. Their module-specific directories
and source records under
`licenses/qt/` retain their own fixed official commits. Collection and package
verification check 108 originals and three source records offline. The headers retain the
directly observed zlib 1.3.2 and libpng 1.6.58 versions and original copyright
and permission text under `licenses/qt/include/`. The package
includes source/package SHA-256 material indexes and an actual payload index.
Collection status remains `partial`, with unavailable sources and open Qt
license text, embedded notices, resource provenance and corresponding source
obligations recorded in `licenses/STATUS.md`. Original SBOM checksum differences
remain unresolved. See [third-party notices](THIRD_PARTY_NOTICES.md).
See [Windows development tools](tools/windows/README.md).

```sh
cmake -B build -DMPASTE_QT_ROOT=C:/Qt/6.11.2/mingw_64
cmake --build build
```

Optional CMake flags:

| Flag | Description |
|---|---|
| `-DMPASTE_QT_ROOT=<path>` | Qt installation prefix |
| `-DMPASTE_MINGW_BIN_DIR=<path>` | MinGW runtime directory used for Windows deployment |
| `-DMPASTE_ENABLE_WINDOWS_DEPLOY=OFF` | Disable post-build Windows deployment packaging |

### Releasing

`.github/workflows/release.yml` builds the Windows zip (MinGW, Qt 6.11, the same Qt as the .deb) and the
Ubuntu 26.10 `.deb` on GitHub Actions. To release:

1. Set the version in `CMakeLists.txt` (`_VERSION_MAJOR/MINOR/PATCH`) and rename
   `## Unreleased` in `CHANGELOG.md` to `## <version>`.
2. Commit, then push a tag with that version: `git tag 0.8.1 && git push origin 0.8.1`
   (`v0.8.1` works too).

The workflow stops if the tag and `CMakeLists.txt` disagree; otherwise it publishes
a GitHub release with both packages, its notes taken from that CHANGELOG section.
Running the workflow by hand (Actions → Release → Run workflow) builds the
packages as artifacts without releasing — a dry run before tagging.

### Rendering Backend

You can control the OpenGL backend with the `MPASTE_OPENGL_BACKEND` environment variable:

| Value | Behavior |
|---|---|
| `auto` | System default |
| `gles` | Force OpenGL ES |
| `software` | Force software rendering |
| `software-gles` | Force OpenGL ES with software fallback attributes |

## Credits

- Upstream project: [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste)
- [KDSingleApplication](https://github.com/KDAB/KDSingleApplication)
- Sound effects from [Zapsplat](https://www.zapsplat.com/)
- Icons by [Pixel Perfect](https://www.flaticon.com/authors/pixel-perfect) from [Flaticon](https://www.flaticon.com/)

## License

[GPLv3](LICENSE)

On GNOME Wayland, hotkeys also work for the XWayland preview: if the companion is not loaded, MPaste registers a GNOME custom shortcut that invokes `--toggle`. The companion takes over when available. This fallback only opens/closes MPaste; background clipboard capture and native automatic paste still require the companion. Shortcut changes are applied after editing finishes, and failed registrations restore the previous setting.

Context menus use consistent logical row/font sizing on GNOME and theme-aware action icons.
