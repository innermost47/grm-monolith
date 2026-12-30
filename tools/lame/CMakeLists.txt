# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
# LAME (https://lame.sourceforge.io), the MP3 encoder, under the GNU Library GPL v2 or later: docs/licenses/LAME.txt.
# Only the encoder is built, from its own sources, unchanged.
FetchContent_Declare(lame
    URL "https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz"
        "https://deb.debian.org/debian/pool/main/l/lame/lame_3.100.orig.tar.gz"
    URL_HASH SHA256=ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e
)
FetchContent_MakeAvailable(lame) # it has no CMakeLists.txt: its files are only put in place

file(GLOB lame_files "${lame_SOURCE_DIR}/libmp3lame/*.c" "${lame_SOURCE_DIR}/libmp3lame/vector/*.c")
add_library(grm_lame STATIC ${lame_files})
target_compile_definitions(grm_lame PRIVATE HAVE_CONFIG_H)
target_include_directories(grm_lame
    PUBLIC "${lame_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${lame_SOURCE_DIR}/libmp3lame")
# The plugins are shared libraries.
set_target_properties(grm_lame PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(grm_lame PRIVATE $<IF:$<C_COMPILER_ID:MSVC>,/w,-w>)
