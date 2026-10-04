#!/bin/sh
# R0529 Gate 0 X1: build against the frozen R0525 libraries and run. Scratch, read-only on the tree.
set -e
cd "$(dirname "$0")/../../../.."
OUT=${1:-logs/r0529_x1_crossing.log}
gcc -std=c11 -O1 -Wall -Wextra -Iinclude -Itests/machine -Ireleases/R0462_Drive_And_Medium/docs/analysis \
    releases/R0529_Disk_Swap_Amiga_Time/docs/gate0_scratch/x1_crossing.c build-r0525/libaminds_machine.a \
    -o /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/x1_crossing
/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/x1_crossing > "$OUT"
cat "$OUT"
