<!-- input: Local clipboard features, build options and the current Paste scope.
     output: Project introduction and the Windows desktop feature roadmap.
     update: Keep feature descriptions aligned with their owning directory documentation. -->
# MPaste

[Windows 面板材质对照](docs/verification/p03n-panel-material.md)包含同一组卡片在明暗背景上的预览，以及只使用合成历史的本机观察入口。

共享业务在 [app/](app/README.md)，系统能力在 [utils/](utils/README.md)，Widgets 与 Quick 宿主分别在 `widget/`、`quick/`。共享层的直接依赖由 [构建检查](cmake/README.md) 自动守卫；本轮重构与验证记录见 [de-entropy](docs/verification/de-entropy.md)。

当前 Paste 功能对应、已完成边界及“先样式、再功能”的顺序见[切片清单](docs/superpowers/plans/2026-12-06-paste-remaining-slices.md)。2026-12-06 起取消 P18 跨设备同步与共享。

Windows 包的 Qt 材料收集包含三模块的七份供应商构建配置。独立源码归档入口 `tools/windows/collect-qt-sources.ps1 -OutputRoot 'build/qt-source-6.11.2'` 保存经过固定 SHA-256 校验的 QtBase、QtDeclarative、QtSvg 6.11.2 完整源码归档、供应商配置与原始 SBOM，并生成伴随源码 ZIP 和逐项清单。命令、目录结构及当前交付范围见[Windows 开发工具](tools/windows/README.md)。

P02 adds an optional independent Qt Quick host (MPASTE_ENABLE_QUICK_UI=ON, --ui=quick) backed by the same C++ sessions/application as the default Widgets UI. Build with -WithTests -WithQuick in build/p02-qml-build; --ui=widgets selects the fallback. Real Quick desktop acceptance and Paste visual parity remain pending. See [P02 verification](docs/verification/p02-qml-adapter.md) and tools/windows/p02.ps1 -PrepareOnly for synthetic comparison.

Windows test builds also support `tools/windows/verify.ps1 -NativeClipboard` for opt-in cross-process text, HTML, plain-text and image export checks through the available hosts and a repeated synthetic profile. The check replaces the shared clipboard with synthetic content and retains readback reports. Physical hotkeys and foreground paste acceptance remain separate checks.

A modern clipboard manager for Windows and Linux, inspired by [Paste](https://pasteapp.io/) for macOS.

> MPaste has no affiliation with Paste for Mac. It is a Qt implementation inspired by that workflow and visual style.

Windows parity work is tracked in [the approved design](docs/superpowers/specs/2026-11-28-paste-windows-design.md). For a separate source build and synthetic regression environment, see [Windows development tools](tools/windows/README.md). Test builds support an explicit `--test-profile <absolute-directory>` with independent settings, history, logs and instance identity; system clipboard access requires the additional `--test-system-clipboard` flag. Daily startup retains its existing data and settings paths. The opt-in CMake `MPASTE_BUILD_TESTS` option enables profile tests, Windows paste-session and receiver-handshake tests, the synthetic fixture runner and a separate controlled paste receiver. The system test requires clicking **开始验证** inside that receiver and confirming native foreground before its ten paste rounds; diagnostics and profiles are retained.

Test builds provide `--mcp-sdk-host` with a fresh isolated profile for the official Python MCP SDK check. Setup and the focused client command are documented in [MCP isolated checks](tests/mcp/README.md). The [Windows Quick material preview](tools/windows/README.md) seeds its own synthetic profile before loading the normal window services.

GNU MinGW test builds split the Quick application contracts into responsibility-focused translation units while keeping one `ApplicationContracts` QTest registration; the split Debug build no longer needs `-Wa,-mbig-obj`.

Windows readback diagnostics correlate unique synthetic text with each run/round/request, observe key and MIME consumption stages, and keep bounded metadata journals. Negative protocol and local Qt editor tests run in the existing receiver test target without injecting system input; clipboard observation there is metadata only. A controller enqueue result never substitutes for exact receiver text.

For manual Windows acceptance, run `./tools/windows/manual.ps1` from PowerShell 7 after building with `-WithTests`. It creates four synthetic samples and isolated settings/history/logs, enables **Win+Alt+V** and a test tray exit, and replaces the shared clipboard with a synthetic startup value before capture begins. `-PrepareOnly` prepares files offscreen without desktop integration or system clipboard access. The extra `--test-interactive` permission is available only in Windows test builds; automatic profiles keep desktop integration disabled. See the [manual steps and acceptance limits](docs/verification/p01e-publication-recovery.md).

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

Get the latest build from [Releases](https://github.com/SeptemberHX/MPaste/releases):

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
- Optional local MCP access, disabled by default. Grant each client specific tools and boards in Widgets Settings → Privacy → Manage local MCP access, or the Quick tray menu → 本地 MCP 设置. The separate stdio bridge supports protocol `2026-07-28` and tools for history search, bounded plain-text reads and alias changes. Copy the generated command/args configuration into a compatible client. [Local MCP setup](mcp/README.md)

## Local writing

Local writing is disabled by default. Prepare a local llama.cpp `llama-server` executable and a GGUF model up to 3.5 GiB, then select both paths and enable local writing in Widgets Settings → Privacy → Local writing settings, or the Quick tray menu → 本地写作设置. In Quick, select one saved plain-text item and choose 本地润色 from its context menu. Review the result, then choose 复制结果 to copy it. The result window shows processing and copy feedback and provides retry, cancel and settings actions.

Related-item lookup has its own default-off switch in the same settings window and uses the selected local engine and model. In Quick, choose 查找相关条目 on one saved plain-text card, review the source-board scope, then choose 开始查找. The local model processes the selected text, limited to 2 KiB, and excerpts of at most 512 UTF-8 bytes from up to 8 recent eligible text items in that board. It returns up to 3 local items with a 前往条目 action. Unknown source applications, excluded applications, unsaved items, equal fingerprints and retained sensitive clipboard markers are filtered. Older records may lack source information or sensitive markers, reducing coverage and limiting sensitive-content detection. The focused synthetic contract validates the local mapping and privacy flow. Real-model semantic ranking and prompt performance still require validation.

Test builds support `MPaste --test-profile <absolute-isolated-directory> --writing-contracts`. Set `MPASTE_WRITING_CONTRACT_ENGINE` and `MPASTE_WRITING_CONTRACT_MODEL` to run real-model contracts. [Local writing contracts](tests/writing/README.md)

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
Widgets host. The package includes the MCP bridge, relative Qt paths, runtime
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

- [KDSingleApplication](https://github.com/KDAB/KDSingleApplication)
- Sound effects from [Zapsplat](https://www.zapsplat.com/)
- Icons by [Pixel Perfect](https://www.flaticon.com/authors/pixel-perfect) from [Flaticon](https://www.flaticon.com/)

## License

[GPLv3](LICENSE)

On GNOME Wayland, hotkeys also work for the XWayland preview: if the companion is not loaded, MPaste registers a GNOME custom shortcut that invokes `--toggle`. The companion takes over when available. This fallback only opens/closes MPaste; background clipboard capture and native automatic paste still require the companion. Shortcut changes are applied after editing finishes, and failed registrations restore the previous setting.

Context menus use consistent logical row/font sizing on GNOME and theme-aware action icons.

### Native menu backdrop blur

On GNOME 51 Wayland, the main panel, menus and dialogs use `ext-background-effect-v1` for real background blur with a translucent tint. This works directly through the compositor and does not need a new Shell extension session. Building this optional backend requires Qt 6.11+, `qt6-base-private-dev`, `libwayland-dev`, `libwayland-bin` and `wayland-protocols` containing the staging background-effect XML. Without these build dependencies or compositor support, menus use a translucent tint fallback.

Card hover tools blur the underlying card content locally because they share its Qt surface. The desktop backend applies blur only behind independent windows; it never blurs foreground text or controls.

On GNOME Wayland, each panel opening uses the pointer's monitor work-area width, including when switching between differently sized monitors. Qt leaves the width resizable so the compositor can apply the correct bounds before painting.


### P13d1 history retention settings

Widgets settings and the Quick tray share a dedicated retention editor with days, weeks, calendar months, calendar years and forever. Finite values range from 1 to 9999. Explicit saves confirm shorter periods, retain drafts on failure and apply through the next normal capture of a new history item. Pinned items are protected.

New profiles default to one calendar month. Complete valid legacy settings retain their saved period, including 30 days. Existing malformed settings conservatively keep history forever until explicitly corrected. Older executables read a finite projection capped at 9999 months, so permanent and large year values have limited fallback compatibility. An older Widgets UI can change the legacy keys while loading or re-saving. The new version detects edits when the legacy values differ from the projection, while edits that produce the same four scalar values remain indistinguishable.
