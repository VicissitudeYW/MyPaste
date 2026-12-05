# Third-party materials for the Windows portable package

MyPaste is based on [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste) and retains the upstream GPL-3.0 license and attribution. The fork source is available at [VicissitudeYW/MyPaste](https://github.com/VicissitudeYW/MyPaste). The package includes the project GPLv3 text in `LICENSE`.

The material collection targets the fixed Qt 6.11.2 and MinGW 13.1.0 Windows toolchain. It copies available original local files and records missing expected sources in `licenses/STATUS.md`. Its status remains `partial` because complete license texts, component notices, resource provenance and corresponding source obligations still require work. This inventory provides no complete compliance verdict.

## Qt 6.11.2

The package uses Qt libraries, plugins and QML modules, including the Base, Declarative and SVG module families. The available upstream JSON SPDX records are copied without modification from the Qt installation's `sbom/` directory.

- `licenses/qt/qtbase-6.11.2.spdx.json`
- `licenses/qt/qtdeclarative-6.11.2.spdx.json`
- `licenses/qt/qtsvg-6.11.2.spdx.json`

These records describe upstream module scope, which also includes components and build tools outside this portable package. Existing copyright and SPDX headers in shipped QML files are retained. The JSON includes copyright statements, license expressions and some extracted license text. Qt Base includes PCRE2 exception, ICC, Lcs-Telegraphics, SHA1 public-domain and Qt commercial license references. The other two records also include a Qt commercial license reference. These commercial options do not establish that this fork has commercial authorization.

The collector also copies the following complete original headers from the Qt installation when available, preserving their bytes and their copyright, disclaimer and permission text.

| Package path | Original source path | Directly observed header contents |
| --- | --- | --- |
| `licenses/qt/include/QtZlib/zlib.h` | `include/QtZlib/zlib.h` | zlib 1.3.2, copyright 1995–2026 Jean-loup Gailly and Mark Adler, with its permission text and three conditions |
| `licenses/qt/include/QtPng/png.h` | `include/QtPng/png.h` | libpng 1.6.58, copyright and contributor statements, PNG Reference Library License versions 2 and 1, and their disclaimers and permission terms |

These headers provide the original license text carried by the supplied zlib and libpng headers. The libpng header also identifies other copyright owners and licenses for some contrib and generated files. Complete component material and corresponding source obligations remain open.

The local Qt installation does not provide a complete `LICENSES` collection or the expected standalone Qt GPL/LGPL license files. The SBOM expressions include MIT, BSD, Zlib, libpng, IJG, FTL, Unicode, Apache and MPL families whose complete texts and component-specific notices have not all been collected. Bundled components include PCRE2, zlib, libpng, libjpeg-turbo, FreeType, HarfBuzz, QML masm, QuickLayouts yoga and SVG xsvg. The remaining material coverage must account for the components embedded in the shipped modules.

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

`licenses/materials.tsv` records each copied Qt or MinGW source-relative path, package-relative target and SHA-256 of the original bytes. The collector compares source and destination hashes. `licenses/payload-sha256.tsv` records actual package files outside `licenses/` and the root notices file. `licenses/STATUS.md` reports expected sources that were unavailable when collecting.

Complete Qt license texts and embedded third-party notices, resource attribution and applicable terms, and the complete corresponding source provision and other obligations for the project and its dependencies remain open. The current inventory does not verify those obligations. Future changes to distributed files require their material coverage to be checked again.
