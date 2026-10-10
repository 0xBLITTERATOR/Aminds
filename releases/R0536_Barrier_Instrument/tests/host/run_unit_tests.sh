#!/usr/bin/env bash
# R0536 (specs/barrier_instrument.md 5.3) - build and run the host tests of the barrier instrument:
#   - gen_golden.py's goldens must equal the committed ones (they are reviewed text);
#   - T1-T8 and T12: test_smp_bar.c, which #includes the real smp_bar.c with BAR_HOST_SEAM, under `timeout 20` (a hang is a failure: this is
#     what kills an unbounded wait); its captures (T4-T8) must equal the goldens;
#   - T9: check_log_grammar.sh passes on K-BAR, K-SMP and OFF boots assembled from what the code printed (T6's run, T8's field) and fails on
#     five malformed ones;
#   - T10 and T11 (aarch64 hosts only): live_bar.c and live_pipelined.c, the real worker and the real core-0 code over pthreads. On any other
#     architecture they print [SKIP] - Gate 4 does not accept a SKIP on the host that ran Gate 3.
#
# Usage: bash run_unit_tests.sh [repo-root] [bar-source-dir]
#   bar-source-dir  a directory holding smp_bar.c, smp_bar.h and smp_bar_worker.S to test (default <repo>/src/hal/rpi4); the mutation runner
#                   points it at a scratch copy. The other headers (uart0.h, smp_layout.h, smp_rpi4.h, am_pmu_rpi4.h) come from the same directory.
# Environment: BAR_UNIT_SKIP_LIVE=1 skips T10/T11 (printed, the mutation runner's seam-only mutants); T11_LAG passes the harness's lag (U19).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
SRC="${2:-${ROOT}/src/hal/rpi4}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0536_unit.XXXXXX")"
trap 'rm -rf "${W}"' EXIT
CC=${CC:-cc}
FAIL=0
echo "=== R0536 host tests T1-T12 (smp_bar.c: ${SRC}/smp_bar.c) ==="
python3 -I "${HERE}/gen_golden.py" "${W}/golden" || exit 2
for f in "${W}"/golden/*; do
    cmp -s "$f" "${HERE}/$(basename "$f")" || { echo "  [FAIL] ${HERE}/$(basename "$f") differs from gen_golden.py's output"; FAIL=1; }
done
mkdir -p "${W}/cap"
if ! $CC -std=gnu17 -Wall -Wextra -Werror -O1 -DBAR_HOST_SEAM -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 "-I${SRC}" "-I${HERE}" -o "${W}/t" "${HERE}/test_smp_bar.c" 2> "${W}/cc.log"; then
    echo "  [FAIL] test_smp_bar.c does not compile"; head -8 "${W}/cc.log"; exit 1
fi
timeout 20 "${W}/t" "${W}/cap" > "${W}/out.log" 2>&1
RC=$?
cat "${W}/out.log"
if [ "${RC}" -eq 0 ]; then echo "  [PASS] T1-T3, T12 and the internal checks of T4-T8"
elif [ "${RC}" -eq 124 ]; then echo "  [FAIL] the unit test did not finish in 20 s (an unbounded wait)"; FAIL=1
else echo "  [FAIL] the unit test failed (rc ${RC})"; FAIL=1; fi
for t in t4 t5 t6 t7 t8; do
    T=$(echo "${t}" | tr t T)
    if [ -f "${W}/cap/${t}.txt" ] && cmp -s "${W}/cap/${t}.txt" "${HERE}/golden_${t}.txt"; then
        echo "  [PASS] ${T}: the output equals golden_${t}.txt ($(wc -l < "${HERE}/golden_${t}.txt") lines)"
    else
        echo "  [FAIL] ${T}: the output differs from golden_${t}.txt"
        [ -f "${W}/cap/${t}.txt" ] && diff "${HERE}/golden_${t}.txt" "${W}/cap/${t}.txt" | head -6 | sed 's/^/    /'
        FAIL=1
    fi
done

# ---- T9: the grammar on boots assembled from what the code printed
G1L="arrived arr_us=5 seen_us=5 el=2 midr=0x00000000410FD083 mpidr=0x000000008000000N x0=0x0000000000000000 daif=0x000003C0 sctlr_el2=0x0000000030C50830 hcr_el2=0x0000000000000000 actlr_el2=0x0000000000000000 cpuactlr=0x0000000000000000 cpuectlr=0x0000000000000040/0x0000000000000040 smpen=found cptr_el2=0x000033FF/0x000033FF cpacr_el1=0x00000000/0x00300000 cnthctl=0x00000003 mdcr_el2=0x00000000 cntfrq=54000000 fpcr=0x00000000 fp=ok join=ok sctlr_el1=0x0000000030D0198D ttbr0=0x0000000000100000 stk=ok sp=0x00000000006A0000 hyp=--- fault=none"
boot() {   # boot <file> <config> <run-file|-> <status-tail|->   : one boot, three status lines
    {
        echo "=== Aminds IMAGE: r0536-unit [layout=default kickstart=yes music=on stages=off$2 disk=x.adf] ==="
        echo "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping"
        case "$2" in *smp=on*) for n in 1 2 3; do echo "[SMP] core ${n}: ${G1L/N/${n}}"; done;; esac
        echo "[BOOT] 5 C environment live, machine model linked"
        [ "$3" != - ] && cat "$3"
        for t in 5 10 15; do
            case "$2" in *smp=on*) S=" smp=3/3 wk=1/2/3";; *) S="";; esac
            echo "[R0449 KS] t=${t}s ratio=100 pmu: inst=1 cyc=2${S}$([ "$4" != - ] && cat "$4") fifo_empty_drains=0 aw: fields=250 late=250 throttled=0x00000000"
        done
    } > "$1"
}
if [ -f "${W}/cap/kbar_run.txt" ] && [ -f "${W}/cap/status1.txt" ]; then
    tr -d '\n' < "${W}/cap/status1.txt" > "${W}/st1"
    boot "${W}/kbar.log" " smp=on smp-bar=on" "${W}/cap/kbar_run.txt" "${W}/st1"
    boot "${W}/ksmp.log" " smp=on" - -
    boot "${W}/off.log" "" - -
    for c in kbar ksmp off; do
        if bash "${HERE}/check_log_grammar.sh" "${W}/${c}.log" > "${W}/g_${c}.log" 2>&1; then
            echo "  [PASS] T9: a ${c} boot built from the printed output passes: $(sed 's/^ *\[PASS\] grammar: //' "${W}/g_${c}.log")"
        else
            echo "  [FAIL] T9: a ${c} boot built from the printed output fails the grammar"; sed 's/^/    /' "${W}/g_${c}.log" | head -6; FAIL=1
        fi
    done
    bad() {   # bad <label> <file>
        if bash "${HERE}/check_log_grammar.sh" "$2" > /dev/null 2>&1; then echo "  [FAIL] T9: a malformed capture passes the grammar (${1})"; FAIL=1
        else echo "  [PASS] T9: a malformed capture fails the grammar (${1})"; fi
    }
    sed -E '/\[BAR\] A id/s/isar0=0x([0-9A-F]*)A/isar0=0x\1a/' "${W}/kbar.log" > "${W}/bad1.log";                 bad "lowercase hex in isar0" "${W}/bad1.log"
    awk '/^\[BAR\] B begin/ { held = $0; next } { print } /^\[R0449 KS\] t=5s/ && held { print held; held = "" }' "${W}/kbar.log" > "${W}/bad2.log"
    bad "a [BAR] line after the first status line" "${W}/bad2.log"
    W1T=" WARNING smp: core 3 fault esr=0x5A000000 elr=0x0000000000000000 far=0x0000000000000000 el=2 vec=8 benchmark=void"
    sed "s/\( dead=0x[0-7]\) fifo_empty_drains=/\1${W1T} fifo_empty_drains=/" "${W}/kbar.log" > "${W}/bad3.log";      bad "a bar field before the W1s" "${W}/bad3.log"
    boot "${W}/bad4.log" "" - "${W}/st1";                                                                           bad "a bar field in an OFF boot" "${W}/bad4.log"
    sed 's/ dead=0x[0-7]//' "${W}/kbar.log" > "${W}/bad5.log";                                                       bad "a missing dead=" "${W}/bad5.log"
    for f in bad1 bad2 bad3 bad5; do cmp -s "${W}/${f}.log" "${W}/kbar.log" && { echo "  [FAIL] T9: the malformation ${f} changed nothing (a test-authoring error)"; FAIL=1; }; done
else
    echo "  [FAIL] T9: the unit test wrote no kbar_run.txt / status1.txt"; FAIL=1
fi

# ---- T10, T11: live, aarch64 only
if [ "${BAR_UNIT_SKIP_LIVE:-0}" = 1 ]; then
    echo "  [SKIP] T10, T11: BAR_UNIT_SKIP_LIVE=1 (the mutation runner, for a seam-only mutant)"
elif [ "$(uname -m)" != aarch64 ]; then
    echo "  [SKIP] T10, T11: this host is $(uname -m), not aarch64 - the real worker cannot run here (Gate 4 does not accept this SKIP on Gate 3's host)"
else
    INC="-DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 -I${SRC} -I${ROOT}/include"
    if ! $CC -c -x assembler-with-cpp -Dcntpct_el0=cntvct_el0 ${INC} "${SRC}/smp_bar_worker.S" -o "${W}/w.o" 2> "${W}/lcc.log" ||
       ! $CC -O2 -Wall -Wextra ${INC} -c "${HERE}/live_bar.c" -o "${W}/lb.o" 2>> "${W}/lcc.log" ||
       ! $CC -O2 -Wall -Wextra ${INC} -DT11_LAG="${T11_LAG:-1}u" -c "${HERE}/live_pipelined.c" -o "${W}/lp.o" 2>> "${W}/lcc.log" ||
       ! $CC "${W}/lb.o" "${W}/w.o" -lpthread -o "${W}/live_bar" 2>> "${W}/lcc.log" ||
       ! $CC "${W}/lp.o" "${W}/w.o" -lpthread -o "${W}/live_pipelined" 2>> "${W}/lcc.log"; then
        echo "  [FAIL] T10/T11: the live harness does not build"; head -8 "${W}/lcc.log"; FAIL=1
    else
        timeout 120 "${W}/live_bar" > "${W}/t10.log" 2>&1; R10=$?
        grep '^T10' "${W}/t10.log" | sed 's/^/    /'
        if [ "${R10}" -eq 0 ]; then echo "  [PASS] T10: the real worker and core 0 over pthreads: 18 variants chk=0 to=0, the shadow's window sound"
        else echo "  [FAIL] T10 (rc ${R10})"; grep -v '^T10' "${W}/t10.log" | grep -E 'void|WATCHDOG|timeout' | head -4 | sed 's/^/    /'; FAIL=1; fi
        timeout 120 "${W}/live_pipelined" > "${W}/t11.log" 2>&1; R11=$?
        sed 's/^/    /' "${W}/t11.log"
        if [ "${R11}" -eq 0 ]; then echo "  [PASS] T11: pipelined rounds - x_d, the period-4 oracle at lag 1 and through bar_shadow, the U19 control flagged"
        else echo "  [FAIL] T11 (rc ${R11}$([ "${R11}" -eq 4 ] && echo ': the warm-up could not tell the residues apart'))"; FAIL=1; fi
    fi
fi
[ "${FAIL}" -eq 0 ] && echo "UNIT TESTS PASS" || echo "UNIT TESTS FAILED"
exit "${FAIL}"
