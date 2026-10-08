#!/usr/bin/env bash
# R0532 A2 Gate 3: the tier check (spec r3 2.3; ADR-0072 A2 R-ROW-ALIGN). usage: tier_check.sh [--measure] <kernel-build-dir-or-elf> <source-tree> [first_period] [periods]
# <elf> is aminds_rpi4_boot.elf (a build dir is accepted: its elf is used); <source-tree> is the tree the image was built from (the layout probe).
# Needs the board toolchain (objdump, nm) - RPI4_TOOLCHAIN_BIN, default the one the Gate 3 builds used - and python3 + the host gcc.
# Exit codes: see tier_check.py. This is a *host-side static check of an image*: it executes the shipped memcpy code in a64.py's interpreter.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
M=""; [ "${1:-}" = "--measure" ] && { M="--measure"; shift; }
E="${1:?elf or build dir}"; T="${2:?source tree}"; shift 2
[ -d "$E" ] && E="$E/$(ls "$E" | grep -E '\.elf$' | head -1)"
[ -f "$E" ] || { echo "tier_check: no ELF at $E" >&2; exit 2; }
exec python3 -I -B "$HERE/tier_check.py" $M "$E" "$T" "$@"
