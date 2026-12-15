#!/usr/bin/env bash
#
# reading_r0590.sh - R0590 Gate 3: THE READING OF THE FIVE ROWS, one command (docs/gate1/f_reader_spec.txt sections 1 and 5; Gate 2 F3, F11, F12). Model in force: Sonnet 5.5.
#   bash reading_r0590.sh --commit <C* full sha> --logs <dir with the five captures> [--h-cmp <cmp.out>] [--cmp-dir <build-r0590-cmp>] [--elf-f <F elf> --elf-u-dir <dir of the U images' folders>]
#                         [--at2b-evidence <dir with <title>.elf_at2.txt>]
#   the captures are <dir>/r0590_f_sota.log, r0590_h_sota.log, r0590_u_sota.log, r0590_u_capricorn.log, r0590_u_wb13.log
# ORDER: (1) the F reader; (2) the K reader's --calibrate on the F capture; (3) the H comparison (board_compare_exit.sh, if --cmp-dir and no cmp.out yet) and the H reader; (4) the
# twin-prefix check, then the K reader for State of the Art with --twin; (5) the K reader for Capricorn One; (6) for Workbench 1.3; (7) the AT-2b list; (8) the fixed sentences.
# CONTROL FLOW (Gate 3 decision D-F11): an F capture that is INVALID (rc 3) or unreadable (rc 2) stops steps (2) and (4) (the calibration and the twin rest on it), "NOT READ"; the other
# rows are still read. An F rc 1 (valid, a term fails) is a FINDING and the script CONTINUES. A twin of another build stops (4) only. Exit status: 0 only if every reader that ran exited 0 and
# none was skipped; otherwise the HIGHEST of the readers' codes (0 clean, 1 a finding/the twin differs, 2 unreadable, 3 invalid or not read, 4 usage); a skipped step counts 3.
# One summary line per clause (F, C, K) at the end. The K reader and the F and H readers are never edited: they are called.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R0589="${HERE}/../../../R0589_Unpaced_Capacity/tests"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
PY="python3 -I -B"
FR="${HERE}/read_f_sota_r0590.py"; HR="${HERE}/read_h_sota_r0590.py"; KR="${R0589}/target/read_k_unpaced_r0589.py"; TW="${HERE}/check_twin_prefix_r0590.py"; EL="${R0589}/host/check_elf_r0589.py"
COMMIT=""; LOGS=""; HCMP=""; CMPDIR=""; ELFF=""; ELFU=""; AT2B=""
OBJDUMP="${RPI4_OBJDUMP:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-objdump}"
while [ $# -gt 0 ]; do case "$1" in
    --commit) COMMIT="${2:-}"; shift 2;; --logs) LOGS="${2:-}"; shift 2;; --h-cmp) HCMP="${2:-}"; shift 2;; --cmp-dir) CMPDIR="${2:-}"; shift 2;;
    --elf-f) ELFF="${2:-}"; shift 2;; --elf-u-dir) ELFU="${2:-}"; shift 2;; --at2b-evidence) AT2B="${2:-}"; shift 2;; *) echo "usage: see the header of $0"; exit 4;; esac; done
[ -n "${COMMIT}" ] && [ -d "${LOGS}" ] || { echo "usage: reading_r0590.sh --commit <C*> --logs <dir> [...] (see the header)"; exit 4; }
F="${LOGS}/r0590_f_sota.log"; H="${LOGS}/r0590_h_sota.log"; US="${LOGS}/r0590_u_sota.log"; UC="${LOGS}/r0590_u_capricorn.log"; UW="${LOGS}/r0590_u_wb13.log"
[ -n "${HCMP}" ] || HCMP="${LOGS}/r0590_h_sota.cmp.out"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"; SOTA="${AMINDS_SOTA_ADF:-/home/francesco/Amiga_Floppy/State of the Art (Spaceballs).adf}"
WORST=0; sum_F=""; sum_C=""; sum_K=""
worse() { [ "$1" -gt "${WORST}" ] && WORST="$1"; return 0; }
echo "=== R0590 READING: five rows, commit ${COMMIT} ==="
echo "--- (1) ROW 1, the F reader: ${F##*/}"
${PY} "${FR}" "${F}"; rcF=$?; worse "${rcF}"
case "${rcF}" in 0) sum_F="CLAUSE F: VALID, the bound holds (T1-T5)";; 1) sum_F="CLAUSE F: VALID, a term FAILS: a FINDING for him, never repeated to find a pass (A-5 R3)";;
    2) sum_F="CLAUSE F: NOT READ, the capture is unreadable (rc 2)";; 3) sum_F="CLAUSE F: INVALID, not read: the row is repeated once (a second INVALID is a finding)";; *) sum_F="CLAUSE F: rc ${rcF}";; esac
echo "--- (2) the K reader's --calibrate on the F capture (the idle pattern of the USB counters)"
if [ "${rcF}" = 0 ] || [ "${rcF}" = 1 ]; then ${PY} "${KR}" --calibrate "${F}" | tail -1; rcCal=${PIPESTATUS[0]}; worse "${rcCal}"
else echo "NOT READ: the F capture is INVALID or unreadable (rc ${rcF}); the calibration rests on it"; rcCal=3; worse 3; fi
echo "--- (3) ROW 2, the H row: ${H##*/}"
if [ ! -f "${HCMP}" ] && [ -n "${CMPDIR}" ] && [ -f "${H}" ]; then
    echo "running tools/board_compare_exit.sh (the replay is long; the coordinator runs it under the timing lock) -> ${HCMP}"
    REFEXPORT_NEW="${CMPDIR}/refexport_new" REFEXPORT_XD="${CMPDIR}/refexport_xd" ORACLE="${CMPDIR}/oracle" bash "${ROOT}/tools/board_compare_exit.sh" "${H}" "${ROM}" "${SOTA}" > "${HCMP}"
fi
if [ -f "${HCMP}" ]; then ${PY} "${HR}" "${H}" "${HCMP}"; rcH=$?; else echo "NOT READ: no comparison output ${HCMP} (give --h-cmp or --cmp-dir)"; rcH=3; fi
worse "${rcH}"
case "${rcH}" in 0) sum_C="CLAUSE C: the Oracle PASSES on the board's own hash stream (coverage as printed above)";; 1) sum_C="CLAUSE C: ORACLE-FAIL: a STOP with a finding, not repeated";;
    *) sum_C="CLAUSE C: NOT READ or INVALID (rc ${rcH}): see the line above";; esac
echo "--- (4) ROW 3, the twin-prefix check, then the K reader for State of the Art with --twin"
if [ "${rcF}" = 0 ] || [ "${rcF}" = 1 ]; then
    ${PY} "${TW}" "${F}" "${US}"; rcT=$?
    if [ "${rcT}" = 0 ]; then ${PY} "${KR}" --title sota --commit "${COMMIT}" --twin "${F}" "${US}"; rcS=$?; else echo "the K reader is NOT called (twin check rc ${rcT})"; rcS=$(( rcT == 1 ? 1 : 3 )); fi
else echo "NOT READ: the K reader's twin is the F capture, which is INVALID or unreadable (rc ${rcF}); the rows 4 and 5 are still read"; rcS=3; fi
worse "${rcS}"
echo "--- (5) ROW 4, the K reader for Capricorn One (no paced twin on this row)"
${PY} "${KR}" --title capricorn --commit "${COMMIT}" "${UC}"; rcCp=$?; worse "${rcCp}"
echo "--- (6) ROW 5, the K reader for Workbench 1.3 (no paced twin on this row)"
${PY} "${KR}" --title wb13 --commit "${COMMIT}" "${UW}"; rcW=$?; worse "${rcW}"
if [ "${rcCal}" = 0 ] && [ "${rcS}" = 0 ] && [ "${rcCp}" = 0 ] && [ "${rcW}" = 0 ]; then sum_K="CLAUSE K: three U rows VALID and RECORDED (no bar, the clock beside every figure), the State of the Art twin equal"
else sum_K="CLAUSE K: calibration rc ${rcCal}, State of the Art rc ${rcS}, Capricorn One rc ${rcCp}, Workbench 1.3 rc ${rcW} (0 recorded; 1 the twin differs or was not read; 3 invalid or not read)"; fi
echo "--- (7) AT-2b: the ON/OFF function diff, stated (R-UNP-ORACLE)"
echo "as R0589 recorded it: the diff lists handle_move_generic.lto_priv.0 (src/machine/am_cpu.c, source unchanged, LTO layout, 1152 vs 1163 instructions, same callees); the sources disagree on the rest of the"
echo "list (gate4_record.txt N3 says a twelve-function list, gate5_freeze.txt:56 says that function and four non-machine HAL functions, gate3_record.txt section 6 lists twelve): not asserted here."
echo "R0590 re-runs the tool (releases/R0589_Unpaced_Capacity/tests/host/check_elf_r0589.py, report-only, its exit status does not fail this reading) on its own ELFs, each U image (ON) against the"
echo "F image of the sitting (OFF; same diskette for State of the Art, so the diskette's bytes do not enter), and prints what it finds:"
for t in sota capricorn wb13; do
    if [ -n "${ELFF}" ] && [ -n "${ELFU}" ] && [ -f "${ELFU}/kernel8-r0590-u-${t}/aminds_rpi4_boot.elf" -o -f "${ELFU}/r0590-u-${t}/aminds_rpi4_boot.elf" ]; then
        e="${ELFU}/r0590-u-${t}/aminds_rpi4_boot.elf"; [ -f "${e}" ] || e="${ELFU}/kernel8-r0590-u-${t}/aminds_rpi4_boot.elf"
        echo "  u-${t} (ON) against the F image's ELF (OFF):"; ${PY} "${EL}" --on "${e}" --off "${ELFF}" --objdump "${OBJDUMP}" 2>&1 | grep '^AT-2b' | sed 's/^/    /'
    elif [ -n "${AT2B}" ] && [ -f "${AT2B}/${t}.elf_at2.txt" ]; then
        echo "  u-${t}: recorded at Gate 3 (the builder's run against the shipped build):"; grep '^AT-2b' "${AT2B}/${t}.elf_at2.txt" | sed 's/^/    /'
    else echo "  u-${t}: AT-2b NOT run (no ELF given: --elf-f and --elf-u-dir, or --at2b-evidence)"; fi
done
echo "the behavioural evidence for the machine function in that list is R0590's twin witness (AU-8, the K reader's TWIN line above) and the board Oracle row; the twin check here compares the build"
echo "prefix only (a twin of another RELEASE); same-release, different-commit is caught by AU-8's per-window equality and by the builder, not by the prefix."
echo "--- (8) the fixed sentences"
echo "R-UNP-LAYOUT: the unpaced binary's layout is not the shipped binary's (-flto: the ON image is a different binary); K's figure is the capacity OF THAT BINARY; the shipped binary's may differ by up"
echo "to the layout lottery (R0460: 6.3 % on one title), not necessarily the same on every title (a stated limit, ADR-0095 D3, D6)."
echo "=== SUMMARY ==="
echo "${sum_F}"; echo "${sum_C}"; echo "${sum_K}"
echo "R0590 READING: exit ${WORST} ($([ "${WORST}" = 0 ] && echo "every reader clean" || echo "the highest code of the readers that ran or were skipped"))"
exit "${WORST}"
