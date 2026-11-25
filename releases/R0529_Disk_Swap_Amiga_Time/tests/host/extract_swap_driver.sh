#!/usr/bin/env bash
#
# extract_swap_driver.sh - R0529 (specs/swap_interval.md Sec 6, T-SEQ): the board's own swap driver text, extracted at
# build time from the tree's own src/hal/rpi4/main.c, so the harness exercises the board's own sequencing and not a copy
# written for it (the method of R0525's extract_new_driver.sh). The ranges are the ones the guard scripts use
# (/^static ... NAME(/ to the first column-0 closing brace); the build FAILS if a name is missing.
#
#   extract_swap_driver.sh <main.c> <out.inc>
#
# The functions: ks_card_write, ks_card_load, g_ks_card (one line), ks_persist, ks_disk_swap, ks_swap_boundary.
# [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D7.1, D7.6; spec 10.3 (F-1, C-7):] ks_disk_swap returns its outcome
# (am_dm_outcome_t, am_disk_outcome.h, which each harness includes before this text), and the extracted ks_swap_boundary writes the
# drive word, so its definition line (g_df0_drive) is emitted too, as g_ks_card's is.
set -eu
M="$1"; OUT="$2"
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 7.2: ks_disk_swap takes the target drive in an
# AM_EXT_DRIVES image, so its signature is a conditional pair, `#ifdef AM_EXT_DRIVES` / the XD signature / `#else` / today's / `#endif`. A match
# directly under an `#ifdef AM_EXT_DRIVES` line starts at that line, so the pair is extracted whole and the harness, compiled without the option,
# takes today's signature. Every other function is extracted as before.]
fn() { awk -v pat="$1" '!p && $0 ~ pat {p=1; if (prev ~ /^#ifdef AM_EXT_DRIVES$/) print prev} p {print} p && /^}/ {exit} {prev=$0}' "$M"; }
line() { grep -E "$1" "$M" | head -1; }
{
  for pat in '^static int ks_card_write\(' '^static int ks_card_load\(' '^static void ks_persist\(void\)' '^static am_dm_outcome_t ks_disk_swap\(' '^static void ks_swap_boundary\('; do
    t="$(fn "${pat}")"
    [ -n "${t}" ] || { echo "extract_swap_driver.sh: ${pat} not found in ${M}" >&2; exit 1; }
    printf '%s\n\n' "${t}"
    if [ "${pat}" = '^static int ks_card_write\(' ]; then
      d="$(line '^static uint8_t g_df0_drive;')"
      [ -n "${d}" ] || { echo "extract_swap_driver.sh: g_df0_drive not found in ${M}" >&2; exit 1; }
      printf '%s\n\n' "${d}"
    fi
    if [ "${pat}" = '^static int ks_card_load\(' ]; then
      c="$(line '^static const am_disk_io_card_t g_ks_card')"
      [ -n "${c}" ] || { echo "extract_swap_driver.sh: g_ks_card not found in ${M}" >&2; exit 1; }
      printf '%s\n\n' "${c}"
    fi
  done
} > "${OUT}"
