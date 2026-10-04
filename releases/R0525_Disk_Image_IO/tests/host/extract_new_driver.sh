#!/usr/bin/env bash
#
# extract_new_driver.sh - R0525 (specs/disk_io.md Sec 6, T-DIFF): the NEW side's driver text,
# extracted at build time from the tree's own src/hal/rpi4/main.c, so the harness exercises
# the board's own sequencing and adapters and not a copy written for it. The ranges are the
# ones the guard scripts use (/^static void NAME/,/^}/); the build FAILS if a name is missing.
#
#   extract_new_driver.sh <main.c> <out.inc>
set -eu
M="$1"; OUT="$2"
fn() { awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
{
  for pat in '^static int ks_card_write\(' '^static int ks_card_load\(' '^static void ks_persist\(void\)' '^static void ks_disk_swap\('; do
    t="$(fn "${pat}")"
    [ -n "${t}" ] || { echo "extract_new_driver.sh: ${pat} not found in ${M}" >&2; exit 1; }
    printf '%s\n\n' "${t}"
    if [ "${pat}" = '^static int ks_card_load\(' ]; then
      c="$(line '^static const am_disk_io_card_t g_ks_card')"
      [ -n "${c}" ] || { echo "extract_new_driver.sh: g_ks_card not found in ${M}" >&2; exit 1; }
      printf '%s\n\n' "${c}"
    fi
  done
} > "${OUT}"
