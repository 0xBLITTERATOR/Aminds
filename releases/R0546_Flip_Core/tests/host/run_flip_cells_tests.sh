#!/usr/bin/env bash
#
# run_flip_cells_tests.sh - R0546 Gate 3 part A (ADR-0084 D4.8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b;
# A-Q5 b; A-Q6 b"; specs/flip_core.md 3.5): THE HOST TESTS OF THE PROTOCOL, on the REAL header src/hal/rpi4/smp_flip_cells.h.
#
#   T-EXPLORE  the stateful explorer (flip_cells_explore.c), exhaustive, the hold of reply + 2P (HOLDP 2), N = 4 at 5 fields x 4 targets and
#              N = 5, 6 at 6 x 5, an offset applied at once / a one-stage latch / a two-stage latch (nine runs), plus N = 5 with the second
#              latch phase (LAM 0) and the one-period hold under the ONE-stage latch (clean): violating_runs = 0, reuse_states > 0 and
#              cdrop_states > 0 in each (a run with reuse_states = 0 FAILS: the bound would not exercise reuse).
#   T-SENSE    the same explorer on the unsafe configurations - the one-period hold under the two-stage latch at N = 4, 5, 6; release at the
#              reply under a one-stage latch at N = 4, 5: violating_runs > 0, exhaustively (a 0 FAILS: the bound would be vacuous). The killed
#              mutants at N = 4 and N = 5 are mutate_flip_cells.sh's (T-MUT), run from here.
#   T-RANDOM   5,000,000 random schedules of 8 fields x 8 targets, three ticks a period, seed 7: 0 for the seven safe configurations, > 0 for
#              the two unsafe ones (the mutants: mutate_flip_cells.sh).
#   T-THREADS  flip_cells_threads.c: three real threads, 20,000 fields, the same hold; 0 violations on the safe configurations (hold 2, one or
#              two stages, applied at once), > 0 on the one-period hold under a two-stage latch and on release at the reply (N = 4, 5); once
#              under -fsanitize=thread (0 reports); and MUT_ACQ_RELAXED under ThreadSanitizer, REPORTED whatever it is (SPEC 3.5).
#   T-TIMED    flip_cells_timed.py all: its output must equal docs/prototype/p1_timed.out to the byte (tables A-F; D the safety table, E and C
#              the cost tables SPEC 3.5 names to the figure).
#
# EXPECTED FIGURES: every explorer result line (exhaustive and random) must ALSO equal, to the byte, the line of the same tag in
# docs/prototype/p1_matrix_summary.out (PROTO's measurement of the same code: the real header keeps the prototype's protocol text). A
# difference is printed and FAILS - it would mean the header's protocol is not the one Gate 2 reviewed.
#
# Usage:  bash run_flip_cells_tests.sh [out-dir] [jobs]     (out-dir is CREATED; default: build-r0546-cells/ at the repository root, which git
#         ignores; jobs default 3 - each exhaustive run holds a 1 GiB visited set, run at most four at a time). About five minutes on three
#         jobs for the matrix, one minute for T-TIMED. aarch64 Linux host with gcc (the explorer's coroutine switch is aarch64 assembly).
#         Exit 0 iff every test passes. Not in `verify` (SPEC 14 (c): unsettled; reported at Gate 4; root CMakeLists.txt untouched).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
PROTO="${ROOT}/releases/R0546_Flip_Core/docs/prototype"
INC="${ROOT}/src/hal/rpi4"
O="${1:-${ROOT}/build-r0546-cells}"; JOBS="${2:-3}"
mkdir -p "${O}" || { echo "[FAIL] cannot create ${O}"; exit 2; }
O="$(cd "${O}" && pwd)"
rm -f "${O}"/*.out "${O}"/x_*
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] the explorer's coroutine switch (ctxsw.h) is aarch64 assembly: run on an aarch64 host"; exit 2; }
command -v gcc >/dev/null || { echo "[FAIL] gcc not found"; exit 2; }
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }

echo "=== R0546 run_flip_cells_tests.sh: the cells and buffer protocol on the real header ($(sha256sum "${INC}/smp_flip_cells.h" | cut -c1-16)...) ==="
cat > "${O}/jobs.txt" <<'EOL'
e_n4_p2_o1 4 2 0 1 1 5 4
e_n4_p2_o2s1 4 2 1 1 1 5 4
e_n4_p2_o2s2 4 2 1 2 1 5 4
e_n5_p2_o1 5 2 0 1 1 6 5
e_n5_p2_o2s1 5 2 1 1 1 6 5
e_n5_p2_o2s2 5 2 1 2 1 6 5
e_n5_p2_o2s2_lam0 5 2 1 2 0 6 5
e_n6_p2_o1 6 2 0 1 1 6 5
e_n6_p2_o2s1 6 2 1 1 1 6 5
e_n6_p2_o2s2 6 2 1 2 1 6 5
e_n5_p1_o2s1 5 1 1 1 1 6 5
u_n4_p1_o2s2 4 1 1 2 1 5 4
u_n5_p1_o2s2 5 1 1 2 1 6 5
u_n6_p1_o2s2 6 1 1 2 1 6 5
u_n4_p0_o2s1 4 0 1 1 1 5 4
u_n5_p0_o2s1 5 0 1 1 1 6 5
EOL
cat > "${O}/rjobs.txt" <<'EOL'
r_n4_p2_o1 4 2 0 1 2 8 8
r_n5_p2_o1 5 2 0 1 2 8 8
r_n6_p2_o1 6 2 0 1 2 8 8
r_n4_p2_o2s2 4 2 1 2 2 8 8
r_n5_p2_o2s2 5 2 1 2 2 8 8
r_n6_p2_o2s2 6 2 1 2 2 8 8
r_n5_p2_o2s1 5 2 1 1 2 8 8
ru_n5_p1_o2s2 5 1 1 2 2 8 8
ru_n5_p0_o2s1 5 0 1 1 2 8 8
EOL
runone() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; shift 8
  gcc -O2 -I"${INC}" -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DLAM=$lam -DFIELDS=$f -DTARGETS=$v -DVBITS=27 "$@" -o "${O}/x_$tag" "${HERE}/flip_cells_explore.c" || { echo "build failed" > "${O}/$tag.out"; exit 0; }
  { "${O}/x_$tag"; } > "${O}/$tag.out" 2>&1; rm -f "${O}/x_$tag"; }
runrand() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; shift 8
  gcc -O2 -I"${INC}" -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DQ=3 -DLAM=$lam -DFIELDS=$f -DTARGETS=$v "$@" -o "${O}/x_$tag" "${HERE}/flip_cells_explore.c" || { echo "build failed" > "${O}/$tag.out"; exit 0; }
  { "${O}/x_$tag" 5000000 7; } > "${O}/$tag.out" 2>&1; rm -f "${O}/x_$tag"; }
export -f runone runrand; export O INC HERE
xargs -P "${JOBS}" -L1 bash -c 'runone "$@"' _ < "${O}/jobs.txt"
xargs -P "${JOBS}" -L1 bash -c 'runrand "$@"' _ < "${O}/rjobs.txt"

field() { sed -n "s/.*\b$2=\([0-9]*\).*/\1/p" "${O}/$1.out" | tail -1; }
expect_line() {   # the result line equals the prototype's committed line of the same tag
    local tag=$1 got want
    got="$(tail -1 "${O}/${tag}.out")"
    want="$(sed -n "s/^${tag}  *//p" "${PROTO}/p1_matrix_summary.out")"
    if [ -n "${want}" ] && [ "${got}" = "${want}" ]; then return 0; fi
    echo "         got:  ${got}"; echo "         want: ${want}"; return 1
}
echo "--- T-EXPLORE (exhaustive, the hold of reply + 2P; 0 violating runs, reuse and cdrop exercised; the prototype's figures)"
for tag in $(awk '/^e_/{print $1}' "${O}/jobs.txt"); do
    vr=$(field "$tag" violating_runs); ru=$(field "$tag" reuse_states); cd_=$(field "$tag" cdrop_states); s=$(field "$tag" states)
    if [ "${vr:-x}" = 0 ] && [ "${ru:-0}" -gt 0 ] && [ "${cd_:-0}" -gt 0 ] && expect_line "$tag"; then pass "T-EXPLORE ${tag}: states=${s} violating_runs=0 reuse_states=${ru} cdrop_states=${cd_} (= PROTO)"
    else fail "T-EXPLORE ${tag}: $(tail -1 "${O}/${tag}.out")"; fi
done
echo "--- T-SENSE (exhaustive, the unsafe configurations: violating runs > 0)"
for tag in $(awk '/^u_/{print $1}' "${O}/jobs.txt"); do
    vr=$(field "$tag" violating_runs)
    if [ "${vr:-0}" -gt 0 ] && expect_line "$tag"; then pass "T-SENSE ${tag}: violating_runs=${vr} first=$(sed -n 's/.*first="\([^"]*\)".*/\1/p' "${O}/${tag}.out" | cut -c1-40)... (= PROTO)"
    else fail "T-SENSE ${tag}: $(tail -1 "${O}/${tag}.out")"; fi
done
echo "--- T-RANDOM (5,000,000 schedules, 8 x 8, Q = 3, seed 7)"
for tag in $(awk '{print $1}' "${O}/rjobs.txt"); do
    vv=$(field "$tag" violating)
    case "$tag" in
        r_*)  if [ "${vv:-x}" = 0 ] && expect_line "$tag"; then pass "T-RANDOM ${tag}: violating=0 (= PROTO)"; else fail "T-RANDOM ${tag}: $(tail -1 "${O}/${tag}.out")"; fi;;
        ru_*) if [ "${vv:-0}" -gt 0 ] && expect_line "$tag"; then pass "T-RANDOM ${tag}: violating=${vv} (unsafe, found; = PROTO)"; else fail "T-RANDOM ${tag}: $(tail -1 "${O}/${tag}.out")"; fi;;
    esac
done
echo "--- T-MUT (mutate_flip_cells.sh: each mutant applied to a copy of the header; exhaustive at N = 4 and 5, random at N = 5)"
if bash "${HERE}/mutate_flip_cells.sh" "${O}/mut" "${JOBS}" > "${O}/mutate.out" 2>&1; then
    grep '^\s*\[' "${O}/mutate.out" | sed 's/^/  /'
else
    grep '^\s*\[' "${O}/mutate.out" | sed 's/^/  /'; fail "T-MUT: mutate_flip_cells.sh exited non-zero (see ${O}/mutate.out)"
fi

echo "--- T-THREADS (three real threads, 20,000 fields; random by nature: the counts are of a kind, not figures)"
TO="${O}/threads"; mkdir -p "${TO}"
i=0
for cfg in "5 2 1 2 safe" "5 2 1 1 safe" "5 2 0 1 safe" "6 2 1 2 safe" "4 2 1 2 safe" "5 1 1 1 info" "5 1 1 2 unsafe" "5 0 1 1 unsafe" "4 0 1 1 unsafe"; do
    set -- $cfg; i=$((i+1))
    gcc -O2 -pthread -I"${INC}" -DNBUF=$1 -DHOLDP=$2 -DLATCHED=$3 -DSTAGES=$4 -o "${TO}/xt" "${HERE}/flip_cells_threads.c" || { fail "T-THREADS: build failed"; break; }
    line="$("${TO}/xt")"; echo "${line}" >> "${TO}/threads.out"
    v=$(echo "${line}" | sed -n 's/.*violations=\([0-9]*\).*/\1/p')
    case "$5" in
        safe)   [ "${v:-x}" = 0 ] && pass "T-THREADS ${line}" || fail "T-THREADS (must be 0) ${line}";;
        unsafe) [ "${v:-0}" -gt 0 ] && pass "T-THREADS (unsafe, found) ${line}" || fail "T-THREADS (must be > 0) ${line}";;
        info)   echo "  [INFO] T-THREADS (the one-period hold under a one-stage latch; SPEC 3.5 requires nothing of it) ${line}";;
    esac
done
gcc -O1 -g -pthread -fsanitize=thread -I"${INC}" -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -o "${TO}/xt" "${HERE}/flip_cells_threads.c" || fail "T-THREADS: the ThreadSanitizer build failed"
"${TO}/xt" > "${TO}/tsan_run.out" 2> "${TO}/tsan.err"; nt=$(grep -c 'WARNING: ThreadSanitizer' "${TO}/tsan.err")
[ "${nt}" = 0 ] && pass "T-THREADS under ThreadSanitizer: 0 reports ($(cat "${TO}/tsan_run.out"))" || fail "T-THREADS under ThreadSanitizer: ${nt} reports (${TO}/tsan.err)"
gcc -O1 -g -pthread -fsanitize=thread -I"${INC}" -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -DMUT_ACQ_RELAXED -o "${TO}/xt" "${HERE}/flip_cells_threads.c" || fail "T-THREADS: the MUT_ACQ_RELAXED build failed"
"${TO}/xt" > "${TO}/tsan_acq_run.out" 2> "${TO}/tsan_acq.err"; na=$(grep -c 'WARNING: ThreadSanitizer' "${TO}/tsan_acq.err")
echo "  [INFO] T-MUT MUT_ACQ_RELAXED under ThreadSanitizer (SPEC 3.5: run and reported, whatever it is): ${na} ThreadSanitizer report(s); $(grep -m1 -o 'data race[^)]*' "${TO}/tsan_acq.err" || echo 'no data race line'); run: $(cat "${TO}/tsan_acq_run.out")"
rm -f "${TO}/xt"

echo "--- T-TIMED (the time-driven model; the output equals docs/prototype/p1_timed.out to the byte)"
if python3 -I -B "${HERE}/flip_cells_timed.py" all > "${O}/timed.out" 2>&1 && cmp -s "${O}/timed.out" "${PROTO}/p1_timed.out"; then
    pass "T-TIMED: $(wc -l < "${O}/timed.out") lines equal to p1_timed.out (table E: N=6 cdrop 0, N=5 $(awk '/^== /{e=0} /^== E/{e=1} e&&/O1/{for(i=1;i<=NF;i++) if($i=="N=5") print $(i+1)}' "${O}/timed.out" | sed 's/cdrop=//' | sort -n | sed -n '1p;$p' | paste -sd- ), N=4 $(awk '/^== /{e=0} /^== E/{e=1} e&&/O1/{for(i=1;i<=NF;i++) if($i=="N=4") print $(i+1)}' "${O}/timed.out" | sed 's/cdrop=//' | sort -n | sed -n '1p;$p' | paste -sd-); D: HP2 unsafe 0 in O1, O2, O2S2)"
else
    fail "T-TIMED: the model's output differs from p1_timed.out ($(diff "${O}/timed.out" "${PROTO}/p1_timed.out" | head -4 | tr '\n' ' '))"
fi
rm -f "${O}/jobs.txt" "${O}/rjobs.txt"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL R0546 CELL TESTS PASS' || echo 'R0546 CELL TESTS FAILED') (outputs in ${O}) ==="
exit "${FAIL}"
