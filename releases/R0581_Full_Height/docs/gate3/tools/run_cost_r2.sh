#!/usr/bin/env bash
# run_cost_r2.sh - R0581 Gate 3 ROUND 2: builds cost_r2.c against round 1's driver and the tree's (common_fh.sh's scratch copy and substitutions, flip with
# the cut: the F image's build; -O3 -mgeneral-regs-only as the board build has no SIMD), then runs them ALTERNATELY R times (default 7) and prints each run,
# the median per kind and the ratio round 2 / round 1 (x 1000). Model in force: Opus 5.5. Relative, host only (cost_r2.c's header states the limit).
# Usage: bash run_cost_r2.sh [R] [fields per kind]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
T="$(cd "${HERE}/../../../tests/host" && pwd)"
REPO="$(cd "${HERE}/../../../../.." && pwd)"
export R0581_SRC="${R0581_SRC:-${REPO}/src/hal/rpi4}" R0581_INC="${R0581_INC:-${REPO}/include}"   # common_fh.sh derives ROOT from its caller's place (tests/host): set them here
source "${T}/common_fh.sh"
R0550H="${REPO}/releases/R0550_Presented_Area/tests/host"
R="${1:-7}"; N="${2:-300}"
mkdir -p "${X}/r1src"; cp "${T}/r2/am_fb_rpi4_round1.c.txt" "${X}/r1src/am_fb_rpi4.c"; cp "${SRC}/am_fb_rpi4.h" "${X}/r1src/am_fb_rpi4.h"
TREE="${SRC}"
for side in r1 r2; do
    [ "${side}" = r1 ] && SRC="${X}/r1src" || SRC="${TREE}"
    build_driver "${X}/${side}"; SRC="${TREE}"
    gcc -std=c17 -O3 -mgeneral-regs-only -Wall -Wextra -Werror -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT -I"${X}/${side}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -I"${T}" \
        -o "${X}/${side}/cost" "${HERE}/cost_r2.c" "${X}/${side}/am_fb_rpi4.c" || { echo "[FAIL] build ${side}"; exit 1; }
done
echo "# run_cost_r2: ${R} alternating runs of ${N} fields per kind; host $(uname -m), $(nproc) CPUs; ns per field"
for k in $(seq 1 "${R}"); do
    for side in r1 r2; do echo "${side} $("${X}/${side}/cost" "${N}")"; done
done | tee "${X}/runs.txt"
python3 -I -B - "${X}/runs.txt" <<'PY'
import re, sys, statistics as st
d = {"r1": {}, "r2": {}}
for l in open(sys.argv[1]):
    s, rest = l.split(" ", 1)
    for k, v in re.findall(r"(tall-LACE|512-LACE|tall|512) (\d+)", rest):
        d[s].setdefault(k, []).append(int(v))
for k in ("tall", "512", "tall-LACE", "512-LACE"):
    a, b = st.median(d["r1"][k]), st.median(d["r2"][k])
    print("median %-9s round 1 %7d ns  round 2 %7d ns  ratio x1000 %4d" % (k, a, b, round(1000 * b / a)))
PY
