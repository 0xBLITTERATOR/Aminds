#!/usr/bin/env bash
#
# R0426 - THE BLITTER'S STRUCTURAL CHECKS (ADR-0036 D11 obligation 7).
#
# Five facts about the SOURCE that no running-machine test can assert,
# because each of them is a property of where code SITS rather than of
# what it computes. They are checked here for the reason
# check_bus_discipline.sh's own four are: a constraint nobody checks is
# a comment, and every one of these four is a constraint whose violation
# would be silent, plausible and wrong.
#
#   (1) ENGINE ORDER. blt_tick must be the LAST engine call in
#       am_chipset_tick, and the in-tick `if (changed) derive_ipl` block
#       must follow it. The blitter reads every other engine's claim for
#       THIS colour clock (ADR-0036 D6), and the BLIT interrupt must be
#       PRESENTED in the colour clock the blit ends in (D8). Moving
#       either is a defect that would show up as a one-frame interrupt
#       delay or as a blitter that outranks the Copper.
#
#   (2) THE REQUEST SCALAR'S SINGLE SPELLING. `blt_claimed` is assigned
#       in exactly TWO places - the head clear and the one site where the
#       blitter takes the slot - which is bpl_claimed's and cop_claimed's
#       discipline (ADR-0026 D3, ADR-0027 D4): the tick DECIDES and
#       RECORDS, the arbiter READS. A second setter is how a prediction
#       gets into the arbiter.
#
#   (2b) THE RELEASED SCALAR'S SINGLE SPELLING (R0496, ADR-0036 A2).
#       `blt_released` is assigned in exactly TWO places for the same
#       reason as (2): the head clear and the one site where the blitter
#       yields the slot. A third setter would be a prediction reaching
#       the arbiter through the one scalar the bus reads for C-BL22.
#
#   (3) THE `dma_slot_taken` WRITER SET (the B7a check). Exactly FOUR
#       assignments, in exactly four functions: the head clear in
#       am_chipset_tick, and one set each in dsk_tick, aud_service and
#       spr_tick. The single-writer-per-colour-clock invariant rests on
#       those three producers' slot ranges being DISJOINT on the R0395
#       grid; a fifth writer would break it silently, and this check is
#       what makes the extension explicit (Manifest Sec 16.3).
#
#       ADR-0036 D11.7 names `aud_tick` where this check names
#       `aud_service`. That is a recorded Gate 3 deviation: aud_service
#       IS aud_tick's transfer point (aud_tick calls nothing else that
#       touches memory), and the alternative was to change a static
#       function's signature so a grep could find the assignment one
#       frame higher. See the release's Gate 3 notes.
#
#   (4) THE RESET. Every one of ADR-0036 D1's scalars has its own line
#       in am_chipset_reset. The acceptance suite asserts the RESULT is
#       zero; this asserts the SPELLING is explicit, because reset may
#       not memset the struct and a field that is zero today by accident
#       is a non-deterministic machine tomorrow.
#
# R0450 (ADR-0036 Amendment A1, A1.6) ADDS TWO MORE, both about the LINE
# datapath, and both backed by a white-box assertion in
# tests/machine/test_blitter_line_kickstart.c (a structural clause
# nobody can see fail is a comment too):
#
#   (6) blt_mod[3] IS NOT READ IN blt_line_pixel - zero occurrences in
#       the function's comment-stripped body. C-BL21: a LINE vertical
#       step moves C AND D by BLTCMOD; BLTDMOD is not consulted in LINE
#       mode. A reintroduced `dm = blt_modulo(chipset->blt_mod[3])` is
#       the ratified rendering coming back, and Kickstart 1.3's hand with
#       it would lose every vertical line.
#       [R0556 / ADR-0036 Amendment A4, RATIFIED 2026-11-08: C-BL21 is
#       RE-DECIDED - D no longer steps from BLTDPT; after every pixel D
#       takes C's value (D4-A4), and the D moves are dead stores kept by
#       R3 a. BLTDMOD is still not consulted, so the zero count stands.
#       A CLAUSE IS ADDED: exactly ONE `chipset->blt_pt[3] =
#       chipset->blt_pt[2]` in blt_line_pixel's comment-stripped body, on
#       a line after every `chipset->blt_pt[2] =` assignment there (the
#       assignment follows C's advance). Zero is A1's rendering back; two
#       is a second spelling (the vertical-step-only and the
#       before-the-write forms are mutants MB3 and MB2 of R0556's
#       runner); one before an advance of C is the pixel-0-at-C form.
#       The white-box companion is releases/R0556_Spooky_Missing_Pictures/
#       tests/host/test_spooky_pictures.c (T-READBACK, T-ONEPX).]
#
#   (7) blt_a_hold IS ASSIGNED IN blt_start EXACTLY ONCE - the LINE start
#       bit, rot16(blt_adat, START) at BLTSIZE (C-BL20). Zero is the
#       ratified rendering (the load's stale rotation); two is a second
#       spelling of the start bit, which is how the AREA path would get
#       one it must not have (an AREA BLTSIZE leaves blt_a_hold as the
#       load left it). The white-box assertion reads the scalar after
#       the BLTSIZE write and before the first step, in both modes.
#
# COMMENTS ARE STRIPPED BEFORE EVERY GREP, exactly as check (3) and
# check (4) of check_bus_discipline.sh do it and for the same reason:
# this file's own prose and am_chipset.c's would otherwise trip it. If
# the stripper is unavailable the check FAILS LOUDLY rather than passing
# on unstripped text (R0387's rule).

set -u
FAIL=0
SRC="src/machine/am_chipset.c"
HDR="include/aminds/am_chipset.h"
STRIP_CC="${CC:-cc}"

echo "R0426 blitter structural check (ADR-0036 D11.7)"

code=$("$STRIP_CC" -fpreprocessed -dD -E "$SRC" 2>/dev/null)
if [ -z "$code" ]; then
    echo "  [FAIL] could not strip comments from $SRC with"
    echo "         '$STRIP_CC -fpreprocessed -dD -E' - the check cannot run, and"
    echo "         is reported as failed rather than silently skipped"
    exit 1
fi

# am_chipset_reset IS EXCLUDED FROM CHECKS (2), (2b) AND (3), and the exclusion
# is required rather than convenient: ADR-0036 D1 obliges reset to assign
# EVERY scalar on its own line - check (4) below is exactly that
# obligation - while D6's "exactly two places" and D11.7's "exactly four
# places" are statements about the RUNNING ENGINE's spellings. Counting
# the reset lines in both would make D1 and D6 contradict each other.
# (Found by this check's own first run, which is how it is recorded in
# the release's Gate 3 notes rather than silently corrected.)
engine=$(printf '%s\n' "$code" | sed '/^am_status_t am_chipset_reset/,/^}/d')

# --- (1) engine order ------------------------------------------------
order=$(printf '%s\n' "$code" \
        | sed -n '/^am_status_t am_chipset_tick/,/^}/p' \
        | grep -nE '(aud_tick|dsk_tick|ser_tick|bpl_tick|cop_tick|spr_tick|blt_tick)\(chipset|derive_ipl\(chipset\)' \
        | sed -E 's/.*(aud_tick|dsk_tick|ser_tick|bpl_tick|cop_tick|spr_tick|blt_tick|derive_ipl).*/\1/')
expected='aud_tick
dsk_tick
ser_tick
bpl_tick
cop_tick
spr_tick
blt_tick
derive_ipl'
if [ "$order" = "$expected" ]; then
    echo "  [PASS] am_chipset_tick's engine order is aud, dsk, ser, bpl, cop, spr,"
    echo "         BLT, then the one in-tick derive_ipl - blt_tick LAST (ADR-0036 D6:"
    echo "         it reads every other engine's claim for THIS colour clock) and the"
    echo "         derivation AFTER it (D8: the BLIT level is presented in the colour"
    echo "         clock the blit ends in; ADR-0023 D3 keeps its single in-tick call)"
else
    echo "  [FAIL] am_chipset_tick's engine order is not ADR-0036 D6's. Found:"
    printf '%s\n' "$order" | sed 's/^/           /'
    echo "         Expected:"
    printf '%s\n' "$expected" | sed 's/^/           /'
    FAIL=1
fi

# --- (2) blt_claimed's two assignment sites --------------------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->blt_claimed[[:space:]]*=')
if [ "$n" -eq 2 ]; then
    echo "  [PASS] blt_claimed is assigned in exactly TWO places - the head clear and"
    echo "         the one site where the blitter takes the slot (ADR-0036 D6's"
    echo "         single-spelling discipline, bpl_claimed's and cop_claimed's own)"
else
    echo "  [FAIL] blt_claimed is assigned in $n places, not 2 - the arbiter must read"
    echo "         a fact the tick recorded once, never a prediction (ADR-0026 D3)"
    FAIL=1
fi

# --- (2b) blt_released's two assignment sites (R0496, ADR-0036 A2) --------
# The second bus-visible scalar of blt_claimed's shape: the head clear and
# the one site where the blitter yields the slot. A third setter would be a
# prediction reaching the arbiter (C-BL22).
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->blt_released[[:space:]]*=')
if [ "$n" -eq 2 ]; then
    echo "  [PASS] blt_released is assigned in exactly TWO places - the head clear and"
    echo "         the one site where the blitter releases the slot (ADR-0036 A2, C-BL22)"
else
    echo "  [FAIL] blt_released is assigned in $n places, not 2 (ADR-0036 A2 D7-A2.2)"
    FAIL=1
fi

# --- (2c) the bus->chipset setter's TWO call sites (R0496, A2) --------
# ADR-0036 D7 as amended states the bound in three places ("ONE BIT, TWO
# CALL SITES in ONE loop"); a bound nobody checks is a comment, which is
# this file's own motto. Both calls are the denial loop's two branches.
BUSSRC="src/machine/am_bus.c"
buscode=$("$STRIP_CC" -fpreprocessed -dD -E "$BUSSRC" 2>/dev/null)
n=$(printf '%s\n' "$buscode" | grep -c 'am_chipset_note_cpu_denied(')
if [ "$n" -eq 2 ]; then
    echo "  [PASS] am_chipset_note_cpu_denied is called in exactly TWO places in"
    echo "         am_bus.c - the denial loop's steal_wait and waits branches"
    echo "         (ADR-0036 D7 as amended by A2: node012B counts colour clocks)"
else
    echo "  [FAIL] am_chipset_note_cpu_denied is called in $n places in am_bus.c,"
    echo "         not 2 - the bus->chipset arrow's bound (ADR-0036 D7/A2)"
    FAIL=1
fi

# --- (3) the dma_slot_taken writer set -------------------------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->dma_slot_taken[[:space:]]*=')
writers=$(printf '%s\n' "$engine" \
          | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                 /chipset->dma_slot_taken[[:space:]]*=/ { print fn }' \
          | sed -E 's/.*[^a-zA-Z_](am_chipset_tick|dsk_tick|aud_service|spr_tick)\(.*/\1/' \
          | sort -u | tr '\n' ' ')
if [ "$n" -eq 4 ] && [ "$writers" = "am_chipset_tick aud_service dsk_tick spr_tick " ]; then
    echo "  [PASS] dma_slot_taken is assigned in exactly FOUR places, in exactly four"
    echo "         functions - the head clear in am_chipset_tick and one set each in"
    echo "         dsk_tick, aud_service and spr_tick. The single-writer-per-colour-"
    echo "         clock invariant rests on those three slot ranges being disjoint on"
    echo "         the R0395 grid (disk \$07-\$0B, audio \$0D-\$13, sprites \$15-\$33);"
    echo "         a fifth writer must extend that invariant explicitly, and this is"
    echo "         the check that stops it happening silently (ADR-0036 D6, B7a)"
else
    echo "  [FAIL] dma_slot_taken has $n assignments in functions: $writers"
    echo "         ADR-0036 D6 licenses exactly four, in am_chipset_tick, dsk_tick,"
    echo "         aud_service and spr_tick, and nowhere else"
    FAIL=1
fi

# --- (4) every D1 scalar has its own reset line ----------------------
missing=""
for field in blt_con0 blt_con1 blt_afwm blt_alwm blt_adat blt_bdat blt_cdat \
             blt_a_hold blt_b_hold blt_a_old blt_b_old blt_d_hold blt_d_addr \
             blt_width blt_height blt_word blt_row blt_d_pending blt_fill_carry \
             blt_seq_len blt_seq_pos blt_line_dot_done blt_busy blt_zero \
             blt_claimed blt_step_kind blt_cpu_denied blt_deny_count blt_released dma_slot_taken; do
    if ! printf '%s\n' "$code" \
            | sed -n '/^am_status_t am_chipset_reset/,/^}/p' \
            | grep -qE "chipset->$field[[:space:]]*="; then
        missing="$missing $field"
    fi
done
for i in 0 1 2 3; do
    if ! printf '%s\n' "$code" \
            | sed -n '/^am_status_t am_chipset_reset/,/^}/p' \
            | grep -qE "chipset->blt_pt\[$i\][[:space:]]*="; then
        missing="$missing blt_pt[$i]"
    fi
    if ! printf '%s\n' "$code" \
            | sed -n '/^am_status_t am_chipset_reset/,/^}/p' \
            | grep -qE "chipset->blt_mod\[$i\][[:space:]]*="; then
        missing="$missing blt_mod[$i]"
    fi
done
for i in 0 1 2 3 4; do
    if ! printf '%s\n' "$code" \
            | sed -n '/^am_status_t am_chipset_reset/,/^}/p' \
            | grep -qE "chipset->blt_seq\[$i\][[:space:]]*="; then
        missing="$missing blt_seq[$i]"
    fi
done
if [ -z "$missing" ]; then
    echo "  [PASS] every ADR-0036 D1 scalar has its OWN LINE in am_chipset_reset -"
    echo "         reset may not memset the struct, and one omission is a"
    echo "         non-deterministic machine after a RESET instruction (C-BL8)"
else
    echo "  [FAIL] these blitter scalars have no reset line:$missing"
    FAIL=1
fi

# --- (5) the header carries the three new macros ---------------------
if grep -q 'AM_CHIPSET_INT_BLIT' "$HDR" \
        && grep -q 'AM_CHIPSET_DMACON_BLTEN' "$HDR" \
        && grep -q 'AM_CHIPSET_DMACON_BLTPRI' "$HDR" \
        && grep -q 'am_chipset_blitter_claims' "$HDR" \
        && grep -q 'am_chipset_note_cpu_denied' "$HDR"; then
    echo "  [PASS] the header carries AM_CHIPSET_INT_BLIT, AM_CHIPSET_DMACON_BLTEN,"
    echo "         AM_CHIPSET_DMACON_BLTPRI and the two inline predicates (ADR-0036 D8)"
else
    echo "  [FAIL] the header is missing one of ADR-0036 D8's three macros or one of"
    echo "         D6/D7's two inline functions"
    FAIL=1
fi

# --- (6) blt_mod[3] is not read in blt_line_pixel (R0450, C-BL21) ------
# The range starts at the DEFINITION (a line not ending in ';' - the
# prototype near the top of the file would otherwise open a range that
# runs to the next function's end). A range that does not contain the
# function's own C-modulo read is a range that missed the function, and
# is reported as a failure rather than passing on nothing.
lp=$(printf '%s\n' "$code" | sed -n '/^static void blt_line_pixel(.*[^;]$/,/^}/p')
lp_ok=$(printf '%s\n' "$lp" | grep -c 'blt_mod\[2\]')
n=$(printf '%s\n' "$lp" | grep -c 'blt_mod\[3\]')
if [ "$lp_ok" -ge 1 ] && [ "$n" -eq 0 ]; then
    echo "  [PASS] blt_mod[3] is read 0 times in blt_line_pixel - a LINE vertical step"
    echo "         moves C by BLTCMOD and BLTDMOD is not consulted in LINE mode"
    echo "         (ADR-0036 Amendment A1, C-BL21; re-decided by A4, the zero count kept)"
else
    echo "  [FAIL] blt_line_pixel: blt_mod[3] appears $n time(s) (function found: $lp_ok"
    echo "         BLTCMOD read(s)) - ADR-0036 A1's C-BL21 licenses none"
    FAIL=1
fi
# (6) R0556 / ADR-0036 Amendment A4 (D4-A4): exactly one D := C, after every advance of C
dc_n=$(printf '%s\n' "$lp" | grep -cE 'chipset->blt_pt\[3\][[:space:]]*=[[:space:]]*chipset->blt_pt\[2\][[:space:]]*;')
dc_line=$(printf '%s\n' "$lp" | grep -nE 'chipset->blt_pt\[3\][[:space:]]*=[[:space:]]*chipset->blt_pt\[2\][[:space:]]*;' | tail -1 | cut -d: -f1)
c_last=$(printf '%s\n' "$lp" | grep -nE 'chipset->blt_pt\[2\][[:space:]]*=([^=]|$)' | tail -1 | cut -d: -f1)
if [ "$lp_ok" -ge 1 ] && [ "$dc_n" -eq 1 ] && [ -n "$c_last" ] && [ "${dc_line:-0}" -gt "$c_last" ]; then
    echo "  [PASS] blt_line_pixel assigns blt_pt[3] = blt_pt[2] exactly ONCE, after every"
    echo "         advance of C (line $dc_line of the body, the last C store at $c_last) -"
    echo "         D takes C after every pixel (ADR-0036 Amendment A4, D4-A4)"
else
    echo "  [FAIL] blt_line_pixel: blt_pt[3] = blt_pt[2] appears $dc_n time(s) (at body line"
    echo "         ${dc_line:-none}; the last C store at ${c_last:-none}) - ADR-0036 A4's D4-A4"
    echo "         is exactly one assignment, after C's advance"
    FAIL=1
fi

# --- (7) blt_a_hold is assigned in blt_start exactly once (R0450, C-BL20)
bs=$(printf '%s\n' "$code" | sed -n '/^static void blt_start(.*[^;]$/,/^}/p')
bs_ok=$(printf '%s\n' "$bs" | grep -c 'blt_build_sequence(chipset)')
n=$(printf '%s\n' "$bs" | grep -cE 'chipset->blt_a_hold[[:space:]]*=([^=]|$)')
if [ "$bs_ok" -ge 1 ] && [ "$n" -eq 1 ]; then
    echo "  [PASS] blt_a_hold is assigned in blt_start exactly ONCE - the LINE start bit,"
    echo "         rot16(blt_adat, START) at BLTSIZE (ADR-0036 Amendment A1, C-BL20); the"
    echo "         white-box assertion in test_blitter_line_kickstart reads it before the"
    echo "         first step in both modes"
else
    echo "  [FAIL] blt_start assigns blt_a_hold $n time(s) (function found: $bs_ok) -"
    echo "         ADR-0036 A1's C-BL20 is exactly one assignment, under LINE = 1"
    FAIL=1
fi

exit $FAIL
