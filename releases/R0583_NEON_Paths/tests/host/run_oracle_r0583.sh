#!/usr/bin/env bash
#
# R0583 T-ORACLE (specs/neon_paths.md revision 4, NP-10.5, NP-13; ADR-0094 D7). Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
#   run_oracle_r0583.sh <neon-build-dir> <scalar-build-dir> <work-parent> [titles...]
#       (default titles: workbench_13 state_of_the_art capricorn_one spooky)
#
# For each title, ONE AT A TIME (each work directory deleted after it):
#   (W) the witness: the NEON build's three exporters hold am_den_spr_step_neon and am_pa_tap_neon; the scalar build's hold neither (a
#       -DAMINDS_SIMD_NEON=OFF build that silently assembled the kernels, or a NEON build that did not, would make the comparison empty);
#   (O) releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh, the Oracle in force since R0555 (read, never edited), on the NEON build
#       and on the scalar build: epsilon = 0 on frames and audio against the Frozen Reference, the F lines equal to golden/<title>/manifest.txt,
#       two cores runs (seeds 1 and 2) byte-equal at every barrier on their common length, every check of ADR-0085 D10; exit 0, or 5 (every
#       check holds and the rcm host FINDING, the exit R0579-R0582 record) - anything else fails;
#   (X) the NEON build's barriers, rows, audio and F/S/END lines EQUAL to the scalar build's, for the serial run (refexport_new) and for the
#       cores run of seed 1 (refexport_cores): byte for byte on the serial files; on the cores files byte-equal on their common length (a
#       cores run may run past the serial run's end by the queue's depth, ADR-0085 D10.1, so the length of a cores file is a host fact).
# Exit 0 iff every title holds; the rcm FINDING lines are reported, not failed.
set -u
BN="$(cd "${1:?neon build dir}" && pwd)"; BS="$(cd "${2:?scalar build dir}" && pwd)"; WP="${3:?work parent}"; shift 3
mkdir -p "${WP}"; WP="$(cd "${WP}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
OR="${ROOT}/releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh"
TITLES="${*:-workbench_13 state_of_the_art capricorn_one spooky}"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
has() { nm "$1" 2>/dev/null | awk '{print $NF}' | grep -qx "$2"; }
echo "=== R0583 T-ORACLE: NEON build ${BN}, scalar build ${BS}; titles: ${TITLES} ==="
for x in refexport refexport_new refexport_cores; do
    if has "${BN}/${x}" am_den_spr_step_neon && has "${BN}/${x}" am_pa_tap_neon; then ok "(W) NEON build: ${x} holds both kernels"; else bad "(W) NEON build: ${x} lacks a kernel"; fi
    if ! has "${BS}/${x}" am_den_spr_step_neon && ! has "${BS}/${x}" am_pa_tap_neon; then ok "(W) scalar build: ${x} holds neither kernel"; else bad "(W) scalar build: ${x} holds a kernel"; fi
done
for t in ${TITLES}; do
    WN="${WP}/neon.${t}"; WS="${WP}/scalar.${t}"
    for side in neon scalar; do
        if [ "${side}" = neon ]; then B="${BN}"; W="${WN}"; else B="${BS}"; W="${WS}"; fi
        echo "--- ${t}: oracle_r0555.sh on the ${side} build"
        bash "${OR}" "${B}" "${W}" "${t}" > "${WP}/${side}.${t}.log" 2>&1
        r=$?
        np=$(grep -c '^  \[PASS\]' "${WP}/${side}.${t}.log"); nf=$(grep -c '^  \[FAIL\]' "${WP}/${side}.${t}.log")
        last=$(tail -1 "${WP}/${side}.${t}.log")
        sed 's/^/    | /' "${WP}/${side}.${t}.log"
        if { [ "${r}" = 0 ] || [ "${r}" = 5 ]; } && [ "${nf}" = 0 ]; then ok "(O) ${t}, ${side}: exit ${r}, ${np} [PASS], 0 [FAIL]: ${last}"
        else bad "(O) ${t}, ${side}: exit ${r}, ${np} [PASS], ${nf} [FAIL]: ${last}"; fi
    done
    # (X) the NEON build against the scalar build
    for tag in ser c1; do
        for k in bar rows audio; do
            a="${WN}/${tag}.${t}.${k}"; b="${WS}/${tag}.${t}.${k}"
            if [ ! -f "${a}" ] || [ ! -f "${b}" ]; then bad "(X) ${t} ${tag}.${k}: a file is missing"; continue; fi
            sa=$(stat -c %s "${a}"); sb=$(stat -c %s "${b}")
            if [ "${tag}" = ser ]; then
                if cmp -s "${a}" "${b}"; then ok "(X) ${t} serial ${k}: NEON = scalar byte for byte (${sa} bytes, sha256 $(sha256sum < "${a}" | cut -c1-16)...)"
                else bad "(X) ${t} serial ${k}: NEON and scalar differ ($(cmp "${a}" "${b}" 2>&1 | head -1); ${sa}/${sb} bytes)"; fi
            else
                m=$(( sa < sb ? sa : sb ))
                if [ "${m}" -gt 0 ] && cmp -s -n "${m}" "${a}" "${b}"; then ok "(X) ${t} cores ${k}: NEON = scalar on their common ${m} bytes (${sa}/${sb})"
                else bad "(X) ${t} cores ${k}: NEON and scalar differ on their common length ($(cmp -n "${m}" "${a}" "${b}" 2>&1 | head -1))"; fi
            fi
        done
        for f in F SE; do
            a="${WN}/${tag}.${t}.${f}"; b="${WS}/${tag}.${t}.${f}"
            if [ -f "${a}" ] && [ -f "${b}" ] && cmp -s "${a}" "${b}"; then ok "(X) ${t} ${tag}: the $( [ ${f} = F ] && echo "$(wc -l < "${a}") F lines" || echo "S and END lines") of the NEON build equal the scalar build's"
            else bad "(X) ${t} ${tag}: the ${f} lines differ between the builds (or a file is missing)"; fi
        done
    done
    python3 -I -c 'import shutil,sys
for p in sys.argv[2:]:
    assert p.startswith(sys.argv[1] + "/") and ("/neon." in p or "/scalar." in p), p
    shutil.rmtree(p, ignore_errors=True)' "${WP}" "${WN}" "${WS}"
done
echo "=== R0583 T-ORACLE: $([ ${rc} -eq 0 ] && echo "PASS (epsilon = 0 on ${TITLES}, NEON and scalar; NEON = scalar at every barrier, row and sample)" || echo FAIL) ==="
exit "${rc}"
