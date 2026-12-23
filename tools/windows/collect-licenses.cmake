# input: Absolute package/source roots, checked-in QtBase, QtDeclarative and QtSvg originals with module provenance and local toolchain roots.
# output: Legacy helper exclusion, original materials, provenance and package hash indexes.
# pos: Windows package target material collection immediately before ZIP creation.
# update: When changing this script, update tools/windows/README.md and root readme.md.
cmake_minimum_required(VERSION 3.16)

function(_mpaste_assert_plain_ancestry path)
    set(_current "${path}")
    while(NOT _current STREQUAL "")
        if(IS_SYMLINK "${_current}")
            message(FATAL_ERROR "Linked paths are not allowed during material collection: ${_current}")
        endif()
        get_filename_component(_parent "${_current}" DIRECTORY)
        if(_parent STREQUAL _current)
            break()
        endif()
        set(_current "${_parent}")
    endwhile()
endfunction()

function(_mpaste_validate_relative path)
    if("${path}" STREQUAL "" OR IS_ABSOLUTE "${path}" OR
            "${path}" MATCHES "[\\\\:\t\r\n]" OR
            "${path}" MATCHES "(^/|/$|//|(^|/)\\.\\.?(/|$))")
        message(FATAL_ERROR "Invalid relative inventory path: ${path}")
    endif()
endfunction()

# Visit one directory at a time so a link is rejected before any traversal.
function(_mpaste_list_plain_files root relative result)
    set(_directory "${root}")
    if(NOT "${relative}" STREQUAL "")
        set(_directory "${root}/${relative}")
    endif()
    _mpaste_assert_plain_ancestry("${_directory}")
    file(GLOB _children LIST_DIRECTORIES true RELATIVE "${_directory}" "${_directory}/*")
    list(SORT _children)
    set(_files "")
    foreach(_child IN LISTS _children)
        set(_relative "${_child}")
        if(NOT "${relative}" STREQUAL "")
            set(_relative "${relative}/${_child}")
        endif()
        _mpaste_validate_relative("${_relative}")
        set(_path "${root}/${_relative}")
        if(IS_SYMLINK "${_path}")
            message(FATAL_ERROR "Linked inventory entries are not allowed: ${_path}")
        elseif(IS_DIRECTORY "${_path}")
            _mpaste_list_plain_files("${root}" "${_relative}" _nested_files)
            list(APPEND _files ${_nested_files})
        elseif(EXISTS "${_path}")
            list(APPEND _files "${_relative}")
        else()
            message(FATAL_ERROR "Inventory entry disappeared: ${_path}")
        endif()
    endforeach()
    set(${result} "${_files}" PARENT_SCOPE)
endfunction()

function(_mpaste_assert_output_file relative)
    _mpaste_validate_relative("${relative}")
    set(_output "${MPASTE_PACKAGE_DIR}/${relative}")
    _mpaste_assert_plain_ancestry("${_output}")
    if(IS_DIRECTORY "${_output}")
        message(FATAL_ERROR "A package output file is an existing directory: ${_output}")
    endif()
endfunction()

function(_mpaste_copy_material source relative result)
    _mpaste_assert_plain_ancestry("${source}")
    if(NOT EXISTS "${source}" OR IS_DIRECTORY "${source}")
        message(FATAL_ERROR "Material source is no longer an ordinary file: ${source}")
    endif()
    _mpaste_assert_output_file("${relative}")
    set(_destination "${MPASTE_PACKAGE_DIR}/${relative}")
    get_filename_component(_destination_directory "${_destination}" DIRECTORY)
    file(SHA256 "${source}" _source_hash)
    file(MAKE_DIRECTORY "${_destination_directory}")
    file(COPY "${source}" DESTINATION "${_destination_directory}")
    _mpaste_assert_plain_ancestry("${_destination}")
    file(SHA256 "${_destination}" _destination_hash)
    file(SHA256 "${source}" _source_after_hash)
    if(NOT _source_hash STREQUAL _destination_hash OR NOT _source_hash STREQUAL _source_after_hash)
        message(FATAL_ERROR "Material copy hash mismatch: ${relative}")
    endif()
    set(${result} "${_source_hash}" PARENT_SCOPE)
endfunction()

foreach(_parameter MPASTE_PACKAGE_DIR MPASTE_QT_ROOT MPASTE_MINGW_ROOT MPASTE_SOURCE_ROOT)
    if(NOT DEFINED ${_parameter} OR "${${_parameter}}" STREQUAL "" OR
            NOT IS_ABSOLUTE "${${_parameter}}" OR "${${_parameter}}" MATCHES "[\t\r\n]")
        message(FATAL_ERROR "${_parameter} must name an absolute directory")
    endif()
    file(TO_CMAKE_PATH "${${_parameter}}" _input_path)
    if(_input_path MATCHES "^//[?.]/")
        message(FATAL_ERROR "Device and extended namespace paths are not supported: ${_parameter}")
    endif()
    get_filename_component(_absolute "${_input_path}" ABSOLUTE)
    _mpaste_assert_plain_ancestry("${_absolute}")
    if(NOT IS_DIRECTORY "${_absolute}")
        message(FATAL_ERROR "${_parameter} is not an existing directory: ${_absolute}")
    endif()
    set(${_parameter} "${_absolute}")
endforeach()

# A package normally lives under source/build. It must never contain the source
# root, overlap a toolchain root, or write into a toolchain installation.
set(_package_compare "${MPASTE_PACKAGE_DIR}/")
set(_source_compare "${MPASTE_SOURCE_ROOT}/")
if(CMAKE_HOST_WIN32)
    string(TOLOWER "${_package_compare}" _package_compare)
    string(TOLOWER "${_source_compare}" _source_compare)
endif()
string(FIND "${_source_compare}" "${_package_compare}" _source_inside_package)
if(_source_inside_package EQUAL 0)
    message(FATAL_ERROR "The package directory must not contain the source root")
endif()
foreach(_toolchain MPASTE_QT_ROOT MPASTE_MINGW_ROOT)
    set(_toolchain_compare "${${_toolchain}}/")
    if(CMAKE_HOST_WIN32)
        string(TOLOWER "${_toolchain_compare}" _toolchain_compare)
    endif()
    string(FIND "${_toolchain_compare}" "${_package_compare}" _toolchain_inside_package)
    string(FIND "${_package_compare}" "${_toolchain_compare}" _package_inside_toolchain)
    if(_toolchain_inside_package EQUAL 0 OR _package_inside_toolchain EQUAL 0)
        message(FATAL_ERROR "The package directory must not overlap a toolchain root")
    endif()
endforeach()

# Validate all existing package entries before the first package write. Unknown
# old material files remain in place for the packaging verifier to reject.
_mpaste_list_plain_files("${MPASTE_PACKAGE_DIR}" "" _package_files)
if(EXISTS "${MPASTE_PACKAGE_DIR}/MPasteMcpBridge.exe")
    message(FATAL_ERROR "Legacy MPasteMcpBridge.exe is present in the package. Use a fresh build directory.")
endif()
foreach(_generated licenses/STATUS.md licenses/materials.tsv licenses/payload-sha256.tsv THIRD_PARTY_NOTICES.md)
    _mpaste_assert_output_file("${_generated}")
endforeach()
if(EXISTS "${MPASTE_PACKAGE_DIR}/licenses" AND NOT IS_DIRECTORY "${MPASTE_PACKAGE_DIR}/licenses")
    message(FATAL_ERROR "The package licenses path is not a directory")
endif()

set(_missing_lines "")
set(_qt_materials "")
foreach(_relative
        sbom/qtbase-6.11.2.spdx.json
        sbom/qtdeclarative-6.11.2.spdx.json
        sbom/qtsvg-6.11.2.spdx.json
        config_qtbase.opt
        config_qtbase.summary
        config_qtdeclarative.opt
        config_qtdeclarative.summary
        config_qtsvg.opt
        config_qtsvg.summary
        mkspecs/qconfig.pri
        include/QtZlib/zlib.h
        include/QtPng/png.h)
    set(_source "${MPASTE_QT_ROOT}/${_relative}")
    _mpaste_assert_plain_ancestry("${_source}")
    if(IS_DIRECTORY "${_source}")
        message(FATAL_ERROR "Expected a Qt material file: ${_source}")
    elseif(EXISTS "${_source}")
        list(APPEND _qt_materials "${_relative}")
    else()
        string(APPEND _missing_lines "MissingMaterial\tqt\t${_relative}\n")
    endif()
endforeach()

set(_mingw_materials "")
foreach(_name gcc winpthreads mingw-w64)
    set(_relative "licenses/${_name}")
    set(_source "${MPASTE_MINGW_ROOT}/${_relative}")
    _mpaste_assert_plain_ancestry("${_source}")
    if(IS_DIRECTORY "${_source}")
        _mpaste_list_plain_files("${MPASTE_MINGW_ROOT}" "${_relative}" _directory_materials)
        list(APPEND _mingw_materials ${_directory_materials})
    elseif(EXISTS "${_source}")
        message(FATAL_ERROR "Expected a MinGW material directory: ${_source}")
    else()
        string(APPEND _missing_lines "MissingMaterial\tmingw\t${_relative}\n")
    endif()
endforeach()

set(_qtbase_root "third_party/licenses/qtbase-6.11.2")
set(_qtbase_label "QtBase")
set(_qtbase_commit "ef55f427f2c8b410d34f8a7681020a3000cf6866")
set(_qtbase_license_paths
    LICENSES/GPL-2.0-only.txt
    LICENSES/GPL-3.0-only.txt
    LICENSES/LGPL-3.0-only.txt
    src/3rdparty/libjpeg/LICENSE
    src/3rdparty/libjpeg/ijg-license.txt
    src/3rdparty/libjpeg/README.ijg
    src/3rdparty/libjpeg/COPYRIGHT.txt
    src/3rdparty/libjpeg/qt_attribution.json
    LICENSES/Apache-2.0.txt
    LICENSES/CC0-1.0.txt
    LICENSES/LicenseRef-SHA1-Public-Domain.txt
    LICENSES/Unicode-3.0.txt
    src/3rdparty/D3D12MemoryAllocator/LICENSE.txt
    src/3rdparty/D3D12MemoryAllocator/qt_attribution.json
    src/3rdparty/VulkanMemoryAllocator/LICENSE.txt
    src/3rdparty/VulkanMemoryAllocator/qt_attribution.json
    src/3rdparty/blake2/COPYING
    src/3rdparty/blake2/qt_attribution.json
    src/3rdparty/double-conversion/LICENSE
    src/3rdparty/double-conversion/qt_attribution.json
    src/3rdparty/easing/LICENSE
    src/3rdparty/easing/qt_attribution.json
    src/3rdparty/emoji-segmenter/emoji_presentation_scanner.c
    src/3rdparty/emoji-segmenter/qt_attribution.json
    src/3rdparty/freetype/BDF-LICENSE.txt
    src/3rdparty/freetype/LICENSE.txt
    src/3rdparty/freetype/PCF-LICENSE.txt
    src/3rdparty/freetype/ZLIB-LICENSE.txt
    src/3rdparty/freetype/docs/FTL.TXT
    src/3rdparty/freetype/docs/GPLv2.TXT
    src/3rdparty/freetype/include/freetype/internal/fthash.h
    src/3rdparty/freetype/qt_attribution.json
    src/3rdparty/freetype/src/base/fthash.c
    src/3rdparty/freetype/src/bdf/README
    src/3rdparty/freetype/src/gzip/zlib.h
    src/3rdparty/freetype/src/pcf/README
    src/3rdparty/harfbuzz-ng/AUTHORS
    src/3rdparty/harfbuzz-ng/COPYING
    src/3rdparty/harfbuzz-ng/config.h
    src/3rdparty/harfbuzz-ng/qt_attribution.json
    src/3rdparty/harfbuzz-ng/src/OT/Color/COLR/colrv1-depend.hh
    src/3rdparty/icc/LICENSE.txt
    src/3rdparty/icc/qt_attribution.json
    src/3rdparty/libpng/LICENSE
    src/3rdparty/libpng/qt_attribution.json
    src/3rdparty/libpsl/PSL-LICENSE.txt
    src/3rdparty/libpsl/qt_attribution.json
    src/3rdparty/libpsl/src/LICENSE.chromium
    src/3rdparty/md4/md4.cpp
    src/3rdparty/md4/md4.h
    src/3rdparty/md4/qt_attribution.json
    src/3rdparty/md4c/LICENSE.md
    src/3rdparty/md4c/qt_attribution.json
    src/3rdparty/md5/md5.cpp
    src/3rdparty/md5/md5.h
    src/3rdparty/md5/qt_attribution.json
    src/3rdparty/pcre2/AUTHORS.md
    src/3rdparty/pcre2/LICENCE.md
    src/3rdparty/pcre2/LICENSE-SLJIT
    src/3rdparty/pcre2/qt_attribution.json
    src/3rdparty/rfc6234/LICENSE
    src/3rdparty/rfc6234/qt_attribution.json
    src/3rdparty/sha1/qt_attribution.json
    src/3rdparty/sha1/sha1.cpp
    src/3rdparty/sha3/BRG_ENDIAN_LICENSE
    src/3rdparty/sha3/CC0_LICENSE
    src/3rdparty/sha3/qt_attribution.json
    src/3rdparty/siphash/qt_attribution.json
    src/3rdparty/siphash/siphash.cpp
    src/3rdparty/tinycbor/LICENSE
    src/3rdparty/tinycbor/qt_attribution.json
    src/3rdparty/wintab/pktdef.h
    src/3rdparty/wintab/qt_attribution.json
    src/3rdparty/wintab/wintab.h
    src/3rdparty/zlib/LICENSE
    src/3rdparty/zlib/qt_attribution.json
    src/corelib/global/qexpected_p.h
    src/corelib/global/qt_attribution.json
    src/corelib/mimetypes/3rdparty/qt_attribution.json
    src/corelib/text/qt_attribution.json
    src/gui/opengl/LICENSE.KHRONOS.txt
    src/gui/opengl/qt_attribution.json
    src/gui/painting/LICENSE.QIMAGETRANSFORM.txt
    src/gui/painting/LICENSE.XCONSORTIUM.txt
    src/gui/painting/qt_attribution.json
    src/gui/painting/qimagescale.cpp
    src/gui/rhi/LICENSE.MiniEngine.txt
    src/gui/rhi/qt_attribution.json
    src/gui/text/LICENSE.AGLFN.txt
    src/gui/text/qt_attribution.json
    src/gui/vulkan/LICENSE.txt
    src/gui/vulkan/qt_attribution.json
    util/gradientgen/LICENSE.WEBGRADIENTS.txt
    util/gradientgen/qt_attribution.json)
set(_qtdeclarative_root "third_party/licenses/qtdeclarative-6.11.2")
set(_qtdeclarative_label "QtDeclarative")
set(_qtdeclarative_commit "4e3399c26ec57246c08de019cfcbda8d23604cfa")
set(_qtdeclarative_license_paths
    LICENSES/Unlicense.txt
    src/3rdparty/masm/assembler/MacroAssemblerX86_64.h
    src/3rdparty/masm/disassembler/udis86/udis86.h
    src/3rdparty/masm/LICENSE
    src/3rdparty/masm/qt_attribution.json
    src/3rdparty/masm/REUSE.toml
    src/3rdparty/masm/yarr/YarrErrorCode.cpp
    src/3rdparty/yoga/LICENSE
    src/3rdparty/yoga/qt_attribution.json
    src/3rdparty/yoga/REUSE.toml
    src/3rdparty/yoga/Yoga.h)
set(_qtsvg_root "third_party/licenses/qtsvg-6.11.2")
set(_qtsvg_label "QtSvg")
set(_qtsvg_commit "17ca512f903f935282ebeca496aac5d11ba4199a")
set(_qtsvg_license_paths
    src/svg/LICENSE.XSVG.txt
    src/svg/qt_attribution.json
    src/svg/REUSE.toml)

set(_repo_materials "")
foreach(_module qtbase qtdeclarative qtsvg)
    set(_module_root "${_${_module}_root}")
    set(_module_label "${_${_module}_label}")
    set(_module_commit "${_${_module}_commit}")
    set(_module_license_paths "${_${_module}_license_paths}")
    foreach(_path IN ITEMS ${_module_license_paths} SOURCES.tsv)
        set(_relative "${_module_root}/${_path}")
        set(_source "${MPASTE_SOURCE_ROOT}/${_relative}")
        _mpaste_assert_plain_ancestry("${_source}")
        if(IS_DIRECTORY "${_source}")
            message(FATAL_ERROR "Expected a repository material file: ${_source}")
        elseif(EXISTS "${_source}")
            list(APPEND _repo_materials "${_relative}")
        else()
            string(APPEND _missing_lines "MissingMaterial\trepo\t${_relative}\n")
        endif()
    endforeach()

    set(_provenance "${MPASTE_SOURCE_ROOT}/${_module_root}/SOURCES.tsv")
    if(EXISTS "${_provenance}")
        file(STRINGS "${_provenance}" _provenance_lines ENCODING UTF-8)
        list(LENGTH _module_license_paths _expected_record_count)
        math(EXPR _expected_line_count "${_expected_record_count} + 1")
        list(LENGTH _provenance_lines _line_count)
        if(NOT _line_count EQUAL _expected_line_count)
            message(FATAL_ERROR "${_module_label} provenance must contain a header and ${_expected_record_count} records")
        endif()
        list(GET _provenance_lines 0 _header)
        if(NOT _header STREQUAL "Path\tCommit\tUrl\tBytes\tSha256")
            message(FATAL_ERROR "Invalid ${_module_label} provenance TSV header")
        endif()
        list(REMOVE_AT _provenance_lines 0)
        set(_seen_paths "")
        foreach(_line IN LISTS _provenance_lines)
            string(REPLACE "\t" ";" _fields "${_line}")
            list(LENGTH _fields _field_count)
            if(NOT _field_count EQUAL 5)
                message(FATAL_ERROR "Malformed ${_module_label} provenance row")
            endif()
            list(GET _fields 0 _path)
            list(GET _fields 1 _commit)
            list(GET _fields 2 _url)
            list(GET _fields 3 _bytes)
            list(GET _fields 4 _sha256)
            list(FIND _module_license_paths "${_path}" _expected_index)
            list(FIND _seen_paths "${_path}" _seen_index)
            string(LENGTH "${_sha256}" _hash_length)
            set(_expected_url "https://code.qt.io/cgit/qt/${_module}.git/plain/${_path}?id=${_module_commit}")
            if(_expected_index EQUAL -1 OR NOT _seen_index EQUAL -1 OR
                    NOT _commit STREQUAL _module_commit OR NOT _url STREQUAL _expected_url OR
                    NOT _bytes MATCHES "^[0-9]+$" OR NOT _hash_length EQUAL 64 OR
                    NOT _sha256 MATCHES "^[0-9a-f]+$")
                message(FATAL_ERROR "Invalid ${_module_label} provenance record: ${_path}")
            endif()
            list(APPEND _seen_paths "${_path}")
            set(_source "${MPASTE_SOURCE_ROOT}/${_module_root}/${_path}")
            if(EXISTS "${_source}")
                file(SIZE "${_source}" _actual_bytes)
                file(SHA256 "${_source}" _actual_sha256)
                if(NOT _actual_bytes EQUAL _bytes OR NOT _actual_sha256 STREQUAL _sha256)
                    message(FATAL_ERROR "${_module_label} material differs from provenance: ${_path}")
                endif()
            endif()
        endforeach()
    endif()
endforeach()

set(_notices_source "${MPASTE_SOURCE_ROOT}/THIRD_PARTY_NOTICES.md")
_mpaste_assert_plain_ancestry("${_notices_source}")
if(NOT EXISTS "${_notices_source}" OR IS_DIRECTORY "${_notices_source}")
    message(FATAL_ERROR "The source THIRD_PARTY_NOTICES.md must be an ordinary file")
endif()

set(_materials "Kind\tSourceRelativePath\tPackageRelativePath\tSha256\n")
foreach(_kind qt mingw repo)
    if(_kind STREQUAL "qt")
        set(_root "${MPASTE_QT_ROOT}")
        set(_sources "${_qt_materials}")
        set(_source_prefix "sbom/")
        set(_target_prefix "licenses/qt")
    elseif(_kind STREQUAL "mingw")
        set(_root "${MPASTE_MINGW_ROOT}")
        set(_sources "${_mingw_materials}")
        set(_source_prefix "licenses/")
        set(_target_prefix "licenses/mingw")
    else()
        set(_root "${MPASTE_SOURCE_ROOT}")
        set(_sources "${_repo_materials}")
        set(_source_prefix "third_party/licenses/")
        set(_target_prefix "licenses/qt")
    endif()
    string(LENGTH "${_source_prefix}" _prefix_length)
    foreach(_relative IN LISTS _sources)
        if(_kind STREQUAL "qt" AND NOT _relative MATCHES "^sbom/")
            set(_suffix "${_relative}")
        else()
            string(SUBSTRING "${_relative}" ${_prefix_length} -1 _suffix)
        endif()
        set(_target "${_target_prefix}/${_suffix}")
        _mpaste_copy_material("${_root}/${_relative}" "${_target}" _hash)
        string(APPEND _materials "${_kind}\t${_relative}\t${_target}\t${_hash}\n")
    endforeach()
endforeach()
_mpaste_copy_material("${_notices_source}" "THIRD_PARTY_NOTICES.md" _hash)

set(_payload "PackageRelativePath\tSha256\n")
set(_notices_path_compare "THIRD_PARTY_NOTICES.md")
if(CMAKE_HOST_WIN32)
    string(TOLOWER "${_notices_path_compare}" _notices_path_compare)
endif()
foreach(_relative IN LISTS _package_files)
    set(_payload_path_compare "${_relative}")
    if(CMAKE_HOST_WIN32)
        string(TOLOWER "${_payload_path_compare}" _payload_path_compare)
    endif()
    if(NOT _payload_path_compare MATCHES "^licenses/" AND
            NOT _payload_path_compare STREQUAL _notices_path_compare)
        _mpaste_assert_plain_ancestry("${MPASTE_PACKAGE_DIR}/${_relative}")
        file(SHA256 "${MPASTE_PACKAGE_DIR}/${_relative}" _hash)
        string(APPEND _payload "${_relative}\t${_hash}\n")
    endif()
endforeach()

set(_status "# Third-party material collection\n\n")
string(APPEND _status "This package collects available local and checked-in material for Qt 6.11.2 and MinGW 13.1.0.\n")
string(APPEND _status "The following block records unavailable expected sources relative to their toolchain roots or the repository root for kind repo.\n\n")
string(APPEND _status "```text\nMaterialsStatus=partial\n${_missing_lines}```\n\n")
string(APPEND _status "When available, the original Qt include/QtZlib/zlib.h and include/QtPng/png.h files are copied in full under licenses/qt/include/. The supplied headers declare zlib 1.3.2 and libpng 1.6.58 and contain their original copyright and permission text, including libpng license versions 1 and 2.\n\n")
string(APPEND _status "Checked-in QtBase 6.11.2 main license texts, libjpeg-turbo 3.2.0 originals and embedded-component license, attribution, author and copyright-bearing materials are copied with SOURCES.tsv under licenses/qt/qtbase-6.11.2/, preserving their source-relative paths. The provenance records the fixed official source commit, URLs, byte lengths and SHA-256 values. When present, that record is checked against every available original before copying. Package collection requires no network access.\n\n")
string(APPEND _status "Checked-in QtDeclarative 6.11.2 masm and Yoga materials and QtSvg 6.11.2 XSVG materials are copied under licenses/qt/qtdeclarative-6.11.2/ and licenses/qt/qtsvg-6.11.2/ with each module's SOURCES.tsv. These bounded batches retain original license, attribution, REUSE and copyright-bearing bytes and use the same fixed-commit provenance checks.\n\n")
string(APPEND _status "Collection remains partial even when every expected local source is available. Open items include complete Qt and embedded third-party material coverage, resource provenance and component-specific terms, and corresponding source provision and other license obligations.\n\n")
string(APPEND _status "The original Qt module SBOM files retain upstream scope and checksums. A prior audit found differences between their recorded DLL checksums and the local Qt binaries, with the cause unproven. The payload index records actual package bytes and does not assert equality with SBOM checksums. Qt commercial license options in upstream materials do not establish authorization for this fork. See THIRD_PARTY_NOTICES.md.\n")
file(MAKE_DIRECTORY "${MPASTE_PACKAGE_DIR}/licenses")
foreach(_generated STATUS.md materials.tsv payload-sha256.tsv)
    _mpaste_assert_output_file("licenses/${_generated}")
endforeach()
file(WRITE "${MPASTE_PACKAGE_DIR}/licenses/STATUS.md" "${_status}")
file(WRITE "${MPASTE_PACKAGE_DIR}/licenses/materials.tsv" "${_materials}")
file(WRITE "${MPASTE_PACKAGE_DIR}/licenses/payload-sha256.tsv" "${_payload}")
message(STATUS "Third-party material collection completed with MaterialsStatus=partial")
