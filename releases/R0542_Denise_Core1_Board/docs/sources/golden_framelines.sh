#!/usr/bin/env bash
# R0542 Gate 0 - the F lines of the Frozen Reference's golden manifests whose frame_lines (field 6) is not 312 or 313: the fields in which a step wraps and
# lines of the new field close in the same step. Capricorn One (the tripwire's title) has none, so on it every field's counted lines belong to one class.
# Run from anywhere:  bash golden_framelines.sh   (reads golden/<title>/manifest.txt of the repository's working tree; writes nothing)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
for t in capricorn_one state_of_the_art workbench_13; do
  awk -v T="$t" '$1=="F"{n++; if($6!=312 && $6!=313) o++} END{printf "%s: F lines %d, frame_lines not 312/313: %d\n", T, n, o+0}' "$ROOT/golden/$t/manifest.txt"
done
