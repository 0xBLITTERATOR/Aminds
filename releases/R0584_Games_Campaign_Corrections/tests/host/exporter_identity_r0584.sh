#!/usr/bin/env bash
#
# exporter_identity_r0584.sh - R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4; Gate 2 item "the exporter identity"): THE ORACLE'S INSTRUMENT SHOWN BY OUTPUT. R0584's
# exporter_identity_r0584.sh (releases/R0584_USB_Two_Players/tests/host/, which it adapts and does not edit): the new-machine exporter (refexport_new) built at the base
# (BASE below: 9d7aecb5, main where r0584-gate0 branched; the one later main commit changes CLAUDE.md only) and at the candidate, each from an extracted tree in its own build directory, run on the three acceptance titles at the
# acceptance set's FULL lengths (12,800 / 12,000 / 6,000 fields) with --rows --audio --barriers --barrier-groups --commit scratch; `cmp` compares the manifest, the rows,
# the raw audio and the barrier file with its groups, base against candidate. EXPECT byte-identical: A (the motor latch), B (the CIA mirrors) touch no acceptance title's
# picture or sample (the goldens are unchanged), and C is off in every host target but this release's PAD2 tests.
# The ROM and the ADFs are read in place; nothing is written outside <out-dir> and the two build directories under ${TMPDIR}.
# Usage: bash exporter_identity_r0584.sh <candidate-commit|WORKTREE> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BASE=9d7aecb5
CAND="${1:?usage: exporter_identity_r0584.sh <candidate-commit|WORKTREE> <out-dir>}"
mkdir -p "${2:?usage}"; O="$(cd "$2" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
J="${R0584_J:-3}"
W="${TMPDIR:-/tmp}/r0584-exporter"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
for x in "${W}/base" "${W}/cand"; do [ -e "${x}" ] && rm -r "${x}"; done
mkdir -p "${W}/base/src" "${W}/cand/src"
git -C "${REPO}" archive "${BASE}" | tar -x -C "${W}/base/src" || exit 2
if [ "${CAND}" = WORKTREE ]; then ( cd "${REPO}" && git ls-files -z --cached --others --exclude-standard | tar -c --null -T - ) | tar -x -C "${W}/cand/src" || exit 2
else git -C "${REPO}" archive "${CAND}" | tar -x -C "${W}/cand/src" || exit 2; fi
for s in base cand; do
    ( cmake -B "${W}/${s}/b" -S "${W}/${s}/src" > "${O}/${s}.cfg.log" 2>&1 && nice -n 19 cmake --build "${W}/${s}/b" --target refexport_new -j"${J}" > "${O}/${s}.build.log" 2>&1 ) \
        || { echo "[FAIL] the ${s} exporter does not build (${O}/${s}.build.log)"; exit 1; }
done
BX="${W}/base/b/refexport_new"; NX="${W}/cand/b/refexport_new"
grep -q "AM_CORES_USB_PAD2" "${W}/cand/b/CMakeFiles/refexport_core_new.dir/flags.make" "${W}/cand/b/CMakeFiles/aminds_machine.dir/flags.make" 2>/dev/null && { echo "[FAIL] the candidate exporter's libraries carry AM_CORES_USB_PAD2 "; exit 1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
job() { # <exporter> <tag> <title>
  local X="$1" tag="$2" t="$3"
  ( cd "$ROOT" && nice -n 19 "$X" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --stages "golden/$t/stages.txt" --title "$t" --commit scratch \
      --out "$O/$tag.$t.manifest" --rows "$WO/$tag.$t.rows" --audio "$WO/$tag.$t.audio" --barriers "$O/$tag.$t.bar" --barrier-groups >/dev/null 2>"$O/$tag.$t.err"; echo "$tag $t rc=$?" )
}
ROOT="${REPO}"
WO="${W}/out"; mkdir -p "${WO}"
export -f job adf_of n_of; export ROM F ROOT O WO
TITLES="state_of_the_art capricorn_one workbench_13"
for t in ${TITLES}; do echo "${BX} base ${t}"; echo "${NX} new ${t}"; done | xargs -P"${J}" -L1 bash -c 'job "$0" "$1" "$2"' | tee "${O}/runs.txt"
rc=0
for t in ${TITLES}; do
  for k in manifest rows audio bar; do
    d="$O"; case "$k" in rows|audio) d="$WO";; esac
    if [ -s "$d/base.$t.$k" ] && cmp -s "$d/base.$t.$k" "$d/new.$t.$k"; then r="[PASS] SAME"; else r="[FAIL] DIFFERENT"; rc=1; fi
    printf '  %s %-18s %-9s %s bytes, sha256 %s\n' "$r" "$t" "$k" "$(stat -c %s "$d/new.$t.$k" 2>/dev/null)" "$(sha256sum < "$d/new.$t.$k" 2>/dev/null | cut -c1-16)"
  done
done
grep -q "rc=[^0]" "${O}/runs.txt" && { echo "  [FAIL] an exporter run returned non-zero"; rc=1; }
for x in "${W}/base" "${W}/cand" "${W}/out"; do [ -e "${x}" ] && rm -r "${x}"; done   # the rows and the raw audio (large) were compared there; their sha256 is recorded above
echo "T-ID (e) (iii): $([ "$rc" = 0 ] && echo 'PASS: the exporter output is byte-identical, base against candidate, on the three titles' || echo FAIL)"
exit $rc
