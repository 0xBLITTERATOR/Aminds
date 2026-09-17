#!/usr/bin/env bash
#
# check_r0463_line_spelling.sh - R0463 Gate 3 part 3
# (specs/sd_storage_path.md §6, §1.2 I-SD12; ADR-0059 D8).
#
# THE STORAGE PATH'S OUTPUT IS AN INSTRUMENT, NOT DECORATION. ADR-0059 D8
# accepts this release on what two boots PRINT: the entry count, the byte
# count, the stop's duration, the SHA-256 and the change counter, and, on
# every refusal, the named code. Francesco reads those lines on a UART
# capture and compares a hash with the one his own computer computes. A line
# that drifts - a renamed code, a lost field, a second spelling of the same
# refusal - does not fail a build and does not fail a test; it makes the
# capture unreadable, or worse, readable and wrong.
#
# This is the prevention, in the style of tests/check_display_window_spelling.sh
# (which spec §6 names). It pins:
#
#   1. THE PREFIX. "[R0463] " is defined exactly once in the tree, as
#      AM_STORAGE_LINE_PREFIX in src/hal/rpi4/am_storage_rpi4.h (I-SD12), and
#      appears as a bare literal nowhere else under src/ or include/.
#   2. THE FIVE LINE SHAPES of spec §6's table, as the literal fragments
#      am_storage_rpi4.c builds them from, each exactly the number of times
#      measured at Gate 3 part 3. A field deleted, added or re-spelled moves a
#      count.
#   3. THE 25 STORAGE CODE SPELLINGS, in spec §6's order, as the WHOLE of
#      am_storage_error_name's table, with AM_STORAGE_ERR_COUNT's enum holding
#      exactly 25 codes and the out-of-set spelling still "?".
#   4. THE BLOCK DEVICE'S 26 ERROR NAMES (am_sd_rpi4_error_name), which §6's
#      error line prints beside a dev= code, on the same terms. (R0466 added
#      the 26th, state-not-tran, with CONV-SD9's CMD13 state check.)
#   5. ONE SPELLING EACH. No other file under src/ or include/ spells a code.
#      Only the codes that are distinctive are swept: "read", "write", "open",
#      "size", "ok" and their kind are ordinary English words that legitimately
#      appear as literals in unrelated drivers, so sweeping them would fail on
#      innocent text and teach the reader to ignore this check. Every code
#      carrying a hyphen is swept, plus "sdsc". That is 15 of the 25 storage
#      codes and 23 of the 25 device codes - every one that could plausibly be
#      duplicated by a second hand-written table.
#
# Comments are stripped before anything is counted, so PROSE about a line -
# which must stay free to quote it - is not a violation. That is R0460's quote
# verifier's lesson, taken from check_display_window_spelling.sh's clause (3).
#
# It refuses to pass vacuously: every input file must exist and every
# extraction must yield something, or the check FAILS. AMINDS_CHECK_ROOT
# points it at another tree (a mutated scratch copy, to prove a clause bites).
set -u
ROOT="${AMINDS_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
STOR_C="${ROOT}/src/hal/rpi4/am_storage_rpi4.c"
STOR_H="${ROOT}/src/hal/rpi4/am_storage_rpi4.h"
SD_C="${ROOT}/src/hal/rpi4/am_sd_rpi4.c"
SD_H="${ROOT}/src/hal/rpi4/am_sd_rpi4.h"
FAIL=0
pass() { echo "  [PASS] $1"; }
fail() { echo "  [FAIL] $1"; FAIL=1; }

echo "=== Checking R0463's output lines have ONE spelling (spec §6, I-SD12) ==="

for t in perl grep sed awk find sort; do
    command -v "${t}" >/dev/null 2>&1 || { fail "required tool '${t}' not found - refusing to pass vacuously"; exit 1; }
done
for f in "${STOR_C}" "${STOR_H}" "${SD_C}" "${SD_H}"; do
    [ -f "${f}" ] || { fail "${f#${ROOT}/} not found - refusing to pass vacuously"; exit 1; }
done

strip() { perl -0777 -pe 's{/\*.*?\*/}{}gs; s{//[^\n]*}{}g' "$1"; }

# --- 1. the prefix ------------------------------------------------------
NDEF=$(strip "${STOR_H}" | grep -cE '^[[:space:]]*#[[:space:]]*define[[:space:]]+AM_STORAGE_LINE_PREFIX[[:space:]]+"\[R0463\] "' || true)
if [ "${NDEF}" -eq 1 ]; then
    pass "AM_STORAGE_LINE_PREFIX is \"[R0463] \", defined once in am_storage_rpi4.h (I-SD12)"
else
    fail "am_storage_rpi4.h defines AM_STORAGE_LINE_PREFIX as \"[R0463] \" ${NDEF} time(s), want exactly 1"
fi
NLIT=0
NLIT_FILES=""
while IFS= read -r f; do
    n=$(strip "${f}" | grep -oF '"[R0463] "' | wc -l)
    n2=$(strip "${f}" | grep -oF '[R0463]' | wc -l)
    [ "${n2}" -eq 0 ] && continue
    NLIT=$((NLIT + n2))
    NLIT_FILES="${NLIT_FILES} ${f#${ROOT}/}(${n2})"
    if [ "${f}" != "${STOR_H}" ] || [ "${n}" -ne 1 ] || [ "${n2}" -ne 1 ]; then
        fail "${f#${ROOT}/} spells [R0463] ${n2} time(s) outside the one #define - the prefix lives once (I-SD12)"
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -type f \( -name '*.c' -o -name '*.h' \))
if [ "${NLIT}" -eq 1 ]; then
    pass "[R0463] appears exactly once in src/ and include/, in that #define"
elif [ "${NLIT}" -eq 0 ]; then
    fail "[R0463] appears nowhere in src/ or include/ - refusing to pass vacuously"
fi

# --- 2. the five line shapes (spec §6's table) --------------------------
# fragment<TAB>count, measured on am_storage_rpi4.c at Gate 3 part 3. The
# fragments carry leading and trailing spaces, so the field separator is a TAB.
STOR_CODE=$(strip "${STOR_C}")
NSHAPE=0
while IFS=$'\t' read -r frag want; do
    [ -z "${frag}" ] && continue
    got=$(printf '%s\n' "${STOR_CODE}" | grep -oF "\"${frag}\"" | wc -l)
    NSHAPE=$((NSHAPE + 1))
    if [ "${got}" -ne "${want}" ]; then
        fail "am_storage_rpi4.c spells \"${frag}\" ${got} time(s), spec §6's line needs ${want}"
    fi
done <<'SHAPES'
storage: 	2
storage: entry 	1
dir	1
 entries in 	1
storage: loaded 	1
 bytes=	1
 clusters=	1
 sectors=	1
 stop=	1
us sha256=	1
storage: written stop=	1
us bytes=	1
 fsync=	1
 sha256=	1
 generation=	1
 refused 	1
 fr=	1
 dev=	1
 lba=	1
 runs=	1
SHAPES
if [ "${NSHAPE}" -ne 20 ]; then
    fail "only ${NSHAPE} line fragments were checked, want 20 - the table above did not load"
elif [ "${FAIL}" -eq 0 ]; then
    pass "spec §6's five line shapes are built from exactly the 20 pinned fragments"
fi

# --- 3. the 25 storage code spellings, in §6's order --------------------
WANT_STOR="ok argument mount not-fat32 no-directory directory open size read duplicate-cluster duplicate-sector list-bound not-loaded not-due guard1-size guard1-dir-sect guard1-sequence guard1-walk guard2-dir-sect guard2-dir-cluster guard2-lba write short-write sync close"
GOT_STOR=$(printf '%s\n' "${STOR_CODE}" \
           | awk '/names\[AM_STORAGE_ERR_COUNT\][ \t]*=/,/^[ \t]*};/' \
           | grep -oE '"[^"]*"' | tr -d '"' | tr '\n' ' ' | sed 's/[[:space:]]*$//')
if [ -z "${GOT_STOR}" ]; then
    fail "am_storage_error_name's table could not be read - refusing to pass vacuously"
elif [ "${GOT_STOR}" = "${WANT_STOR}" ]; then
    pass "am_storage_error_name spells spec §6's 25 codes, in §6's order"
else
    fail "am_storage_error_name's table drifted from spec §6:"
    echo "         got  [${GOT_STOR}]"
    echo "         want [${WANT_STOR}]"
fi
# The first entry is "AM_STORAGE_OK = 0," - the initialiser sits between the
# name and the comma, so the pattern has to allow it. (Written without it
# first, this clause counted 24 and failed on a correct header: a check that
# is wrong about the thing it guards is worse than no check.)
NSTOR=$(strip "${STOR_H}" | awk '/AM_STORAGE_OK = 0/,/AM_STORAGE_ERR_COUNT/' \
        | grep -cE '^[[:space:]]*AM_STORAGE_(OK|ERR_[A-Z0-9_]+)([[:space:]]*=[[:space:]]*[0-9]+)?,' || true)
if [ "${NSTOR}" -eq 25 ]; then
    pass "the storage enum holds exactly 25 codes before AM_STORAGE_ERR_COUNT"
else
    fail "the storage enum holds ${NSTOR} codes before AM_STORAGE_ERR_COUNT, spec §6 fixes 25"
fi
if printf '%s\n' "${STOR_CODE}" | grep -q 'return "?"'; then
    pass "a code outside the set still prints \"?\" (spec §1.2)"
else
    fail "am_storage_error_name no longer returns \"?\" outside the set"
fi

# --- 4. the block device's 25 error names -------------------------------
WANT_SD="ok argument not-ready signaling-1v8 reset-timeout base-clock-zero id-clock-range data-clock-range clock-stable-timeout no-3v3 cmd-inhibit-timeout dat-inhibit-timeout cmd-timeout cmd-error busy-timeout buffer-timeout transfer-timeout data-error no-cmd8-response cmd8-echo acmd41-timeout acmd41-interval sdsc rca-zero card-status state-not-tran ?"
GOT_SD=$(strip "${SD_C}" \
         | awk '/^const char \*am_sd_rpi4_error_name/,/^}/' \
         | grep -oE 'return[[:space:]]+"[^"]*"' | grep -oE '"[^"]*"' | tr -d '"' \
         | tr '\n' ' ' | sed 's/[[:space:]]*$//')
if [ -z "${GOT_SD}" ]; then
    fail "am_sd_rpi4_error_name could not be read - refusing to pass vacuously"
elif [ "${GOT_SD}" = "${WANT_SD}" ]; then
    pass "am_sd_rpi4_error_name spells its 26 codes, in the enum's order, and \"?\" outside the set"
else
    fail "am_sd_rpi4_error_name's names drifted:"
    echo "         got  [${GOT_SD}]"
    echo "         want [${WANT_SD}]"
fi
NSD=$(strip "${SD_H}" | awk '/AM_SD_OK = 0/,/AM_SD_ERR_COUNT/' \
      | grep -cE '^[[:space:]]*AM_SD_(OK|ERR_[A-Z0-9_]+)([[:space:]]*=[[:space:]]*[0-9]+)?,' || true)
# R0466 (spec §5.2 item 2): state-not-tran is the 26th code, CONV-SD9's own.
if [ "${NSD}" -eq 26 ]; then
    pass "the block device's enum holds exactly 26 codes before AM_SD_ERR_COUNT"
else
    fail "the block device's enum holds ${NSD} codes before AM_SD_ERR_COUNT, want 26"
fi

# --- 5. one spelling each -----------------------------------------------
# Every code carrying a hyphen, plus sdsc. See this file's header for why the
# ordinary-word codes are deliberately not swept.
NSWEPT=0
DUP=0
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    CODE=$(strip "${f}")
    NSWEPT=$((NSWEPT + 1))
    for code in ${WANT_STOR} ${WANT_SD}; do
        case "${code}" in
            *-*|sdsc) ;;
            *) continue;;
        esac
        n=$(printf '%s\n' "${CODE}" | grep -oF "\"${code}\"" | wc -l)
        [ "${n}" -eq 0 ] && continue
        owner="${STOR_C}"
        case " ${WANT_SD} " in *" ${code} "*) owner="${SD_C}";; esac
        case " ${WANT_STOR} " in *" ${code} "*) owner="${STOR_C}";; esac
        if [ "${f}" != "${owner}" ] || [ "${n}" -ne 1 ]; then
            fail "${rel} spells \"${code}\" ${n} time(s) - it belongs once, in ${owner#${ROOT}/}"
            DUP=$((DUP + 1))
        fi
    done
done < <(find "${ROOT}/src" "${ROOT}/include" -type f \( -name '*.c' -o -name '*.h' \))
if [ "${NSWEPT}" -eq 0 ]; then
    fail "no source swept under src/ or include/ - refusing to pass vacuously"
elif [ "${DUP}" -eq 0 ]; then
    pass "${NSWEPT} files swept: every hyphenated code (and sdsc) is spelled once, in its own unit"
fi

# --- 6. the stage's own lines (I-SD18, Gate 3 part 4) -------------------
# Until Gate 3 part 4 there was no stage, so spec §6's error line - "every
# named error has one line, with its code, the step, and the raw register
# values that decided it" - had no code to pin. The block device never prints
# (spec §1.1), so THE STAGE IS THE ONLY PLACE its 25 error names can reach a
# capture, and an unpinned stage would let them drift out of the very capture
# Francesco compares hashes on.
#
# The counts are measured on main.c at Gate 3 part 4. A field deleted, added
# or re-spelled moves one.
MAIN_C="${ROOT}/src/hal/rpi4/main.c"
if [ ! -f "${MAIN_C}" ]; then
    fail "src/hal/rpi4/main.c not found - refusing to pass vacuously"
else
    MAIN_CODE=$(strip "${MAIN_C}")
    NSTAGE=0
    STAGE_BAD=0
    while IFS=$'\t' read -r frag want; do
        [ -z "${frag}" ] && continue
        got=$(printf '%s\n' "${MAIN_CODE}" | grep -oF "\"${frag}\"" | wc -l)
        NSTAGE=$((NSTAGE + 1))
        if [ "${got}" -ne "${want}" ]; then
            fail "main.c spells \"${frag}\" ${got} time(s), spec §6's stage line needs ${want}"
            STAGE_BAD=$((STAGE_BAD + 1))
        fi
    done <<'STAGE'
sd: fw=	1
 emmc2=	1
Hz measured=	1
Hz power0=	1
failed	1
sd: asfound 	1
sd: signaling 1v8=	1
sd: init ok base=	1
Hz mbox=	1
 id=	1
Hz data=	1
Hz ver=	1
 ocr=	1
 rca=	1
 us=	1
sd: 	1
 refused 	1
 step=	1
 cmd=	1
 present=	1
 int=	1
 resp=	1
 reset=	1
sd: inserted df0 generation=	1
sd: insert refused status=	1
STAGE
    if [ "${NSTAGE}" -ne 25 ]; then
        fail "only ${NSTAGE} stage fragments were checked, want 25 - the table above did not load"
    elif [ "${STAGE_BAD}" -eq 0 ]; then
        pass "spec §6's stage lines are built from exactly the 25 pinned fragments (I-SD18)"
    fi

    # The driver's 25 names reach the capture through exactly one call.
    NCALL=$(printf '%s\n' "${MAIN_CODE}" | grep -c 'am_sd_rpi4_error_name' || true)
    if [ "${NCALL}" -eq 1 ]; then
        pass "the stage prints the block device's names through one am_sd_rpi4_error_name call"
    else
        fail "main.c calls am_sd_rpi4_error_name ${NCALL} time(s), want exactly 1 (spec §6)"
    fi
fi

exit "${FAIL}"
