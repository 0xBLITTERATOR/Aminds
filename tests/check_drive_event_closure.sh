#!/usr/bin/env bash
#
# check_drive_event_closure.sh
#
# R0467 - THE DRIVE'S EVENT CLOSURE (ADR-0061 Amendment A1, RATIFIED
# 2026-09-17; Gate 1 specification
# releases/R0467_Drive_Tick_Cost/specs/drive_tick_cost.md Sec 9.4).
#
# WHAT THIS GUARDS, and why no running machine can do it instead.
#
# R0467 stops calling the drive on every colour clock. The drive is now
# told about CIA-B's port B pins only at the discrete events that can
# move them, and the whole correctness of that rests on ONE claim -
# E-DT1, the CLOSURE:
#
#   PB0-PB3 (DSKSTEP*, DSKDIREC, DSKSIDE, DSKSEL0*) can change ONLY
#   through three paths: a CIA-B PRB write, a CIA-B DDRB write, and the
#   CIA reset taken at the RESET instruction. PB7 (DSKMOTOR*) can also
#   move through the PBON timer paths (node0135), which is exactly why
#   PB7 is never read from `prev_pins` and is always read LIVE at the
#   SEL0*-falling latch (CONV-DT1).
#   [R0584 (ADR-0061 A4.3 (b), RATIFIED by Francesco 2026-12-10, "a: ratifico A4 (Recommended)"): "never read from prev_pins" is about the
#   CURRENT level of PB7, still read live from the pins at the latch; the latch's OR also reads the level PB7 HAD at the previous event, the
#   stored one (R-DM-MTR-PREV). Annotation only: none of the seven clauses below counts PB7 reads, and none changes.]
#
#   [R0570 (ADR-0091 D4.6 and its Amends row ADR-0061 A3, RATIFIED by
#   Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; D-PBON (b), "b:
#   confermo la convenzione (Recommended)"; review C2-7), as amended:
#   PB0-PB5 (PB4-PB6 are SEL1*-SEL3*) move ONLY through those three paths
#   (P1-P3), so a drive's select is licensed from `prev_pins` for PB0-PB5;
#   PB6 (SEL3*) can also move through the timer-A PBON paths (P7a-P7d),
#   NOT events by convention [CONV] (R-XD-PBON), and is read LIVE at DF3's
#   own word boundaries; PB7 is read live at the latch, as before. Clauses
#   (6) and (7) below pin the two new places.]
#
# That claim is a property of WHERE CODE SITS, not of what the machine
# does. No test that runs the model can assert it: a second writer of
# `prb`, or a second caller of `am_cia_write`, would be silent,
# plausible and wrong - the drive would simply stop being told about an
# edge, and the failure would surface much later as a lost step pulse
# or a written run that ended at the wrong colour clock.
#
# It is checked here in the counted-set idiom of
# tests/check_disk_sense_structure.sh and tests/check_bus_discipline.sh
# check (4): comments stripped before every grep, a missing stripper
# failing loudly, and the blind spots named rather than hidden.
#
# THE FIVE CLAUSES:
#
#   (1) `prb` and `ddrb` are ASSIGNED only in src/machine/am_cia.c.
#       Any other writer could move a drive pin with no event raised.
#
#   (2) `port_b_input` is ASSIGNED only in am_cia_init, and has no
#       setter. It is the constant $FF pull-up level the pins read
#       through DDRB's input bits; a setter would make it a third,
#       unhooked way to move all five pins (path P8).
#
#   (3) `am_cia_write(` is CALLED from src/ inside EXACTLY ONE
#       enclosing function, src/machine/am_memory.c's timed_byte_write
#       - which is hook site A. A second calling function would be a
#       PRB/DDRB write with no event.
#       [R0561 / ADR-0022 Amendment A1 D4, RATIFIED by Francesco 2026-11-15
#       ("R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"; his Q2 a: the payment of
#       the CIAs' deferred E ticks is the chipset's): the 68000's CIA writes
#       now reach am_cia_write through am_chipset_cia_write, so the one path
#       is a CHAIN of two links, each checked as exactly one enclosing
#       function: am_cia_write( is called only inside src/machine/
#       am_chipset.c's am_chipset_cia_write, and am_chipset_cia_write( only
#       inside src/machine/am_memory.c's timed_byte_write, hook site A, which
#       raises the drive's pin event after the entry returns. The closure
#       E-DT1 states is unchanged; the clause is amended where it lives
#       because a ratified rule moved the call. Was: am_cia_write( inside
#       timed_byte_write alone.]
#
#   (4) `am_cia_reset(` is CALLED from src/ inside EXACTLY ONE
#       enclosing function, src/machine/am_chipset.c's
#       am_chipset_reset - which is what makes P3 the only reset path,
#       and hook site B sufficient for it.
#
#   (5) `am_bus_drive_pins_event(` is referenced in src/ from EXACTLY
#       TWO sites, in src/machine/am_memory.c and src/machine/
#       am_machine.c - so neither hook can be deleted silently, and a
#       third cannot appear unnoticed.
#
# ONE ENCLOSING FUNCTION, NOT ONE TEXTUAL REFERENCE (Gate 2, condition
# C4). Revision 1 of the specification wrote clauses (3) and (4) as
# "referenced from exactly one site". `am_cia_reset(` appears SEVEN
# times in src/ - two real calls (am_chipset.c, for CIA-A and CIA-B)
# and five in comments - so that clause WOULD HAVE FAILED ON THE
# UNMUTATED TREE. A guard that fails green gets relaxed under
# pressure, which is how a structure check dies. The invariant the
# closure actually needs is one enclosing FUNCTION: two calls to
# am_cia_reset inside am_chipset_reset are one reset path, which is
# exactly what P3 claims.
#
# SCOPE: every .c and .h under src/ AND include/. The second tree is
# scanned deliberately: include/aminds/ holds `static inline`
# functions compiled into every translation unit that includes them,
# so a writer or a caller placed in one is exactly the site the
# closure forbids, and a src/-only scan would not see it. Declarations
# and definitions are excluded before counting - a line beginning at
# column 0 with a return type and the function's name is the prototype
# or the definition's head, not a call site. tests/ is out of scope: a
# test may legitimately drive a CIA directly.
#
# NAMED BLIND SPOTS (recorded, not hidden) - the four
# check_disk_sense_structure.sh carries, plus one of this check's own:
#   - a write through a pointer to the field
#     (`uint8_t *p = &cia->prb; *p = 0;`);
#   - a memcpy/memset over a whole am_cia_t or am_chipset_t (which is
#     also how am_cia_init itself works, inside am_cia.c);
#   - a call through a macro defined outside the scanned trees;
#   - a call through a FUNCTION POINTER, which no name-based grep can
#     match. None exists in src/machine today; ADR-0061 A1's Gate 2
#     review swept for whole-struct copies specifically and found none.
#
# If the stripper produces nothing for any file in scope the check
# FAILS LOUDLY rather than passing on unstripped or missing text
# (R0387's rule).

set -u
FAIL=0
STRIP_CC="${CC:-cc}"
US=$'\x1f'

echo "R0467 drive event-closure structural check (ADR-0061 A1, E-DT1)"

files=$(find src include -type f \( -name '*.c' -o -name '*.h' \) 2>/dev/null | LC_ALL=C sort)
if [ -z "$files" ]; then
    echo "  [FAIL] no .c/.h files found under src/ and include/ - run from the"
    echo "         repository root (verify does); the check cannot run"
    exit 1
fi

# One stream for the whole scope: FILE <US> ENCLOSING-FUNCTION <US> CODE.
# The enclosing function is the last column-0 line with a '(' seen before
# the line - check_disk_sense_structure.sh's own attribution rule.
stream=""
nfiles=0
for f in $files; do
    code=$("$STRIP_CC" -x c -fpreprocessed -dD -E "$f" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $f with"
        echo "         '$STRIP_CC -x c -fpreprocessed -dD -E' - the check cannot run,"
        echo "         and is reported as failed rather than silently skipped"
        exit 1
    fi
    stream+=$(printf '%s\n' "$code" | awk -v F="$f" -v US="$US" '
        /^[A-Za-z_].*\(/ {
            h = $0; sub(/\(.*/, "", h)
            n = split(h, a, /[^A-Za-z0-9_]+/)
            fn = (a[n] != "") ? a[n] : a[n - 1]
        }
        { print F US fn US $0 }')
    stream+=$'\n'
    nfiles=$((nfiles + 1))
done

# assigns NAME - every line that ASSIGNS NAME, as FILE <US> FN.
# "Assigned" is every C assignment operator (=, the ten compound forms)
# and ++/-- in either position (C17 6.5.2.4/6.5.3.1 define them as
# assignments) - check_disk_sense_structure.sh's own spelling.
assigns() {
    printf '%s\n' "$stream" | awk -F"$US" -v N="$1" -v US="$US" '
        {
            code = $3
            post = "(^|[^A-Za-z0-9_])" N "[ \t]*(=([^=]|$)|[-+*/%&|^]=|<<=|>>=|[+][+]|--)"
            pre = "([+][+]|--)[ \t]*([A-Za-z_][A-Za-z0-9_]*[ \t]*(->|[.])[ \t]*)*" N "([^A-Za-z0-9_]|$)"
            if (code ~ post || code ~ pre) print $1 US $2
        }'
}

# refs NAME - every NON-DECLARATION line mentioning NAME as an
# identifier, as FILE <US> FN <US> OCCURRENCES.
refs() {
    printf '%s\n' "$stream" | awk -F"$US" -v N="$1" -v US="$US" '
        {
            code = $3
            id = "(^|[^A-Za-z0-9_])" N "([^A-Za-z0-9_]|$)"
            if (code !~ id) next
            decl = "^((static|extern|inline)[ \t]+)*(const[ \t]+)?(am_status_t|int|uint8_t|uint16_t|uint64_t|void)[ \t]+[*]*" N "[ \t]*\\("
            if (code ~ decl) next
            t = code; k = 0
            while (match(t, N)) {
                pre = (RSTART > 1) ? substr(t, RSTART - 1, 1) : ""
                post = substr(t, RSTART + RLENGTH, 1)
                if (pre !~ /[A-Za-z0-9_]/ && post !~ /[A-Za-z0-9_]/) k++
                t = substr(t, RSTART + RLENGTH)
            }
            print $1 US $2 US k
        }'
}

# --- (1) prb and ddrb: assigned only inside am_cia.c -------------------
for field in prb ddrb; do
    w=$(assigns "$field")
    nw=$(printf '%s' "$w" | grep -c . || true)
    outside=$(printf '%s\n' "$w" | awk -F"$US" -v F=src/machine/am_cia.c \
        'NF && $1 != F { print "           " $1 " in " $2 "()" }')
    inside=$(printf '%s\n' "$w" | awk -F"$US" -v F=src/machine/am_cia.c \
        'NF && $1 == F { print $2 }' | sort -u | tr '\n' ' ')
    if [ -z "$outside" ] && [ "$nw" -ge 1 ]; then
        echo "  [PASS] \`$field\` is assigned only in src/machine/am_cia.c ($nw assignment(s),"
        echo "         in: $inside) - no module outside the CIA can move a drive pin"
        echo "         without an event being raised (E-DT1, clause 1)"
    else
        if [ "$nw" -lt 1 ]; then
            echo "  [FAIL] no assignment of \`$field\` found at all, not even am_cia.c's own -"
            echo "         the scan is not seeing the code, so a pass would be vacuous"
        else
            echo "  [FAIL] \`$field\` is assigned outside src/machine/am_cia.c:"
            printf '%s\n' "$outside"
            echo "         E-DT1: PB0-PB3 move only through a PRB write, a DDRB write and"
            echo "         the CIA reset. A second writer breaks the closure the drive's"
            echo "         whole event model rests on"
        fi
        FAIL=1
    fi
done

# --- (2) port_b_input: assigned only in am_cia_init, no setter ---------
w=$(assigns port_b_input)
nw=$(printf '%s' "$w" | grep -c . || true)
bad=$(printf '%s\n' "$w" | awk -F"$US" -v F=src/machine/am_cia.c -v FN=am_cia_init \
    'NF && ($1 != F || $2 != FN) { print "           " $1 " in " $2 "()" }')
if [ -z "$bad" ] && [ "$nw" -ge 1 ]; then
    echo "  [PASS] \`port_b_input\` is assigned only in am_cia_init ($nw assignment) and has"
    echo "         no setter anywhere in src/ or include/ - the pull-up level the pins read"
    echo "         through DDRB's input bits is a constant, not a third way to move them"
    echo "         (E-DT1, clause 2; path P8)"
else
    if [ "$nw" -lt 1 ]; then
        echo "  [FAIL] no assignment of \`port_b_input\` found at all - the scan is not"
        echo "         seeing am_cia_init's own, so a pass would be vacuous"
    else
        echo "  [FAIL] \`port_b_input\` is assigned outside am_cia_init:"
        printf '%s\n' "$bad"
        echo "         E-DT1 path P8: it is a constant with no setter. A writer makes it"
        echo "         an unhooked path that can move all five drive pins"
    fi
    FAIL=1
fi

# --- (3) am_cia_write and (4) am_cia_reset: ONE enclosing function -----
#
# COUNTED BY ENCLOSING FUNCTION, NOT BY REFERENCE (condition C4).
check_one_function() {
    name="$1"; want_file="$2"; want_fn="$3"; clause="$4"; why="$5"
    r=$(refs "$name")
    sites=$(printf '%s\n' "$r" | awk -F"$US" -v US="$US" 'NF { print $1 US $2 }' | sort -u)
    nsites=$(printf '%s' "$sites" | grep -c . || true)
    ncalls=$(printf '%s\n' "$r" | awk -F"$US" 'NF { s += $3 } END { print s + 0 }')
    listed=$(printf '%s\n' "$sites" | awk -F"$US" 'NF { print "           " $1 " in " $2 "()" }')
    wrong=$(printf '%s\n' "$sites" \
        | awk -F"$US" -v F="$want_file" -v FN="$want_fn" 'NF && ($1 != F || $2 != FN) { print $1 }')
    if [ "$nsites" -eq 1 ] && [ -z "$wrong" ] && [ "$ncalls" -ge 1 ]; then
        echo "  [PASS] \`$name\` is called from src/ inside EXACTLY ONE enclosing function,"
        echo "         $want_fn ($ncalls call(s) in it) - $why"
        echo "         (E-DT1, clause $clause; counted by enclosing FUNCTION, not by"
        echo "         reference - comments are stripped and the definition and the"
        echo "         prototype are excluded)"
    else
        echo "  [FAIL] \`$name\` is called from $nsites enclosing function(s), not exactly"
        echo "         one ($want_file's $want_fn):"
        printf '%s\n' "$listed"
        [ "$ncalls" -lt 1 ] && echo "           (no call at all - the scan is not seeing the code)"
        echo "         E-DT1: a second calling function is a path that moves CIA-B's port B"
        echo "         with no drive event raised"
        FAIL=1
    fi
}

check_one_function am_cia_write src/machine/am_chipset.c am_chipset_cia_write 3 \
    "the chipset's entry, which pays the CIAs' deferred E ticks first (R0561, ADR-0022 A1 D4); its own one caller follows"
check_one_function am_chipset_cia_write src/machine/am_memory.c timed_byte_write 3 \
    "hook site A raises the drive's pin event right there, after the write"
check_one_function am_cia_reset src/machine/am_chipset.c am_chipset_reset 4 \
    "which is what makes P3 the only reset path, and hook site B sufficient for it"

# --- (5) am_bus_drive_pins_event: exactly TWO hook sites ---------------
r=$(refs am_bus_drive_pins_event)
sites=$(printf '%s\n' "$r" | awk -F"$US" -v US="$US" 'NF { print $1 US $2 }' | sort -u)
nsites=$(printf '%s' "$sites" | grep -c . || true)
listed=$(printf '%s\n' "$sites" | awk -F"$US" 'NF { print "           " $1 " in " $2 "()" }')
files_seen=$(printf '%s\n' "$sites" | awk -F"$US" 'NF { print $1 }' | sort -u | tr '\n' ' ')
if [ "$nsites" -eq 2 ] \
        && printf '%s' "$files_seen" | grep -q 'src/machine/am_machine.c' \
        && printf '%s' "$files_seen" | grep -q 'src/machine/am_memory.c'; then
    echo "  [PASS] \`am_bus_drive_pins_event\` is referenced from EXACTLY TWO sites in src/,"
    echo "         one in src/machine/am_memory.c (site A, the CIA-B PRB/DDRB write) and"
    echo "         one in src/machine/am_machine.c (site B, the CIA reset at the RESET"
    echo "         instruction) - neither hook can be deleted silently, and a third"
    echo "         cannot appear unnoticed (E-DT1, clause 5)"
else
    echo "  [FAIL] \`am_bus_drive_pins_event\` is referenced from $nsites site(s) in src/,"
    echo "         not exactly two (am_memory.c and am_machine.c):"
    printf '%s\n' "$listed"
    echo "         SITE B IS NOT OPTIONAL: the CIA reset moves all five pins to their"
    echo "         pull-ups with NO PRB or DDRB write (node0153), so a memory-side hook"
    echo "         alone would miss it and D5.2's run end on SEL0* rising would fire late"
    FAIL=1
fi

# --- (6) R0570 (spec 5.5b.4): DF3's live select at its boundary; pbon_sel3's one writer -----
#
# Only in a tree that has the XD build's merged word (bus->drv_next). (a) In
# enter_one_cck, inside the unit loop, the select of unit 3 is read LIVE
# through am_chipset_disk_drive_pins, once, and passed as the boundary's
# live_sel; (b) `pbon_sel3` is ASSIGNED only in am_bus.c's
# am_bus_drive_cra_pbon; (c) am_bus_drive_cra_pbon( is called from src/ at
# exactly ONE site, am_memory.c's timed_byte_write (hook site A, a CIA-B CRA
# write with PBON set).
if printf '%s\n' "$stream" | grep -q 'bus->drv_next'; then
    eoc=$(printf '%s\n' "$stream" | awk -F"$US" '$1 == "src/machine/am_bus.c" && $2 == "enter_one_cck" { print $3 }')
    n_live=$(printf '%s\n' "$eoc" | grep -cE 'live = \(\(am_chipset_disk_drive_pins\(bus->chipset\) & am_drive_select_bit\(d\)\) == 0u\) \? 1 : 0;' || true)
    n_u3=$(printf '%s\n' "$eoc" | grep -cE 'if \(u == 3u\) \{' || true)
    n_pass=$(printf '%s\n' "$eoc" | grep -cE 'am_drive_word_boundary_ex\(d, bus->chipset, now, deliver, live\);' || true)
    n_pins=$(printf '%s\n' "$eoc" | grep -cE 'am_chipset_disk_drive_pins\(' || true)
    w=$(assigns pbon_sel3)
    wbad=$(printf '%s\n' "$w" | awk -F"$US" 'NF && ($1 != "src/machine/am_bus.c" || $2 != "am_bus_drive_cra_pbon") { print "           " $1 " in " $2 "()" }')
    nw=$(printf '%s' "$w" | grep -c . || true)
    r=$(refs am_bus_drive_cra_pbon)
    sites=$(printf '%s\n' "$r" | awk -F"$US" -v US="$US" 'NF { print $1 US $2 }' | sort -u)
    nsites=$(printf '%s' "$sites" | grep -c . || true)
    swrong=$(printf '%s\n' "$sites" | awk -F"$US" 'NF && ($1 != "src/machine/am_memory.c" || $2 != "timed_byte_write") { print $1 }')
    if [ "$n_live" -eq 1 ] && [ "$n_u3" -eq 1 ] && [ "$n_pass" -eq 1 ] && [ "$n_pins" -eq 1 ] && [ "$nw" -ge 1 ] && [ -z "$wbad" ] \
            && [ "$nsites" -eq 1 ] && [ -z "$swrong" ]; then
        echo "  [PASS] (6) R0570: DF3's SEL3* is read LIVE once in enter_one_cck's unit loop (unit 3 only) and"
        echo "         passed as the boundary's live_sel; pbon_sel3 is assigned only in am_bus_drive_cra_pbon"
        echo "         ($nw assignment(s)), whose one caller is am_memory.c's timed_byte_write (hook site A)"
        echo "         (ADR-0091 D4.6, D-PBON (b): a timer-made SEL3* edge is not an event)"
    else
        echo "  [FAIL] (6) R0570: the live SEL3* read in enter_one_cck: read $n_live, unit-3 guard $n_u3, passed"
        echo "         $n_pass, pins reads $n_pins (want 1 each); pbon_sel3 writers outside am_bus_drive_cra_pbon:"
        printf '%s\n' "${wbad:-           none}"
        echo "         am_bus_drive_cra_pbon call sites: $nsites (want 1, am_memory.c's timed_byte_write) $swrong"
        FAIL=1
    fi

    # --- (7) R0570 (spec 6.2): every writer of a drive's schedule is followed by the merged word's recompute -----
    #
    # (a) next_boundary_cck is ASSIGNED in src/ only in am_drive.c, in the
    # drive's own entries (am_drive_init, am_drive_reset, am_drive_dresb,
    # am_drive_pins_event, the word boundary); (b) every call of
    # am_drive_pins_event / am_drive_reset / am_drive_dresb in am_bus.c sits in
    # a function that then calls bus_drv_recompute (am_bus_drive_pins_event,
    # am_bus_drive_units_reset, am_bus_drive_units_dresb), and the boundary's
    # call sits in enter_one_cck before its bus_drv_recompute; (c) the machine's
    # insert and eject with a unit end with am_bus_drive_recompute.
    w=$(assigns next_boundary_cck)
    nbad=$(printf '%s\n' "$w" | awk -F"$US" 'NF && !($1 == "src/machine/am_drive.c" && ($2 == "am_drive_init" || $2 == "am_drive_reset" || $2 == "am_drive_dresb" || $2 == "am_drive_pins_event" || $2 == "am_drive_word_boundary" || $2 == "am_drive_word_boundary_ex")) { print "           " $1 " in " $2 "()" }')
    rbad=""
    for fn in am_bus_drive_pins_event am_bus_drive_units_reset am_bus_drive_units_dresb enter_one_cck; do
        body=$(printf '%s\n' "$stream" | awk -F"$US" -v F="$fn" '$1 == "src/machine/am_bus.c" && $2 == F { print $3 }')
        # the FIRST drive call against the LAST recompute: the default (#else) bodies of the same name follow the XD ones in the text
        lc=$(printf '%s\n' "$body" | grep -nE 'am_drive_(pins_event|reset|dresb|word_boundary_ex)\(' | head -1 | cut -d: -f1)
        lr=$(printf '%s\n' "$body" | grep -nE 'bus_drv_recompute\(bus\)' | tail -1 | cut -d: -f1)
        if [ -z "$lc" ] || [ -z "$lr" ] || [ "$lc" -ge "$lr" ]; then rbad="$rbad $fn"; fi
    done
    for fn in am_machine_disk_insert_unit am_machine_disk_eject_unit; do
        body=$(printf '%s\n' "$stream" | awk -F"$US" -v F="$fn" '$1 == "src/machine/am_machine.c" && $2 == F { print $3 }')
        printf '%s\n' "$body" | grep -qE 'return am_bus_drive_recompute\(&machine->bus\);' || rbad="$rbad $fn"
    done
    if [ -z "$nbad" ] && [ -z "$rbad" ]; then
        echo "  [PASS] (7) R0570: next_boundary_cck is assigned only in am_drive.c's own entries; every"
        echo "         bus entry that calls a drive entry able to move a schedule ends with the merged word's"
        echo "         recompute, and so do the machine's insert and eject with a unit (ADR-0091 D4.7)"
    else
        echo "  [FAIL] (7) R0570: next_boundary_cck assigned outside the drive's entries:"
        printf '%s\n' "${nbad:-           none}"
        echo "         functions without a recompute after their drive call:${rbad:- none}"
        FAIL=1
    fi
fi

if [ "$FAIL" -eq 0 ]; then
    echo "  scanned $nfiles files under src/ and include/, comments stripped"
fi
exit $FAIL
