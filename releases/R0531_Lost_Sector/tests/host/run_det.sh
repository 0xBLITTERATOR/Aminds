#!/usr/bin/env bash
# R0531 T-DET (specs/lost_sector.md section 3; Manifest 28.5, 31.4; ADR-0061 A2.D3 (iii)): determinism of the corrected Reference on a WRITING workload.
# The two-makedir scratch disk at phase 2016, 3,000 fields, run TWICE on the corrected Reference (and, as a control of the harness, on the new
# machine): the two logs and the two media are byte-identical. The original Wb13_1.adf is read in place. Without it: SKIPPED, exit 0.
#   run_det.sh <bin-dir>
set -u
. "$(dirname "${BASH_SOURCE[0]}")/r0531_common.sh"
BIN="$(cd "$1" && pwd)"
have_inputs || { echo "T-DET: SKIPPED (ADF absent)"; exit 0; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
min_disk ss_min2.txt "$W/min2.adf"
for m in census_ref census; do
    for r in 1 2; do "$BIN/$m" "$ROM" "$W/min2.adf" 3000 "$W/$m.$r.adf" 2016 > "$W/$m.$r.log" & done
    wait
    cmp -s "$W/$m.1.log" "$W/$m.2.log" && ok "$m run twice: the two logs are byte-identical ($(sha256sum "$W/$m.1.log" | cut -c1-8)...)" || bad "$m: the two logs differ"
    cmp -s "$W/$m.1.adf" "$W/$m.2.adf" && ok "$m run twice: the two media are byte-identical ($(sha256sum "$W/$m.1.adf" | cut -c1-8)...)" || bad "$m: the two media differ"
    [ "$(endf "$W/$m.1.log" runs)" = 7 ] && [ "$(endf "$W/$m.1.log" gen)" = 8 ] && ok "$m: the workload writes (7 runs, generation 8)" || bad "$m: not the writing workload expected"
done
if [ $fail = 0 ]; then echo "T-DET: PASS"; else echo "T-DET: FAIL"; fi
exit $fail
