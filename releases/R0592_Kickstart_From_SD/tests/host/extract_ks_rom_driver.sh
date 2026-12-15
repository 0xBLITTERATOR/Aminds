#!/usr/bin/env bash
#
# extract_ks_rom_driver.sh - R0592 AT-4 (spec KS-13 AT-4; Gate 2 F12a; the form of R0571's extract_xd_driver.sh): the board's own text, EXTRACTED VERBATIM from the
# tree's src/hal/rpi4/main.c, so the harness exercises the board's ROM step and not a copy written for it. The build fails if a piece is missing.
#
#   extract_ks_rom_driver.sh <main.c> <out.inc>
#
# Emitted, in this order: the two statics of the card stop (g_xd_sd_ok, g_ks_stop_start_us); ks_sd_error; ks_card_stop; g_ks_rom_buf and g_ks_rom_hex; ks_rom_step.
set -eu
M="$1"; OUT="$2"
fn() { awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
need() { [ -n "$2" ] || { echo "extract_ks_rom_driver.sh: $1 not found in ${M}" >&2; exit 1; }; }
{
  for pat in '^static int      g_xd_sd_ok;' '^static uint64_t g_ks_stop_start_us;'; do t="$(line "${pat}")"; need "${pat}" "$t"; printf '%s\n' "$t"; done
  printf '\n'
  for pat in '^static void ks_sd_error\(const char \*op\)' '^static int ks_card_stop\(void\)'; do t="$(fn "${pat}")"; need "${pat}" "$t"; printf '%s\n\n' "$t"; done
  for pat in '^static uint8_t g_ks_rom_buf\[' '^static char    g_ks_rom_hex\['; do t="$(line "${pat}")"; need "${pat}" "$t"; printf '%s\n' "$t"; done
  printf '\n'
  t="$(fn '^static int ks_rom_step\(int card_ok\)')"; need ks_rom_step "$t"; printf '%s\n' "$t"
} > "${OUT}"
