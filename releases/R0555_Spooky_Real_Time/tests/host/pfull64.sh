#!/usr/bin/env bash
# R0555 Gate 3 finding G3-F2 (the implementation notes): T-PFULL built with the 64-row log (R0528's test-only override -DAM_PRES_ROWS=64u on
# every unit, inline64.sh's form) reaches the inline drain DURING a pull (am_bus_deliver_rows' push of a row finds the ring full) with
# groups whose close <= pulled but whose rows are still in Denise's ring: D4.7's bound (D4.4 (i')'s max(pulled, newest row)) admits them,
# their marks are consumed, and the rows pulled after them belong to no pending group - at the final detach they stay in the log, the
# outgoing sink never receives them. Evidence, not a gate: prints T-PFULL's result in that build.
# Usage: bash pfull64.sh <work-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
W="${1:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
cmake -S "$ROOT" -B "$W/build64" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-DAM_PRES_ROWS=64u > "$W/cfg64.log" 2>&1 && cmake --build "$W/build64" -j3 --target test_cores_pfull > "$W/build64.log" 2>&1 || { echo "[FAIL] the 64-row build"; exit 2; }
"$W/build64/test_cores_pfull"; echo "T-PFULL (64-row log) exit $?"
