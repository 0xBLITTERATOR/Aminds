#!/usr/bin/env bash
# R0541 Gate 0 - three sweeps over the tree at the base commit (59c8fe54), read with git (no working-tree dependence), repeatable:
#  1. E-LPROF (ADR-0079 D6.1 asks Gate 1 to repeat the sweep): every file of src include tests tools CMakeLists.txt that names the line profile;
#  2. every reader or writer of Denise's state outside src/machine/am_denise.c and its header (who touches am_denise_t from another unit);
#  3. every test, tool or source file that names ring_r / the row ring's counters (what ADR-0080 amends if ring_r moves).
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
B="${R0541_BASE:-59c8fe54}"
echo "== 1. files naming the line profile at $B (src include tests tools CMakeLists.txt) =="
git -C "$ROOT" grep -l -i -E "LINE_PROFILE|am_lprof|AM_LPROF|smp_lprof|line_profile|E-LPROF" "$B" -- src include tests tools CMakeLists.txt | sed "s|^$B:||" | sort
echo "== 2. units that reach Denise's state (->denise, .denise, bus->denise) outside am_denise.c/.h =="
git -C "$ROOT" grep -n -E "(->|\.)denise\b" "$B" -- src include | sed "s|^$B:||" | grep -v "^src/machine/am_denise.c\|^include/aminds/am_denise.h" | grep -v ':[0-9]*:[[:space:]]*\(\*\|//\|/\*\)' | cut -c1-150
echo "== 3. files that name ring_r (not paula_ring_r / row_r) at $B, with counts =="
git -C "$ROOT" grep -c -w "ring_r" "$B" -- tests releases tools src include | sed "s|^$B:||" | grep -v ":0$" | grep -E "^(tests|tools|src|include)/|/tests/" | sort -t: -k2 -n -r
