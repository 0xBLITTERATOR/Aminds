#!/usr/bin/env bash
# run_seam_va.sh - R0579 Gate 3 (specs/visible_area.txt VA-9.2, round 1 m-7; spec 7.4 (b)): THE COUNTS THE RUN SHEET TELLS HIM, measured on the host machine for the
# three acceptance titles (seam_counts_va.c: in-clock, every field's frame hash checked against golden/<title>/manifest.txt). Model in force: Opus 5.5.
# A Gate-3 measurement, not a ctest (it reads the ROM and the three ADFs in place: AMINDS_KICKSTART_ROM, AMINDS_ADF_DIR); its output is recorded in docs/gate3/.
# Usage: bash run_seam_va.sh <libaminds_machine.a> [fields, default 3200]      exit 0 iff every run matched its golden manifest
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
LIB="${1:?usage: run_seam_va.sh <libaminds_machine.a> [fields]}"; N="${2:-3200}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"; ADF="${AMINDS_ADF_DIR:-/home/francesco/Amiga_Floppy}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0579_seam.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
gcc -std=gnu11 -O2 -Wall -Wextra -Werror -I"${ROOT}/include" -o "${X}/seam" "${HERE}/seam_counts_va.c" "${LIB}" -lm || { echo "[FAIL] build"; exit 2; }
rc=0
for t in "state_of_the_art|State of the Art (Spaceballs).adf" "capricorn_one|Capricorn One (Cydonia).adf" "workbench_13|Wb13_1.adf"; do
    g="${t%%|*}"; a="${t#*|}"
    echo "=== ${g} (${a}), ${N} fields"
    "${X}/seam" "${ROM}" "${ADF}/${a}" "${ROOT}/golden/${g}/manifest.txt" "${N}" > "${X}/${g}.txt" 2>&1; r=$?
    grep -v '^    ' "${X}/${g}.txt"
    python3 -I -B - "${X}/${g}.txt" <<'PY'
import re, sys
rows = {"A": [], "B": []}
for l in open(sys.argv[1]):
    m = re.match(r"^    ([AB]) row (\d+): (\d+) fields", l)
    if m: rows[m.group(1)].append((int(m.group(2)), int(m.group(3))))
for k, v in rows.items():
    if not v: continue
    r, s = [], None
    for w, _ in v:
        if s and w == s[1] + 1: s[1] = w
        else:
            s = [w, w]; r.append(s)
    print("    %s rows: %s; fields per row %d..%d" % (k, ", ".join("%d..%d" % tuple(x) if x[0] != x[1] else str(x[0]) for x in r), min(n for _, n in v), max(n for _, n in v)))
PY
    [ "${r}" = 0 ] || { echo "  [FAIL] ${g}: exit ${r}"; rc=1; }
done
exit "${rc}"
