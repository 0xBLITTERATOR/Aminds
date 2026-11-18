#!/usr/bin/env bash
#
# mutate_swap_driver.sh - R0529 T-V (specs/swap_interval.md Sec 6, T-V; a Gate 4 instrument, not part of verify): THE HARNESS'S SENSITIVITY.
# Seeded variants of the EXTRACTED driver text and of the swap unit (edited copies, never the tree), each of which T-SEQ and T-DIFF-Z
# together must KILL. The unedited copies must pass FIRST (the controls); an edit whose anchor is not found is an ERROR of the runner,
# never a pass.
#
#   V1  the insert one boundary early (the unit)            V7  the countdown armed before the load (a failed load then leaves a pending insert)
#   V2  the insert one boundary late (the unit)             V8  a card write during the interval
#   V3  the refusal does not restore the catalogue index    V9  the load moved to the insert (made at +N instead of at the gesture)
#   V4  the refusal runs after the window count             V10 the gesture taken before the countdown at the due boundary (the harness's
#   V5  the interval counted in timing.frame (the unit        transcription of ks_field, which only T-SEQ is asked to kill)
#       reads the machine's frame, as a variant)            V11 the insert's stop always re-anchors the governor
#   V6  the refusal queues the gesture (the latch kept)     V12 the unit's field count not advanced when idle
#
# V10 edits the harness's TRANSCRIPTION of ks_field's statements (test_swap_seq.c's do_boundary), not extracted text: it shows that T-SEQ is
# sensitive to the order it transcribes; that the order in main.c is the harness's is pinned by the check's R10 (f) and mutants S19-S20.
#
# Usage: bash mutate_swap_driver.sh <repo-root> <build-dir>      (the build dir holds libaminds_machine.a and r0529_ks_swap_driver.inc)
set -u
ROOT="$(cd "${1:-.}" && pwd)"
BUILD="$(cd "${2:-${ROOT}/build-r0529}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0529_tv.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
H="${ROOT}/releases/R0529_Disk_Swap_Amiga_Time/tests/host"
ANALYSIS="${ROOT}/releases/R0462_Drive_And_Medium/docs/analysis"
BAD=0; KILLED=0; TOTAL=0
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }

SEQ_SRC="${H}/test_swap_seq.c"
fresh() { cp "${BUILD}/r0529_ks_swap_driver.inc" "${WORK}/driver.inc"; cp "${ROOT}/src/hal/am_disk_swap.c" "${WORK}/unit.c"; SEQ_SRC="${H}/test_swap_seq.c"; }
perl_edit() { perl -0777 -i -pe "$2" "${WORK}/$1" || die "edit failed in $1"; }

build_seq() {
    cc -std=gnu17 -O1 -w -I"${ROOT}/src" -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -I"${ANALYSIS}" -I"${BUILD}" \
       -DSWAP_DRIVER_INC="\"${WORK}/driver.inc\"" -DDSW_UNIT_C="\"${WORK}/unit.c\"" \
       "${SEQ_SRC}" "${BUILD}/libaminds_machine.a" -o "${WORK}/seq" 2>"${WORK}/seq.err" || { cat "${WORK}/seq.err" | head -5; die "the T-SEQ variant does not compile"; }
}
build_diff() {
    cc -std=gnu17 -O2 -w -DNDEBUG \
       -DAM_DIO_IMAGE_GENERATOR="\"${ROOT}/releases/R0525_Disk_Image_IO/tests/host/make_disk_io_images.sh\"" \
       -DAM_STORAGE_TEST_DIR="\"${WORK}/diff_images\"" \
       -DAM_STORAGE_TEST_GENERATOR="\"${ROOT}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh\"" \
       -DR0525_SWAP_PIN_SHA256="\"15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d\"" \
       -DSWAP_BASE_INC="\"${ROOT}/releases/R0525_Disk_Image_IO/tests/host/ref/ks_disk_swap_r0525.inc\"" \
       -DSWAP_DRIVER_INC="\"${WORK}/driver.inc\"" -DDSW_UNIT_C="\"${WORK}/unit.c\"" \
       -I"${BUILD}" -I"${ROOT}/include" -I"${ROOT}/src" -I"${ROOT}/src/hal/rpi4" -I"${ROOT}/third_party/fatfs" \
       "${H}/test_swap_diff.c" "${ROOT}/src/hal/rpi4/am_storage_rpi4.c" "${ROOT}/src/hal/rpi4/am_sha256.c" "${ROOT}/third_party/fatfs/ff.c" "${ROOT}/third_party/fatfs/ffunicode.c" \
       "${BUILD}/libaminds_machine.a" -o "${WORK}/diff" 2>"${WORK}/diff.err"
}
# T-DIFF-Z over seeds 1..12 -> 0 when it passes
run_diff() { ( cd "${WORK}" && "${WORK}/diff" 1 12 > "${WORK}/diff.out" 2>&1 ); }
# kill <label>: T-SEQ first, then T-DIFF-Z over seeds 1..12
kill_variant() {
    local label="$1" by=""
    TOTAL=$((TOTAL + 1))
    build_seq
    if ! "${WORK}/seq" > "${WORK}/seq.out" 2>&1; then by="T-SEQ ($(grep -c '\[FAIL\]' "${WORK}/seq.out") fail lines)"; fi
    if build_diff; then
        if ! run_diff; then by="${by:+${by} and }T-DIFF-Z ($(grep -c '\[FAIL\]' "${WORK}/diff.out") fail lines)"; fi
    else
        # the variant does not compile in T-DIFF-Z's prelude (it names a type only T-SEQ's prelude has): T-SEQ alone is asked to kill it
        echo "           (T-DIFF-Z: the variant does not compile in its prelude - $(head -1 "${WORK}/diff.err" | cut -c1-110))"
    fi
    if [ -n "${by}" ]; then KILLED=$((KILLED + 1)); echo "  killed   ${label}: by ${by}"
    else BAD=1; echo "  SURVIVED ${label}: T-SEQ and T-DIFF-Z both passed - a gap in the tests"; fi
}

echo "=== R0529 T-V: the harness's sensitivity (seeded variants of the extracted driver text and the unit) ==="
# [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D7.1; spec 10.3 (F-1):] V4, V5, V7 and V9 follow ks_disk_swap's outcome
# returns and its new return type; every variant still makes the same edit.
echo "--- controls"
fresh; build_seq; build_diff || die "the unedited text does not compile in T-DIFF-Z"
if "${WORK}/seq" > "${WORK}/c1.out" 2>&1 && run_diff; then echo "  as required  the unedited text passes T-SEQ and T-DIFF-Z (seeds 1..12)"
else BAD=1; echo "  UNEXPECTED   the unedited text does not pass:"; grep '\[FAIL\]' "${WORK}/c1.out" "${WORK}/diff.out" | head -5 | cut -c1-200; fi
echo "--- variants"
fresh; perl_edit unit.c 's/if \(sw->elapsed < sw->interval\) \{/if (sw->elapsed + 1u < sw->interval) {/ or die'; kill_variant "V1 the insert one boundary early"
fresh; perl_edit unit.c 's/if \(sw->elapsed < sw->interval\) \{/if (sw->elapsed <= sw->interval) {/ or die'; kill_variant "V2 the insert one boundary late"
fresh; perl_edit driver.inc 's/[ \t]*\(void\)am_disk_select_set_current\(kbd_input_disk_select\(\), am_disk_swap_name\(&g_swap\)\);[^\n]*\n// or die'; kill_variant "V3 the refusal does not restore current"
fresh; perl_edit driver.inc 's/(    if \(am_disk_swap_busy\(&g_swap\)\) \{.*?\n        return AM_DM_OUT_REFUSED_PENDING;\n    \}\n)//s or die "a"; $b = $1; s/(        g_d8_window_swaps\+\+;\n    \}\n)/$1$b/ or die "b"'; kill_variant "V4 the refusal runs after the window count"
fresh; perl_edit unit.c 's/(#include "aminds\/am_disk_swap.h"\n)/$1uint32_t v5_frame_src;\n/ or die "a"; s/sw->ejected_at = sw->fields;/sw->ejected_at = v5_frame_src;/ or die "b"; s/sw->elapsed\+\+;/sw->elapsed = (uint32_t)(v5_frame_src - sw->ejected_at);/ or die "c"'
perl_edit driver.inc 's/(static void ks_swap_boundary\(am_machine_t \*m\)\n\{\n)/$1    v5_frame_src = (uint32_t)m->timing.frame;\n/ or die "d"; s/(static am_dm_outcome_t ks_disk_swap\(am_machine_t \*m, const char \*name\)\n\{\n)/$1    v5_frame_src = (uint32_t)m->timing.frame;\n/ or die "e"'
kill_variant "V5 the interval counted in timing.frame (the unit reads the machine's frame)"
fresh; perl_edit driver.inc 's/(    rc = am_disk_io_load\(&g_disk_io, name, ks_now_us\(NULL\)\);\n    if \(rc != 0\) \{.*?\n        return AM_DM_OUT_EMPTY_LOAD;\n    \}\n)//s or die "a"; s/(    t0 = ks_now_us\(NULL\);\n    st = am_disk_io_insert)/    (void)am_disk_io_load(&g_disk_io, name, ks_now_us(NULL));\n$1/ or die "b"'; kill_variant "V9 the load moved to the insert"
fresh; sed "s#\"../../../R0462#\"${ROOT}/releases/R0462#" "${H}/test_swap_seq.c" > "${WORK}/seq_v10.c"; SEQ_SRC="${WORK}/seq_v10.c"
perl -0777 -i -pe 's/(    ks_swap_boundary\(&g_machine\);[^\n]*\n)(    if \(am_disk_select_take\(kbd_input_disk_select\(\), &want\) != 0\) \{ ks_disk_swap\(&g_machine, want\); \}\n)/$2$1/ or die "v10"' "${SEQ_SRC}" || die "V10 edit failed"
kill_variant "V10 the gesture taken before the countdown at the due boundary"
fresh; perl_edit driver.inc 's/\(void\)am_disk_select_set_current\(kbd_input_disk_select\(\), am_disk_swap_name\(&g_swap\)\);/kbd_input_disk_select()->pending = 1u;/ or die'; kill_variant "V6 the refusal queues the gesture (the latch is kept)"
fresh; perl_edit driver.inc 's/(    if \(am_disk_swap_begin\(&g_swap, name\) != AM_DISK_SWAP_OK\) \{\n        uart0_puts\("\[R0529\] swap interval refused[^\n]*\n        return AM_DM_OUT_EMPTY_ARM;\n    \}\n)//s or die "a"; s/(    rc = am_disk_io_load\(&g_disk_io, name, ks_now_us\(NULL\)\);\n)/    (void)am_disk_swap_begin(&g_swap, name);\n$1/ or die "b"'; kill_variant "V7 the countdown armed before the load"
fresh; perl_edit driver.inc 's/(    if \(am_disk_swap_boundary\(&g_swap, &name\) != AM_DISK_SWAP_DUE\) \{\n)(        return;)/$1        (void)ks_card_write(NULL, g_disk_medium.bytes, 0u, 1u);\n$2/ or die'; kill_variant "V8 a card write during the interval"
fresh; perl_edit driver.inc 's/    if \(us >= \(uint64_t\)AM_KS_FIELD_US\) \{\n        gov_prime\(\);\n    \}/    gov_prime();/ or die'; kill_variant "V11 the insert's stop always re-anchors"
fresh; perl_edit unit.c 's/    sw->fields\+\+;\n    if \(sw->name == NULL\) \{ return AM_DISK_SWAP_IDLE; \}/    if (sw->name == NULL) { return AM_DISK_SWAP_IDLE; }\n    sw->fields++;/ or die'; kill_variant "V12 the unit's field count not advanced when idle"

echo
echo "T-V: ${KILLED} of ${TOTAL} variants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 12 ]; then echo "ALL KILLED (12), the control as required"; exit 0; fi
echo "FAILED: a control or a variant did not behave as required (or the variant count is not 12)"
exit 1
