#!/usr/bin/env bash
#
# exporter_identity_r0578.sh - R0578 T-ID (e) (iii) (specs/usb_two_players.txt revision 4, TP-3.5 (e) (iii), G2-4; ADR-0069 A2, RATIFIED by Francesco 2026-12-03): THE ORACLE'S
# INSTRUMENT SHOWN BY OUTPUT. The new-machine exporter (refexport_new: the machine through am_machine_line_advance, the input record unit, the barrier file) built at the base
# (5af848a1, R0577's freeze) and at the candidate (macro off: no host target but this release's own tests gets AM_CORES_USB_PAD2, TP-3.7), each from an extracted tree in its own
# build directory, run on the three acceptance titles at the acceptance set's FULL lengths [G3: the run length named here - 12,800 / 12,000 / 6,000 fields, R0528's T-DIFF form,
# releases/R0528_Presentation/tests/host/diff_titles.sh, which this script adapts and does not edit] with --rows --audio --barriers --barrier-groups --commit scratch; `cmp`
# compares the manifest, the rows, the raw audio and the barrier file with its groups, base against candidate. EXPECT byte-identical.
# The ROM and the ADFs are read in place; nothing is written outside <out-dir> and the two build directories under ${TMPDIR}.
# Usage: bash exporter_identity_r0578.sh <candidate-commit|WORKTREE> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BASE=5af848a1
CAND="${1:?usage: exporter_identity_r0578.sh <candidate-commit|WORKTREE> <out-dir>}"
mkdir -p "${2:?usage}"; O="$(cd "$2" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
J="${R0578_J:-3}"
W="${TMPDIR:-/tmp}/r0578-exporter"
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
grep -q "AM_CORES_USB_PAD2" "${W}/cand/b/CMakeFiles/refexport_core_new.dir/flags.make" "${W}/cand/b/CMakeFiles/aminds_machine.dir/flags.make" 2>/dev/null && { echo "[FAIL] the candidate exporter's libraries carry AM_CORES_USB_PAD2 (TP-3.7)"; exit 1; }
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
