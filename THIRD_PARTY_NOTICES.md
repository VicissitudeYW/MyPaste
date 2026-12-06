# Third-party materials for the Windows portable package

MyPaste is based on [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste) and retains the upstream GPL-3.0 license and attribution. The fork source is available at [VicissitudeYW/MyPaste](https://github.com/VicissitudeYW/MyPaste). The package includes the project GPLv3 text in `LICENSE`.

The material collection targets the fixed Qt 6.11.2 and MinGW 13.1.0 Windows toolchain. It copies available original local files and checked-in upstream license texts, and records missing expected sources in `licenses/STATUS.md`. Its status remains `partial` because complete license texts, component notices, resource provenance and corresponding source obligations still require work. This inventory provides no complete compliance verdict.

## Qt 6.11.2

The package uses Qt libraries, plugins and QML modules, including the Base, Declarative and SVG module families. The available upstream JSON SPDX records are copied without modification from the Qt installation's `sbom/` directory.

- `licenses/qt/qtbase-6.11.2.spdx.json`
- `licenses/qt/qtdeclarative-6.11.2.spdx.json`
- `licenses/qt/qtsvg-6.11.2.spdx.json`

The collector also includes the supplier's `config_qtbase.opt`,
`config_qtbase.summary`, `config_qtdeclarative.opt`,
`config_qtdeclarative.summary`, `config_qtsvg.opt`, `config_qtsvg.summary`
and `mkspecs/qconfig.pri` under `licenses/qt/`, retaining their original bytes
and paths. These records describe the supplier's build options and environment.

The separate `tools/windows/collect-qt-sources.ps1` entry downloads the official
complete QtBase, QtDeclarative and QtSvg 6.11.2 source archives, checks fixed
published SHA-256 values and creates `MPaste-qt-6.11.2-source.zip`. It includes
the seven supplier configuration files and three original SBOMs, with source
URLs, fixed module commit identities and a per-file byte/hash manifest.
The ZIP stores those materials below `MPaste/` and the manifest at its root.
An identical-binary Qt rebuild has not been verified. Run the documented entry
and distribute its output alongside a corresponding binary package.

These records describe upstream module scope, which also includes components and build tools outside this portable package. Existing copyright and SPDX headers in shipped QML files are retained. The JSON includes copyright statements, license expressions and some extracted license text. Qt Base includes PCRE2 exception, ICC, Lcs-Telegraphics, SHA1 public-domain and Qt commercial license references. The other two records also include a Qt commercial license reference. These commercial options do not establish that this fork has commercial authorization.

The collector also copies the following complete original headers from the Qt installation when available, preserving their bytes and their copyright, disclaimer and permission text.

| Package path | Original source path | Directly observed header contents |
| --- | --- | --- |
| `licenses/qt/include/QtZlib/zlib.h` | `include/QtZlib/zlib.h` | zlib 1.3.2, copyright 1995–2026 Jean-loup Gailly and Mark Adler, with its permission text and three conditions |
| `licenses/qt/include/QtPng/png.h` | `include/QtPng/png.h` | libpng 1.6.58, copyright and contributor statements, PNG Reference Library License versions 2 and 1, and their disclaimers and permission terms |

These headers provide the original license text carried by the supplied zlib and libpng headers. The libpng header also identifies other copyright owners and licenses for some contrib and generated files. Complete component material and corresponding source obligations remain open.

The package also includes the original `GPL-2.0-only.txt`, `GPL-3.0-only.txt` and `LGPL-3.0-only.txt` under `licenses/qt/qtbase-6.11.2/LICENSES/`. These texts come from the official QtBase commit `ef55f427f2c8b410d34f8a7681020a3000cf6866`, identified by the local QtBase SBOM and the upstream v6.11.2 tag. The adjacent `SOURCES.tsv` records each upstream path, full commit, official URL, byte length and SHA-256. The repository preserves the downloaded original bytes, and package collection uses the checked-in copies offline. Source records are checked against available originals during collection and package verification.

The same QtBase commit supplies the libjpeg-turbo 3.2.0 originals under
`licenses/qt/qtbase-6.11.2/src/3rdparty/libjpeg/`. The package includes `LICENSE`,
`ijg-license.txt`, `README.ijg`, `COPYRIGHT.txt` and `qt_attribution.json`. The
QtBase SBOM records the JPEG plugin dependency on BundledLibjpeg, and the
portable payload contains `imageformats/qjpeg.dll`. These five originals are
also covered by `SOURCES.tsv` and the offline byte verification.

This software is based in part on the work of the Independent JPEG Group.

The package additionally includes 83 QtBase originals covering Core, Gui,
Network and Windows plugin dependencies. They retain the same source commit
and upstream paths under `licenses/qt/qtbase-6.11.2/`, with 94 originals in
`SOURCES.tsv` overall after the additional copyright-bearing files below. Their material groups include the following.

| Material group | Included originals |
| --- | --- |
| Fonts and text | HarfBuzz 14.3.0 COPYING and AUTHORS, FreeType 2.14.3 main and referenced licenses, BDF/PCF/zlib notices and referenced copyright files, AGLFN, Unicode UCD/CLDR and emoji segmenter materials |
| Matching, serialization and hashes | PCRE2 10.47 and SLJIT licenses and authors, double-conversion 3.4.0, TinyCBOR 7.0, MD4C 0.5.3, tl::expected, SipHash, BLAKE2, MD4/MD5, SHA1/SHA3 and RFC6234 notices or copyright-bearing source files |
| Images and graphics | libpng 1.6.58, ICC profile, D3D12MemoryAllocator, VulkanMemoryAllocator 3.2.1, OpenGL/ES headers, Vulkan registry, grayraster, smooth scaling, X Server helper, D3D12 mipmap, Wintab and WebGradients materials |
| Compression and network data | zlib 1.3.2, libpsl and Public Suffix List notices, plus the original Qt attribution records |
| Shared license texts | Apache-2.0, CC0-1.0, Unicode-3.0 and the SHA1 public-domain text |

The FreeType license, copyright statements and referenced files are preserved
under `src/3rdparty/freetype/`. Portions of this software are copyright © 2026
The FreeType Project (www.freetype.org). All rights reserved.

These materials preserve component-specific scope. The FreeType gzip header
identifies its embedded zlib as 1.3.1 / 2024, while the separate QtBase zlib
component identifies 1.3.2. The original libpsl, SHA3 and corelib/text attribution
files contain raw newlines in strings and are preserved byte for byte.

Some referenced files remain unavailable at this fixed QtBase commit.
PCRE2 refers to `deps/sljit/LICENSE`, while its Qt attribution specifies the
included root `LICENSE-SLJIT`. Smooth scaling refers to `COPYING.PLAIN`, while
`LICENSE.QIMAGETRANSFORM.txt` contains the BSD-2-Clause and Imlib2 texts. The same fixed commit also supplies the original HarfBuzz `config.h` with
Konstantin Ritt and Qt notices, `src/OT/Color/COLR/colrv1-depend.hh` with its
2025 Skef Iterum notice, and `src/gui/painting/qimagescale.cpp` with the
smooth-scaling copyright statements. The painting attribution identifies that
exact source file. These files are covered by the module provenance and offline
byte checks. Complete per-file HarfBuzz and smooth-scaling copyright lists
remain open.

The package also includes 11 QtDeclarative originals under
`licenses/qt/qtdeclarative-6.11.2/` and three QtSvg originals under
`licenses/qt/qtsvg-6.11.2/`. Each module has its own `SOURCES.tsv`, fixed official
commit, URLs, byte lengths and SHA-256 values. The commits are
`4e3399c26ec57246c08de019cfcbda8d23604cfa` for QtDeclarative and
`17ca512f903f935282ebeca496aac5d11ba4199a` for QtSvg, matching their local SBOM
source locations and upstream v6.11.2 tags.

| Material group | Included originals |
| --- | --- |
| JavaScriptCore Macro Assembler | Main BSD-2-Clause LICENSE, Qt attribution, REUSE mapping, x86_64 assembler and udis86 copyright-bearing headers, and the Unlicense text referenced by its mapping |
| Yoga 2.0.1 | MIT LICENSE, Qt attribution, REUSE mapping and Yoga.h with its original copyright and permission text |
| XSVG | HPND-sell-variant LICENSE.XSVG.txt, Qt attribution and REUSE mapping |

The material set retains the masm aggregate attribution, selected headers and
`src/3rdparty/masm/yarr/YarrErrorCode.cpp` with its 2017 Yusuke Suzuki notice.
The full per-file copyright coverage, exact compiled file selection and all
license variants remain open. Yoga retains the Facebook, Meta and Qt notices
in their respective originals. The XSVG mapping refers to `qsvghandler.cpp`.
The upstream attribution, main license and REUSE mapping retain that scope.

A prior P15a audit matched packaged Qt files to the corresponding originals in the local toolkit. It also found differences between original SBOM DLL checksum records and the actual Qt DLLs. The cause remains unproven. The original JSON checksums are preserved. The current `licenses/payload-sha256.tsv` records the actual shipped bytes and establishes the current payload inventory. It makes no SBOM checksum equality claim.

## MinGW 13.1.0

Available ordinary files from the toolchain's following directories are copied with their relative paths preserved. Their original text and applicability statements remain authoritative for each material.

| Package directory | Original source directory | Material scope |
| --- | --- | --- |
| `licenses/mingw/gcc/` | `licenses/gcc/` | GCC materials, including GPLv3 and GCC Runtime Library Exception 3.1 for the runtime material associated with `libgcc_s_seh-1.dll` and `libstdc++-6.dll`, plus the supplied GPLv2, LGPLv2.1 and LGPLv3 texts |
| `licenses/mingw/winpthreads/` | `licenses/winpthreads/` | winpthreads copyright and license text associated with `libwinpthread-1.dll` |
| `licenses/mingw/mingw-w64/` | `licenses/mingw-w64/` | MinGW-w64 runtime copyright and license statements, disclaimers and supplemental files supplied by the toolchain |

The MinGW-w64 runtime notice describes its applicability to programs or libraries built with MinGW-w64 and statically linked with its runtime. Supplemental DDK and DirectX files keep their original scope. Copying this directory does not assert that every supplemental component is shipped in this package.

## Existing project credits and resource provenance

The project retains its existing credits.

- [KDSingleApplication](https://github.com/KDAB/KDSingleApplication)
- Sound effects from [Zapsplat](https://www.zapsplat.com/)
- Icons by [Pixel Perfect](https://www.flaticon.com/authors/pixel-perfect) from [Flaticon](https://www.flaticon.com/)

The current single-application implementation uses `utils/SingleApplication.h` and `.cpp`. The audited dependency configuration and source did not establish the relationship between that implementation and the retained KDSingleApplication credit or locate a dedicated KDAB license file.

The copy sound lacks its original sound-item URL, download or authorization record, and a specific license copy. Static icons lack a per-resource mapping to authors, original pages and license terms. Some first/last/star SVG resources preserve SVG Repo markers, which do not establish their exact original items, authors or terms. Their provenance cannot be assigned to the Pixel Perfect credit without further evidence. Quick Canvas icons and historical recolored resources also lack a complete additional author-source record. This package inventory contains no bundled font files.

## Package indexes and open obligations

`licenses/materials.tsv` records each copied Qt, MinGW or repository source-relative path, package-relative target and SHA-256 of the original bytes. The `repo` kind resolves against the repository root and covers 94 QtBase, 11 QtDeclarative and three QtSvg originals, plus their three provenance records, for 111 files. The collector compares source and destination hashes. `licenses/payload-sha256.tsv` records actual package files outside `licenses/` and the root notices file. `licenses/STATUS.md` reports expected sources that were unavailable when collecting.

Complete Qt license texts and embedded third-party notices, resource attribution and applicable terms, and the complete corresponding source provision and other obligations for the project and its dependencies remain open. The current inventory does not verify those obligations. Future changes to distributed files require their material coverage to be checked again.
