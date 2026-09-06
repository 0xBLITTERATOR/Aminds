#!/usr/bin/env bash
#
# R0427/R0428/R0429 - DENISE'S STRUCTURAL CHECKS (ADR-0037 D8 obligation
# 12, extended by ADR-0038 D8 obligation 11 and ADR-0039 D5 obligation
# 10).
#
# SIXTEEN facts about the SOURCE that no running-machine test can assert,
# because each of them is a property of where code SITS rather than of
# what it computes. They are checked here for the reason
# check_blitter_structure.sh's own four are: a constraint nobody checks
# is a comment, and every one of these is a constraint whose violation
# would be silent, plausible and wrong.
#
#   (1) ENGINE ORDER, BY NAME. den_tick must be called AFTER spr_tick
#       and BEFORE blt_tick in am_chipset_tick (ADR-0037 D6). Asserting
#       it HERE is not redundant with check_blitter_structure.sh: that
#       check's own grep matches only the SEVEN engines that existed at
#       R0426, so it cannot see an eighth and would pass with den_tick
#       on either side of blt_tick. ADR-0037 D6 records that coverage
#       narrowing as a known fact rather than a discovery, and this is
#       the check that closes it.
#
#   (2) ADR-0036's CHECK IS UNTOUCHED. check_blitter_structure.sh must
#       still exist and still assert its own seven-engine order. R0427
#       may not weaken a frozen release's guard (Manifest Sec 6.5), and
#       running den_tick BEFORE blt_tick is exactly what keeps
#       ADR-0036 D6's "blt_tick is the last engine call" literally true.
#
#   (3) den_load's TWO CALL SITES, and only two. The plane-1 landing in
#       bpl_tick and the BPL1DAT case of am_chipset_custom_write
#       (ADR-0037 D6). This is the project's FIRST direct cross-engine
#       call: every other inter-engine fact travels through a recorded
#       scalar a later reader consults. A flag would not do, because
#       node0023 triggers a conversion on EACH BPL1DAT write and a DMA
#       landing plus a same-colour-clock Copper MOVE are two loads that
#       must not collapse into one (C-DN7). The call carries an EVENT,
#       and its blast radius is bounded by this count.
#
#   (4) THE COLOUR MASK IS AT THE WRITE. den_color is assigned in
#       exactly one place outside reset - the COLOR00-COLOR31 write case
#       - and that assignment applies AM_CHIPSET_COLOR_MASK (ADR-0037
#       D1, convention C-DN6). A second, unmasked assignment would put
#       dead state into a write-only register and split two
#       behaviourally identical machines under the determinism memcmp.
#
#   (5) EVERY D1 FIELD HAS ITS OWN RESET LINE. The acceptance suite
#       asserts the RESULT is zero; this asserts the SPELLING is
#       explicit, because am_chipset_reset may not memset the struct and
#       a field that is zero today by accident is a non-deterministic
#       machine tomorrow.
#
#       A RECORDED RENDERING (ADR-0037 D1 says "every reset line
#       explicit"): the four large arrays - den_color[32], den_sr[6],
#       den_hist[6] and the two 912-entry line buffers - are zeroed by
#       LOOPS over their own indices, not by 1,876 unrolled lines. The
#       loop is not a memset in disguise: it names these fields and no
#       others, which is the property the rule exists to protect. This
#       check therefore looks for an assignment TO EACH NAMED FIELD
#       inside am_chipset_reset, whatever its index expression.
#
#   (6) THE VERTICAL WINDOW HAS ONE SPELLING. bpl_vertical_open is
#       defined once and V8 = /V7 appears nowhere else: ADR-0037 D8
#       forbids a second spelling, and den_tick calls the helper R0410
#       already wrote rather than repeating node0071's complement rule.
#
#   (7) THE HEADER CARRIES THE NEW SURFACE. The BPLCON0 HOMOD/DBLPF
#       macros, BPLCON1/BPLCON2's field macros, the colour mask, the
#       line-period bound, the am_display_line_t type and the accessor
#       (ADR-0037 D1/D5/D8).
#
# R0428 EXTENDS THIS FILE WITH FOUR CHECKS AND NOTHING ELSE (ADR-0038
# D8's own list: "extended with the genuinely new checks only"). Check
# (1) above ALREADY asserts spr_tick < den_tick < blt_tick by name, so
# D6's promotion of that order from a freedom to a CONSTRAINT needs no
# new check - it needed a new reason, and ADR-0038 D6 states it.
#
#   (8) THE den_spr BOUND. den_spr is assigned in exactly one place
#       outside reset and that place is INSIDE the same
#       AM_CHIPSET_DEN_LINE_PERIODS guard that bounds den_line and
#       den_code (ADR-0038 D5). One guard, three buffers: a fourth
#       assignment, or one outside the guard, would be a write past the
#       end of a 912-entry array in a tick that ADR-0015 forbids to
#       fail.
#
#   (9) EVERY ADR-0038 D1 FIELD HAS ITS OWN RESET ASSIGNMENT - the four
#       sprite arrays and den_spr, by the same rendering R0427 recorded
#       (loops over their own indices, naming these fields and no
#       others, because 1,856 unrolled lines are not a spelling).
#
#  (10) den_sprites IS CALLED FROM EXACTLY ONE SITE, and that site is
#       inside den_tick (ADR-0038 D8). The sprite phase has ONE owner
#       and ONE insertion point between ADR-0037 D3's steps 5 and 6; a
#       second call would be a second merge.
#
#  (11) den_hold IS ASSIGNED FROM THE PLAYFIELD COLOUR AT EXACTLY ONE
#       SITE (ADR-0038 D4, convention C-DS9). This is the one place
#       where the release OVERRIDES a literal sentence of the manual -
#       node008F's "the color of the pixel immediately to the left" -
#       and the override is invisible in the emitted line whenever no
#       sprite is armed, which is precisely why it needs a structural
#       guard rather than only a behavioural one.
#
# R0429 EXTENDS IT WITH THREE MORE AND NOTHING ELSE (ADR-0039 D5's own
# list: den_collide's single site, the two reset lines, and clxdat's two
# writers).
#
#  (12) den_collide IS CALLED FROM EXACTLY ONE SITE, that site is inside
#       den_tick, and it comes AFTER the den_sprites call in the same
#       function (ADR-0039 D3/D5). The order is the whole reason the
#       helper can read the period's sprite presence at all: den_sprites
#       is the one place that computes it (ADR-0038 D6), and a
#       den_collide placed before it would silently evaluate the
#       PREVIOUS period's sprites - a defect no picture would show,
#       because collisions are invisible on screen.
#
#  (13) EVERY ADR-0039 D1 FIELD HAS ITS OWN RESET LINE - clxcon and
#       clxdat, spelled, for the reason checks (5) and (9) exist: reset
#       may not memset the struct.
#
# R0433 EXTENDS IT WITH ONE MORE AND NOTHING ELSE (ADR-0042 D5), and the
# fifteenth is justified exactly as R0428's (9) and R0429's (13) were -
# and, more sharply, because ADR-0042's own Gate 2 attempt 1 found a
# defect of PRECISELY the class this file's header names. The draft put
# the playfield invalidation in the BPL1DAT register case, which is one
# of den_load's TWO callers; the other is the fetch engine's plane-1
# landing, and the result would have been that every DMA-fed display -
# i.e. every real Amiga display - was gated to black. Silent, plausible
# and wrong.
#
#  (15) THE TWO QUIESCENCE FLAGS ARE CLEARED IN EXACTLY ONE FUNCTION
#       EACH, SET IN EXACTLY THREE, AND BOTH HAVE THEIR OWN RESET LINE
#       (ADR-0042 D1/D2/D5).
#
#       den_pf_quiet is cleared only inside den_load - the CALLEE, so
#       that both of its callers clear it and the call count stays two
#       (check 3). den_spr_quiet is cleared only in
#       am_chipset_custom_write's SPRx case - one case for thirty-two
#       offsets, which sprite DMA and a Copper MOVE both reach through
#       am_chipset_custom_write, so one clear covers three writers.
#
#       Each is set in am_chipset_init, am_chipset_reset and den_tick,
#       and in nothing else. THREE AND NOT THE TWO ADR-0042 D5 PREDICTS:
#       D5's count is written on D1's "reset" alone, and init is the
#       sibling site D1's own placement argument requires - two machines
#       in the same state must carry the same flags, and am_chipset_init
#       does not call am_chipset_reset. That is R0432's ratified D-1
#       precedent for aud_quiet, applied unchanged and recorded as
#       rendering R-2 in R0433's Gate 3 notes. The CONSTRAINT this check
#       exists to protect - one clear site per flag, at the right site,
#       and a spelled reset line - is unchanged by the count.
#
#       den_tick may only SET them: the re-derivations at the end of the
#       tick are guarded on the current value and write 1 or nothing, so
#       that "cleared in exactly one function" is a statement about the
#       code and not about the control flow.
#
# R0439 EXTENDS IT WITH ONE MORE AND NOTHING ELSE (ADR-0042 D5's R0439
# addendum, D3'), justified as (9), (13) and (15) were: the violation it
# guards against is silent, plausible and wrong. A second spelling of the
# window compare would pass every golden on the day it was written and
# drift the day either copy was edited; and a predicate evaluated PER
# PERIOD instead of once above the loop would pass every golden FOREVER,
# because it computes the same thing - it would only cost what the
# release exists to save, and no test that reads the machine can see it.
#
#  (16) THE WINDOW COMPARE HAS ONE SPELLING, AND THE FAST PREDICATE IS
#       ASSIGNED ONCE, ABOVE THE LOOP (ADR-0042 D3', ADR-0037 D8).
#
#       `p >= hstart && p < hstop` occurs exactly ONCE in the model code
#       and that occurrence is inside den_in_window's one-line body;
#       den_in_window is named exactly FOUR times - its definition, the
#       two call expressions of the predicate's single statement, and
#       step 4's per-period call - and in exactly two functions, itself
#       and den_tick; and `fast = ` is assigned exactly once, inside
#       den_tick, TEXTUALLY ABOVE the four-period loop, in a statement
#       that names den_pf_quiet, den_spr_quiet and den_in_window and no
#       register at all.
#
#       COUNTS ARE OCCURRENCE COUNTS over check (6)'s own `model_code` -
#       the file with the `#ifdef AM_ENGINE_PROFILE` blocks removed -
#       because the research-only per-class classifier am_ep_den_class
#       carries its own p0/p1 copy of the horizontal compare. That is
#       check (6)'s recorded test-layer exclusion, reused here so that
#       the check and the claim mean the same thing.
#
#  (14) clxdat IS WRITTEN OUTSIDE RESET IN EXACTLY TWO FUNCTIONS -
#       den_collide, which ORs the period's bits in, and
#       am_chipset_custom_read_effect, which clears it after reporting
#       it. A third writer would be a second owner of the model's first
#       read-and-clear register; a write from the ordinary write path
#       would make CLXDAT writable, which node0060's direction column
#       forbids.
#
# COMMENTS ARE STRIPPED BEFORE EVERY GREP, exactly as
# check_blitter_structure.sh and check_bus_discipline.sh do it and for
# the same reason: this file's own prose and am_chipset.c's would
# otherwise trip it. If the stripper is unavailable the check FAILS
# LOUDLY rather than passing on unstripped text (R0387's rule).

set -u
FAIL=0
SRC="src/machine/am_chipset.c"
HDR="include/aminds/am_chipset.h"
BLT="tests/check_blitter_structure.sh"
STRIP_CC="${CC:-cc}"

echo "R0427/R0428/R0429/R0433/R0439 Denise structural check (ADR-0037 D8.12, ADR-0038 D8.11, ADR-0039 D5.10, ADR-0042 D5/D3')"

code=$("$STRIP_CC" -fpreprocessed -dD -E "$SRC" 2>/dev/null)
if [ -z "$code" ]; then
    echo "  [FAIL] could not strip comments from $SRC with"
    echo "         '$STRIP_CC -fpreprocessed -dD -E' - the check cannot run, and"
    echo "         is reported as failed rather than silently skipped"
    exit 1
fi

reset_body=$(printf '%s\n' "$code" | sed -n '/^am_status_t am_chipset_reset/,/^}/p')
engine=$(printf '%s\n' "$code" | sed '/^am_status_t am_chipset_reset/,/^}/d')

# --- (1) den_tick's position, by name -------------------------------
order=$(printf '%s\n' "$code" \
        | sed -n '/^am_status_t am_chipset_tick/,/^}/p' \
        | grep -oE '(spr_tick|den_tick|blt_tick)\(chipset' \
        | sed -E 's/\(chipset//')
expected='spr_tick
den_tick
blt_tick'
if [ "$order" = "$expected" ]; then
    echo "  [PASS] am_chipset_tick calls den_tick AFTER spr_tick and BEFORE blt_tick"
    echo "         (ADR-0037 D6): after the fetch engine and the Copper is a"
    echo "         CONSTRAINT - the plane-1 landing must serialize in its own colour"
    echo "         clock and a Copper MOVE at N must be seen at N - and before the"
    echo "         blitter is DELIBERATE, so ADR-0036 D6's 'blt_tick is the last"
    echo "         engine call' stays literally true"
else
    echo "  [FAIL] den_tick is not between spr_tick and blt_tick in am_chipset_tick."
    echo "         Found:"
    printf '%s\n' "$order" | sed 's/^/           /'
    echo "         Expected:"
    printf '%s\n' "$expected" | sed 's/^/           /'
    FAIL=1
fi

# --- (2) ADR-0036's own check is untouched ---------------------------
if [ -f "$BLT" ] && grep -q "blt_tick LAST" "$BLT" \
        && grep -q "aud_tick|dsk_tick|ser_tick|bpl_tick|cop_tick|spr_tick|blt_tick" "$BLT"; then
    echo "  [PASS] tests/check_blitter_structure.sh still carries ADR-0036 D6's own"
    echo "         seven-engine order check, unmodified by this release - R0427 may"
    echo "         not weaken a frozen release's guard (Manifest Sec 6.5). Its grep"
    echo "         matches only those seven names, which is exactly why check (1)"
    echo "         above exists (ADR-0037 D6's coverage note)"
else
    echo "  [FAIL] tests/check_blitter_structure.sh is missing or its engine-order"
    echo "         check has been altered - ADR-0036 is frozen"
    FAIL=1
fi

# --- (3) den_load's two call sites ------------------------------------
n=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_load\(chipset\)')
sites=$(printf '%s\n' "$engine" \
        | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
               /(^|[^a-zA-Z_])den_load\(chipset\)/ { print fn }' \
        | sed -E 's/.*[^a-zA-Z_](am_chipset_custom_write|bpl_tick)\(.*/\1/' \
        | sort -u | tr '\n' ' ')
if [ "$n" -eq 2 ] && [ "$sites" = "am_chipset_custom_write bpl_tick " ]; then
    echo "  [PASS] den_load is CALLED from exactly TWO places, in exactly two"
    echo "         functions - bpl_tick's plane-1 landing and am_chipset_custom_write's"
    echo "         BPL1DAT case (ADR-0037 D6). It is the project's first direct"
    echo "         cross-engine call and its blast radius is this count; a third site"
    echo "         must be argued, not discovered"
else
    echo "  [FAIL] den_load is called $n times, in functions: $sites"
    echo "         ADR-0037 D6 licenses exactly two, in bpl_tick and"
    echo "         am_chipset_custom_write, and nowhere else"
    FAIL=1
fi

# --- (4) the colour mask, at the write --------------------------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_color\[[^]]*\][[:space:]]*=')
masked=$(printf '%s\n' "$engine" \
         | grep -A2 -E 'chipset->den_color\[[^]]*\][[:space:]]*=' \
         | grep -c 'AM_CHIPSET_COLOR_MASK')
if [ "$n" -eq 1 ] && [ "$masked" -ge 1 ]; then
    echo "  [PASS] den_color is assigned in exactly ONE place outside reset - the"
    echo "         COLOR00-COLOR31 write case - and that assignment applies"
    echo "         AM_CHIPSET_COLOR_MASK (ADR-0037 D1, C-DN6): F-DN4's bits 15-12 are"
    echo "         \"Unused (set these to 0)\", and an unmasked \$F000 in a write-only"
    echo "         register would be dead state splitting two behaviourally identical"
    echo "         machines under the determinism memcmp"
else
    echo "  [FAIL] den_color has $n assignments outside reset and $masked of them are"
    echo "         masked - ADR-0037 D1 licenses exactly one, masked"
    FAIL=1
fi

# --- (5) every D1 field has its own reset line ------------------------
missing=""
for field in bplcon1 bplcon2 den_sr_left den_out den_hold den_line_vpos \
             den_cur den_units den_done_vpos den_done_units; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field[[:space:]]*="; then
        missing="$missing $field"
    fi
done
for field in den_color den_sr den_hist den_line den_code; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field\["; then
        missing="$missing $field[]"
    fi
done
if [ -z "$missing" ]; then
    echo "  [PASS] every ADR-0037 D1 field is assigned in am_chipset_reset - the ten"
    echo "         scalars on their own lines and the five arrays through loops over"
    echo "         their own indices. Reset may not memset the struct (\`initialized\`"
    echo "         must survive) and one omission is a non-deterministic machine after"
    echo "         a RESET instruction (C-DN6)"
else
    echo "  [FAIL] these Denise fields have no reset assignment:$missing"
    FAIL=1
fi

# --- (6) the vertical window has one spelling -------------------------
# R-PMU (research/Platform_Output_Cost/pmu_profile.md, 2026-09-06): the
# per-engine profile's CCK classifiers - research-only code under
# `#ifdef AM_ENGINE_PROFILE`, compiled into no shipped or host build (the
# shipped kernel8.img is byte-identical with it present) - call
# bpl_vertical_open too, PRECISELY so that they do not spell V8 = /V7 a
# second time. The CALLER count is therefore taken over the model's code
# with those blocks removed (-fpreprocessed leaves #ifdef lines in place,
# so the block is delimited textually); the COMPLEMENT count stays over
# the WHOLE file, research blocks included - that is the invariant D8
# protects, and it is unchanged. Recorded as a test-layer deviation in
# the research record and the milestone state file.
model_code=$(printf '%s\n' "$code" \
    | awk '/^#ifdef AM_ENGINE_PROFILE/ { skip = 1; next }
           skip && /^#endif/          { skip = 0; next }
           !skip')
defs=$(printf '%s\n' "$model_code" | grep -cE '^static int bpl_vertical_open')
callers=$(printf '%s\n' "$model_code" | grep -cE '[^a-zA-Z_]bpl_vertical_open\(chipset')
complements=$(printf '%s\n' "$code" | grep -cE '\(~\(chipset->diwstop >> 15\)\)')
if [ "$defs" -eq 1 ] && [ "$callers" -eq 2 ] && [ "$complements" -eq 1 ]; then
    echo "  [PASS] bpl_vertical_open is defined ONCE and called TWICE - by bpl_tick"
    echo "         since R0410 and by den_tick since R0427 - and node0071's V8 = /V7"
    echo "         complement rule appears exactly once in the file. ADR-0037 D8"
    echo "         forbids a second spelling, and node002C is why one serves both:"
    echo "         \"the vertical bitplane DMA timing is identical to the display"
    echo "         windows\""
else
    echo "  [FAIL] bpl_vertical_open: $defs definitions, $callers callers,"
    echo "         $complements spellings of the V8 = /V7 complement (want 1, 2, 1)"
    FAIL=1
fi

# --- (7) the header carries the new surface ---------------------------
if grep -q 'AM_CHIPSET_BPLCON0_HOMOD' "$HDR" \
        && grep -q 'AM_CHIPSET_BPLCON0_DBLPF' "$HDR" \
        && grep -q 'AM_CHIPSET_BPLCON1_PF1H_MASK' "$HDR" \
        && grep -q 'AM_CHIPSET_BPLCON1_PF2H_SHIFT' "$HDR" \
        && grep -q 'AM_CHIPSET_BPLCON2_PF2PRI' "$HDR" \
        && grep -q 'AM_CHIPSET_COLOR_MASK' "$HDR" \
        && grep -q 'AM_CHIPSET_DEN_LINE_PERIODS' "$HDR" \
        && grep -q 'am_display_line_t' "$HDR" \
        && grep -q 'am_chipset_display_line' "$HDR"; then
    echo "  [PASS] the header carries ADR-0037 D8's new surface: the BPLCON0"
    echo "         HOMOD/DBLPF macros, BPLCON1's PF1H/PF2H and BPLCON2's PF2PRI, the"
    echo "         12-bit colour mask, the 912-period bound, am_display_line_t and"
    echo "         am_chipset_display_line"
else
    echo "  [FAIL] the header is missing one of ADR-0037 D1/D5/D8's macros, the"
    echo "         am_display_line_t type or the am_chipset_display_line accessor"
    FAIL=1
fi


# --- (8) the den_spr bound, R0428 --------------------------------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=')
guarded=$(printf '%s\n' "$engine" \
          | grep -A4 -E 'chipset->den_units[[:space:]]*<[[:space:]]*AM_CHIPSET_DEN_LINE_PERIODS' \
          | grep -c 'chipset->den_spr\[')
if [ "$n" -eq 1 ] && [ "$guarded" -eq 1 ]; then
    echo "  [PASS] den_spr is assigned in exactly ONE place outside reset and that place"
    echo "         is INSIDE the AM_CHIPSET_DEN_LINE_PERIODS guard that already bounds"
    echo "         den_line and den_code (ADR-0038 D5). One guard, three buffers: the"
    echo "         chipset tick may not fail (ADR-0015), so the bound is a guard on the"
    echo "         store and every store must sit behind it"
else
    echo "  [FAIL] den_spr has $n assignments outside reset and $guarded of them are"
    echo "         inside the den_units bound guard - ADR-0038 D5 licenses exactly one,"
    echo "         guarded"
    FAIL=1
fi

# --- (9) every R0428 D1 field has its own reset line --------------------
missing=""
for field in spr_sr_a spr_sr_b spr_sr_left spr_out den_spr; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field\["; then
        missing="$missing $field[]"
    fi
done
if [ -z "$missing" ]; then
    echo "  [PASS] every ADR-0038 D1 field is assigned in am_chipset_reset - the four"
    echo "         per-channel sprite arrays and the presence buffer, through loops over"
    echo "         their own indices (R0427's recorded rendering R-3, unchanged). Reset"
    echo "         may not memset the struct and one omission is a non-deterministic"
    echo "         machine after a RESET instruction"
else
    echo "  [FAIL] these R0428 fields have no reset assignment:$missing"
    FAIL=1
fi

# --- (10) den_sprites at exactly one call site --------------------------
n=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_sprites\(chipset')
sites=$(printf '%s\n' "$engine" \
        | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
               /(^|[^a-zA-Z_])den_sprites\(chipset/ { print fn }' \
        | sed -E 's/.*[^a-zA-Z_](den_tick)\(.*/\1/' \
        | sort -u | tr '\n' ' ')
if [ "$n" -eq 1 ] && [ "$sites" = "den_tick " ]; then
    echo "  [PASS] den_sprites is CALLED from exactly ONE place, and that place is inside"
    echo "         den_tick (ADR-0038 D8): the sprite phase has one owner and one"
    echo "         insertion point, between ADR-0037 D3's step 5 and its step 6. A second"
    echo "         call would be a second merge of the same period"
else
    echo "  [FAIL] den_sprites is called $n times, in functions: $sites"
    echo "         ADR-0038 D8 licenses exactly one, in den_tick, and nowhere else"
    FAIL=1
fi

# --- (11) den_hold takes the PLAYFIELD colour, at one site --------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_hold[[:space:]]*=')
from_rgb=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_hold[[:space:]]*=[[:space:]]*rgb;')
if [ "$n" -eq 1 ] && [ "$from_rgb" -eq 1 ]; then
    echo "  [PASS] den_hold is assigned outside reset at exactly ONE site, from the"
    echo "         PLAYFIELD path's colour \`rgb\` and not from the merged one (ADR-0038"
    echo "         D4, convention C-DS9). This is where the release overrides a literal"
    echo "         sentence of node008F on the strength of the same node's placement of"
    echo "         the hold and of Figure 4-13's \"output to video priority\" downstream"
    echo "         of it - an override that is INVISIBLE in the emitted line whenever no"
    echo "         sprite is armed, which is exactly why it needs a structural guard"
else
    echo "  [FAIL] den_hold has $n assignments outside reset, $from_rgb of them from the"
    echo "         playfield colour \`rgb\` - ADR-0038 D4 licenses exactly one, from rgb"
    FAIL=1
fi

# --- (12) den_collide at one call site, after den_sprites -------------
n=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_collide\(chipset')
sites=$(printf '%s\n' "$engine" \
        | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
               /(^|[^a-zA-Z_])den_collide\(chipset/ { print fn }' \
        | sed -E 's/.*[^a-zA-Z_](den_tick)\(.*/\1/' \
        | sort -u | tr '\n' ' ')
order=$(printf '%s\n' "$engine" \
        | sed -n '/^static void den_tick/,/^}/p' \
        | grep -oE '(den_sprites|den_collide)\(chipset' \
        | sed -E 's/\(chipset//')
expected_pair='den_sprites
den_collide'
if [ "$n" -eq 1 ] && [ "$sites" = "den_tick " ] && [ "$order" = "$expected_pair" ]; then
    echo "  [PASS] den_collide is CALLED from exactly ONE place, that place is inside"
    echo "         den_tick, and it comes AFTER den_sprites (ADR-0039 D3/D5). The order"
    echo "         is the reason the helper can read the period own sprite presence:"
    echo "         den_sprites is the one site that computes it (ADR-0038 D6), and a"
    echo "         collision phase placed before it would evaluate the PREVIOUS period"
    echo "         sprites - a defect no picture would ever show"
else
    echo "  [FAIL] den_collide is called $n times, in functions: $sites"
    echo "         den_tick calls, in order:"
    printf '%s\n' "$order" | sed 's/^/           /'
    echo "         ADR-0039 D5 licenses exactly one call, in den_tick, after den_sprites"
    FAIL=1
fi

# --- (13) the two R0429 reset lines -----------------------------------
missing=""
for field in clxcon clxdat; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field[[:space:]]*="; then
        missing="$missing $field"
    fi
done
if [ -z "$missing" ]; then
    echo "  [PASS] both ADR-0039 D1 fields are assigned in am_chipset_reset - clxcon and"
    echo "         clxdat, on their own lines (convention C-CX4: no source states a"
    echo "         non-zero power-up value, and reset may not memset the struct)"
else
    echo "  [FAIL] these R0429 fields have no reset assignment:$missing"
    FAIL=1
fi

# --- (14) clxdat has exactly two writers outside reset ----------------
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->clxdat[[:space:]]*=')
writers=$(printf '%s\n' "$engine" \
          | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                 /chipset->clxdat[[:space:]]*=/ { print fn }' \
          | sed -E 's/.*[^a-zA-Z_](den_collide|am_chipset_custom_read_effect)\(.*/\1/' \
          | sort -u | tr '\n' ' ')
if [ "$n" -eq 2 ] && [ "$writers" = "am_chipset_custom_read_effect den_collide " ]; then
    echo "  [PASS] clxdat is written outside reset in exactly TWO functions -"
    echo "         den_collide, which ORs the period bits in, and"
    echo "         am_chipset_custom_read_effect, which clears it AFTER reporting it"
    echo "         (ADR-0039 D2/D3). A third writer would be a second owner of the"
    echo "         model first read-and-clear register, and a write from the ordinary"
    echo "         write path would make CLXDAT writable, which node0060 direction"
    echo "         column forbids"
else
    echo "  [FAIL] clxdat has $n assignments outside reset, in functions: $writers"
    echo "         ADR-0039 licenses exactly two: den_collide and"
    echo "         am_chipset_custom_read_effect"
    FAIL=1
fi

# --- (15) the two quiescence flags, R0433 ------------------------------
for flag in den_pf_quiet den_spr_quiet; do
    case "$flag" in
        den_pf_quiet)  want_clear="den_load" ;;
        den_spr_quiet) want_clear="am_chipset_custom_write" ;;
    esac

    nclear=$(printf '%s\n' "$engine" \
             | grep -cE "chipset->$flag[[:space:]]*=[[:space:]]*0u;")
    clear_fns=$(printf '%s\n' "$engine" \
                | awk -v f="chipset->$flag[[:space:]]*=[[:space:]]*0u;" \
                      '/^[a-zA-Z_].*\(/ { fn=$0 }
                       $0 ~ f { print fn }' \
                | sed -E 's/.*[^a-zA-Z_](den_load|am_chipset_custom_write|den_tick|den_sprites|den_collide|bpl_tick|am_chipset_init)\(.*/\1/' \
                | sort -u | tr '\n' ' ')
    nset=$(printf '%s\n' "$code" \
           | grep -cE "chipset->$flag[[:space:]]*=[[:space:]]*1u;")
    set_fns=$(printf '%s\n' "$code" \
              | awk -v f="chipset->$flag[[:space:]]*=[[:space:]]*1u;" \
                    '/^[a-zA-Z_].*\(/ { fn=$0 }
                     $0 ~ f { print fn }' \
              | sed -E 's/.*[^a-zA-Z_](am_chipset_init|am_chipset_reset|den_tick|den_load|am_chipset_custom_write)\(.*/\1/' \
              | sort -u | tr '\n' ' ')
    has_reset=0
    if printf '%s\n' "$reset_body" | grep -qE "chipset->$flag[[:space:]]*="; then
        has_reset=1
    fi

    if [ "$nclear" -eq 1 ] && [ "$clear_fns" = "$want_clear " ] \
            && [ "$nset" -eq 3 ] \
            && [ "$set_fns" = "am_chipset_init am_chipset_reset den_tick " ] \
            && [ "$has_reset" -eq 1 ]; then
        echo "  [PASS] $flag is CLEARED in exactly ONE function - $want_clear - SET in"
        echo "         exactly THREE (am_chipset_init, am_chipset_reset, den_tick) and"
        echo "         has its own line in am_chipset_reset (ADR-0042 D1/D2). The clear"
        echo "         site is the constraint: den_pf_quiet is cleared inside den_load"
        echo "         so that BOTH of its callers clear it - the BPL1DAT case and"
        echo "         bpl_tick's plane-1 landing - and den_spr_quiet in the ONE SPRx"
        echo "         case all three sprite-register writers reach. A clear at a"
        echo "         caller instead of the callee would gate every DMA-fed display,"
        echo "         which is exactly the defect ADR-0042's Gate 2 attempt 1 found"
    else
        echo "  [FAIL] $flag: $nclear clear(s) outside reset in functions: $clear_fns"
        echo "         (want exactly 1, in $want_clear); $nset set(s) in functions:"
        echo "         $set_fns (want exactly 3, in am_chipset_init am_chipset_reset"
        echo "         den_tick); own reset line: $has_reset (want 1)"
        FAIL=1
    fi
done

# --- (16) one spelling of the window compare; the predicate above the
#          loop, R0439 --------------------------------------------------
nwin=$(printf '%s\n' "$model_code" | grep -oE 'p >= hstart && p < hstop' | wc -l)
nwin_body=$(printf '%s\n' "$model_code" \
            | sed -n '/^static int den_in_window/,/^}/p' \
            | grep -oE 'p >= hstart && p < hstop' | wc -l)
niw=$(printf '%s\n' "$model_code" | grep -oE '[^a-zA-Z_]den_in_window\(' | wc -l)
iw_fns=$(printf '%s\n' "$model_code" \
         | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                /[^a-zA-Z_]den_in_window\(/ { print fn }' \
         | sed -E 's/.*[^a-zA-Z_](den_in_window|den_tick)\(.*/\1/' \
         | sort -u | tr '\n' ' ')
nfast=$(printf '%s\n' "$model_code" | grep -oE 'fast = ' | wc -l)
fast_fns=$(printf '%s\n' "$model_code" \
           | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                  /fast = / { print fn }' \
           | sed -E 's/.*[^a-zA-Z_](den_tick)\(.*/\1/' \
           | sort -u | tr '\n' ' ')
den_body=$(printf '%s\n' "$model_code" | sed -n '/^static void den_tick/,/^}/p')
fast_ln=$(printf '%s\n' "$den_body" | grep -n 'fast = ' | head -1 | cut -d: -f1)
loop_ln=$(printf '%s\n' "$den_body" | grep -n 'for (q = 0u; q < 4u; q++)' \
          | head -1 | cut -d: -f1)
# The statement is five lines as the spec spells it: the assignment and
# grep's own next four, checks (4) and (8)'s -A2/-A4 idiom.
fast_stmt=$(printf '%s\n' "$den_body" | grep -A4 'fast = ')
operands=0
if printf '%s\n' "$fast_stmt" | grep -q 'den_pf_quiet' \
        && printf '%s\n' "$fast_stmt" | grep -q 'den_spr_quiet' \
        && printf '%s\n' "$fast_stmt" | grep -q 'den_in_window' \
        && ! printf '%s\n' "$fast_stmt" | grep -q 'chipset->diwstrt' \
        && ! printf '%s\n' "$fast_stmt" | grep -q 'chipset->diwstop' \
        && ! printf '%s\n' "$fast_stmt" | grep -q 'bpl_vertical_open('; then
    operands=1
fi

if [ "$nwin" -eq 1 ] && [ "$nwin_body" -eq 1 ] \
        && [ "$niw" -eq 4 ] && [ "$iw_fns" = "den_in_window den_tick " ] \
        && [ "$nfast" -eq 1 ] && [ "$fast_fns" = "den_tick " ] \
        && [ -n "$fast_ln" ] && [ -n "$loop_ln" ] && [ "$fast_ln" -lt "$loop_ln" ] \
        && [ "$operands" -eq 1 ]; then
    echo "  [PASS] the window compare 'p >= hstart && p < hstop' is spelled ONCE in the"
    echo "         model code, inside den_in_window's one-line body; den_in_window is"
    echo "         named FOUR times - its definition, the predicate's two call"
    echo "         expressions and step 4's per-period call - in exactly two functions,"
    echo "         itself and den_tick; and \`fast\` is assigned ONCE, inside den_tick,"
    echo "         textually above the four-period loop, from den_pf_quiet,"
    echo "         den_spr_quiet and den_in_window and from no register (ADR-0042 D3',"
    echo "         ADR-0037 D8). A second spelling would drift silently the day either"
    echo "         copy was edited; a per-period predicate would pass every golden"
    echo "         forever and cost exactly what this release exists to save. Counts"
    echo "         are over check (6)'s model_code - am_ep_den_class's own p0/p1 copy"
    echo "         lives under #ifdef AM_ENGINE_PROFILE, the same recorded exclusion"
else
    echo "  [FAIL] R0439's window-compare structure:"
    echo "         'p >= hstart && p < hstop' occurrences: $nwin (want 1),"
    echo "         of them inside den_in_window's body: $nwin_body (want 1)"
    echo "         den_in_window occurrences: $niw (want 4), in functions: $iw_fns"
    echo "         (want 'den_in_window den_tick ')"
    echo "         'fast = ' occurrences: $nfast (want 1), in functions: $fast_fns"
    echo "         (want 'den_tick '); its line in den_tick: $fast_ln, the loop's:"
    echo "         $loop_ln (want the assignment ABOVE the loop); the statement names"
    echo "         den_pf_quiet, den_spr_quiet and den_in_window and no register:"
    echo "         $operands (want 1)"
    FAIL=1
fi

exit $FAIL
