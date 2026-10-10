#!/usr/bin/env bash
# R0537 (specs/line_profile.md 5.3) - build and run the host tests of the line profile:
#   - gen_golden.py's goldens and lt7_data.h must equal the committed ones (they are reviewed text);
#   - LT1-LT8 and LT10: test_lprof.c, which #includes the real smp_lprof.c with LP_HOST_SEAM, under `timeout 20` (a hang is a failure);
#     its captures (LT6, LT7) must equal golden_lt6.txt and golden_lt7.txt;
#   - LT9: check_log_grammar.sh passes on a K-LP boot and a void K-LP boot assembled from what the code printed, and on two truncated
#     captures, and fails on six malformed ones; as a control R0536's own script rejects the K-LP boot on its status-tail rule;
#   - LT11 (live, host): the machine's barrier-hash stream with the E-LPROF sites ON (smp_lprof.c through its seam as the provider) equals
#     OFF over 150 fields of Kickstart 1.3 read in place, the profile saw n = barriers and ro = 1 and bad = 0, and the positive control
#     (the seam writes the machine) differs. [SKIP] if the ROM is absent (AMINDS_R0537_ROM): Gate 4 accepts no SKIP.
#
# Usage: bash run_unit_tests.sh [repo-root] [lprof-source-dir]
#   lprof-source-dir  a directory holding smp_lprof.c and smp_lprof.h to test (default <repo>/src/hal/rpi4); the mutation runner points it
#                     at a scratch copy. The other headers (uart0.h, am_pmu_rpi4.h) come from the same directory; the machine from <repo-root>.
# Environment: LPU_SKIP_LIVE=1 skips LT11 (printed; the mutation runner, for the seam-only mutants).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
SRC="${2:-${ROOT}/src/hal/rpi4}"
R36="${ROOT}/releases/R0536_Barrier_Instrument/tests/host"
ROM="${AMINDS_R0537_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0537_unit.XXXXXX")"
trap '[ -n "${LPU_KEEP:-}" ] || rm -rf "${W}"' EXIT
CC=${CC:-cc}
FAIL=0
echo "=== R0537 host tests LT1-LT11 (smp_lprof.c: ${SRC}/smp_lprof.c) ==="
python3 -I "${HERE}/gen_golden.py" "${W}/golden" || exit 2
for f in "${W}"/golden/*; do
    cmp -s "$f" "${HERE}/$(basename "$f")" || { echo "  [FAIL] ${HERE}/$(basename "$f") differs from gen_golden.py's output"; FAIL=1; }
done
mkdir -p "${W}/cap"
if ! $CC -std=gnu17 -Wall -Wextra -Werror -O1 -DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1 "-I${SRC}" "-I${ROOT}/include" "-I${HERE}" -o "${W}/t" "${HERE}/test_lprof.c" 2> "${W}/cc.log"; then
    echo "  [FAIL] test_lprof.c does not compile"; head -8 "${W}/cc.log"; exit 1
fi
timeout 20 "${W}/t" "${W}/cap" > "${W}/out.log" 2>&1
RC=$?
cat "${W}/out.log"
if [ "${RC}" -eq 0 ]; then echo "  [PASS] LT1-LT8 and LT10 (and the internal checks of LT6, LT7)"
elif [ "${RC}" -eq 124 ]; then echo "  [FAIL] the unit test did not finish in 20 s"; FAIL=1
else echo "  [FAIL] the unit test failed (rc ${RC})"; FAIL=1; fi
for t in lt6 lt7; do
    T=$(echo "${t}" | tr t T | tr l L)
    if [ -f "${W}/cap/${t}.txt" ] && cmp -s "${W}/cap/${t}.txt" "${HERE}/golden_${t}.txt"; then
        echo "  [PASS] ${T}: the output equals golden_${t}.txt ($(wc -l < "${HERE}/golden_${t}.txt") lines)"
    else
        echo "  [FAIL] ${T}: the output differs from golden_${t}.txt"
        [ -f "${W}/cap/${t}.txt" ] && diff "${HERE}/golden_${t}.txt" "${W}/cap/${t}.txt" | head -6 | cut -c1-200 | sed 's/^/    /'
        FAIL=1
    fi
done

# ---- LT9: the grammar on boots assembled from what the code printed
G1L="arrived arr_us=5 seen_us=5 el=2 midr=0x00000000410FD083 mpidr=0x000000008000000N x0=0x0000000000000000 daif=0x000003C0 sctlr_el2=0x0000000030C50830 hcr_el2=0x0000000000000000 actlr_el2=0x0000000000000000 cpuactlr=0x0000000000000000 cpuectlr=0x0000000000000040/0x0000000000000040 smpen=found cptr_el2=0x000033FF/0x000033FF cpacr_el1=0x00000000/0x00300000 cnthctl=0x00000003 mdcr_el2=0x00000000 cntfrq=54000000 fpcr=0x00000000 fp=ok join=ok sctlr_el1=0x0000000030D0198D ttbr0=0x0000000000100000 stk=ok sp=0x00000000006A0000 hyp=--- fault=none"
if [ -f "${W}/cap/lp_run.txt" ] && [ -f "${W}/cap/lp_status.txt" ] && [ -f "${W}/cap/lp_window.txt" ] && [ -f "${R36}/golden_t6.txt" ] && [ -f "${R36}/golden_t8.txt" ]; then
    grep '^T6 full: ' "${R36}/golden_t6.txt" | sed 's/^T6 full: //' > "${W}/barrun.txt"
    grep '^T6 pmu: ' "${R36}/golden_t6.txt" | sed 's/^T6 pmu: //' > "${W}/barrun_void.txt"
    sed -n 1p "${R36}/golden_t8.txt" | tr -d '\n' > "${W}/barf.txt"
    sed -n 3p "${R36}/golden_t8.txt" | tr -d '\n' > "${W}/barv.txt"
    grep '^LT6 void: ' "${W}/cap/../../cap/lt6.txt" 2>/dev/null | sed 's/^LT6 void: //' > "${W}/lpl3.txt"
    sed -n 's/^LT6 void status: "\(.*\)"$/\1/p' "${W}/cap/lt6.txt" | tr -d '\n' > "${W}/lpv.txt"
    grep '^LT6 void: ' "${W}/cap/lt6.txt" | sed 's/^LT6 void: //' > "${W}/lpl3.txt"
    tr -d '\n' < "${W}/cap/lp_status.txt" > "${W}/lpf.txt"
    boot() {   # boot <file> <config-extra> <bar-run-file> <lp-run-file|-> <bar-field-file> <lp-field-file|-> <windows 0|1>
        {
            echo "=== Aminds IMAGE: r0537-unit [layout=default kickstart=yes music=on stages=off smp=on smp-bar=on$2 disk=x.adf] ==="
            echo "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping"
            for n in 1 2 3; do echo "[SMP] core ${n}: ${G1L/N/${n}}"; done
            echo "[BOOT] 5 C environment live, machine model linked"
            cat "$3"
            [ "$4" != - ] && cat "$4"
            for t in 65 70 75; do
                echo "[R0449 KS] t=${t}s ratio=100 pmu: inst=1 cyc=2 smp=3/3 wk=1/2/3$(cat "$5")$([ "$6" != - ] && cat "$6") fifo_empty_drains=0 aw: fields=250 late=250 throttled=0x00000000"
                [ "$7" = 1 ] && sed "s/t=65s/t=${t}s/" "${W}/cap/lp_window.txt"
            done
        } > "$1"
    }
    boot "${W}/lp.log" " line-profile=on" "${W}/barrun.txt" "${W}/cap/lp_run.txt" "${W}/barf.txt" "${W}/lpf.txt" 1
    boot "${W}/lpvoid.log" " line-profile=on" "${W}/barrun_void.txt" "${W}/lpl3.txt" "${W}/barv.txt" "${W}/lpv.txt" 0
    for c in lp lpvoid; do
        if bash "${HERE}/check_log_grammar.sh" "${W}/${c}.log" > "${W}/g_${c}.log" 2>&1; then
            echo "  [PASS] LT9: a K-LP boot built from the printed output passes (${c}): $(sed 's/^ *\[PASS\] grammar: //' "${W}/g_${c}.log" | cut -c1-220)"
        else
            echo "  [FAIL] LT9: a K-LP boot built from the printed output fails the grammar (${c})"; sed 's/^/    /' "${W}/g_${c}.log" | head -6 | cut -c1-240; FAIL=1
        fi
    done
    # the control: R0536's own script cannot accept a K-LP status tail
    if bash "${R36}/check_log_grammar.sh" "${W}/lp.log" > "${W}/g36.log" 2>&1; then
        echo "  [FAIL] LT9: R0536's script accepts the K-LP boot (the control: it must reject it on its status-tail rule)"; FAIL=1
    elif grep -q "after ST only W1s, then W2s, then one bar field may follow" "${W}/g36.log"; then
        echo "  [PASS] LT9: the control - R0536's own script rejects the K-LP boot on its status-tail rule (so the re-implementation is needed and is what accepts it)"
    else
        echo "  [FAIL] LT9: R0536's script rejects the K-LP boot, but not on its status-tail rule"; head -3 "${W}/g36.log" | cut -c1-200; FAIL=1
    fi
    ok() {   # ok <label> <file>
        if bash "${HERE}/check_log_grammar.sh" "$2" > /dev/null 2>&1; then echo "  [PASS] LT9: a truncated capture passes the grammar (${1})"
        else echo "  [FAIL] LT9: a truncated capture fails the grammar (${1})"; FAIL=1; fi
    }
    bad() {   # bad <label> <file>
        if bash "${HERE}/check_log_grammar.sh" "$2" > /dev/null 2>&1; then echo "  [FAIL] LT9: a malformed capture passes the grammar (${1})"; FAIL=1
        else echo "  [PASS] LT9: a malformed capture fails the grammar (${1})"; fi
    }
    N=$(grep -n '^\[R0449 KS\] t=75s' "${W}/lp.log" | cut -d: -f1)
    head -n $((N + 3)) "${W}/lp.log" > "${W}/trunc1.log";               ok "ends inside the last window's six [LP] lines" "${W}/trunc1.log"
    N=$(grep -n '^\[BAR\] B begin' "${W}/lp.log" | cut -d: -f1)
    head -n "${N}" "${W}/lp.log" > "${W}/trunc2.log";                    ok "ends before the first [LP] line" "${W}/trunc2.log"
    # 1: an [LP] line before the [BAR] B begin line
    awk '/^\[BAR\] B begin/ { held = $0; next } /^\[LP\] cal/ { print; if (held != "") { print held; held = "" }; next } { print }' "${W}/lp.log" > "${W}/bad1.log"
    bad "an [LP] line before [BAR] B begin" "${W}/bad1.log"
    # 2: a status line without ` lp:`
    awk '/^\[R0449 KS\] t=65s/ { sub(/ lp: .* fifo_empty_drains=/, " fifo_empty_drains=") } { print }' "${W}/lp.log" > "${W}/bad2.log"
    bad "a status line without its lp: field" "${W}/bad2.log"
    # 3: ` lp:` before the bar field's `dead=`
    sed -E 's/( dead=0x[0-7])( lp: .* bad=[0-9]+)( fifo_empty_drains=)/\2\1\3/' "${W}/lp.log" > "${W}/bad3.log"
    bad "lp: before the bar field's dead=" "${W}/bad3.log"
    # 4: an e line whose n is not its bins plus u plus o
    sed '0,/ e1 n=5900 /s// e1 n=5901 /' "${W}/lp.log" > "${W}/bad4.log"
    bad "an e line whose n is not its bins + u + o" "${W}/bad4.log"
    # 5: a window with five [LP] lines
    sed '0,/ md n=/{/ md n=/d}' "${W}/lp.log" > "${W}/bad5.log"
    bad "a window with five [LP] lines" "${W}/bad5.log"
    # 6: an lp: field in a K-BAR boot
    sed 's/ line-profile=on//' "${W}/lp.log" > "${W}/bad6.log"
    bad "an lp: field and [LP] lines in a K-BAR boot" "${W}/bad6.log"
    # Gate 4 amendment: the guest's t=60s R0454 D8 block sits between the status line and the [LP] lines on the board (R0536's captures carry it too)
    D8='[R0454 KS] D8 [prime, run end]: path=dma dma_hold_episodes=2211 dma_late_links=7713
        fifo_empty_seen=0 fifo_full_seen=0 ring_short=5301114
        final_fill=5876 (whole queue at run end; target 2304) PWM_STA(end)=0x00000600
[R0454 KS] audio delivery: DMA (mask=0x000037F5 ch=7 DMA-Lite DEBUG.LITE=1) self-test pacing=PASS refetch=PASS fallback=none quiesce_timeouts=0
'
    awk -v blk="${D8}" '{ print } /^\[R0449 KS\] t=70s/ { print blk }' "${W}/lp.log" > "${W}/d8ok.log"
    if bash "${HERE}/check_log_grammar.sh" "${W}/d8ok.log" > /dev/null 2>&1; then echo "  [PASS] LT9: the R0454 D8 block between a status line and its [LP] lines passes the grammar"
    else echo "  [FAIL] LT9: the R0454 D8 block between a status line and its [LP] lines fails the grammar"; FAIL=1; fi
    awk -v blk="${D8}" '{ print } /^\[R0449 KS\] t=70s/ { print blk; print "[R0454 KS] something else" }' "${W}/lp.log" > "${W}/bad7.log"
    bad "a foreign line after the D8 block, before the [LP] lines" "${W}/bad7.log"
    cmp -s "${W}/d8ok.log" "${W}/lp.log" && { echo "  [FAIL] LT9: the D8 insertion changed nothing (a test-authoring error)"; FAIL=1; }
    for f in bad1 bad2 bad3 bad4 bad5 bad6 bad7; do cmp -s "${W}/${f}.log" "${W}/lp.log" && { echo "  [FAIL] LT9: the malformation ${f} changed nothing (a test-authoring error)"; FAIL=1; }; done
else
    echo "  [FAIL] LT9: the unit test wrote no capture, or R0536's goldens are absent"; FAIL=1
fi

# ---- LT11: the machine does not notice (live, host)
if [ "${LPU_SKIP_LIVE:-0}" = 1 ]; then
    echo "  [SKIP] LT11: LPU_SKIP_LIVE=1 (the mutation runner, for a seam-only mutant)"
elif [ ! -f "${ROM}" ]; then
    echo "  [SKIP] LT11: the Kickstart ROM is not present (${ROM}) - Gate 4 accepts no SKIP"
else
    OK11=1
    for v in off on corrupt; do
        case "${v}" in
            off)     D="";;
            on)      D="-DLD_ON=1 -DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1";;
            corrupt) D="-DLD_ON=1 -DLD_CORRUPT=1 -DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1";;
        esac
        if ! $CC -std=gnu17 -O2 -Wall -Wextra -Werror ${D} "-I${ROOT}/include" "-I${SRC}" "-I${HERE}" -o "${W}/ld_${v}" "${HERE}/live_det.c" "${ROOT}"/src/machine/*.c 2> "${W}/ld_${v}.cc"; then
            echo "  [FAIL] LT11: the ${v} build does not compile"; head -5 "${W}/ld_${v}.cc"; OK11=0; FAIL=1; break
        fi
        timeout 300 "${W}/ld_${v}" 150 "${ROM}" > "${W}/ld_${v}.out" 2>&1 || { echo "  [FAIL] LT11: the ${v} run failed (rc $?)"; OK11=0; FAIL=1; break; }
    done
    if [ "${OK11}" = 1 ]; then
        BO=$(sed -n 1p "${W}/ld_off.out"); BN=$(sed -n 1p "${W}/ld_on.out"); BC=$(sed -n 1p "${W}/ld_corrupt.out"); PR=$(sed -n 2p "${W}/ld_on.out")
        echo "    OFF ${BO}"; echo "    ON  ${BN}   ${PR}"; echo "    CTL ${BC}"
        NB=${BO#barriers=}; NB=${NB%% *}
        if [ "${BO}" = "${BN}" ]; then echo "  [PASS] LT11: the barrier-hash stream with the stamps ON equals OFF (${BO})"
        else echo "  [FAIL] LT11: ON differs from OFF"; FAIL=1; fi
        if [ "${PR}" = "profile: lines n=${NB} ro=1 pr=$((NB - 1)) bad=0" ]; then echo "  [PASS] LT11: the profile counted n = the barriers (${NB}), ro = 1, pr = n - 1, bad = 0"
        else echo "  [FAIL] LT11: the profile's counts are '${PR}', want n=${NB} ro=1 pr=$((NB - 1)) bad=0"; FAIL=1; fi
        if [ "${BC}" != "${BO}" ]; then echo "  [PASS] LT11: the positive control (the seam writes the machine) differs - the comparison can see it"
        else echo "  [FAIL] LT11: the positive control equals OFF (the comparison is blind)"; FAIL=1; fi
    fi
fi
[ "${FAIL}" -eq 0 ] && echo "UNIT TESTS PASS" || echo "UNIT TESTS FAILED"
exit "${FAIL}"
