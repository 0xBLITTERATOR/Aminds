#!/usr/bin/env bash
#
# R0583 T-ORACLE (specs/neon_paths.md revision 4, NP-10.5, NP-13; ADR-0094 D7). Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
#   run_oracle_r0583.sh <neon-build-dir> <scalar-build-dir> <work-parent> [titles...]
#       (default titles: workbench_13 state_of_the_art capricorn_one spooky)
#
# For each title, ONE AT A TIME (each work directory deleted after it):
#   (W) the witness: the NEON build's two machine exporters hold am_den_spr_step_neon and am_pa_tap_neon; the scalar build's hold neither, and
#       refexport (the Frozen Reference) holds neither on either build (a
#       -DAMINDS_SIMD_NEON=OFF build that silently assembled the kernels, or a NEON build that did not, would make the comparison empty);
#   (O) releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh, the Oracle in force since R0555 (read, never edited), on the NEON build
#       and on the scalar build: epsilon = 0 on frames and audio against the Frozen Reference, the F lines equal to golden/<title>/manifest.txt,
#       two cores runs (seeds 1 and 2) byte-equal at every barrier on their common length, every check of ADR-0085 D10; exit 0, or 5 (every
#       check holds and the rcm host FINDING, the exit R0579-R0582 record) - anything else fails;
#   (X) the NEON build's barriers, rows, audio and F/S/END lines EQUAL to the scalar build's, for the serial run (refexport_new) and for the
#       cores run of seed 1 (refexport_cores): the serial files equal in size and sha256; the cores files equal on the serial run's length (a
#       cores run may run past the serial run's end by the queue's depth, ADR-0085 D10.1, so the length of a cores file is a host fact). The
#       sides are compared by DIGEST, each side's work directory deleted before the other runs (Gate 3 D-O1: the disk's free space).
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
# refexport is the Frozen Reference's exporter (aminds_reference, never the machine library): it holds NEITHER kernel on EITHER build - the
# Reference is not touched (NP-13). [Gate 3 test-authoring bug TA-2: the first text required refexport to hold the kernels on the NEON
# build, which it never can; found reading CMakeLists.txt's refexport_core (aminds_reference) before the first run.]
for B in "${BN}" "${BS}"; do
    if ! has "${B}/refexport" am_den_spr_step_neon && ! has "${B}/refexport" am_pa_tap_neon; then ok "(W) ${B##*/}: refexport (the Frozen Reference) holds neither kernel"; else bad "(W) ${B##*/}: refexport (the Frozen Reference) holds a kernel"; fi
done
for x in refexport_new refexport_cores; do
    if has "${BN}/${x}" am_den_spr_step_neon && has "${BN}/${x}" am_pa_tap_neon; then ok "(W) NEON build: ${x} holds both kernels"; else bad "(W) NEON build: ${x} lacks a kernel"; fi
    if ! has "${BS}/${x}" am_den_spr_step_neon && ! has "${BS}/${x}" am_pa_tap_neon; then ok "(W) scalar build: ${x} holds neither kernel"; else bad "(W) scalar build: ${x} holds a kernel"; fi
done
digest() {   # digest <work dir> <title> <out>: sizes and sha256 of the serial and c1 files, the c1 files' sha256 on the serial file's length, the F and S/END lines
    local w="$1" t="$2" o="$3" tag k f n
    : > "${o}"
    for tag in ser c1; do
        for k in bar rows audio; do
            f="${w}/${tag}.${t}.${k}"
            if [ ! -f "${f}" ]; then echo "${tag}.${k} missing" >> "${o}"; continue; fi
            echo "${tag}.${k} size $(stat -c %s "${f}") sha256 $(sha256sum < "${f}" | cut -c1-64)" >> "${o}"
        done
    done
    for k in bar rows audio; do
        [ -f "${w}/ser.${t}.${k}" ] && [ -f "${w}/c1.${t}.${k}" ] || continue
        n=$(stat -c %s "${w}/ser.${t}.${k}")
        echo "c1.${k} on-serial-length ${n} sha256 $(head -c "${n}" "${w}/c1.${t}.${k}" | sha256sum | cut -c1-64)" >> "${o}"
    done
    for tag in ser c1; do
        for f in F SE; do [ -f "${w}/${tag}.${t}.${f}" ] && cp "${w}/${tag}.${t}.${f}" "${o%.digest}.${tag}.${f}"; done
    done
}
digest() {   # digest <work dir> <title> <out>: sizes and sha256 of the serial and c1 files, the c1 files' sha256 on the serial file's length, the F and S/END lines
    local w="$1" t="$2" o="$3" tag k f n
    : > "${o}"
    for tag in ser c1; do
        for k in bar rows audio; do
            f="${w}/${tag}.${t}.${k}"
            if [ ! -f "${f}" ]; then echo "${tag}.${k} missing" >> "${o}"; continue; fi
            echo "${tag}.${k} size $(stat -c %s "${f}") sha256 $(sha256sum < "${f}" | cut -c1-64)" >> "${o}"
        done
    done
    for k in bar rows audio; do
        [ -f "${w}/ser.${t}.${k}" ] && [ -f "${w}/c1.${t}.${k}" ] || continue
        n=$(stat -c %s "${w}/ser.${t}.${k}")
        echo "c1.${k} on-serial-length ${n} sha256 $(head -c "${n}" "${w}/c1.${t}.${k}" | sha256sum | cut -c1-64)" >> "${o}"
    done
    for tag in ser c1; do
        for f in F SE; do [ -f "${w}/${tag}.${t}.${f}" ] && cp "${w}/${tag}.${t}.${f}" "${o%.digest}.${tag}.${f}"; done
    done
}
for t in ${TITLES}; do
    for side in neon scalar; do
        if [ "${side}" = neon ]; then B="${BN}"; else B="${BS}"; fi
        W="${WP}/${side}.${t}"
        echo "--- ${t}: oracle_r0555.sh on the ${side} build (free ${WP}: $(df -h "${WP}" | awk 'NR==2{print $4}'))"
        bash "${OR}" "${B}" "${W}" "${t}" > "${WP}/${side}.${t}.log" 2>&1
        r=$?
        np=$(grep -c '^  \[PASS\]' "${WP}/${side}.${t}.log"); nf=$(grep -c '^  \[FAIL\]' "${WP}/${side}.${t}.log")
        last=$(tail -1 "${WP}/${side}.${t}.log")
        sed 's/^/    | /' "${WP}/${side}.${t}.log"
        if { [ "${r}" = 0 ] || [ "${r}" = 5 ]; } && [ "${nf}" = 0 ]; then ok "(O) ${t}, ${side}: exit ${r}, ${np} [PASS], 0 [FAIL]: ${last}"
        else bad "(O) ${t}, ${side}: exit ${r}, ${np} [PASS], ${nf} [FAIL]: ${last}"; fi
        # the side's digest, then its work directory deleted BEFORE the other side runs (Gate 3 D-O1: the disk held 1.3 GB free at Gate 3; a title's
        # three runs and the Reference's take up to a few GB, so the two sides are compared by digest, not side by side)
        digest "${W}" "${t}" "${WP}/${side}.${t}.digest"
        python3 -I -c 'import shutil,sys
p = sys.argv[2]
assert p.startswith(sys.argv[1] + "/") and ("/neon." in p or "/scalar." in p), p
shutil.rmtree(p, ignore_errors=True)' "${WP}" "${W}"
    done
    # (X) the NEON build against the scalar build: the serial files equal in size and sha256; the cores (seed 1) files equal on the serial run's length
    # (each build's Oracle row (1)/(2) already shows its serial run a byte-equal prefix of its cores run, D10.1; beyond that length a cores file's length
    # is a host fact); the F lines and the S/END lines equal
    for tag in ser c1; do
        for k in bar rows audio; do
            if [ "${tag}" = ser ]; then key="ser.${k} "; else key="c1.${k} on-serial-length "; fi
            a=$(grep "^${key}" "${WP}/neon.${t}.digest"); b=$(grep "^${key}" "${WP}/scalar.${t}.digest")
            if [ -n "${a}" ] && [ "${a}" = "${b}" ]; then ok "(X) ${t} $([ ${tag} = ser ] && echo serial || echo 'cores (seed 1)') ${k}: NEON = scalar (${a#${key}})"
            else bad "(X) ${t} ${tag} ${k}: NEON '${a:-missing}' / scalar '${b:-missing}'"; fi
        done
        for f in F SE; do
            a="${WP}/neon.${t}.${tag}.${f}"; b="${WP}/scalar.${t}.${tag}.${f}"
            if [ -f "${a}" ] && [ -f "${b}" ] && cmp -s "${a}" "${b}"; then ok "(X) ${t} ${tag}: the $( [ ${f} = F ] && echo "$(wc -l < "${a}") F lines" || echo "S and END lines") of the NEON build equal the scalar build's"
            else bad "(X) ${t} ${tag}: the ${f} lines differ between the builds (or a file is missing)"; fi
        done
    done
    grep -E '^c1\.(bar|rows|audio) size' "${WP}/neon.${t}.digest" "${WP}/scalar.${t}.digest" | sed 's#^.*/##; s/^/  [INFO] whole cores files: /'
done
echo "=== R0583 T-ORACLE: $([ ${rc} -eq 0 ] && echo "PASS (epsilon = 0 on ${TITLES}, NEON and scalar; NEON = scalar at every barrier, row and sample)" || echo FAIL) ==="
exit "${rc}"
