#!/usr/bin/env bash
#
# R0427/R0428/R0429 - DENISE'S STRUCTURAL CHECKS (ADR-0037 D8 obligation
# 12, extended by ADR-0038 D8 obligation 11 and ADR-0039 D5 obligation
# 10).
#
# EIGHTEEN facts about the SOURCE that no running-machine test can assert,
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
#       R0446 AMENDMENT A1 (ADR-0054 "D3 - Amendment A1", RATIFIED
#       2026-09-10) RE-WRITES THIS CHECK TO TWO NAMED SITES, den_emit
#       and den_emit_run, because a fill of n identical periods and a
#       per-period emit are two OPERATIONS and not two spellings of one
#       (the per-period call inside the quiet run's loop gave back four
#       of the five points the run exists to save). Three things change
#       and each has its own reason. The COUNT goes to two and is
#       accompanied by a FUNCTION-SITE LIST in the checks-12/14/16
#       idiom, because a bare count of two names nowhere. The -A4
#       "inside the guard" sub-check STAYS AT ONE and now covers
#       den_emit ALONE: den_emit_run spells the same bound on its LOCAL
#       `units`, which the anchor on `chipset->den_units <` cannot see,
#       so a numeric-only edit (2 assignments, 1 guarded) would have
#       produced a check that passes while asserting nothing whatever
#       about the new site. And den_emit_run's bound is pinned instead
#       by its own SPELLINGS, which ADR-0054 A1 therefore makes
#       NORMATIVE: `AM_CHIPSET_DEN_LINE_PERIODS - units` is a bound only
#       if `units` is chipset->den_units, only if the store index base
#       is `units`, and only if the loop limit is `m` - so the check
#       reads all of them, plus the single write-back and the fact that
#       den_units appears exactly twice in the body. The room ternary is
#       matched ANCHORED on `) : 0u;` so that an off-by-one `- units +
#       1` fails where a loose substring grep would pass, and the stores
#       are matched INDEXED so that a pointer alias - the nominally
#       fastest form, rejected on principle - fails rather than hides.
#       The blind spot is named in the PASS text and here: this pins
#       spellings, not arithmetic.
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
#       R0446 AMENDMENT A1 RE-WRITES THIS CHECK TO TWO NAMED SITES TOO -
#       den_emit and den_emit_run - AND STRENGTHENS IT, which is the
#       point worth stating rather than assuming. Until now this check
#       was a BARE COUNT of one, and at one a count IS a site pin: there
#       is only one place it can be. At two it is not - any second
#       `chipset->den_hold = rgb;` anywhere in the file, in den_colour
#       or den_tick or den_flush, would satisfy "2 and 2" if the one in
#       den_emit_run were removed or moved, and the check protecting the
#       node008F override would have been weakened as a side effect of a
#       performance amendment. So the counts stay (den_hold = twice,
#       den_hold = rgb twice, which is what keeps `merged` out) and the
#       check GAINS the function-site list it never had. The substance
#       of ADR-0038 D4 is untouched: both sites take the PLAYFIELD
#       colour, and both keep the hold OUTSIDE the bound, which is why
#       den_emit_run is equivalent to n calls of den_emit and not to m.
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
#  (14) clxdat IS WRITTEN OUTSIDE RESET IN EXACTLY TWO FUNCTIONS -
#       den_collide, which ORs the period's bits in, and
#       am_chipset_custom_read_effect, which clears it after reporting
#       it. A third writer would be a second owner of the model's first
#       read-and-clear register; a write from the ordinary write path
#       would make CLXDAT writable, which node0060's direction column
#       forbids.
#
# R0446 EXTENDS IT WITH TWO MORE AND NOTHING ELSE (ADR-0054 D3's own
# list), and both exist because the DEFERRED DENISE moves work away from
# the clock that owns it - which makes two facts load-bearing that were
# free before.
#
#  (17) THE FLUSH SITES, THE QUIET RUN'S GUARD, THE CLOCK APPEND'S
#       PLACEMENT, AND THE SYNC HOOK'S ABSENCE FROM src/ (ADR-0054
#       D1/D2/D4).
#
#       den_flush is called from exactly the FIVE sites D1 names -
#       am_chipset_custom_write's input hook, bpl_tick's landing
#       overflow, am_chipset_custom_read_effect's CLXDAT case,
#       am_chipset_tick's line boundary and am_chipset_denise_sync - and
#       the count is the whole exactness argument: a sixth site would be
#       harmless, but a MISSING one is a clock replayed against an input
#       it never saw.
#
#       den_quiet_run is called from exactly ONE site, inside den_flush,
#       and the ordered token sequence there is den_pf_quiet != 0u,
#       den_spr_quiet != 0u, next_load > k, den_quiet_run( - ALL THREE
#       CONJUNCTS. The third is what makes "no landing inside the run"
#       true, and it is the one a reader would most plausibly drop as
#       redundant; without it a run would swallow a plane-1 landing and
#       paint the border where a playfield belongs.
#
#       The CLOCK APPEND is pinned as the ordered sequence hpos == 0u,
#       den_flush(, den_tick(chipset, 0u, else, den_defer_n++ in
#       am_chipset_tick's body - the idiom of checks (1) and (12) - with
#       the FIRST TOKEN ANCHORED to the line immediately preceding the
#       den_flush( call, because am_chipset_tick already contains an
#       earlier hpos == 0u (the CIA TOD block) that an unanchored match
#       would take. The append being strictly the `else` of the boundary
#       branch is coupling (b) of am_chipset.h: it is why a run never
#       crosses hpos 0 and why hpos0 + k reconstructs each pending
#       clock's hpos.
#
#       R0446 AMENDMENT A1 ADDS ONE CLAUSE: den_emit_run is called from
#       exactly ONE site, and that site is inside den_quiet_run - the
#       same nquiet/quiet_fns idiom, one level down. The run fill is a
#       second emit site licensed for the quiet run and for NOTHING
#       ELSE; checks 8 and 11 would still read "two sites" if den_tick
#       called it too, so the constraint that keeps the in-window path
#       on den_emit lives here, where call sites are counted, rather
#       than there, where assignments are.
#
#       And am_chipset_denise_sync HAS NO CALLER IN src/. It is a public
#       MUTATING entry point in the shipped header, and ADR-0054 D4's
#       "the model never calls it" is enforced here rather than
#       remembered: a model that synced itself would be a model with a
#       flush site nobody argued.
#
#  (18) NOTHING OUTSIDE am_chipset.c ASSIGNS A DENISE INPUT FIELD
#       (ADR-0054 D1's observation contract, its precondition).
#
#       The contract says: no input changes between a deferred clock and
#       its replay, because every input write flushes first. That holds
#       for writes through am_chipset_custom_write, the plane-1 landing
#       and reset - which in src/ is every writer there is. Code that
#       assigns bplcon0/1/2, diwstrt/diwstop, den_color[], clxcon,
#       spr_pos/ctl/data/datb[] or bpl_dat[] DIRECTLY is outside the
#       contract, and this check is what keeps that population empty.
#
#       The population is SOURCE, not prose: every tracked *.c and *.h
#       outside src/machine/am_chipset.c, comment-stripped (the literal
#       chipset.den_color[1] = 0x0000u also occurs in this release's own
#       Gate 0 record and its Gate 2 reviews, which are documents and not
#       code), and keyed on the CHIPSET OBJECT - chipset. / chipset-> and
#       any identifier the file declares as am_chipset_t - rather than on
#       field names alone, which would also catch test_bitplane_dma.c's
#       test-local bpl_setup_t.diwstrt.
#
#       TWO FILES ARE EXCLUDED BY ARGUMENT, and the exclusion is written
#       into the script as check (6) writes its own AM_ENGINE_PROFILE
#       one: a file that #defines a macro whose name matches the ANCHORED
#       pattern ^AM_[A-Z0-9_]*_SELFTEST$ (anchored deliberately -
#       am_keymap.h defines AM_SPECIAL_SELFTEST_BAD, which is not a
#       self-test harness) and that contains no am_chipset_tick(,
#       am_machine_step( or am_bus_elapse( is a white-box harness on a
#       chipset that IS NEVER TICKED. A chipset that is never ticked
#       carries no pending run, so a direct write cannot precede any
#       deferred clock. Today that population is exactly
#       test_denise_hoists.c and test_collision_lut.c.
#
# COMMENTS ARE STRIPPED BEFORE EVERY GREP, exactly as
# check_blitter_structure.sh and check_bus_discipline.sh do it and for
# the same reason: this file's own prose and am_chipset.c's would
# otherwise trip it. If the stripper is unavailable the check FAILS
# LOUDLY rather than passing on unstripped text (R0387's rule).

set -u
FAIL=0
# R0518 (ADR-0066 D7): Denise left am_chipset.c for her own process in the
# new machine, and these eighteen checks "stand as they are for reference/" -
# they run, unchanged, over the Frozen Reference's copy of the model that
# defined them. The new machine's re-homed eighteen are
# tests/check_denise_process_structure.sh. Check (18)'s population still
# excludes src/machine/am_chipset.c: the new machine's write path is the one
# writer of the bus process's live Denise inputs, which that script's (18)
# asserts as a rule over functions.
SRC="reference/src/machine/am_chipset.c"
HDR="reference/include/aminds/am_chipset.h"
BLT="tests/check_blitter_structure.sh"
STRIP_CC="${CC:-cc}"

echo "R0427/R0428/R0429/R0433/R0445/R0446 Denise structural check (ADR-0037 D8.12, ADR-0038 D8.11, ADR-0039 D5.10, ADR-0042 D5, ADR-0053 D5, ADR-0054 D3)"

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
# R0446 (ADR-0054 D3): the load BODY moved into den_load_words, so
# den_load's own count no longer bounds the plane-1 conversion. The
# constraint ADR-0037 D6 MEANT - the conversion happens at a bounded,
# argued set of sites - is RESTATED over the body: den_load_words is
# called from exactly THREE sites in exactly TWO functions (den_load's
# body; den_flush's in-run replay; den_flush's trailing replay). Its own
# whitelist names den_load and den_flush, the CALLERS, and not
# den_load_words, which is the callee.
nw=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_load_words\(chipset')
wsites=$(printf '%s\n' "$engine" \
         | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                /(^|[^a-zA-Z_])den_load_words\(chipset/ { print fn }' \
         | sed -E 's/.*[^a-zA-Z_](den_load|den_flush)\(.*/\1/' \
         | sort -u | tr '\n' ' ')
if [ "$n" -eq 2 ] && [ "$sites" = "am_chipset_custom_write bpl_tick " ] \
        && [ "$nw" -eq 3 ] && [ "$wsites" = "den_flush den_load " ]; then
    echo "  [PASS] den_load is CALLED from exactly TWO places, in exactly two"
    echo "         functions - bpl_tick's plane-1 landing and am_chipset_custom_write's"
    echo "         BPL1DAT case (ADR-0037 D6). It is the project's first direct"
    echo "         cross-engine call and its blast radius is this count; a third site"
    echo "         must be argued, not discovered. AND den_load_words, the BODY the"
    echo "         deferral's replay shares with it, is called from exactly THREE"
    echo "         sites in exactly TWO functions - den_load and den_flush (ADR-0054"
    echo "         D3): the landing log replays a landing with the words it SAW, so"
    echo "         the conversion count is bounded over the body and not only over"
    echo "         the wrapper"
else
    echo "  [FAIL] den_load is called $n times, in functions: $sites"
    echo "         (want 2, in bpl_tick and am_chipset_custom_write);"
    echo "         den_load_words is called $nw times, in functions: $wsites"
    echo "         (want 3, in den_load and den_flush)"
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
# R0551 (ADR-0037 A1, D7-A1): den_dl, the pending-load state, joins the scalars - one assignment by name in the reset
for field in bplcon1 bplcon2 den_sr_left den_out den_hold den_line_vpos \
             den_cur den_units den_done_vpos den_done_units \
             den_defer_n den_defer_hpos0 den_defer_vpos den_defer_nload den_dl; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field[[:space:]]*="; then
        missing="$missing $field"
    fi
done
for field in den_color den_sr den_hist den_line den_code \
             den_defer_load_idx den_defer_load_dat; do
    if ! printf '%s\n' "$reset_body" | grep -qE "chipset->$field\["; then
        missing="$missing $field[]"
    fi
done
if [ -z "$missing" ]; then
    echo "  [PASS] every ADR-0037 D1 field - and, since R0446, every ADR-0054 D1"
    echo "         pending-run field - is assigned in am_chipset_reset: the FOURTEEN"
    echo "         scalars on their own lines and the SEVEN arrays through loops over"
    echo "         their own indices. Reset may not memset the struct (\`initialized\`"
    echo "         must survive) and one omission is a non-deterministic machine after"
    echo "         a RESET instruction (C-DN6). The pending run and the landing log are"
    echo "         not exempted by the argument that the dropped clocks are dead -"
    echo "         den_line/den_code/den_spr are equally dead and are reset all the"
    echo "         same, and identical trajectories must carry identical log RESIDUE or"
    echo "         the four full-struct cross-instance memcmps split (ADR-0054 D1)"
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
# R0446 (ADR-0054 D3): the two callers are NAMED, not merely counted. The
# quiet run needs the window too, and extracting den_window rather than
# repeating the arithmetic is what keeps this check at two - so the check
# must be able to say WHICH two, or a third caller could appear while a
# second one vanished.
caller_fns=$(printf '%s\n' "$model_code" \
             | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                    /[^a-zA-Z_]bpl_vertical_open\(chipset/ { print fn }' \
             | sed -E 's/.*[^a-zA-Z_](bpl_tick|den_window|den_tick|den_quiet_run)\(.*/\1/' \
             | sort -u | tr '\n' ' ')
complements=$(printf '%s\n' "$code" | grep -cE '\(~\(chipset->diwstop >> 15\)\)')
if [ "$defs" -eq 1 ] && [ "$callers" -eq 2 ] \
        && [ "$caller_fns" = "bpl_tick den_window " ] && [ "$complements" -eq 1 ]; then
    echo "  [PASS] bpl_vertical_open is defined ONCE and called TWICE, by bpl_tick"
    echo "         since R0410 and by den_window since R0446 (it was den_tick's own"
    echo "         call from R0427 until ADR-0054 D3 extracted the window into the ONE"
    echo "         spelling den_tick and den_quiet_run share) - and node0071's V8 = /V7"
    echo "         complement rule appears exactly once in the file. ADR-0037 D8"
    echo "         forbids a second spelling, and node002C is why one serves both:"
    echo "         \"the vertical bitplane DMA timing is identical to the display"
    echo "         windows\""
else
    echo "  [FAIL] bpl_vertical_open: $defs definitions, $callers callers in"
    echo "         functions: $caller_fns (want bpl_tick den_window),"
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


# --- (8) the den_spr bound, R0428, re-written by ADR-0054 A1 ------------
# The count is now TWO and the sites are NAMED (checks 12/14/16's idiom),
# because ADR-0054 "D3 - Amendment A1" licenses a second emit site. The
# -A4 guarded sub-check STAYS AT ONE and now covers den_emit alone:
# den_emit_run spells its bound on the LOCAL `units`, so the anchor cannot
# see it, and a numeric-only edit would have left the new site's bound
# unchecked entirely. den_emit_run's bound is pinned instead by its own
# NORMATIVE spellings, over its comment-stripped body.
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=')
guarded=$(printf '%s\n' "$engine" \
          | grep -A4 -E 'chipset->den_units[[:space:]]*<[[:space:]]*AM_CHIPSET_DEN_LINE_PERIODS' \
          | grep -c 'chipset->den_spr\[')
spr_fns=$(printf '%s\n' "$engine" \
          | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                 /chipset->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=/ { print fn }' \
          | sed -E 's/.*[^a-zA-Z_](den_emit|den_emit_run|den_tick|den_quiet_run|den_flush)\(.*/\1/' \
          | sort -u | tr '\n' ' ')
run_body=$(printf '%s\n' "$engine" | sed -n '/^static void den_emit_run/,/^}/p')
u_prov=$(printf '%s\n' "$run_body" \
         | grep -cE '^[[:space:]]*unsigned units = chipset->den_units;$')
c_prov=$(printf '%s\n' "$run_body" \
         | grep -cE '^[[:space:]]*unsigned cur = chipset->den_cur;$')
room=$(printf '%s\n' "$run_body" \
       | grep -cE '\?[[:space:]]*\(AM_CHIPSET_DEN_LINE_PERIODS - units\)[[:space:]]*:[[:space:]]*0u;')
mmin=$(printf '%s\n' "$run_body" \
       | grep -cE '^[[:space:]]*unsigned m = \(n < room\) \? n : room;$')
loop=$(printf '%s\n' "$run_body" \
       | grep -cE '^[[:space:]]*for \(i = 0u; i < m; i\+\+\) \{$')
stor=$(printf '%s\n' "$run_body" \
       | grep -cE 'chipset->den_(line|code|spr)\[cur\]\[units \+ i\][[:space:]]*=')
back=$(printf '%s\n' "$run_body" \
       | grep -cE 'chipset->den_units = \(uint16_t\)\(units \+ m\);')
nunits=$(printf '%s\n' "$run_body" | grep -c 'chipset->den_units')
shape="$u_prov $c_prov $room $mmin $loop $stor $back $nunits"
shape_want='1 1 1 1 1 3 1 2'
if [ "$n" -eq 2 ] && [ "$guarded" -eq 1 ] \
        && [ "$spr_fns" = "den_emit den_emit_run " ] \
        && [ "$shape" = "$shape_want" ]; then
    echo "  [PASS] den_spr is assigned outside reset at exactly TWO NAMED SITES -"
    echo "         den_emit and den_emit_run (ADR-0038 D5 as re-decided by ADR-0054"
    echo "         D3 Amendment A1). One guard, three buffers, at each site: the"
    echo "         chipset tick may not fail (ADR-0015), so the bound is a guard on"
    echo "         the store and every store must sit behind it. den_emit's store is"
    echo "         inside the AM_CHIPSET_DEN_LINE_PERIODS guard the -A4 anchor reads"
    echo "         (still exactly ONE, and it now covers den_emit ALONE, because"
    echo "         den_emit_run spells the same bound on its LOCAL \`units\`)."
    echo "         den_emit_run's bound is pinned by its NORMATIVE spellings instead:"
    echo "         units and cur read from chipset->den_units / chipset->den_cur, the"
    echo "         ANCHORED room ternary (so an off-by-one \`- units + 1\` fails where"
    echo "         a loose substring grep would pass), m = min(n, room), the loop"
    echo "         limit m, three INDEXED stores [cur][units + i] - not pointer"
    echo "         aliases, which would be invisible here - the single write-back"
    echo "         (uint16_t)(units + m), and exactly two mentions of den_units in the"
    echo "         body, the read and the write-back, so no second advance can hide"
    echo "         after the loop. NAMED BLIND SPOT: these greps pin SPELLINGS, not"
    echo "         ARITHMETIC. A differently-spelled store elsewhere in the file is"
    echo "         caught by the site list, one inside den_emit_run by the store"
    echo "         count, one outside am_chipset.c by check 18"
else
    echo "  [FAIL] den_spr has $n assignments outside reset (want 2), $guarded of them"
    echo "         inside the den_units bound guard (want 1 - den_emit's), in"
    echo "         functions: $spr_fns (want den_emit den_emit_run);"
    echo "         den_emit_run's normative shape [$shape]"
    echo "         want                          [$shape_want]"
    echo "         (units provenance, cur provenance, anchored room ternary, m ="
    echo "         min(n, room), for (i = 0u; i < m; i++), three [cur][units + i]"
    echo "         stores, the (uint16_t)(units + m) write-back, den_units mentioned"
    echo "         exactly twice). ADR-0054 D3 Amendment A1 licenses exactly these"
    echo "         two sites, spelled exactly this way"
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

# --- (11) den_hold takes the PLAYFIELD colour, at two named sites -------
# R0446 (ADR-0054 D3 Amendment A1): the count goes to TWO and the check
# GAINS a function-site list it never had. At one, a bare count IS a site
# pin; at two it is not - any second `chipset->den_hold = rgb;` anywhere
# in the file would satisfy the counts if the one in den_emit_run were
# removed or moved. The list is the checks-12/14 idiom.
n=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_hold[[:space:]]*=')
from_rgb=$(printf '%s\n' "$engine" | grep -cE 'chipset->den_hold[[:space:]]*=[[:space:]]*rgb;')
hold_fns=$(printf '%s\n' "$engine" \
           | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                  /chipset->den_hold[[:space:]]*=/ { print fn }' \
           | sed -E 's/.*[^a-zA-Z_](den_emit|den_emit_run|den_tick|den_colour|den_quiet_run|den_flush)\(.*/\1/' \
           | sort -u | tr '\n' ' ')
if [ "$n" -eq 2 ] && [ "$from_rgb" -eq 2 ] \
        && [ "$hold_fns" = "den_emit den_emit_run " ]; then
    echo "  [PASS] den_hold is assigned outside reset at exactly TWO NAMED SITES -"
    echo "         den_emit and den_emit_run - and BOTH take the PLAYFIELD path's"
    echo "         colour \`rgb\` and not the merged one (ADR-0038 D4 / C-DS9, as"
    echo "         re-decided by ADR-0054 D3 Amendment A1; the substance is unchanged"
    echo "         and only the number of licensed sites moved). This is where the"
    echo "         release overrides a literal sentence of node008F on the strength of"
    echo "         the same node's placement of the hold and of Figure 4-13's \"output"
    echo "         to video priority\" downstream of it - an override that is INVISIBLE"
    echo "         in the emitted line whenever no sprite is armed, which is exactly"
    echo "         why it needs a structural guard. At TWO sites the counts alone no"
    echo "         longer pin WHERE, so the function list is what does it: a second"
    echo "         hold in den_colour, den_tick or den_flush now FAILS even though the"
    echo "         counts would still read 2 and 2"
else
    echo "  [FAIL] den_hold has $n assignments outside reset (want 2), $from_rgb of them"
    echo "         from the playfield colour \`rgb\` (want 2), in functions: $hold_fns"
    echo "         (want den_emit den_emit_run) - ADR-0038 D4 as re-decided by"
    echo "         ADR-0054 D3 Amendment A1 licenses exactly those two, both from rgb"
    FAIL=1
fi

# --- (12) den_collide at one call site, after den_sprites -------------
n=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_collide\(chipset')
# R0446 (ADR-0054 D3): the whitelist gains den_quiet_run, and so does the
# expected site list - the check is RE-DECIDED to two named sites rather
# than evaded.
sites=$(printf '%s\n' "$engine" \
        | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
               /(^|[^a-zA-Z_])den_collide\(chipset/ { print fn }' \
        | sed -E 's/.*[^a-zA-Z_](den_tick|den_quiet_run)\(.*/\1/' \
        | sort -u | tr '\n' ' ')
order=$(printf '%s\n' "$engine" \
        | sed -n '/^static void den_tick/,/^}/p' \
        | grep -oE '(den_sprites|den_collide)\(chipset' \
        | sed -E 's/\(chipset//')
expected_pair='den_sprites
den_collide'
if [ "$n" -eq 2 ] && [ "$sites" = "den_quiet_run den_tick " ] \
        && [ "$order" = "$expected_pair" ]; then
    echo "  [PASS] den_collide is CALLED from exactly TWO NAMED places, both inside"
    echo "         Denise - den_tick's per-period tail, AFTER den_sprites, and"
    echo "         den_quiet_run, once per run (ADR-0039 D3/D5 as re-decided by"
    echo "         ADR-0054 D3). The ORDER inside den_tick is the reason the helper can"
    echo "         read the period's own sprite presence: den_sprites is the one site"
    echo "         that computes it (ADR-0038 D6), and a collision phase placed before"
    echo "         it would evaluate the PREVIOUS period's sprites - a defect no"
    echo "         picture would ever show. In den_quiet_run that ordering reason is"
    echo "         VACUOUS by construction: no sprite phase runs, present is 0 for"
    echo "         every period of the run, and the OR is idempotent over a"
    echo "         clxcon-constant operand. Check 14 is untouched: the quiet run ORs"
    echo "         THROUGH den_collide and never writes clxdat itself"
else
    echo "  [FAIL] den_collide is called $n times, in functions: $sites"
    echo "         den_tick calls, in order:"
    printf '%s\n' "$order" | sed 's/^/           /'
    echo "         ADR-0054 D3 licenses exactly two calls - den_tick (after"
    echo "         den_sprites) and den_quiet_run - and nowhere else"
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
        den_pf_quiet)  want_clear="den_load_words" ;;   # R0446 (ADR-0054 D3): the
                                                        # clear moved with the body
        den_spr_quiet) want_clear="am_chipset_custom_write" ;;
    esac

    nclear=$(printf '%s\n' "$engine" \
             | grep -cE "chipset->$flag[[:space:]]*=[[:space:]]*0u;")
    clear_fns=$(printf '%s\n' "$engine" \
                | awk -v f="chipset->$flag[[:space:]]*=[[:space:]]*0u;" \
                      '/^[a-zA-Z_].*\(/ { fn=$0 }
                       $0 ~ f { print fn }' \
                | sed -E 's/.*[^a-zA-Z_](den_load_words|den_load|am_chipset_custom_write|den_tick|den_sprites|den_collide|den_quiet_run|bpl_tick|am_chipset_init)\(.*/\1/' \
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
        echo "         site is the constraint: den_pf_quiet is cleared inside"
        echo "         den_load_words, the CALLEE the two wrapper call sites AND the"
        echo "         deferral's replay all share (ADR-0054 D3 moved it there with the"
        echo "         load body - the reason grows stronger, not weaker), and"
        echo "         den_spr_quiet in the ONE SPRx case all three sprite-register"
        echo "         writers reach. A clear at a caller instead of the callee would"
        echo "         gate every DMA-fed display, which is exactly the defect"
        echo "         ADR-0042's Gate 2 attempt 1 found"
    else
        echo "  [FAIL] $flag: $nclear clear(s) outside reset in functions: $clear_fns"
        echo "         (want exactly 1, in $want_clear); $nset set(s) in functions:"
        echo "         $set_fns (want exactly 3, in am_chipset_init am_chipset_reset"
        echo "         den_tick); own reset line: $has_reset (want 1)"
        FAIL=1
    fi
done

# --- (16) the four shift-register fields' writers, R0445 ----------------
# ADR-0053 D1/D5 (2026-09-09): den_shift_cck computes ADR-0037 D3's steps
# 1-3 for the colour clock's four periods ABOVE den_tick's per-period
# loop. That reorder is exact ONLY because nothing in the per-period tail
# (window, colour, sprites, collision, emit, hold) writes any input of the
# batched block. The preserved-reference test (test_denise_hoists) drives
# the block in isolation and cannot see a future tail write, so the
# invariant is pinned HERE, in the idiom of checks 8/11/14/15: outside
# reset, den_sr and den_sr_left are assigned in exactly two functions -
# den_load (the plane-1 load) and den_shift_cck - and den_out and den_hist
# in exactly one, den_shift_cck. The count is taken over the model's code
# with the AM_DENISE_HOISTS_SELFTEST block removed textually (check 6's
# idiom for AM_ENGINE_PROFILE): den_shift_reference, the preserved oracle,
# writes the same fields and is compiled into no shipped or host build.
model16=$(printf '%s\n' "$engine" \
    | awk '/^#ifdef AM_DENISE_HOISTS_SELFTEST/ { skip = 1; next }
           skip && /^#endif/                 { skip = 0; next }
           !skip')
bad16=""
# R0551 (ADR-0037 Amendment A1, RATIFIED 2026-11-02; D7-A1; amended where it lives): the trigger QUEUES and the serializers load in
# the step, so den_sr and den_sr_left are written only by den_shift_cck; den_hist is kept UNWRITTEN (R-DNHIST-REF: no writer outside
# reset); den_dl, the pending-load state, is written member by member (a function taking its address would count too) by
# den_load_words (the append) and den_shift_cck. Was: den_sr/den_sr_left by den_load_words and den_shift_cck; den_out and den_hist by den_shift_cck.
for field in den_sr den_sr_left den_out den_hist den_dl; do
    case "$field" in
        den_sr|den_hist) pat="chipset->$field\\[[^]]*\\][[:space:]]*=[^=]"
                         ;;
        den_dl)          pat="&chipset->den_dl([^.[a-zA-Z_]|\$)|chipset->den_dl(\\.[a-z_]+)?(\\[[^]]*\\])*[[:space:]]*(=|\\+=|-=|&=|\\|=)[^=]"
                         ;;
        *)               pat="chipset->$field[[:space:]]*=[^=]"
                         ;;
    esac
    case "$field" in
        den_dl)  want="den_load_words den_shift_cck " ;;   # R0551 (ADR-0037 A1)
        den_hist) want="" ;;                              # R0551: unwritten (R-DNHIST-REF)
        *)       want="den_shift_cck " ;;                 # R0551: den_sr, den_sr_left, den_out
    esac
    fns=$(printf '%s\n' "$model16" \
          | awk -v f="$pat" '/^[a-zA-Z_].*\(/ { fn=$0 } $0 ~ f { print fn }' \
          | sed -E 's/.*[^a-zA-Z_](den_load_words|den_load|den_shift_cck|den_shift_reference|den_tick|den_sprites|den_collide|den_colour|den_quiet_run|bpl_tick|am_chipset_init|am_chipset_custom_write|am_chipset_tick)\(.*/\1/' \
          | sort -u | tr '\n' ' ')
    if [ "$fns" != "$want" ]; then
        bad16="$bad16 $field:[${fns}] (want [${want}])"
    fi
done
if [ -z "$bad16" ]; then
    echo "  [PASS] outside reset, den_sr, den_sr_left and den_out are written only by"
    echo "         den_shift_cck, den_hist by nothing (R0551: unwritten, R-DNHIST-REF), and"
    echo "         the pending-load state den_dl only by den_load_words and den_shift_cck"
    echo "         (ADR-0053 D1/D5). den_shift_cck runs ADR-0037 D3's steps 1-3 for"
    echo "         the four periods ABOVE the per-period loop, which is exact only"
    echo "         while the tail writes none of those fields - the load-bearing"
    echo "         coupling the isolated equivalence test cannot see, pinned here"
else
    echo "  [FAIL] shift-register field writers outside reset:$bad16"
    echo "         ADR-0053 D5, as amended by ADR-0054 D3, licenses den_load_words +"
    echo "         den_shift_cck for den_sr and den_sr_left, and den_shift_cck alone"
    echo "         for den_out and den_hist"
    FAIL=1
fi

# --- (17) the flush sites, the quiet run's guard, the append, the hook --
# R0446 (ADR-0054 D1/D2/D4). See this file's header for why each half is
# load-bearing.
nflush=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_flush\(chipset')
flush_fns=$(printf '%s\n' "$code" \
            | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                   /(^|[^a-zA-Z_])den_flush\(chipset/ { print fn }' \
            | sed -E 's/.*[^a-zA-Z_](am_chipset_custom_write|bpl_tick|am_chipset_custom_read_effect|am_chipset_tick|am_chipset_denise_sync|den_flush|den_tick|den_quiet_run)\(.*/\1/' \
            | sort -u | tr '\n' ' ')
nquiet=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_quiet_run\(chipset')
quiet_fns=$(printf '%s\n' "$engine" \
            | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                   /(^|[^a-zA-Z_])den_quiet_run\(chipset/ { print fn }' \
            | sed -E 's/.*[^a-zA-Z_](den_flush|den_tick|am_chipset_tick)\(.*/\1/' \
            | sort -u | tr '\n' ' ')
# R0446 (ADR-0054 D3 Amendment A1): the RUN FILL exists for the quiet run
# and for nothing else. Same nquiet/quiet_fns idiom, one level down.
nrun=$(printf '%s\n' "$engine" | grep -cE '(^|[^a-zA-Z_])den_emit_run\(chipset')
run_fns=$(printf '%s\n' "$engine" \
          | awk '/^[a-zA-Z_].*\(/ { fn=$0 }
                 /(^|[^a-zA-Z_])den_emit_run\(chipset/ { print fn }' \
          | sed -E 's/.*[^a-zA-Z_](den_quiet_run|den_tick|den_flush)\(.*/\1/' \
          | sort -u | tr '\n' ' ')
# the three conjuncts, in order, immediately before the call
guard=$(printf '%s\n' "$code" \
        | sed -n '/^static void den_flush/,/^}/p' \
        | grep -oE 'den_pf_quiet != 0u|den_spr_quiet != 0u|next_load > k|den_quiet_run\(' \
        | tr '\n' ' ')
guard_want='den_pf_quiet != 0u den_spr_quiet != 0u next_load > k den_quiet_run( '
# the clock append in am_chipset_tick, with the boundary test ANCHORED to
# the line before the den_flush( call (an unanchored hpos == 0u would
# match the CIA TOD block far above it)
tick_body=$(printf '%s\n' "$code" | sed -n '/^am_status_t am_chipset_tick/,/^}/p')
fl=$(printf '%s\n' "$tick_body" | grep -nE '(^|[^a-zA-Z_])den_flush\(chipset' \
     | head -1 | cut -d: -f1)
anchor_ok=0
if [ -n "$fl" ] && [ "$fl" -gt 1 ] \
        && printf '%s\n' "$tick_body" | sed -n "$((fl - 1))p" | grep -q 'hpos == 0u'; then
    anchor_ok=1
fi
# den_defer_hpos0 is in the sequence too, and it is not decoration: the
# RUN ORIGIN must be recorded inside the same `else`. Hoisting it above
# the branch keeps den_defer_n++ where it belongs and still breaks
# coupling (b) - Gate 3 found exactly that mutation slipping through the
# four-token form, and the token was added rather than the mutation
# excused.
append=$(printf '%s\n' "$tick_body" | sed -n "${fl:-1},\$p" \
         | grep -oE 'den_flush\(|den_tick\(chipset, 0u|else|den_defer_hpos0|den_defer_n[+][+]' \
         | head -5 | tr '\n' ' ')
append_want='den_flush( den_tick(chipset, 0u else den_defer_hpos0 den_defer_n++ '
# the hook has no caller in src/ - the DEFINITION is not a call
nsync=$(grep -rn 'am_chipset_denise_sync(' src/ 2>/dev/null \
        | grep -vc 'am_status_t am_chipset_denise_sync(')
if [ "$nflush" -eq 5 ] \
        && [ "$flush_fns" = "am_chipset_custom_read_effect am_chipset_custom_write am_chipset_denise_sync am_chipset_tick bpl_tick " ] \
        && [ "$nquiet" -eq 1 ] && [ "$quiet_fns" = "den_flush " ] \
        && [ "$nrun" -eq 1 ] && [ "$run_fns" = "den_quiet_run " ] \
        && [ "$guard" = "$guard_want" ] \
        && [ "$anchor_ok" -eq 1 ] && [ "$append" = "$append_want" ] \
        && [ "$nsync" -eq 0 ]; then
    echo "  [PASS] den_flush is called from exactly the FIVE sites ADR-0054 D1 names -"
    echo "         am_chipset_custom_write's input hook, bpl_tick's landing overflow,"
    echo "         am_chipset_custom_read_effect's CLXDAT case, am_chipset_tick's line"
    echo "         boundary and am_chipset_denise_sync - and den_quiet_run from exactly"
    echo "         ONE, inside den_flush, under ALL THREE conjuncts in order"
    echo "         (den_pf_quiet, den_spr_quiet, next_load > k), the third being what"
    echo "         makes \"no landing inside the run\" true. And den_emit_run is called"
    echo "         from exactly ONE site, inside den_quiet_run (ADR-0054 D3 Amendment"
    echo "         A1): the run fill is a SECOND emit site licensed for the quiet run"
    echo "         and for nothing else, so a call of it from den_tick - which would"
    echo "         put the fill on the in-window path checks 8 and 11 name den_emit"
    echo "         for - fails here rather than passing as \"still two sites\"."
    echo "         The clock append is the"
    echo "         \`else\` of the boundary branch - hpos == 0u on the line immediately"
    echo "         before den_flush(, then den_tick(chipset, 0u, then else, then the"
    echo "         run origin den_defer_hpos0, then den_defer_n++ - which is coupling"
    echo "         (b) of am_chipset.h: a run never"
    echo "         crosses hpos 0, so hpos0 + k reconstructs each pending clock's hpos."
    echo "         And am_chipset_denise_sync has NO CALLER in src/: ADR-0054 D4's \"the"
    echo "         model never calls it\" is enforced, not remembered"
else
    echo "  [FAIL] den_flush: $nflush call(s) in functions: $flush_fns"
    echo "         (want 5: am_chipset_custom_read_effect am_chipset_custom_write"
    echo "         am_chipset_denise_sync am_chipset_tick bpl_tick)"
    echo "         den_quiet_run: $nquiet call(s) in functions: $quiet_fns (want 1, den_flush)"
    echo "         den_emit_run: $nrun call(s) in functions: $run_fns (want 1, den_quiet_run)"
    echo "         guard tokens: [$guard]"
    echo "         want:         [$guard_want]"
    echo "         append tokens: [$append] (boundary test anchored: $anchor_ok)"
    echo "         want:          [$append_want] (anchored: 1)"
    echo "         am_chipset_denise_sync callers in src/: $nsync (want 0)"
    FAIL=1
fi

# --- (18) nothing outside am_chipset.c assigns a Denise input field -----
# R0446 (ADR-0054 D1/D3). See this file's header for the population, the
# object-keyed criterion and the two argued exclusions.
den_inputs='bplcon0|bplcon1|bplcon2|diwstrt|diwstop|den_color|clxcon|spr_pos|spr_ctl|spr_data|spr_datb|bpl_dat'
bad18=""
skipped18=""
# R0511 (R0530): the Frozen Reference under reference/ is the model at its
# named commit plus the patches under reference/corrections/, guarded by
# check_reference_frozen.sh;
# it is not a second writer of Denise's inputs and is excluded here.
for f in $(git ls-files '*.c' '*.h' 2>/dev/null | grep -v '^reference/'); do
    if [ "$f" = "src/machine/am_chipset.c" ]; then
        continue
    fi
    # the two argued exclusions: a *_SELFTEST harness on a chipset that is
    # never ticked carries no pending run (ADR-0054 D1)
    if awk '/^[[:space:]]*#[[:space:]]*define[[:space:]]/ { print $2 }' "$f" \
           | sed 's/(.*//' | grep -qE '^AM_[A-Z0-9_]*_SELFTEST$' \
       && ! grep -qE 'am_chipset_tick\(|am_machine_step\(|am_bus_elapse\(' "$f"; then
        skipped18="$skipped18 $f"
        continue
    fi
    body=$("$STRIP_CC" -fpreprocessed -dD -E "$f" 2>/dev/null)
    if [ -z "$body" ]; then
        echo "  [FAIL] could not strip comments from $f - the check cannot run over the"
        echo "         whole population, and is reported as failed rather than silently"
        echo "         narrowed (R0387's rule)"
        FAIL=1
        continue
    fi
    # key 1: the chipset object reached through a member named `chipset`
    hits=$(printf '%s\n' "$body" \
           | grep -cE "chipset(\.|->)($den_inputs)(\[[^]]*\])?[[:space:]]*=[^=]")
    # key 2: any identifier this file declares as am_chipset_t
    for obj in $(printf '%s\n' "$body" \
                 | grep -oE 'am_chipset_t[[:space:]]+\**[a-zA-Z_][a-zA-Z0-9_]*' \
                 | grep -oE '[a-zA-Z_][a-zA-Z0-9_]*$' | sort -u); do
        n18=$(printf '%s\n' "$body" \
              | grep -cE "(^|[^a-zA-Z0-9_])$obj(\.|->)($den_inputs)(\[[^]]*\])?[[:space:]]*=[^=]")
        hits=$((hits + n18))
    done
    if [ "$hits" -ne 0 ]; then
        bad18="$bad18 $f($hits)"
    fi
done
if [ -z "$bad18" ]; then
    echo "  [PASS] no tracked *.c or *.h outside src/machine/am_chipset.c assigns a"
    echo "         DENISE INPUT FIELD on a chipset object - bplcon0/1/2,"
    echo "         diwstrt/diwstop, den_color[], clxcon, spr_pos/ctl/data/datb[] or"
    echo "         bpl_dat[]. That is the PRECONDITION of ADR-0054 D1's observation"
    echo "         contract: Denise's deferred work is exact because every input write"
    echo "         flushes first, and a direct assignment from outside the model would"
    echo "         change an input behind a pending clock's back. Excluded by the"
    echo "         argument in D1, and by name:$skipped18 - *_SELFTEST harnesses that"
    echo "         never tick a chipset, so their chipsets carry no pending run"
else
    echo "  [FAIL] these files assign a Denise input field on a chipset object:$bad18"
    echo "         ADR-0054 D1 requires such code to go through"
    echo "         am_chipset_custom_write, or to call am_chipset_denise_sync first"
    echo "         and be argued into this check's exclusion"
    FAIL=1
fi

exit $FAIL
