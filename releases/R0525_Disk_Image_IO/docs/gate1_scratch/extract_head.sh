#!/usr/bin/env bash
# R0525 Gate 1 SCRATCH (not a test, not part of any build): extracts HEAD's disk host
# code VERBATIM from src/hal/rpi4/main.c into head_disk.inc, and prints the hashes so a
# reader can see which text was run. Usage: extract_head.sh <repo-root> <out.inc>
set -eu
R=$1; OUT=$2; M=$R/src/hal/rpi4/main.c
echo "main.c sha256 $(sha256sum "$M" | cut -d' ' -f1)"
fn() { awk -v pat="$1" '$0 ~ pat {p=1} p {print} p && /^}/ {exit}' "$M"; }
{
  # the R0480 constants and the shadow/counters block (:1595-1613)
  awk '/^#define AM_WT_SECTOR_BYTES/ {p=1} p {print} /^static uint32_t g_wt_long_stops;/ {exit}' "$M"
  echo
  fn '^static void ks_write_through_arm\(void\)'
  echo
  fn '^static int ks_sector_differs\('
  echo
  fn '^static void ks_write_through\(void\)'
  echo
  fn '^static void ks_disk_swap\('
} > "$OUT"
echo "head_disk.inc sha256 $(sha256sum "$OUT" | cut -d' ' -f1)  lines $(wc -l < "$OUT")"
