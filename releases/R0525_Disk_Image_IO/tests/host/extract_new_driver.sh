#!/usr/bin/env bash
#
# extract_new_driver.sh - R0525 (specs/disk_io.md Sec 6, T-DIFF): the NEW side's driver text,
# extracted at build time from the tree's own src/hal/rpi4/main.c, so the harness exercises
# the board's own sequencing and adapters and not a copy written for it. The ranges are the
# ones the guard scripts use (/^static void NAME/,/^}/); the build FAILS if a name is missing.
#
#   extract_new_driver.sh <main.c> <out.inc>
#
# R0529 (ADR-0071, ratified 2026-10-04) - THE ONE RETARGET, made where the assertion lives: the live
# `ks_disk_swap` is no longer what R0525 froze (the insert moved to ks_swap_boundary, N field boundaries after
# the load; the lines gained the field; a gesture in the interval is refused - by design). Live coverage of the
# board's `ks_disk_swap` and of the swap's insert moved to R0529's T-DIFF-Z and T-SEQ. This script therefore
# reads `ks_disk_swap` from ref/ks_disk_swap_r0525.inc - the 73 lines :2288-2360 of src/hal/rpi4/main.c at
# 1a040dfa, the text R0525 froze, sha256 15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d,
# re-derived by `git show 1a040dfa:src/hal/rpi4/main.c | sed -n '2288,2360p' | sha256sum` - and FAILS the build
# if the pinned file's hash differs. The other three functions and g_ks_card stay extracted from the live
# main.c. test_disk_io_diff.c, the assertion file, is unchanged: only this one input moves, from live text to
# text pinned by hash, so the assertions are not weakened and R0525's claim (pre-A2 == its frozen swap) stays
# closed; R0529's T-DIFF-Z reuses the same pinned file by path.
set -eu
M="$1"; OUT="$2"
PIN="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/ref/ks_disk_swap_r0525.inc"
PIN_SHA256="15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d"
[ -f "${PIN}" ] || { echo "extract_new_driver.sh: the pinned ks_disk_swap ${PIN} is missing" >&2; exit 1; }
[ "$(sha256sum "${PIN}" | cut -d' ' -f1)" = "${PIN_SHA256}" ] || { echo "extract_new_driver.sh: ${PIN} does not hash to ${PIN_SHA256}" >&2; exit 1; }
fn() {
  if [ "$1" = '^static void ks_disk_swap\(' ]; then
    awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "${PIN}"
  else
    awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"
  fi
}
line() { grep -E "$1" "$M" | head -1; }
{
  for pat in '^static int ks_card_write\(' '^static int ks_card_load\(' '^static void ks_persist\(void\)' '^static void ks_disk_swap\('; do
    t="$(fn "${pat}")"
    [ -n "${t}" ] || { echo "extract_new_driver.sh: ${pat} not found in ${M} (ks_disk_swap: in ${PIN})" >&2; exit 1; }
    printf '%s\n\n' "${t}"
    if [ "${pat}" = '^static int ks_card_load\(' ]; then
      c="$(line '^static const am_disk_io_card_t g_ks_card')"
      [ -n "${c}" ] || { echo "extract_new_driver.sh: g_ks_card not found in ${M}" >&2; exit 1; }
      printf '%s\n\n' "${c}"
    fi
  done
} > "${OUT}"
