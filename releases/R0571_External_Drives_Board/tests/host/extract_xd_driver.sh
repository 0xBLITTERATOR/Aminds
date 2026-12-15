#!/usr/bin/env bash
#
# extract_xd_driver.sh - R0571 T-PON, T-SWAP-XD, T-W1 (specs/external_drives_board.txt 13.5-13.7; R0529's and R0564's method,
# extract_swap_driver.sh, extract_menu_driver.sh): the board's own text, EXTRACTED VERBATIM from the tree's src/hal/rpi4/main.c at build
# time, so the harness exercises the board's text and not a copy written for it. The build fails if a piece is missing.
#
#   extract_xd_driver.sh <main.c> <out.inc>
#
# Emitted, in this order (the harness compiles it with AM_EXT_DRIVES and without AMINDS_BOARD_HASH and AMINDS_DISK_MENU):
#   - the definition line of g_df0_drive;
#   - ks_card_write, ks_card_load, g_ks_card (one line), and the XD block that follows g_ks_card (#ifdef AM_EXT_DRIVES ... #endif: the
#     statics, the adapters, g_xd_card, ks_xd_io, ks_xd_tag, ks_xd_persist_unit);
#   - ks_persist; ks_catalog_entry, ks_catalogue_boot, ks_catalogue_boot_drive; ks_xd_poweron; ks_storage_load (whole, both views of its
#     #ifdef AM_EXT_DRIVES arms, the preprocessor choosing);
#   - ks_disk_swap (from the #ifdef AM_EXT_DRIVES line above its signature), the gesture's block of XD helpers (ks_xd_gesture_refused,
#     ks_xd_pending_restore), ks_swap_boundary, ks_xd_field_tail, ks_dm_apply;
#   - ks_field's request block, wrapped as `static void ks_field_requests(void) { ... }`, and ks_field's tail (DF0's publication and
#     ks_persist, then the XD call), wrapped as `static void ks_field_tail(void) { ... }`: the one transcription, of the wrappers' lines.
#   extract_xd_driver.sh --load <main.c> <out.inc>   ks_storage_load alone (the harness compiles it a second time, default view)
set -eu
LOAD=0
if [ "${1:-}" = "--load" ]; then LOAD=1; shift; fi
M="$1"; OUT="$2"
fn() { awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
need() { [ -n "$2" ] || { echo "extract_xd_driver.sh: $1 not found in ${M}" >&2; exit 1; }; }
blk() { perl -0777 -ne "print \$1 if /$1/s" "$M"; }
if [ "${LOAD}" = 1 ]; then
  t="$(fn '^static void ks_storage_load\(am_machine_t \*m\)')"; need ks_storage_load "$t"; printf '%s\n' "$t" > "${OUT}"; exit 0
fi
{
  d="$(line '^static uint8_t g_df0_drive;')"; need g_df0_drive "$d"; printf '%s\n\n' "$d"
  # [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-6.1: g_xd_sd_ok and g_ks_stop_start_us left the XD block - the card stop is in every image - and are
  #  two unconditional statics; the extracted ks_storage_load reads both]
  d="$(line '^static int      g_xd_sd_ok;')"; need g_xd_sd_ok "$d"; printf '%s\n' "$d"
  d="$(line '^static uint64_t g_ks_stop_start_us;')"; need g_ks_stop_start_us "$d"; printf '%s\n\n' "$d"
  for pat in '^static int ks_card_write\(' '^static int ks_card_load\('; do t="$(fn "${pat}")"; need "${pat}" "$t"; printf '%s\n\n' "$t"; done
  c="$(line '^static const am_disk_io_card_t g_ks_card')"; need g_ks_card "$c"; printf '%s\n\n' "$c"
  x="$(blk '\n(#ifdef AM_EXT_DRIVES\n#include "aminds\/am_xd_config.h"\n.*?\n#endif \/\* AM_EXT_DRIVES \*\/\n)')"; need "the XD statics block" "$x"
  printf '%s\n' "$x"
  for pat in '^static void ks_persist\(void\)' '^static void ks_catalog_entry\(' '^static void ks_catalogue_boot\(void\)' \
             '^static void ks_catalogue_boot_drive\(' '^static void ks_xd_poweron\(' '^static void ks_storage_load\(am_machine_t \*m\)'; do
    t="$(fn "${pat}")"; need "${pat}" "$t"; printf '%s\n\n' "$t"
  done
  s="$(blk '\n(#ifdef AM_EXT_DRIVES\nstatic am_dm_outcome_t ks_disk_swap\(.*?\n}\n)')"; need "ks_disk_swap (XD view)" "$s"; printf '%s\n' "$s"
  g="$(blk '\n(#ifdef AM_EXT_DRIVES\n\/\*\n \* R0571 \(ADR-0092 D7\.4.*?\n#endif \/\* AM_EXT_DRIVES \*\/\n)')"; need "the gesture's XD helpers" "$g"; printf '%s\n' "$g"
  # [Gate 3 revision, recorded: ks_dm_apply by its definition line (ending in `)`), so a prototype earlier in the file (mutant X26) is not
  #  taken for it]
  for pat in '^static void ks_swap_boundary\(' '^static void ks_xd_field_tail\(' '^static void ks_dm_apply\(uint32_t prev, am_dm_outcome_t o\)$'; do
    t="$(fn "${pat}")"; need "${pat}" "$t"; printf '%s\n\n' "$t"
  done
  b="$(perl -0777 -ne 'print $1 if /\n(    \{\n        const char \*want = NULL;\n.*?\n#ifdef AMINDS_DISK_MENU\n    ks_menu_step\(&g_machine\);[^\n]*\n#endif\n)/s' "$M")"
  need "ks_field's request block" "$b"
  printf 'static void ks_field_requests(void)\n{\n%s\n}\n\n' "$b"
  # [Gate 3 revision, recorded: the tail is taken whole after the request block's `#endif`, whatever the order of its statements, so a
  #  mutant that reorders them (X16) is extracted as written rather than failing the extraction]
  e="$(perl -0777 -ne 'print $1 if /\n#ifdef AMINDS_DISK_MENU\n    ks_menu_step\(&g_machine\);[^\n]*\n#endif\n(.*?)\n}\n#endif \/\* AMINDS_KICKSTART \*\//s' "$M")"
  need "ks_field's tail" "$e"
  printf 'static void ks_field_tail(void)\n{\n%s\n}\n' "$e"
} > "${OUT}"
