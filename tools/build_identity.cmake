# tools/build_identity.cmake - R0522 (ADR-0070 D2, D6, ratified 2026-10-04):
# THE BUILD IDENTITY, generated AT BUILD TIME (a custom target runs this script
# on every build), never at configure time - a configure-time identity goes
# stale as soon as the tree changes without a re-configure, and the comparison
# tool would then accept a board image and an exporter built from different
# sources.
#
#   cmake -DAMINDS_SRC=<repository> -DAMINDS_OUT=<header> -P build_identity.cmake
#
# Writes AM_BUILD_ID as "<40-hex commit>" or "<40-hex commit>-dirty", dirty
# when `git status --porcelain` (untracked files included, .gitignore honoured)
# reports anything. The header is rewritten only when its text changes, so an
# unchanged identity recompiles nothing. Used by the board's hash image banner
# (src/hal/rpi4/main.c) and by `refexport --version`; tools/board_compare.sh
# refuses a mismatch or a dirty build.
if(NOT AMINDS_SRC OR NOT AMINDS_OUT)
    message(FATAL_ERROR "build_identity.cmake: AMINDS_SRC and AMINDS_OUT are required")
endif()
execute_process(COMMAND git -C "${AMINDS_SRC}" rev-parse HEAD
                OUTPUT_VARIABLE _commit OUTPUT_STRIP_TRAILING_WHITESPACE
                RESULT_VARIABLE _rc1 ERROR_QUIET)
execute_process(COMMAND git -C "${AMINDS_SRC}" status --porcelain --untracked-files=normal
                OUTPUT_VARIABLE _status OUTPUT_STRIP_TRAILING_WHITESPACE
                RESULT_VARIABLE _rc2 ERROR_QUIET)
if(NOT _rc1 EQUAL 0 OR NOT _rc2 EQUAL 0 OR NOT _commit MATCHES "^[0-9a-f]+$")
    # No repository: an identity that can never match a committed build.
    set(_id "unknown-dirty")
elseif(_status STREQUAL "")
    set(_id "${_commit}")
else()
    set(_id "${_commit}-dirty")
endif()
set(_text "/* GENERATED at build time by tools/build_identity.cmake (R0522, ADR-0070 D2). Never edit. */\n#ifndef AM_BUILD_IDENTITY_H\n#define AM_BUILD_IDENTITY_H\n#define AM_BUILD_ID \"${_id}\"\n#endif\n")
set(_old "")
if(EXISTS "${AMINDS_OUT}")
    file(READ "${AMINDS_OUT}" _old)
endif()
if(NOT _old STREQUAL _text)
    file(WRITE "${AMINDS_OUT}" "${_text}")
endif()
