#!/usr/bin/env bash
#
# extract_xd_menu.sh - R0572 T-XD-TAKE, T-XD-LIGHT (d) (specs/external_drives_menu.txt 14.4, 14.5; R0564's and R0571's method): the board's own text,
# EXTRACTED VERBATIM from the tree's src/hal/rpi4/main.c at build time, so the harness exercises the board's text and not a copy written for it.
# The build fails if a piece is missing.
#
#   extract_xd_menu.sh <main.c> <out.inc>
#
# Emitted, in this order: a forward declaration of ks_menu_step; R0571's whole set (releases/R0571_External_Drives_Board/tests/host/extract_xd_driver.sh,
# run as it is: the XD statics, the card adapters, ks_xd_poweron, ks_storage_load, ks_disk_swap, the gesture's helpers, ks_swap_boundary, ks_xd_field_tail,
# ks_dm_apply, ks_field's request block and tail); the menu's words (g_panel, g_dm_first_field, g_dm_fields, g_dm_take_late, g_dm_aux); and the menu's
# driver step: ks_dm_entry, ks_dm_same, ks_dm_busy, ks_dm_holder, ks_dm_ident_check, ks_dm_apply_unit, ks_dm_fill_units, ks_dm_take, ks_menu_step.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R0571="${HERE}/../../../R0571_External_Drives_Board/tests/host/extract_xd_driver.sh"
M="$1"; OUT="$2"
fn() { awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
need() { [ -n "$2" ] || { echo "extract_xd_menu.sh: $1 not found in ${M}" >&2; exit 1; }; }
bash "${R0571}" "$M" "${OUT}.base"
{
  printf 'static void ks_menu_step(am_machine_t *m);\n\n'
  cat "${OUT}.base"
  printf '\n'
  for w in '^static am_fb_panel_t g_panel;' '^static uint32_t g_dm_first_field;' '^static uint32_t g_dm_fields;' '^static uint32_t g_dm_take_late;' '^static uint8_t g_dm_aux;'; do
    t="$(line "$w")"; need "$w" "$t"; printf '%s\n' "$t"
  done
  printf '\n'
  for pat in '^static const char \*ks_dm_entry\(' '^static int ks_dm_same\(' '^static int ks_dm_busy\(' '^static int ks_dm_holder\(' '^static am_dm_outcome_t ks_dm_ident_check\(' \
             '^static void ks_dm_apply_unit\(' '^static void ks_dm_fill_units\(' '^static am_dm_outcome_t ks_dm_take\(' '^static void ks_menu_step\('; do
    t="$(fn "${pat}")"; need "${pat}" "${t}"; printf '%s\n\n' "${t}"
  done
} > "${OUT}"
rm -f "${OUT}.base"
