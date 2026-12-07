#!/usr/bin/env bash
# run_clean_explore.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md
# revision 3, CC-15.4 the explorer and M6, CC-15.6 T-THREADS, CC-16 the mutants M-POST, M-TAKE, M-IDX, M-OLD, M-REFUSED, M-ACQ). Model in force: Opus 5.5.
#
#   T-EXPLORE-CLEAN  clean_explore.c, exhaustive (stateful), the hold of reply + 2P, every configuration R0546's T-EXPLORE runs (N = 4 at 5 fields x 4
#                    targets, N = 5 and 6 at 6 x 5: R0546's bounds; visited sets of 2^26 / 2^28 / 2^29 slots, 0.5 / 2 / 4 GiB; the bound is printed
#                    on every line), offsets applied at once / one-stage / two-stage latch, and N = 5 with the second latch phase (LAM 0); violating_runs = 0, and reuse, cdrop and late states exercised (a run with late_states = 0 FAILS: the bound would not reach
#                    a take whose publication still needs its clean). With -DPHANTOM (a corrupted slot, CC-7.3): violating 0, refused states > 0.
#   T-MUT-CLEAN      each mutant of CC-16 that the explorer kills, on the same explorer: violating_runs > 0 (a 0 is a SURVIVING mutant: FAIL).
#                    DECLARED NON-KILLS (each must give violating_runs = 0, printed as INFO with its reason): MUT_COMMIT_BEFORE_CLEAN (CC-18 N4: the
#                    reservation precedes the clean either way, as R0546's MUT_BUSY_LATE) and MUT_REFUSED_MARK (a refused span that marks: the take
#                    re-checks the span, so the mark has no effect: Gate 3's finding, notes F-G3-6). The mutants run first, at N = 4 (5 x 4).
#   T-RANDOM-CLEAN   2,000,000 random schedules of 8 fields x 8 targets, Q = 3, seed 7: 0 for the safe configurations, > 0 for each killed mutant.
#   T-THREADS-CLEAN  clean_threads.c: three real threads, 20,000 fields; 0 violations on the safe configurations; once under -fsanitize=thread with 0
#                    reports; MUT_CLN_ACQ_RELAXED under ThreadSanitizer must be REPORTED (a data race on the pixels): M-ACQ killed.
#
# Usage:  bash run_clean_explore.sh [out-dir] [jobs]   (out-dir CREATED; default build-r0582-explore/ at the repository root; jobs default 3; each exhaustive
#         run holds a visited set of 2^VBITS x 8 bytes: with 3 jobs at most 8 GiB at once; about 40 minutes). aarch64 Linux host with gcc. Exit 0 iff every test passes. R0546's own explorer
#         (releases/R0546_Flip_Core/tests/host/run_flip_cells_tests.sh) is the regression of the unchanged parts and is run SEPARATELY, unchanged.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
INC="${R0582_SRC:-${ROOT}/src/hal/rpi4}"
CTX="${ROOT}/releases/R0546_Flip_Core/tests/host"
O="${1:-${ROOT}/build-r0582-explore}"; JOBS="${2:-3}"
mkdir -p "${O}" || { echo "[FAIL] cannot create ${O}"; exit 2; }
O="$(cd "${O}" && pwd)"
rm -f "${O}"/*.out "${O}"/x_*
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] ctxsw.h is aarch64 assembly: run on an aarch64 host"; exit 2; }
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
echo "=== R0582 run_clean_explore.sh: the clean on core 2 on the real header ($(sha256sum "${INC}/smp_flip_cells.h" | cut -c1-16)...) ==="
# tag NBUF HOLDP LATCHED STAGES LAM FIELDS TARGETS VBITS [extra -D...]
cat > "${O}/jobs.txt" <<'EOL'
m_take 4 2 1 1 1 5 4 26 -DMUT_CLN_TAKE
m_idx 4 2 1 1 1 5 4 26 -DMUT_MARK_BY_INDEX
m_old 4 2 1 1 1 5 4 26 -DMUT_CLN_OLDEST
m_refpost 4 2 1 1 1 5 4 26 -DPHANTOM=2 -DMUT_REFUSED_POST
m_post 4 2 1 1 1 5 4 26 -DMUT_POST_BEFORE_CLEAN
n_commit 4 2 1 1 1 5 4 26 -DMUT_COMMIT_BEFORE_CLEAN
n_refmark 4 2 1 1 1 5 4 26 -DPHANTOM=2 -DMUT_REFUSED_MARK
e_n4_o1 4 2 0 1 1 5 4 26
e_n4_o2s1 4 2 1 1 1 5 4 26
e_n4_o2s2 4 2 1 2 1 5 4 26
p_n4_o2s1 4 2 1 1 1 5 4 26 -DPHANTOM=2
e_n5_o1 5 2 0 1 1 6 5 28
e_n5_o2s1 5 2 1 1 1 6 5 28
e_n5_o2s2 5 2 1 2 1 6 5 28
e_n5_o2s2_lam0 5 2 1 2 0 6 5 28
p_n5_o2s2 5 2 1 2 1 6 5 28 -DPHANTOM=3
e_n6_o1 6 2 0 1 1 6 5 29
e_n6_o2s1 6 2 1 1 1 6 5 29
e_n6_o2s2 6 2 1 2 1 6 5 29
EOL
cat > "${O}/rjobs.txt" <<'EOL'
r_n5_o1 5 2 0 1 2 8 8
r_n5_o2s2 5 2 1 2 2 8 8
r_n6_o2s2 6 2 1 2 2 8 8
r_n5_o2s2_ph 5 2 1 2 2 8 8 -DPHANTOM=4
rm_take 5 2 1 2 2 8 8 -DMUT_CLN_TAKE
rm_idx 5 2 1 2 2 8 8 -DMUT_MARK_BY_INDEX
rm_old 5 2 1 2 2 8 8 -DMUT_CLN_OLDEST
rm_post 5 2 1 2 2 8 8 -DMUT_POST_BEFORE_CLEAN
EOL
runone() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; vb=$9; shift 9
  gcc -O2 -I"${INC}" -I"${CTX}" -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DLAM=$lam -DFIELDS=$f -DTARGETS=$v -DVBITS=$vb "$@" -o "${O}/x_$tag" "${HERE}/clean_explore.c" > "${O}/$tag.build" 2>&1 || { echo "build failed" > "${O}/$tag.out"; exit 0; }
  { "${O}/x_$tag"; } > "${O}/$tag.out" 2>&1; rm -f "${O}/x_$tag"; }
runrand() { tag=$1; n=$2; hp=$3; la=$4; st=$5; lam=$6; f=$7; v=$8; shift 8
  gcc -O2 -I"${INC}" -I"${CTX}" -DNBUF=$n -DHOLDP=$hp -DLATCHED=$la -DSTAGES=$st -DQ=3 -DLAM=$lam -DFIELDS=$f -DTARGETS=$v "$@" -o "${O}/x_$tag" "${HERE}/clean_explore.c" > "${O}/$tag.build" 2>&1 || { echo "build failed" > "${O}/$tag.out"; exit 0; }
  { "${O}/x_$tag" 2000000 7; } > "${O}/$tag.out" 2>&1; rm -f "${O}/x_$tag"; }
export -f runone runrand; export O INC HERE CTX
xargs -P "${JOBS}" -L1 bash -c 'runone "$@"' _ < "${O}/jobs.txt"
xargs -P "${JOBS}" -L1 bash -c 'runrand "$@"' _ < "${O}/rjobs.txt"
field() { sed -n "s/.*\b$2=\([0-9]*\).*/\1/p" "${O}/$1.out" | tail -1; }
bound() { head -1 "${O}/$1.out" | sed 's/^# //'; }
echo "--- T-EXPLORE-CLEAN (exhaustive; violating_runs 0; reuse, cdrop and late states exercised; the phantom's refusals exercised)"
for tag in $(awk '/^[ep]_/{print $1}' "${O}/jobs.txt"); do
    vr=$(field "$tag" violating_runs); ru=$(field "$tag" reuse_states); cd_=$(field "$tag" cdrop_states); la=$(field "$tag" late_states); rf=$(field "$tag" refused_states)
    ok=1; [ "${vr:-x}" = 0 ] || ok=0; [ "${ru:-0}" -gt 0 ] || ok=0; [ "${cd_:-0}" -gt 0 ] || ok=0; [ "${la:-0}" -gt 0 ] || ok=0
    case "$tag" in p_*) [ "${rf:-0}" -gt 0 ] || ok=0;; *) [ "${rf:-x}" = 0 ] || ok=0;; esac
    [ "${ok}" = 1 ] && pass "T-EXPLORE-CLEAN ${tag} [$(bound "$tag")]: $(tail -1 "${O}/${tag}.out")" || fail "T-EXPLORE-CLEAN ${tag} [$(bound "$tag")]: $(tail -1 "${O}/${tag}.out")"
done
echo "--- T-MUT-CLEAN (each killed mutant: violating_runs > 0; the declared non-kills: 0)"
for tag in $(awk '/^[mn]_/{print $1}' "${O}/jobs.txt"); do
    vr=$(field "$tag" violating_runs); first=$(sed -n 's/.*first="\([^"]*\)".*/\1/p' "${O}/${tag}.out" | cut -c1-70)
    case "$tag" in
        m_*) [ "${vr:-0}" -gt 0 ] && pass "T-MUT-CLEAN ${tag} KILLED: violating_runs=${vr} first=\"${first}\"" || fail "T-MUT-CLEAN ${tag} SURVIVED: $(tail -1 "${O}/${tag}.out")";;
        n_*) [ "${vr:-x}" = 0 ] && echo "  [INFO] T-MUT-CLEAN ${tag}: a DECLARED NON-KILL, violating_runs=0 as declared ($(case "$tag" in n_commit) echo 'CC-18 N4: back before the clean; the reservation precedes the clean either way';; n_refmark) echo 'the take re-checks the span: a refused mark has no effect (notes F-G3-6)';; esac))" \
             || fail "T-MUT-CLEAN ${tag}: declared a non-kill but violating_runs=${vr:-?} first=\"${first}\" (the declaration is wrong: a finding)";;
    esac
done
echo "--- T-RANDOM-CLEAN (2,000,000 schedules, 8 x 8, Q = 3, seed 7)"
for tag in $(awk '{print $1}' "${O}/rjobs.txt"); do
    vv=$(field "$tag" violating)
    case "$tag" in
        r_*)  [ "${vv:-x}" = 0 ] && pass "T-RANDOM-CLEAN ${tag}: $(tail -1 "${O}/${tag}.out")" || fail "T-RANDOM-CLEAN ${tag}: $(tail -1 "${O}/${tag}.out")";;
        rm_*) [ "${vv:-0}" -gt 0 ] && pass "T-RANDOM-CLEAN ${tag} (mutant, found): violating=${vv}" || fail "T-RANDOM-CLEAN ${tag} (mutant SURVIVED): $(tail -1 "${O}/${tag}.out")";;
    esac
done
echo "--- T-THREADS-CLEAN (three real threads, 20,000 fields)"
TO="${O}/threads"; mkdir -p "${TO}"
for cfg in "5 2 1 2" "5 2 1 1" "5 2 0 1" "6 2 1 2" "4 2 1 2"; do
    set -- $cfg
    gcc -O2 -pthread -I"${INC}" -DNBUF=$1 -DHOLDP=$2 -DLATCHED=$3 -DSTAGES=$4 -o "${TO}/xt" "${HERE}/clean_threads.c" || { fail "T-THREADS-CLEAN: build failed"; break; }
    line="$("${TO}/xt")"; v=$(echo "${line}" | sed -n 's/.*violations=\([0-9]*\).*/\1/p'); c=$(echo "${line}" | sed -n 's/.*cleans=\([0-9]*\).*/\1/p')
    [ "${v:-x}" = 0 ] && [ "${c:-0}" -gt 0 ] && pass "T-THREADS-CLEAN ${line}" || fail "T-THREADS-CLEAN (violations must be 0, cleans > 0) ${line}"
done
gcc -O1 -g -pthread -fsanitize=thread -I"${INC}" -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -DFIELDS=5000 -o "${TO}/xt" "${HERE}/clean_threads.c" || fail "T-THREADS-CLEAN: the ThreadSanitizer build failed"
"${TO}/xt" > "${TO}/tsan_run.out" 2> "${TO}/tsan.err"; nt=$(grep -c 'WARNING: ThreadSanitizer' "${TO}/tsan.err")
[ "${nt}" = 0 ] && pass "T-THREADS-CLEAN under ThreadSanitizer: 0 reports ($(cat "${TO}/tsan_run.out"))" || fail "T-THREADS-CLEAN under ThreadSanitizer: ${nt} reports (${TO}/tsan.err)"
gcc -O1 -g -pthread -fsanitize=thread -I"${INC}" -DNBUF=5 -DHOLDP=2 -DLATCHED=1 -DSTAGES=2 -DFIELDS=5000 -DMUT_CLN_ACQ_RELAXED -o "${TO}/xt" "${HERE}/clean_threads.c" || fail "T-THREADS-CLEAN: the MUT_CLN_ACQ_RELAXED build failed"
"${TO}/xt" > "${TO}/tsan_acq_run.out" 2> "${TO}/tsan_acq.err"; na=$(grep -c 'WARNING: ThreadSanitizer: data race' "${TO}/tsan_acq.err")
[ "${na}" -gt 0 ] && pass "M-ACQ (MUT_CLN_ACQ_RELAXED) KILLED under ThreadSanitizer: ${na} data race report(s)" || fail "M-ACQ (MUT_CLN_ACQ_RELAXED) SURVIVED: no data race reported"
rm -f "${TO}/xt" "${O}/jobs.txt" "${O}/rjobs.txt"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL R0582 EXPLORER TESTS PASS' || echo 'R0582 EXPLORER TESTS FAILED') (outputs in ${O}) ==="
exit "${FAIL}"
