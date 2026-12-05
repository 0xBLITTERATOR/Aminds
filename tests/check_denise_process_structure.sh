#!/usr/bin/env bash
#
# R0518 - DENISE'S PROCESS: THE EIGHTEEN STRUCTURAL CHECKS, RE-HOMED
# (ADR-0066 D7). tests/check_denise_structure.sh keeps the eighteen as they
# were written, over the Frozen Reference's copy (reference/); this file is
# their new-machine form, over src/machine/am_denise.c (the process), the
# bus process's am_chipset.c (the record's writers) and am_machine.c (the
# merge). Numbering follows the original so that each line of D7 maps to
# one check here:
#
#   (1) the phase rule: ENGINE entries before den_tick(h), CPU entries
#       after, in the replay; and the bus-side switch point between
#       spr_tick and blt_tick where the phase changes
#   (2) ADR-0036's check_blitter_structure.sh untouched
#   (3) den_load_words: two calls, both in den_apply_entry - the LANDING
#       entry and the BPL1DAT entry, and only those
#   (4) the colour mask at the entry's application, the one assignment
#   (5)+(9) every am_denise_t field has a reset line in am_denise_reset,
#       the row ring and the process's bookkeeping excepted by name
#   (6) one spelling of the vertical window: am_den_vertical_open
#   (7) the headers carry am_bus_deliver_rows and the ring's two functions
#       (am_denise_ring_peek, am_denise_ring_release; the pop is gone, R0526),
#       the row's frame and serial stamps; the retired accessor is gone
#   (8) den_spr at two named sites, den_emit's inside the period bound
#  (10) den_sprites called once, inside den_tick
#  (11) den_hold assigned at two named sites, both from rgb
#  (12) den_collide at two named sites, den_tick's after den_sprites
#  (13) clxcon's reset line in the process, clxdat's in the bus's reset
#       (R0520, ADR-0068 D1: and clx_merged's, beside clxdat's)
#  (14) clxdat's writers: the merge (am_machine_line) and E1's read-clear; [R0555 / ADR-0085 D2: the merge is am_bus_clx_read_sync, at the read]
#       the accumulators' writers: den_collide (the working delta), the
#       fold, the merge's clear and the reset
#       R0520 (ADR-0068 D1, D8, ratified 2026-10-03; amended where the
#       assertion lives): the merge is one static function, machine_merge,
#       called from the step's boundary (am_machine_step, the host schedule)
#       and from am_machine_line_advance (the deferred schedule) and nowhere
#       else; clx_merged's writers are the merge, the first barrier's clear
#       (am_machine_line_barriers), am_line_attach's discard and
#       am_chipset_reset
#  (15) the quiescence flags: each cleared in one function, set in
#       am_denise_reset and den_tick only (init sets them through reset)
#  (16) shift-register writers: den_load_words and den_shift_cck (and the
#       self-test oracle, compiled only under AM_DENISE_HOISTS_SELFTEST)
#  (17) no flush and no append exist; the quiet run's guard in the replay
#       - h > 0, both flags, bounded by the next entry - and den_emit_run
#       called only from den_quiet_run; am_chipset_denise_sync is gone
#  (18) nothing outside am_denise.c assigns an am_denise_t field; and the
#       bus process's live Denise inputs (bplcon0, diwstrt/stop,
#       spr_pos/ctl, bpl_dat) are assigned only in the register write path,
#       bpl_tick, init and reset - the rule that keeps the record complete
#
# COMMENTS ARE STRIPPED BEFORE EVERY GREP; a failed strip fails the check
# (R0387's rule). Self-test blocks (#ifdef *_SELFTEST) are removed with the
# preprocessor's own -fpreprocessed pass left intact, then by sed.

set -u
FAIL=0
DEN="src/machine/am_denise.c"
DENH="include/aminds/am_denise.h"
CS="src/machine/am_chipset.c"
MC="src/machine/am_machine.c"
BUSH="include/aminds/am_bus.h"
CSH="include/aminds/am_chipset.h"
BLT="tests/check_blitter_structure.sh"
CC_="${CC:-cc}"

echo "R0518 Denise's process structural check (ADR-0066 D7)"

# R0541 (ADR-0080 D2.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; amended where it lives because a ratified
# rule changed src/machine): the files now carry the cores schedule under AM_CORES. cores_view resolves the AM_CORES* conditionals - `off`:
# none defined, the configuration of every default image, whose preprocessed text releases/R0541_Denise_Core1/tests/host/
# off_preprocessed_identity.sh (CS7) pins to the base's; `on`: AM_CORES, AM_CORES_CHECK and AM_CORES_SWITCH all defined - and keeps every
# other directive. Rules (1)-(18) below read the OFF view, unchanged; the section "R0541 ON" at the end checks the ON view against the
# declared differences of the cores layout, each named with its decision.
cores_view() {   # cores_view on|off: stdin -> stdout
    awk -v on="$([ "$1" = on ] && echo 1 || echo 0)" '
    function isc(s) { return s ~ /(^|[^A-Za-z0-9_])AM_CORES[A-Za-z0-9_]*/ }
    BEGIN { n = 0; act = 1 }
    /^[ \t]*#[ \t]*(ifdef|ifndef|if)[ \t(]/ {
        k = $0; sub(/^[ \t]*#[ \t]*/, "", k); split(k, a, /[ \t(]/); k = a[1]
        if (isc($0)) { v = (k == "ifndef") ? !on : on; n++; T[n] = "c"; P[n] = act; V[n] = v; act = act && v; print ""; next }
        n++; T[n] = "o"; P[n] = act; if (act) print; else print ""; next
    }
    /^[ \t]*#[ \t]*(else|elif)/ { if (n > 0 && T[n] == "c") { act = P[n] && !V[n]; print ""; next } if (n > 0 && P[n]) print; else print ""; next }
    /^[ \t]*#[ \t]*endif/ { if (n > 0) { t = T[n]; p = P[n]; n--; act = p; if (t == "c") { print ""; next } if (p) print; else print ""; next } print; next }
    { if (act) print; else print "" }'
}
strip_raw() { "$CC_" -fpreprocessed -dD -E "$1" 2>/dev/null | grep -v '^# [0-9]'; }
strip() { strip_raw "$1" | cores_view off; }
strip_on() { strip_raw "$1" | cores_view on; }
den=$(strip "$DEN"); cs=$(strip "$CS"); mc=$(strip "$MC"); denh=$(strip "$DENH")
for v in den cs mc denh; do
    if [ -z "${!v}" ]; then echo "  [FAIL] could not strip comments ($v) - reported as failed, not skipped"; exit 1; fi
done
# drop the self-test oracles: they are compiled only under *_SELFTEST
den_live=$(printf '%s\n' "$den" | sed '/^#ifdef AM_[A-Z_]*_SELFTEST/,/^#endif/d')

body() { printf '%s\n' "$1" | sed -n "/^[a-zA-Z_].*[^a-zA-Z0-9_]$2(/,/^}/p"; }
# the functions in which a pattern occurs: "fn1 fn2 " (sorted, unique)
sites() { printf '%s\n' "$1" | awk -v pat="$2" '/^[a-zA-Z_].*\(/ { fn=$0; sub(/\(.*/,"",fn); n=split(fn,a,/[ *]+/); fn=a[n] } $0 ~ pat { print fn }' | sort -u | tr '\n' ' '; }
count() { printf '%s\n' "$1" | grep -cE "$2"; }
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }

# --- (1) the phase rule, and the bus-side switch point -----------------
order=$(body "$den_live" den_replay_range \
        | grep -oE 'AM_DEN_PHASE_ENGINE\) \{ den_apply_entry|den_quiet_run\(|den_tick\(den, h|AM_DEN_PHASE_CPU\) \{ den_apply_entry' \
        | sed -E 's/\) \{ den_apply_entry//; s/\(den, h//; s/\($//')
want='AM_DEN_PHASE_ENGINE
den_quiet_run
den_tick
AM_DEN_PHASE_CPU'
tick=$(body "$cs" am_chipset_tick | grep -oE 'den_tick_phase = 1u|spr_tick\(chipset|den_tick_phase = 0u|blt_tick\(chipset' | sed -E 's/\(chipset//')
want_tick='den_tick_phase = 1u
spr_tick
den_tick_phase = 0u
blt_tick'
if [ "$order" = "$want" ] && [ "$tick" = "$want_tick" ]; then
    pass "(1) the replay applies a clock's ENGINE entries, then the quiet run or den_tick(h), then its CPU entries (ADR-0066 D1/D2); and am_chipset_tick stamps ENGINE from its entry and switches to CPU between spr_tick and blt_tick - Denise's former slot (D7 (1))"
else
    fail "(1) phase order in den_replay_range: [$(echo $order)] want [$(echo $want)]; am_chipset_tick: [$(echo $tick)] want [$(echo $want_tick)]"
fi

# --- (2) ADR-0036's check untouched ----------------------------------
if [ -f "$BLT" ] && grep -q "blt_tick LAST" "$BLT" \
        && grep -q "aud_tick|dsk_tick|ser_tick|bpl_tick|cop_tick|spr_tick|blt_tick" "$BLT"; then
    pass "(2) tests/check_blitter_structure.sh still carries ADR-0036 D6's seven-engine order"
else
    fail "(2) tests/check_blitter_structure.sh is missing or its engine-order check was altered"
fi

# --- (3) den_load_words: the LANDING and BPL1DAT entries ----------------
n=$(count "$den_live" '(^|[^a-zA-Z_])den_load_words\(den,')
s=$(sites "$den_live" '(^|[^a-zA-Z_])den_load_words\(den,')
# [R0580 Gate 3 round 2 (specs/right_edge.txt revision 5.3, RE-L.5; RE-10.4 names this script, "Gate 3 runs them and amends by name if needed"): each
#  of the two cases may now end the replay's window span before the load, "if (den->den_pgate == 0u) *ws_until = 0u;" (the load opens the gate), so
#  the LANDING case's call is read within two lines of its label and the BPL1DAT case's after that optional statement. The check itself - two calls,
#  both in den_apply_entry, one per case - is unchanged. Was: grep -A1 for the landing; 'case AM_CHIPSET_CUSTOM_BPL1DAT: den_load_words(den' literal.]
land=$(body "$den_live" den_apply_entry | grep -A2 'case AM_DEN_KIND_LANDING:' | grep -c 'den_load_words(den')
b1=$(body "$den_live" den_apply_entry | grep -cE 'case AM_CHIPSET_CUSTOM_BPL1DAT: (if \(den->den_pgate == 0u\) \*ws_until = 0u; )?den_load_words\(den')
if [ "$n" -eq 2 ] && [ "$s" = "den_apply_entry " ] && [ "$land" -eq 1 ] && [ "$b1" -eq 1 ]; then
    pass "(3) den_load_words is called exactly twice, both in den_apply_entry: the LANDING entry and the BPL1DAT entry - node0023's two conversions, each with the six words the record carries"
else
    fail "(3) den_load_words: $n calls in [$s], landing case $land, BPL1DAT case $b1 (want 2, den_apply_entry, 1, 1)"
fi

# --- (4) the colour mask, at the entry's application ---------------------
reset_den=$(body "$den_live" am_denise_reset)
engine_den=$(printf '%s\n' "$den_live" | sed '/^void am_denise_reset/,/^}/d')
n=$(count "$engine_den" 'den->colour\[[^]]*\][[:space:]]*=[^=]')
m=$(printf '%s\n' "$engine_den" | grep -E 'den->colour\[[^]]*\][[:space:]]*=[^=]' | grep -c 'AM_CHIPSET_COLOR_MASK')
s=$(sites "$engine_den" 'den->colour\[[^]]*\][[:space:]]*=[^=]')
if [ "$n" -eq 1 ] && [ "$m" -eq 1 ] && [ "$s" = "den_apply_entry " ]; then
    pass "(4) colour[] is assigned in exactly one place outside reset - the COLORxx entry in den_apply_entry - masked with AM_CHIPSET_COLOR_MASK (ADR-0037 D1, C-DN6)"
else
    fail "(4) colour[] assignments outside reset: $n, masked $m, in [$s]"
fi

# --- (5)+(9) every am_denise_t field has its own reset line ---------------
# R0532 (ADR-0072 Amendment A2.D1, Gate 3; amended where it lives because a ratified rule changed the header - the precedent
# R0528 set for this very list): a member may carry an _Alignas(N) prefix, which the parser below used to leave glued to the
# type and so DROPPED the member from the list WITHOUT a failure (the check then still reported PASS over fewer fields: den_line,
# den_code and den_spr were the three). The prefix is stripped first; and a declaration that yields no member name at all is now
# a FAILURE, not a silent omission (the guard after the loop), so that the next form this parser cannot read is loud.
# R0541 (ADR-0080 D3.3, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; amended where it lives because a ratified
# rule changed the header): am_denise_t has two forms, the cores layout under AM_CORES (its cells D, R and A anonymous structs, the cell
# words _Atomic) and the base's under #else. BOTH are read: every line of every typedef of the struct, the typedef lines themselves, the
# anonymous struct braces and the _Atomic qualifier dropped. Any other form still fails as unparsed.
decls=$(printf '%s\n' "$denh" | sed -n '/^typedef struct am_denise {/,/^} am_denise_t;/p' \
         | grep -vE '^(typedef struct am_denise \{|\} am_denise_t;)' | grep -vE '^[[:space:]]*(struct[[:space:]]*\{|\};)[[:space:]]*$' \
         | sed -E 's/_Atomic[[:space:]]+//g' \
         | sed -E 's/_Alignas\([^)]*\)[[:space:]]*//g' | sed -E 's/\[[^]]*\]//g' | tr ';' '\n')
names_of() { printf '%s\n' "$1" | sed -E 's/^[[:space:]]*(const[[:space:]]+)?[a-zA-Z_0-9]+[[:space:]]+//' | tr ',' '\n' \
         | sed -E 's/[[:space:]*]//g' | grep -E '^[a-zA-Z_][a-zA-Z0-9_]*$'; }
fields=$(names_of "$decls" | sort -u)
unparsed=""
while IFS= read -r d; do
    [ -z "$(printf '%s' "$d" | tr -d '[:space:]')" ] && continue
    [ -n "$(names_of "$d")" ] || unparsed="$unparsed [$(printf '%s' "$d" | tr -s '[:space:]' ' ')]"
done <<EOF_DECLS
$decls
EOF_DECLS
# excepted by name: the row ring (outside the reset's reach, D3), the
# process's bookkeeping (initialized, replayed_serial, the row counters),
# the ring's overflow flag and the TEST-ONLY continuation's cursor (outside
# the reset's reach by ADR-0066 Amendment A1, R0526: A1.D2 (d), A1.D1 (b) -
# the progress of a replay is not a register the guest can reset),
# and the two collision LUTs, which the reset REBUILDS through
# den_collide_rebuild from the reset clxcon (checked below), and - R0528
# (ADR-0072 D7, Gate 3; amended where it lives because a ratified rule added
# the member; the specification's guard table did not list this assertion) -
# the replay's RESET latch reset_instr_seen: set by a RESET_INSTR entry, which
# calls am_denise_reset in the middle of a replay, and cleared at the replay's
# end, so it is NOT reset there, by the cursor's precedent
# R0541 (ADR-0080 D5.2): two members of the cores layout are excepted by name as well - the collision lock's word (never reset: the reset's
# own clear of the accumulators runs inside the lock) and lock_me, the holder the replaying core names (set by the worker and by init, like
# the continuation's cursor not a register the guest can reset)
except=' initialized ring ring_w ring_r rows_produced rows_dropped ring_overflow cont_serial cont_hpos cont_n replayed_serial reset_instr_seen clx_cpf_lut clx_sp_lut lock lock_me '
missing=""
for f in $fields; do
    case "$except" in *" $f "*) continue;; esac
    printf '%s\n' "$reset_den" | grep -qE "den->$f(\[[^]]*\])*[[:space:]]*=[^=]" || missing="$missing $f"
done
rebuild=$(printf '%s\n' "$reset_den" | grep -c 'den_collide_rebuild(den)')
if [ -z "$missing" ] && [ -z "$unparsed" ] && [ "$rebuild" -eq 1 ] && [ -n "$fields" ]; then
    pass "(5)(9) every am_denise_t field is assigned in am_denise_reset by name ($(echo $fields | wc -w) fields), except by name the row ring, its indices and overflow flag, the row counters, the continuation's cursor, the RESET latch (R0528), initialized and replayed_serial; the collision LUTs are rebuilt there from the reset CLXCON (den_collide_rebuild)"
else
    fail "(5)(9) fields with no reset line in am_denise_reset:$missing; declarations this check's parser could not read (R0532: a member silently dropped from the list is a failure):$unparsed (den_collide_rebuild calls: $rebuild)"
fi

# --- (6) the vertical window has one spelling ---------------------------
defs=$(cat "$DEN" "$DENH" "$CS" "$CSH" | grep -cE 'int am_den_vertical_open\(')
rule=$(printf '%s\n%s\n%s\n' "$den" "$cs" "$denh" | grep -cE '>> 15\)\) & 1u\) << 8')
csuse=$(body "$cs" bpl_vertical_open | grep -c 'am_den_vertical_open(')
denuse=$(sites "$den_live" 'am_den_vertical_open\(')
if [ "$defs" -eq 1 ] && [ "$rule" -eq 1 ] && [ "$csuse" -eq 1 ] && [ "$denuse" = "den_window " ]; then
    pass "(6) node0071's vertical rule (V8 = /V7) is spelled once, in am_den_vertical_open; the bus side's bpl_vertical_open and Denise's den_window both call it (ADR-0066 D2)"
else
    fail "(6) am_den_vertical_open definitions $defs, V8 spellings $rule, bpl_vertical_open uses it $csuse, Denise callers [$denuse]"
fi

# --- (7) the headers carry the new surface ------------------------------
ok7=1
grep -qE 'void am_bus_deliver_rows\(am_bus_t \*bus\)' "$BUSH" || ok7=0
grep -qE 'int am_denise_ring_peek\(' "$DENH" || ok7=0
grep -qE 'void am_denise_ring_release\(' "$DENH" || ok7=0
grep -qE 'am_denise_ring_pop' "$DENH" && ok7=0   # the pop is gone (ADR-0066 A1.D2 (b)): its body released at the read
grep -qE 'am_chipset_display_line\(|am_chipset_denise_sync\(' <(strip "$CSH") && ok7=0
dl=$(strip "$CSH" | sed -n '/^typedef struct am_display_line {/,/^} am_display_line_t;/p')
printf '%s\n' "$dl" | grep -qE 'uint32_t[[:space:]]+frame;' || ok7=0
printf '%s\n' "$dl" | grep -qE 'uint64_t[[:space:]]+serial;' || ok7=0
if [ "$ok7" -eq 1 ]; then
    pass "(7) am_bus.h declares am_bus_deliver_rows, am_denise.h the ring's two functions am_denise_ring_peek and am_denise_ring_release (and no am_denise_ring_pop), am_display_line_t carries frame and serial, and am_chipset.h no longer declares am_chipset_display_line or am_chipset_denise_sync (ADR-0066 D3, Amends ADR-0037 D5)"
else
    fail "(7) the header surface is not ADR-0066 D3's (deliver_rows, ring_peek and ring_release without ring_pop, frame/serial, retired accessor and sync)"
fi

# --- (8) den_spr: two named sites, den_emit's inside the bound -----------
n=$(count "$engine_den" 'den->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=[^=]')
s=$(sites "$engine_den" 'den->den_spr\[[^]]*\]\[[^]]*\][[:space:]]*=[^=]')
g=$(body "$den_live" den_emit | grep -B4 -E 'den->den_spr\[' | grep -c 'den->den_units < AM_CHIPSET_DEN_LINE_PERIODS')
r=$(body "$den_live" den_emit_run | grep -cE '\(AM_CHIPSET_DEN_LINE_PERIODS - units\) : 0u;|for \(i = 0u; i < m; i\+\+\)|den->den_spr\[cur\]\[units \+ i\] = present;')
if [ "$n" -eq 2 ] && [ "$s" = "den_emit den_emit_run " ] && [ "$g" -eq 1 ] && [ "$r" -eq 3 ]; then
    pass "(8) den_spr is written at exactly two named sites, den_emit (inside the den_units < AM_CHIPSET_DEN_LINE_PERIODS guard) and den_emit_run (its room bound, loop limit and indexed store spelled as ADR-0054 A1 normed) - spellings, not arithmetic"
else
    fail "(8) den_spr writes $n in [$s], den_emit guarded $g, den_emit_run spellings $r/3"
fi

# --- (10) den_sprites: one site, in den_tick ----------------------------
n=$(count "$den_live" '(^|[^a-zA-Z_])den_sprites\(den,')
s=$(sites "$den_live" '(^|[^a-zA-Z_])den_sprites\(den,')
if [ "$n" -eq 1 ] && [ "$s" = "den_tick " ]; then pass "(10) den_sprites is called exactly once, inside den_tick (ADR-0038 D8)"; else fail "(10) den_sprites: $n calls in [$s]"; fi

# --- (11) den_hold: two named sites, both the playfield colour -----------
n=$(count "$engine_den" 'den->den_hold[[:space:]]*=[^=]')
nr=$(count "$engine_den" 'den->den_hold[[:space:]]*=[[:space:]]*rgb;')
s=$(sites "$engine_den" 'den->den_hold[[:space:]]*=[^=]')
if [ "$n" -eq 2 ] && [ "$nr" -eq 2 ] && [ "$s" = "den_emit den_emit_run " ]; then
    pass "(11) den_hold is assigned outside reset at exactly two named sites, den_emit and den_emit_run, both from rgb - the playfield colour (ADR-0038 D4, C-DS9)"
else
    fail "(11) den_hold assignments $n ($nr from rgb) in [$s]"
fi

# --- (12) den_collide: two named sites, den_tick's after den_sprites -----
n=$(count "$den_live" '(^|[^a-zA-Z_])den_collide\(den,')
s=$(sites "$den_live" '(^|[^a-zA-Z_])den_collide\(den,')
o=$(body "$den_live" den_tick | grep -oE 'den_sprites\(den|den_collide\(den' | tr '\n' ' ')
if [ "$n" -eq 2 ] && [ "$s" = "den_quiet_run den_tick " ] && [ "$o" = "den_sprites(den den_collide(den " ]; then
    pass "(12) den_collide is called at exactly two named sites, den_tick (after den_sprites, so it reads the period's presence) and den_quiet_run (ADR-0039 D3/D5)"
else
    fail "(12) den_collide: $n calls in [$s]; order in den_tick [$o]"
fi

# --- (13) clxcon's and clxdat's reset lines ------------------------------
a=$(printf '%s\n' "$reset_den" | grep -cE 'den->clxcon[[:space:]]*=[[:space:]]*0u')
b=$(body "$cs" am_chipset_reset | grep -cE 'chipset->clxdat[[:space:]]*=[[:space:]]*0u')
cm=$(body "$cs" am_chipset_reset | grep -cE 'chipset->clx_merged[[:space:]]*=[[:space:]]*0u')
if [ "$a" -ge 1 ] && [ "$b" -ge 1 ] && [ "$cm" -ge 1 ]; then pass "(13) clxcon has its reset line in am_denise_reset, clxdat and the accumulated mask clx_merged in am_chipset_reset - the bus's (ADR-0066 D7 (13); ADR-0068 D1)"; else fail "(13) clxcon reset lines $a, clxdat reset lines $b, clx_merged reset lines $cm"; fi

# --- (14) clxdat's writers and the accumulators' -------------------------
w_cs=$(sites "$(printf '%s\n' "$cs" | sed '/^am_status_t am_chipset_reset/,/^}/d')" 'chipset->clxdat[[:space:]]*(=|\|=|&=)[^=]')
w_mc=$(sites "$mc" 'chipset\.clxdat[[:space:]]*(=|\|=|&=)[^=]')
w_den=$(count "$den" 'clxdat[[:space:]]*(=|\|=|&=)[^=]')
# [R0555 / ADR-0085 D2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."), Amends row 4: the merge's body moved into am_bus.c
# (am_bus_clx_read_sync), its one caller the CLXDAT read (am_memory.c custom_read_word); machine_merge is gone. Amended where it lives:
# am_bus.c's writers are read here, the merge's definition and caller are the bus's. Was: machine_merge in am_machine.c, called from the
# step's boundary and am_machine_line_advance.]
BU="src/machine/am_bus.c"; ME="src/machine/am_memory.c"
bu=$(strip "$BU"); me=$(strip "$ME")
w_bu=$(sites "$bu" 'chipset->clxdat[[:space:]]*(=|\|=|&=)[^=]')
cm_bu=$(sites "$bu" 'chipset->clx_merged[[:space:]]*(=|\|=|&=)[^=]')
w_other=0
for f in $(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 2>/dev/null); do
    case "$f" in "$CS"|"$MC"|"$BU") continue;; esac
    c=$(strip "$f" | grep -cE '(chipset(\.|->))clxdat[[:space:]]*(=|\|=|&=)[^=]')
    w_other=$((w_other + c))
done
# R0520 (ADR-0068 D1): the merge's callers, and clx_merged's writers
mcall=$(sites "$me" '(^|[^a-zA-Z_])am_bus_clx_read_sync\(')
mdef=$(printf '%s\n' "$bu" | grep -cE '^void am_bus_clx_read_sync\(')
mold=$(grep -lE 'machine_merge\(' $(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 2>/dev/null) 2>/dev/null | wc -l)
cm_cs=$(sites "$(printf '%s\n' "$cs" | sed '/^am_status_t am_chipset_reset/,/^}/d')" 'chipset->clx_merged[[:space:]]*(=|\|=|&=)[^=]')
cm_mc=$(sites "$mc" 'chipset\.clx_merged[[:space:]]*(=|\|=|&=)[^=]')
cm_other=0
for f in $(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 2>/dev/null) src/hal/am_input_port.c; do
    case "$f" in "$CS"|"$MC"|"$BU") continue;; esac
    [ -f "$f" ] || continue
    c=$(strip "$f" | grep -cE '(chipset(\.|->))clx_merged[[:space:]]*(=|\|=|&=)[^=]')
    cm_other=$((cm_other + c))
done
work=$(sites "$engine_den" 'den->clx_work[[:space:]]*(=|\|=)[^=]')
due=$(sites "$engine_den" 'den->clx_due[[:space:]]*(=|\|=)[^=]')
last=$(sites "$engine_den" 'den->clx_last[[:space:]]*(=|\|=)[^=]')
if [ "$w_cs" = "am_chipset_custom_read_effect " ] && [ -z "$w_mc" ] && [ "$w_bu" = "am_bus_clx_read_sync " ] && [ "$w_den" -eq 0 ] && [ "$w_other" -eq 0 ] \
   && [ "$mdef" -eq 1 ] && [ "$mcall" = "custom_read_word " ] && [ "$mold" -eq 0 ] \
   && [ -z "$cm_cs" ] && [ "$cm_mc" = "am_line_attach am_machine_line_barriers " ] && [ "$cm_bu" = "am_bus_clx_read_sync " ] && [ "$cm_other" -eq 0 ] \
   && [ "$work" = "den_collide den_fold " ] && [ "$due" = "am_denise_take_merge den_fold " ] && [ "$last" = "am_denise_take_merge den_fold " ]; then
    pass "(14) the live CLXDAT is written outside reset only by the merge (am_bus_clx_read_sync, called from the CLXDAT read alone, custom_read_word - R0555, ADR-0085 D2; was machine_merge at the boundary, R0520) and E1's read-clear (am_chipset_custom_read_effect) - Denise never writes it; clx_merged by the merge, the first barrier's clear (am_machine_line_barriers), am_line_attach's discard and the reset; the accumulators: clx_work by den_collide and the fold, clx_due and clx_last by the fold and the merge's clear (ADR-0066 D4)"
else
    fail "(14) clxdat writers: am_chipset.c [$w_cs] am_machine.c [$w_mc] am_bus.c [$w_bu] am_denise.c $w_den elsewhere $w_other; am_bus_clx_read_sync definitions $mdef, callers [$mcall] (want custom_read_word); files naming machine_merge $mold; clx_merged writers: am_chipset.c outside reset [$cm_cs] am_machine.c [$cm_mc] am_bus.c [$cm_bu] elsewhere $cm_other; clx_work [$work] clx_due [$due] clx_last [$last]"
fi

# --- (15) the quiescence flags ------------------------------------------
c_pf=$(sites "$engine_den" 'den->den_pf_quiet[[:space:]]*=[[:space:]]*0u')
c_sp=$(sites "$engine_den" 'den->den_spr_quiet[[:space:]]*=[[:space:]]*0u')
s_pf=$(sites "$den_live" 'den->den_pf_quiet[[:space:]]*=[[:space:]]*1u')
s_sp=$(sites "$den_live" 'den->den_spr_quiet[[:space:]]*=[[:space:]]*1u')
initr=$(body "$den_live" am_denise_init | grep -c 'am_denise_reset(den)')
if [ "$c_pf" = "den_load_words " ] && [ "$c_sp" = "den_apply_entry " ] && [ "$s_pf" = "am_denise_reset den_tick " ] && [ "$s_sp" = "am_denise_reset den_tick " ] && [ "$initr" -eq 1 ]; then
    pass "(15) den_pf_quiet is cleared only in den_load_words, den_spr_quiet only in den_apply_entry's SPRx case; both are set only in am_denise_reset and den_tick, and am_denise_init sets them through am_denise_reset (ADR-0042 D1/D2/D5, re-homed)"
else
    fail "(15) pf clear [$c_pf] spr clear [$c_sp] pf set [$s_pf] spr set [$s_sp] init->reset $initr"
fi

# --- (16) shift-register writers ----------------------------------------
# R0551 (ADR-0037 Amendment A1, RATIFIED 2026-11-02; D7-A1; amended where it lives because a ratified rule changed the writers): the
# trigger now QUEUES a pending word and the serializers load inside the step, so den_sr and den_sr_left are written only by den_shift_cck
# (den_sr_left as the larger of the two parities' counts, Gate 3's option 1); den_hist is gone from the machine; the new pending-load state
# den_dl is written through a local alias (am_den_dl_t *dl = &den->den_dl), so its writers are the functions that take its address or
# assign it - den_load_words (the append) and den_shift_cck (the loads, the ages, the removals). Was: den_sr/den_sr_left by den_load_words
# and den_shift_cck, den_out and den_hist by den_shift_cck.
outside_reset=$(printf '%s\n' "$den_live" | sed '/^void am_denise_reset/,/^}/d')
w2=$(sites "$outside_reset" 'den->den_out[[:space:]]*(=|\|=|<<=)[^=]')
w1l=$(sites "$outside_reset" 'den->(den_sr|den_sr_left)(\[[^]]*\])?[[:space:]]*(=|-=|<<=)[^=]')
w3=$(sites "$outside_reset" '&den->den_dl([^.[a-zA-Z_]|$)|den->den_dl(\.[a-z_]+)?(\[[^]]*\])*[[:space:]]*(=|\+=|-=|&=|\|=)[^=]')
if [ "$w1l" = "den_shift_cck " ] && [ "$w2" = "den_shift_cck " ] && [ "$w3" = "den_load_words den_shift_cck " ]; then
    pass "(16) outside reset and the self-test oracle, den_sr, den_sr_left and den_out are written only by den_shift_cck, and the pending-load state den_dl only by den_load_words (the append) and den_shift_cck (ADR-0053 D5 as amended by ADR-0054 D3 and ADR-0037 A1)"
else
    fail "(16) den_sr/den_sr_left writers [$w1l] (want den_shift_cck); den_out writers [$w2] (want den_shift_cck); den_dl writers [$w3] (want den_load_words den_shift_cck)"
fi

# --- (17) no flush, no append; the quiet run's guard; the sync is gone ----
flush=$(printf '%s\n%s\n%s\n' "$den" "$cs" "$mc" | grep -cE 'den_flush\(|den_defer_|am_chipset_denise_sync\(')
qr=$(sites "$den_live" '(^|[^a-zA-Z_])den_quiet_run\(den,')
er=$(sites "$den_live" '(^|[^a-zA-Z_])den_emit_run\(den,')
guard=$(body "$den_live" den_replay_range | grep -oE 'h != 0u|den->den_pf_quiet != 0u|den->den_spr_quiet != 0u|rec->e\[i\]\.hpos : \(upto \+ 1u\)|den_quiet_run\(' | tr '\n' '|')
want_g='h != 0u|den->den_pf_quiet != 0u|den->den_spr_quiet != 0u|rec->e[i].hpos : (upto + 1u)|den_quiet_run(|'
if [ "$flush" -eq 0 ] && [ "$qr" = "den_replay_range " ] && [ "$er" = "den_quiet_run " ] && [ "$guard" = "$want_g" ]; then
    pass "(17) no flush, no deferral log and no sync exist in the new machine; the quiet run is called only from den_replay_range under its guard - h > 0, both flags set, bounded by the next entry's clock, re-tested per clock - and den_emit_run only from den_quiet_run"
else
    fail "(17) flush/defer/sync tokens $flush; den_quiet_run callers [$qr]; den_emit_run callers [$er]; guard [$guard] want [$want_g]"
fi

# --- (18) the two halves ----------------------------------------------------
bad=""
for f in $(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 'tools/*.c' 2>/dev/null); do
    [ "$f" = "$DEN" ] && continue
    c=$(strip "$f" | grep -cE '(denise(\.|->)|(^|[^a-zA-Z_])den->)[a-z_0-9]+(\[[^]]*\])*[[:space:]]*(=|\|=|&=|\+=|-=)[^=]')
    [ "$c" -ne 0 ] && bad="$bad $f($c)"
done
inputs='bplcon0|diwstrt|diwstop|spr_pos|spr_ctl|bpl_dat'
s=$(sites "$cs" "chipset->($inputs)(\[[^]]*\])?[[:space:]]*(=|\|=|&=)[^=]")
outside=0
for f in $(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 2>/dev/null); do
    [ "$f" = "$CS" ] && continue
    c=$(strip "$f" | grep -cE "chipset(\.|->)($inputs)(\[[^]]*\])?[[:space:]]*(=|\|=|&=)[^=]")
    outside=$((outside + c))
done
# licensed: the write path, the landing, init and reset - init licensed, not
# required (am_chipset_init may leave them to its zeroing); the other three required
lic_ok=1
for fn in $s; do case " am_chipset_custom_write am_chipset_init am_chipset_reset bpl_tick " in *" $fn "*) ;; *) lic_ok=0;; esac; done
for fn in am_chipset_custom_write am_chipset_reset bpl_tick; do case " $s" in *" $fn "*) ;; *) lic_ok=0;; esac; done
if [ -z "$bad" ] && [ "$outside" -eq 0 ] && [ "$lic_ok" -eq 1 ]; then
    pass "(18) nothing in src/, include/ or tools/ outside am_denise.c assigns an am_denise_t field; and the bus process's live Denise inputs (bplcon0, diwstrt/stop, spr_pos/ctl, bpl_dat) are assigned only in am_chipset_custom_write, bpl_tick, am_chipset_init and am_chipset_reset - the write path, the landing, init and reset, so every input change reaches the record (ADR-0066 D7 (18))"
else
    fail "(18) am_denise_t fields assigned outside am_denise.c:${bad:- none}; live inputs assigned in [$s] (licensed: am_chipset_custom_write, am_chipset_init, am_chipset_reset, bpl_tick; the first, third and fourth required), outside am_chipset.c: $outside"
fi

# --- R0541 ON: the cores configuration against the declared differences (ADR-0080; AM_CORES, AM_CORES_CHECK, AM_CORES_SWITCH) -------
den_on=$(strip_on "$DEN"); denh_on=$(strip_on "$DENH")
den_on_live=$(printf '%s\n' "$den_on" | sed '/^#ifdef AM_[A-Z_]*_SELFTEST/,/^#endif/d')
reset_on=$(body "$den_on_live" am_denise_reset)
engine_on=$(printf '%s\n' "$den_on_live" | sed '/^void am_denise_reset/,/^}/d')
decls_on=$(printf '%s\n' "$denh_on" | sed -n '/^typedef struct am_denise {/,/^} am_denise_t;/p' \
         | grep -vE '^(typedef struct am_denise \{|\} am_denise_t;)' | grep -vE '^[[:space:]]*(struct[[:space:]]*\{|\};)[[:space:]]*$' \
         | sed -E 's/_Atomic[[:space:]]+//g' | sed -E 's/_Alignas\([^)]*\)[[:space:]]*//g' | sed -E 's/\[[^]]*\]//g' | tr ';' '\n')
fields_on=$(names_of "$decls_on" | sort -u)
unparsed_on=""
while IFS= read -r d; do
    [ -z "$(printf '%s' "$d" | tr -d '[:space:]')" ] && continue
    [ -n "$(names_of "$d")" ] || unparsed_on="$unparsed_on [$(printf '%s' "$d" | tr -s '[:space:]' ' ')]"
done <<EOF_DECLS_ON
$decls_on
EOF_DECLS_ON
missing_on=""
for f in $fields_on; do
    case "$except" in *" $f "*) continue;; esac
    printf '%s\n' "$reset_on" | grep -qE "den->$f(\[[^]]*\])*[[:space:]]*=[^=]" || missing_on="$missing_on $f"
done
want_on=$(printf '%s\n' $fields lock lock_me | sort -u | tr '\n' ' ')
if [ -z "$missing_on" ] && [ -z "$unparsed_on" ] && [ "$(printf '%s\n' $fields_on | sort -u | tr '\n' ' ')" = "$want_on" ]; then
    pass "R0541 ON (5)(9): the cores layout of am_denise_t has the base's $(echo $fields | wc -w) fields by name plus lock and lock_me ($(echo $fields_on | wc -w)), the cell words' _Atomic and the anonymous cells read; every one is reset in am_denise_reset or excepted by name (the lock word and lock_me, ADR-0080 D5.2)"
else
    fail "R0541 ON (5)(9): fields with no reset line:$missing_on; unparsed:$unparsed_on; $(echo $fields_on | wc -w) fields against the OFF form's $(echo $fields | wc -w)"
fi
due_on=$(sites "$engine_on" 'den->clx_due[[:space:]]*(=|\|=)[^=]')
last_on=$(sites "$engine_on" 'den->clx_last[[:space:]]*(=|\|=)[^=]')
work_on=$(sites "$engine_on" 'den->clx_work[[:space:]]*(=|\|=)[^=]')
if [ "$work_on" = "den_collide den_fold " ] && [ "$due_on" = "den_fold den_take_merge_body " ] && [ "$last_on" = "den_fold den_take_merge_body " ]; then
    pass "R0541 ON (14): the accumulators' writers are the base's, the merge's clear moved into den_take_merge_body - the collision lock's third critical section, called by am_denise_take_merge (which takes the lock) and am_denise_take_merge_locked (ADR-0080 D5.1 (iii))"
else
    fail "R0541 ON (14): clx_work [$work_on] clx_due [$due_on] clx_last [$last_on] (want den_collide den_fold / den_fold den_take_merge_body twice)"
fi
bad_on=""
# the file list: git's, or - in a scratch copy that is not a work tree (R0526's mutate_denise_record.sh JN2 runs this script on one) - the
# same four patterns by find, sorted as git sorts; the OFF rule (18) above passes vacuously there, this ON rule requires its two sites
on_files=$(git ls-files 'src/*.c' 'src/*.h' 'include/*.h' 'tools/*.c' 2>/dev/null)
[ -n "$on_files" ] || on_files=$( { find src -type f \( -name '*.c' -o -name '*.h' \); find include -type f -name '*.h'; find tools -type f -name '*.c'; } 2>/dev/null | LC_ALL=C sort)
for f in $on_files; do
    [ "$f" = "$DEN" ] && continue
    c=$(strip_on "$f" | grep -cE '(denise(\.|->)|(^|[^a-zA-Z_])den->)[a-z_0-9]+(\[[^]]*\])*[[:space:]]*(=|\|=|&=|\+=|-=)[^=]')
    [ "$c" -ne 0 ] && bad_on="$bad_on $f($c)"
done
lm_cores=$(strip_on src/machine/am_cores.c | grep -cE '(^|[^a-zA-Z_])den->lock_me[[:space:]]*=[^=]')
lm_mach=$(strip_on "$MC" | grep -cE 'denise\.lock_me[[:space:]]*=[^=]')
if [ "$bad_on" = " src/machine/am_cores.c(1) src/machine/am_machine.c(1)" ] && [ "$lm_cores" -eq 1 ] && [ "$lm_mach" -eq 1 ]; then
    # [Annotated by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D1 and D16:
    # the worker's lock_me assignment is now in am_cores_worker_step, the one record am_cores_worker_run loops over; the rule (one assignment
    # in am_cores.c) is unchanged and passes unchanged; only this message names the function.]
    pass "R0541 ON (18): outside am_denise.c exactly two assignments of an am_denise_t field, both lock_me - the holder the worker names before it replays (am_cores_worker_step, R0542: the loop body of am_cores_worker_run) and core 0's after the P -> S drain (am_machine_cores_set_class, AM_CORES_SWITCH): ADR-0080 D5.2"
else
    fail "R0541 ON (18): am_denise_t fields assigned outside am_denise.c:${bad_on:- none} (want am_cores.c(1) am_machine.c(1), both lock_me: $lm_cores, $lm_mach)"
fi

exit $FAIL
