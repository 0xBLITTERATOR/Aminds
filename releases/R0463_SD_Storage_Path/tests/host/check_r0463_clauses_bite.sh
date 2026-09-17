#!/usr/bin/env bash
#
# check_r0463_clauses_bite.sh - R0463 Gate 4
# (specs/sd_storage_path.md §8.1 items 9 and 13).
#
# BOTH CRITERIA SAY "SHOWN TO BITE", AND A CHECK THAT PASSES IS NOT EVIDENCE
# THAT IT WOULD FAIL. §8.1 item 9 asks that each clause of
# tools/check_r0463_line_spelling.sh be shown to bite against a mutated copy,
# and item 13 asks the same of the stage-wiring clauses in
# tools/check_rpi4_boot_image.sh. Gate 3 did that by hand, once, and recorded
# the outcome in prose. This script is the same demonstration made repeatable:
# it mutates a SCRATCH COPY of the tree - never the tracked files - runs the
# check against it, and fails unless the check fails.
#
#   check_r0463_clauses_bite.sh <scratch-dir> [<elf> <kernel8.img>]
#
# The ELF and image are optional: without them only the spelling clauses are
# exercised, and the boot-image ones are reported as skipped rather than
# silently passed. With them, every mutation below is run.
#
# It refuses to pass vacuously in the way that matters here: before any
# mutation it asserts that the UNMUTATED copy PASSES, so a clause that fails
# for an unrelated reason cannot be mistaken for a clause that bit.
set -u

# host/ -> tests/ -> R0463_SD_Storage_Path/ -> releases/ -> the repository root.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
SCRATCH="${1:?usage: check_r0463_clauses_bite.sh <scratch-dir> [<elf> <img>]}"
ELF="${2:-}"
IMG="${3:-}"
FAIL=0
N_BIT=0

# tools/check_rpi4_boot_image.sh reads the cross binutils from these three
# variables and falls back to bare names on PATH. When they are absent it
# reports FAILs that look like image defects - the instrument defect recorded
# in PLATFORM_INPUT_MILESTONE_STATE.md, found again here by this script's own
# "the unmutated copy must pass" guard. So they are resolved once, up front,
# and the boot-image half is SKIPPED loudly rather than run into false bites.
RPI4_OBJDUMP="${RPI4_OBJDUMP:-aarch64-none-elf-objdump}"
RPI4_NM="${RPI4_NM:-${RPI4_OBJDUMP%objdump}nm}"
RPI4_READELF="${RPI4_READELF:-aarch64-none-elf-readelf}"
export RPI4_OBJDUMP RPI4_NM RPI4_READELF

have_cross_tools() {
    command -v "${RPI4_OBJDUMP}" >/dev/null 2>&1 &&
    command -v "${RPI4_NM}"      >/dev/null 2>&1 &&
    command -v "${RPI4_READELF}" >/dev/null 2>&1
}

pass() { echo "  [PASS] $1"; }
fail() { echo "  [FAIL] $1"; FAIL=1; }

MUT="${SCRATCH}/mutant"

fresh_copy() {
    rm -rf "${MUT}"
    mkdir -p "${MUT}"
    cp -a "${ROOT}/src" "${ROOT}/include" "${ROOT}/tools" "${MUT}/"
    mkdir -p "${MUT}/tests/execution"
    cp -a "${ROOT}/tests/execution/frozen" "${MUT}/tests/execution/"
}

# The spelling check reads the tree AMINDS_CHECK_ROOT names.
run_spelling() {
    AMINDS_CHECK_ROOT="${MUT}" bash "${ROOT}/tools/check_r0463_line_spelling.sh" > "${SCRATCH}/out.txt" 2>&1
    return $?
}

# The boot-image check reads the sources beside ITSELF, so the copy's own
# script is run; the ELF and image are the real ones.
run_bootimage() {
    bash "${MUT}/tools/check_rpi4_boot_image.sh" "${ELF}" "${IMG}" > "${SCRATCH}/out.txt" 2>&1
    return $?
}

# expect_fail <runner> <clause> <mutation-description> <sed-command> <file>
expect_fail() {
    local runner="$1" clause="$2" what="$3" prog="$4" file="$5"

    fresh_copy
    perl -0777 -i -pe "${prog}" "${MUT}/${file}" || { fail "${what}: the mutation itself failed"; return; }
    if cmp -s "${ROOT}/${file}" "${MUT}/${file}"; then
        fail "${what}: the mutation changed nothing - it would prove nothing"
        return
    fi
    if "${runner}"; then
        fail "${what}: the check PASSED on the mutated copy - ${clause} does not bite"
    else
        if grep -q "\[FAIL\]" "${SCRATCH}/out.txt"; then
            pass "${what} -> ${clause} fails"
            N_BIT=$((N_BIT + 1))
        else
            fail "${what}: the check failed without printing a [FAIL] line"
        fi
    fi
}

echo "=== R0463 Gate 4: each clause of the two checks, shown to bite (§8.1 items 9, 13) ==="

# --- the unmutated copy must pass ---------------------------------------
fresh_copy
if run_spelling; then
    pass "the unmutated copy passes the line-spelling check"
else
    fail "the unmutated copy FAILS the line-spelling check - nothing below would mean anything"
    sed 's/^/      /' "${SCRATCH}/out.txt"
fi

# --- §8.1 item 9: the spelling check's clauses --------------------------
expect_fail run_spelling "clause 1 (the prefix lives once)" \
    "a second spelling of the [R0463] prefix" \
    's{\Qstatic void ln_reset(void)\E}{static const char *k_second_prefix = "[R0463] ";\nstatic void ln_reset(void)}' \
    src/hal/rpi4/am_storage_rpi4.c

expect_fail run_spelling "clause 2 (the five line shapes)" \
    "a field dropped from the refusal line" \
    's{\Q ln_str(" lba=");\E\n}{}' \
    src/hal/rpi4/am_storage_rpi4.c

expect_fail run_spelling "clause 3 (the 25 storage codes)" \
    "a storage code re-spelled" \
    's{"guard1-dir-sect"}{"guard1-dirsect"}' \
    src/hal/rpi4/am_storage_rpi4.c

expect_fail run_spelling "clause 3 (the enum holds 25)" \
    "a 26th code added to the storage enum" \
    's{\QAM_STORAGE_ERR_COUNT\E}{AM_STORAGE_ERR_EXTRA,\n    AM_STORAGE_ERR_COUNT}' \
    src/hal/rpi4/am_storage_rpi4.h

expect_fail run_spelling "clause 4 (the block device's 25 names)" \
    "a driver error name re-spelled" \
    's{"acmd41-interval"}{"acmd41-gap"}' \
    src/hal/rpi4/am_sd_rpi4.c

expect_fail run_spelling "clause 5 (one spelling each)" \
    "a second hand spelling a driver code" \
    's{\Qstatic void ln_reset(void)\E}{static const char *k_copy = "acmd41-interval";\nstatic void ln_reset(void)}' \
    src/hal/rpi4/am_storage_rpi4.c

expect_fail run_spelling "clause 6 (the stage's own lines)" \
    "a stage line re-spelled" \
    's{"sd: init ok base="}{"sd: init ok clk="}' \
    src/hal/rpi4/main.c

expect_fail run_spelling "clause 6 (one am_sd_rpi4_error_name call)" \
    "the driver's names printed by a second hand" \
    's{\Q    uart0_puts(am_sd_rpi4_error_name(e->code));\E}{    uart0_puts(am_sd_rpi4_error_name(e->code));\n    uart0_puts(am_sd_rpi4_error_name(0));}' \
    src/hal/rpi4/main.c

# --- §8.1 item 13: the stage-wiring clauses -----------------------------
if [ -z "${ELF}" ] || [ -z "${IMG}" ] || [ ! -f "${ELF}" ] || [ ! -f "${IMG}" ]; then
    echo "  [SKIP] the boot-image clauses need the cross-built ELF and kernel8.img - none given"
elif ! have_cross_tools; then
    echo "  [SKIP] the boot-image clauses need the cross binutils (${RPI4_OBJDUMP}, ${RPI4_NM}, ${RPI4_READELF}) - not on PATH; export RPI4_OBJDUMP/RPI4_NM/RPI4_READELF"
else
    fresh_copy
    if run_bootimage; then
        pass "the unmutated copy passes the boot-image check"
    else
        fail "the unmutated copy FAILS the boot-image check - nothing below would mean anything"
        sed 's/^/      /' "${SCRATCH}/out.txt"
    fi

    expect_fail run_bootimage "the load-before-prime clause" \
        "the load deleted from ks_on_start" \
        's{\Q    ks_storage_load((am_machine_t *)ctx);\E\n}{}' \
        src/hal/rpi4/main.c

    expect_fail run_bootimage "the load-before-prime clause" \
        "the load moved AFTER gov_prime()" \
        's{\Q    ks_storage_load((am_machine_t *)ctx);\E\n\n\Q    gov_prime();\E}{    gov_prime();\n    ks_storage_load((am_machine_t *)ctx);}' \
        src/hal/rpi4/main.c

    expect_fail run_bootimage "the 65 s window clause" \
        "the window lowered to 55 s" \
        's{\Q#define AM_KS_WRITEBACK_FIRST_SECONDS 65u\E}{#define AM_KS_WRITEBACK_FIRST_SECONDS 55u}' \
        src/hal/rpi4/main.c

    expect_fail run_bootimage "the wait-hook clause" \
        "the storage wait-hook install removed" \
        's{\Qam_sd_rpi4_set_wait_hook(audio_drain_cb, &g_audio);\E}{(void)0;}' \
        src/hal/rpi4/main.c

    expect_fail run_bootimage "ADR-0059 D3's enforcement clause" \
        "the audio path making a storage call" \
        's{\Qvoid am_audio_rpi4_reset_counters\E}{void am_audio_rpi4_storage_probe(void) { (void)am_storage_error_name(0); }\nvoid am_audio_rpi4_reset_counters}' \
        src/hal/rpi4/am_audio_rpi4.c

    expect_fail run_bootimage "the block-device-never-prints clause" \
        "a print inside the block device" \
        's{\Qconst char *am_sd_rpi4_error_name\E}{void am_sd_rpi4_chatter(void) { uart0_puts("hello"); }\nconst char *am_sd_rpi4_error_name}' \
        src/hal/rpi4/am_sd_rpi4.c

    # ------------------------------------------------------------------
    # R0468 acceptance criterion A7: THE TOOL GUARD ITSELF MUST BITE.
    #
    # Every mutation above has the shape "break the code, expect the check
    # to FAIL". This one is the opposite and has to be, because the defect
    # R0468 removes is a check that PASSES when it cannot know anything:
    # with no nm, "the linked image has no undefined symbols at all" used to
    # pass vacuously - and the libc loop below it delegates its whole
    # guarantee to that clause, so an unresolved memset read as "inlined
    # away under LTO".
    #
    # So: disable the guard's DETECTION on a scratch copy (the block stays,
    # HAVE_* stay 1, the tool-dependent groups run with a nonexistent
    # binary - exactly the pre-R0468 behaviour), hide nm from both, and
    # require the vacuous PASS to come back on the unguarded copy and to be
    # absent on the real one. A guard that cannot fail would be the same
    # defect in a new place.
    # ------------------------------------------------------------------
    VACUOUS='PASS\] the linked image has no undefined symbols at all'
    fresh_copy
    # The mutation empties the guard's tool list, so no tool is ever tested,
    # HAVE_* stay 1, and the tool-dependent groups run against a nonexistent
    # binary - the pre-R0468 behaviour exactly. The target deliberately
    # contains no '$': perl's \Q..\E suppresses metacharacters but NOT
    # interpolation, so a pattern mentioning ${bin} would interpolate an empty
    # perl variable and silently match nothing. (It did, on the first attempt;
    # the harness caught it as "the mutation changed nothing", which is the
    # guarantee this whole script exists to give.)
    perl -0777 -i -pe 's{\Qfor t in OBJDUMP NM READELF; do\E}{for t in ; do}' \
        "${MUT}/tools/check_rpi4_boot_image.sh"
    if cmp -s "${ROOT}/tools/check_rpi4_boot_image.sh" "${MUT}/tools/check_rpi4_boot_image.sh"; then
        fail "R0468's tool guard: the mutation changed nothing - it would prove nothing"
    else
        RPI4_NM=/nonexistent-nm bash "${MUT}/tools/check_rpi4_boot_image.sh" \
            "${ELF}" "${IMG}" > "${SCRATCH}/out.txt" 2>&1
        if ! grep -qE "${VACUOUS}" "${SCRATCH}/out.txt"; then
            fail "R0468's tool guard: the UNGUARDED copy did not reproduce the vacuous PASS - the mutation no longer removes the guard"
        else
            RPI4_NM=/nonexistent-nm bash "${ROOT}/tools/check_rpi4_boot_image.sh" \
                "${ELF}" "${IMG}" > "${SCRATCH}/out.txt" 2>&1
            if grep -qE "${VACUOUS}" "${SCRATCH}/out.txt"; then
                fail "R0468's tool guard: the guarded script passes vacuously too - the guard does not bite"
            else
                pass "the tool guard removed -> an absent nm passes 'no undefined symbols' vacuously; with the guard it does not"
                N_BIT=$((N_BIT + 1))
            fi
        fi
    fi
fi

rm -rf "${MUT}" "${SCRATCH}/out.txt"
echo "=== ${N_BIT} mutations, ${N_BIT} distinct failures ==="
if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] every clause exercised bit the mutation made for it"
else
    echo "  [FAIL] a clause did not bite"
fi
exit "${FAIL}"
