#!/usr/bin/env bash
#
# extract_mmu_tables.sh - R0567 Gate 3, T-MMU (spec 11): mmu.c's text from its MAIR block ("/* ---- MAIR_EL1") through build_tables'
# closing brace (the first column-0 "}" after "static void build_tables(void)"), extracted VERBATIM at build time from the tree's own
# src/hal/rpi4/mmu.c (R0529's method, releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh), so the host builds the
# board's own tables and compiles no asm (the enable sequence and the set/way loop lie after the range). Model in force: Opus 5.5.
#   extract_mmu_tables.sh <mmu.c> <out.inc>        the build FAILS if either end is missing
set -eu
M="$1"; OUT="$2"
awk '/^\/\* ---- MAIR_EL1/ {p=1} p {print} p && /^static void build_tables\(void\)/ {b=1} b && /^}/ {exit}' "${M}" > "${OUT}"
grep -q '^/\* ---- MAIR_EL1' "${OUT}" || { echo "extract_mmu_tables.sh: the MAIR block is not found in ${M}" >&2; exit 1; }
grep -q '^static void build_tables(void)' "${OUT}" || { echo "extract_mmu_tables.sh: build_tables is not found in ${M}" >&2; exit 1; }
[ "$(tail -1 "${OUT}")" = "}" ] || { echo "extract_mmu_tables.sh: build_tables' closing brace is not found in ${M}" >&2; exit 1; }
if grep -qE '__asm__|\basm\b' "${OUT}"; then echo "extract_mmu_tables.sh: the range holds asm" >&2; exit 1; fi
