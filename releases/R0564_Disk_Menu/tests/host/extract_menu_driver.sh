#!/usr/bin/env bash
#
# extract_menu_driver.sh - R0564 T-SWAP (spec revision 3, 10.2; R0529's method, extract_swap_driver.sh): the board's own request path,
# EXTRACTED VERBATIM from the tree's src/hal/rpi4/main.c at build time, so the harness exercises the board's text and not a copy written for
# it. The build fails if a name is missing.
#
#   extract_menu_driver.sh [--hash] <main.c> <out.inc>
#
# Emitted, in this order:
#   - the definition lines of g_df0_drive and of ks_menu_step's words (g_panel, g_dm_first_field, g_dm_fields, g_dm_take_late);
#   - ks_card_write, ks_card_load, g_ks_card (one line), ks_persist, ks_disk_swap, ks_swap_boundary (R0529's set; WITHOUT --hash only,
#     since main.c compiles the last two only without AMINDS_BOARD_HASH);
#   - ks_catalog_entry, ks_catalogue_boot, ks_catalogue_boot_drive (the boot's catalogue, C-8);
#   - ks_dm_apply (the restore rule), ks_dm_entry, ks_dm_same, ks_dm_busy, ks_dm_take, ks_menu_step (the menu's driver step);
#   - ks_field's request block (the gesture's take and its restore, then the call of ks_menu_step), wrapped as
#     `static void ks_field_requests(void) { ... }`: the one transcription, of the wrapper's two lines only.
set -eu
HASH=0
if [ "${1:-}" = "--hash" ]; then HASH=1; shift; fi
M="$1"; OUT="$2"
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 7.2: ks_disk_swap takes the target drive in an
# AM_EXT_DRIVES image, so its signature is a conditional pair, `#ifdef AM_EXT_DRIVES` / the XD signature / `#else` / today's / `#endif`. A match
# directly under an `#ifdef AM_EXT_DRIVES` line starts at that line, so the pair is extracted whole and the harness, compiled without the option,
# takes today's signature. Every other function is extracted as before.]
fn() { awk -v pat="$1" '!p && $0 ~ pat {p=1; if (prev ~ /^#ifdef AM_EXT_DRIVES$/) print prev} p {print} p && /^}/ {exit} {prev=$0}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
need() { [ -n "$2" ] || { echo "extract_menu_driver.sh: $1 not found in ${M}" >&2; exit 1; }; }
{
  d="$(line '^static uint8_t g_df0_drive;')"; need g_df0_drive "$d"; printf '%s\n' "$d"
  for w in '^static am_fb_panel_t g_panel;' '^static uint32_t g_dm_first_field;' '^static uint32_t g_dm_fields;' '^static uint32_t g_dm_take_late;'; do
    t="$(line "$w")"; need "$w" "$t"; printf '%s\n' "$t"
  done
  printf '\n'
  {
    printf '%s\n' '^static int ks_card_write\(' '^static int ks_card_load\(' '^static void ks_persist\(void\)'
    [ "${HASH}" = 0 ] && printf '%s\n' '^static am_dm_outcome_t ks_disk_swap\(' '^static void ks_swap_boundary\('
    printf '%s\n' '^static void ks_catalog_entry\(' '^static void ks_catalogue_boot\(void\)' '^static void ks_catalogue_boot_drive\(' \
                   '^static void ks_dm_apply\(' '^static const char \*ks_dm_entry\(' '^static int ks_dm_same\(' '^static int ks_dm_busy\(' \
                   '^static am_dm_outcome_t ks_dm_take\(' '^static void ks_menu_step\('
  } > "${OUT}.pats"
  while IFS= read -r pat; do
    t="$(fn "${pat}")"; need "${pat}" "${t}"
    printf '%s\n\n' "${t}"
    if [ "${pat}" = '^static int ks_card_load\(' ]; then
      c="$(line '^static const am_disk_io_card_t g_ks_card')"; need g_ks_card "$c"; printf '%s\n\n' "$c"
    fi
  done < "${OUT}.pats"
  rm -f "${OUT}.pats"
  b="$(perl -0777 -ne 'print $1 if /\n(    \{\n        const char \*want = NULL;\n.*?\n#ifdef AMINDS_DISK_MENU\n    ks_menu_step\(&g_machine\);[^\n]*\n#endif\n)/s' "$M")"
  need "ks_field's request block" "$b"
  printf 'static void ks_field_requests(void)\n{\n%s\n}\n' "$b"
} > "${OUT}"
