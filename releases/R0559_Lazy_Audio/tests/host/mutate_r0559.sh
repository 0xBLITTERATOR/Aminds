#!/usr/bin/env bash
#
# mutate_r0559.sh - R0559 T3, THE MUTANTS (ADR-0041 Amendment A1 D8 T3, RATIFIED by Francesco 2026-11-15). R0557's runner shape: each
# mutant is an edit of a SCRATCH copy of the tree (never the repository), made by pattern (exit 3 if the pattern is absent: a vacuous mutant
# is an error), built, and read by every instrument T3 names:
#   T1   the audio suites with their frozen goldens (test_audio_quiescence, test_audio_dma, test_audio_output);
#   T2   the differential harness against the Frozen Reference (run_audio_diff.sh; this runner's size: family R 200 x 400,000 and
#        family L 16 x 600,000), observing after every write, tick and reset, the invariants asserted;
#   T2m  the machine-level Copper case against the unchanged machine's barrier golden;
#   M15t M15's test (am_chipset_state_equal on the exact counters);
#   S    tests/check_audio_lazy_structure.sh on the mutant's tree;
#   H    the per-line hash: refexport_new --barriers --barrier-groups, 1,200 fields, on Capricorn One, State of the Art and Spooky Town,
#        against the UNCHANGED machine's barrier files (oracle barriers), the ROM and the diskettes read in place.
# M0 (a comment-only edit) must pass everything; every other mutant must be caught by at least one instrument; M9 is predicted EQUIVALENT
# in effect (A1 D8 T3: after a reset every channel is quiet, the next un-quieting event is a write that pays to nobody and clears left,
# and the accessor ignores the debt of a quiet channel) and its row says what, if anything, sees it.
# [2026-11-15, R0559's rework after the board visit of 2026-11-15, Francesco's "Q1 a"; P1, the horizon pass's early exit] T2 now runs
# family P too (period 1 on every channel; this runner's size 16 x 600,000), and two mutants of P1 are added: M18, the exit removed
# (P1 undone), predicted EQUIVALENT in effect like M9 (the exit changes no value: a horizon of 0 cannot be lowered), seen only by S's
# clause (e); and M19, the exit taken at a horizon of 1 instead of 0 (a wrong floor), which T2 must see.
# Usage: TMPDIR=<outside every work tree> bash mutate_r0559.sh <unchanged-build-dir> <unchanged-src-dir> <work-dir> [mutant ids...]
#   <unchanged-build-dir> holds refexport_new and oracle built from <unchanged-src-dir> (the tree before A1).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "${HERE}/../../../.." && pwd)"
UB="$(cd "${1:?unchanged build dir}" && pwd)"; US="$(cd "${2:?unchanged source dir}" && pwd)"; W="${3:?work dir}"; mkdir -p "${W}"; W="$(cd "${W}" && pwd)"; shift 3
ONLY="${*:-}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
TITLES="capricorn_one state_of_the_art spooky"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
stages_of() { [ "$1" = spooky ] && return; echo "--stages golden/$1/stages.txt"; }
J="${R0559_J:-3}"
T="${W}/tree"; BD="${W}/build"; OUT="${W}/mutants.txt"
cd "${REPO}" || exit 2

# the scratch tree and its build (configured once; each mutant rebuilds incrementally)
if [ ! -d "${T}" ]; then
    mkdir -p "${T}"; git -C "${REPO}" archive HEAD | tar -x -C "${T}"
    cp "${REPO}/src/machine/am_chipset.c" "${REPO}/src/machine/am_machine.c" "${T}/src/machine/"
fi
cp "${T}/src/machine/am_chipset.c" "${W}/pristine_am_chipset.c" 2>/dev/null
cp "${T}/src/machine/am_machine.c" "${W}/pristine_am_machine.c" 2>/dev/null
cmake -S "${T}" -B "${BD}" -DCMAKE_BUILD_TYPE=Release > "${W}/cfg.log" 2>&1 || { echo "configure failed"; exit 2; }
TGT="aminds_machine aminds_reference refexport_new oracle test_audio_quiescence test_audio_dma test_audio_output test_audio_lazy_diff test_audio_lazy_diff_ref test_audio_lazy_copper test_audio_lazy_equal"

# the unchanged machine's barrier files, once
for t in ${TITLES}; do
    if [ ! -s "${W}/base.${t}.bar" ]; then
        # shellcheck disable=SC2046
        ( cd "${US}" && "${UB}/refexport_new" --rom "${ROM}" --adf "$(adf_of "${t}")" --fields 1200 $(stages_of "${t}") --title "${t}" --commit scratch \
            --out "${W}/base.${t}.man" --barriers "${W}/base.${t}.bar" --barrier-groups > /dev/null 2>&1 ) || { echo "the unchanged run of ${t} failed"; exit 2; }
    fi
done

edit() {      # <file> <old> <new> : by pattern, the first occurrence, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
C="${T}/src/machine/am_chipset.c"; M="${T}/src/machine/am_machine.c"
WIN='    if (chipset->aud_lazy_left != 0u
            && (unsigned)((unsigned)timing->hpos - (unsigned)AM_CHIPSET_AUD_SLOT0)
               > 2u * (4u - 1u)) {'
PAYQ='    for (channel = 0u; channel < 4u; channel++) {
        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) == 0u) {
            chipset->aud_percnt_stored[channel] = (uint16_t)(chipset->aud_percnt_stored[channel] - debt);
        }
    }'
mut() {   # mut <id>: apply mutant <id> to the scratch tree
    case "$1" in
    M0)  edit "$C" "/* O1: the debt, now (A1 D4) */" "/* O1: the debt, now (A1 D4) - mutant M0, a comment */";;
    M1)  edit "$C" "${WIN}" '    if (chipset->aud_lazy_left != 0u) {';;
    M2)  edit "$C" "        if ((uint32_t)chipset->aud_percnt_stored[channel] - 1u < horizon) {
            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;" "        if ((uint32_t)chipset->aud_percnt_stored[channel] < horizon) {
            horizon = (uint32_t)chipset->aud_percnt_stored[channel];";;
    M3)  edit "$C" "        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;" "        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;";;
    M4)  edit "$C" "        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);" "        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);";;
    M5)  edit "$C" "        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);" "        aud_lazy_pay(chipset);
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);"
         edit "$C" "        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;" "        aud_lazy_pay(chipset);
        chipset->aud_quiet = 0u;";;
    M6)  edit "$C" "    }
    chipset->aud_lazy_debt = 0u;
}" "    }
}";;
    M7)  edit "$C" "${PAYQ}" '    for (channel = 0u; channel < 4u; channel++) {
        chipset->aud_percnt_stored[channel] = (uint16_t)(chipset->aud_percnt_stored[channel] - debt);
    }';;
    M8)  edit "$M" "aud_percnt_exact[ch] = am_chipset_aud_percnt(cs, ch);" "aud_percnt_exact[ch] = cs->aud_percnt_stored[ch];";;
    M9)  edit "$C" "    chipset->aud_lazy_debt = 0u;
    chipset->aud_lazy_left = 0u;
    chipset->adkcon = 0u;" "    chipset->adkcon = 0u;";;
    M10) edit "$C" "        if ((st != (uint8_t)AM_CHIPSET_AUD_OUT_HI && st != (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                || chipset->aud_percnt_stored[channel] == 0u) {" "        if ((st != (uint8_t)AM_CHIPSET_AUD_OUT_HI && st != (uint8_t)AM_CHIPSET_AUD_OUT_LO)) {";;
    M10b) edit "$C" "        if ((st != (uint8_t)AM_CHIPSET_AUD_OUT_HI && st != (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                || chipset->aud_percnt_stored[channel] == 0u) {
            horizon = 0u;
            break;
        }" "        if ((st != (uint8_t)AM_CHIPSET_AUD_OUT_HI && st != (uint8_t)AM_CHIPSET_AUD_OUT_LO)) {
            horizon = 0u;
            break;
        }
        if (chipset->aud_percnt_stored[channel] == 0u) {
            horizon = UINT32_MAX - 1u;
            break;
        }";;
    M11) edit "$C" "        if ((uint32_t)chipset->aud_percnt_stored[channel] - 1u < horizon) {" "        if (horizon == UINT32_MAX || (uint32_t)chipset->aud_percnt_stored[channel] - 1u > horizon) {";;
    M13) edit "$C" "        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);" "        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);
        aud_lazy_pay(chipset);";;
    M14) edit "$C" "    return (uint16_t)(stored - chipset->aud_lazy_debt);" "    return stored;";;
    M15) edit "$M" "    for (ch = 0u; ch < 4u; ch++) {
        if (am_chipset_aud_percnt(a, ch) != am_chipset_aud_percnt(b, ch)) return 0;
    }
    return 1;" "    (void)ch;   /* mutant M15: the comparison dropped (the cast keeps -Werror's unused-variable quiet) */
    return 1;";;
    M16) edit "$C" "               > 2u * (4u - 1u)) {" "               > 2u * (4u - 1u) - 1u) {";;
    M18) edit "$C" "            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (horizon == 0u) {" "            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (0) {";;
    M19) edit "$C" "            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (horizon == 0u) {" "            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (horizon == 1u) {";;
    M17) edit "$C" "    if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
        return stored;
    }
    return (uint16_t)(stored - chipset->aud_lazy_debt);" "    return (uint16_t)(stored - chipset->aud_lazy_debt);";;
    *) echo "unknown mutant $1"; exit 2;;
    esac
}
desc() {
    case "$1" in
    M0) echo "control: a comment-only change";; M1) echo "the slot window removed";; M2) echo "left = min (the arc one colour clock late)";;
    M3) echo "no payment at the DMACON write";; M4) echo "no payment at an AUDx write";; M5) echo "writes do not clear left (R0545's first-version bug)";;
    M6) echo "the payment leaves the debt";; M7) echo "the payment charges quiet channels";; M8) echo "the barrier hashes the stored counter";;
    M9) echo "reset leaves the debt and left";; M10) echo "counter 0 in the horizon: the literal edit here (the zero test removed)";;
    M10b) echo "counter 0 in the horizon: Gate 0's semantics (0 - 1 taken as the horizon)";;
    M11) echo "the horizon from the largest counter";; M13) echo "the AUDx payment after the quiet-bit clear";;
    M14) echo "the accessor ignores the debt";; M15) echo "am_chipset_state_equal drops the counter comparison";;
    M16) echo "the window narrowed by one at \$13";; M17) echo "the accessor charges quiet channels";;
    M18) echo "P1's early exit removed (P1 undone)";; M19) echo "P1's early exit at a horizon of 1 (a wrong floor)";;
    esac
}
IDS="M0 M1 M2 M3 M4 M5 M6 M7 M8 M9 M10 M10b M11 M13 M14 M15 M16 M17 M18 M19"
[ -n "${ONLY}" ] && IDS="${ONLY}"
echo "# R0559 mutants ($(date -u +%Y-%m-%dT%H:%MZ)): T1 audio suites, T2 harness (R 200 x 400,000, L 16 x 600,000, P 16 x 600,000), T2m Copper case, M15t, S structural check, H per-line hash (1,200 fields x 3 titles)" | tee -a "${OUT}"
for id in ${IDS}; do
    cp "${W}/pristine_am_chipset.c" "$C"; cp "${W}/pristine_am_machine.c" "$M"
    mut "${id}"
    if ! cmake --build "${BD}" -j"${J}" --target ${TGT} > "${W}/${id}.build.log" 2>&1; then
        echo "${id} | $(desc "${id}") | BUILD FAILED: $(grep -m1 -E 'error' "${W}/${id}.build.log")" | tee -a "${OUT}"; continue
    fi
    k=""
    t1=""; for x in test_audio_quiescence test_audio_dma test_audio_output; do ( cd "${T}" && "${BD}/${x}" > "${W}/${id}.${x}.out" 2>&1 ) || t1="${t1} ${x}"; done
    [ -n "${t1}" ] && k="${k} T1(${t1# })"
    bash "${T}/releases/R0559_Lazy_Audio/tests/host/run_audio_diff.sh" "${BD}/test_audio_lazy_diff" "${BD}/test_audio_lazy_diff_ref" "${W}/${id}.t2" 200 400000 16 600000 16 600000 > "${W}/${id}.t2.out" 2>&1 \
        || k="${k} T2($(grep -oE 'family [RLP]: the traces differ|invariant violations: [^;]*|P FAMILY COVERAGE: FAIL' "${W}/${id}.t2.out" | sort -u | tr '\n' ';' | sed 's/;$//'))"
    "${BD}/test_audio_lazy_copper" "${T}/releases/R0559_Lazy_Audio/tests/host/r0559_copper_barriers.golden" > "${W}/${id}.t2m.out" 2>&1 \
        || k="${k} T2m($(grep -oE '\[FAIL\] \([DA] [0-9]\)' "${W}/${id}.t2m.out" | sed 's/\[FAIL\] //' | tr -d '()' | sort -u | tr '\n' ',' | sed 's/,$//'))"
    "${BD}/test_audio_lazy_equal" > "${W}/${id}.m15.out" 2>&1 || k="${k} M15t($(grep -oE '\[FAIL\] E[0-9]' "${W}/${id}.m15.out" | sed 's/\[FAIL\] //' | sort -u | tr '\n' ',' | sed 's/,$//'))"
    R0559_CHECK_ROOT="${T}" bash "${T}/tests/check_audio_lazy_structure.sh" > "${W}/${id}.s.out" 2>&1 || k="${k} S($(grep -c '\[FAIL\]' "${W}/${id}.s.out") clauses)"
    h=""
    for t in ${TITLES}; do
        # shellcheck disable=SC2046
        ( cd "${T}" && "${BD}/refexport_new" --rom "${ROM}" --adf "$(adf_of "${t}")" --fields 1200 $(stages_of "${t}") --title "${t}" --commit scratch \
            --out "${W}/m.${t}.man" --barriers "${W}/m.${t}.bar" --barrier-groups > /dev/null 2>&1 )
        ob=$("${UB}/oracle" barriers --a "${W}/base.${t}.bar" --b "${W}/m.${t}.bar" 2>&1 | tail -1)
        case "${ob}" in *PASS*) ;; *) h="${h} ${t}@$(printf '%s' "${ob}" | grep -oE 'barrier [0-9]+' | head -1 | tr -d 'barier ')";; esac
        rm -f "${W}/m.${t}.bar"
    done
    [ -n "${h}" ] && k="${k} H(${h# })"
    rm -rf "${W}/${id}.t2"
    if [ "${id}" = M0 ]; then
        [ -z "${k}" ] && v="PASSES every instrument (control)" || v="FAILS:${k} - the instruments are not sound"
    elif [ "${id}" = M9 ] || [ "${id}" = M18 ]; then
        [ -z "${k}" ] && v="EQUIVALENT in effect, as predicted (no instrument sees it)" || v="seen by:${k}"
    else
        [ -n "${k}" ] && v="KILLED by:${k}" || v="SURVIVES every instrument - equivalent, or a defect of the instruments"
    fi
    echo "${id} | $(desc "${id}") | ${v}" | tee -a "${OUT}"
done
cp "${W}/pristine_am_chipset.c" "$C"; cp "${W}/pristine_am_machine.c" "$M"
