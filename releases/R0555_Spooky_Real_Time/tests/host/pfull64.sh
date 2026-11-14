#!/usr/bin/env bash
# R0555 T-PFULL64 (ADR-0085 Amendment A1.4, RATIFIED by Francesco 2026-11-10, "R0555 A1: ratifico"): T-PFULL built with the 64-row log
# (R0528's test-only override -DAM_PRES_ROWS=64u on every unit, inline64.sh's form), so the inline drain runs INSIDE a pull (a row push
# finds the ring full) with Denise behind - the case of finding G3-F2. With A1.2 (pulled stored when the pull completes) every sink's stream
# equals the serial run's, rows and field ends included, on runs B and F with the held worker; M13 and M21 are killed here.
# [Gate 3 history: before A1 this script was evidence of G3-F2 - run B delivered 3,057 rows and 9 field ends against 3,120 and 10.]
# Usage: bash pfull64.sh <work-dir>      exit = T-PFULL's exit in that build (0 iff every check holds)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
W="${1:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
cmake -S "$ROOT" -B "$W/build64" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-DAM_PRES_ROWS=64u > "$W/cfg64.log" 2>&1 && cmake --build "$W/build64" -j3 --target test_cores_pfull > "$W/build64.log" 2>&1 || { echo "[FAIL] the 64-row build"; tail -5 "$W/build64.log"; exit 2; }
"$W/build64/test_cores_pfull"; rc=$?
echo "T-PFULL64 (the 64-row log): exit $rc"
exit $rc
