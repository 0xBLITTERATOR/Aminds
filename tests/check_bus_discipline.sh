#!/usr/bin/env bash
#
# check_bus_discipline.sh
#
# Static architectural checks for R0352 - Machine Timing: The Timed Bus
# Path. They discharge the structural confirmations ADR-0013 left owed
# and ADR-0015 Decision 13 scheduled as Gate obligations.
#
# Both facts below are trivially true today. That is exactly why they
# are checked by a script: a fact that is easy to keep true is also easy
# to break silently, and neither of these has any other guard. This
# exists in the same spirit, and beside, check_no_dynamic_allocation.sh
# - the project owner (Roadmap Sec 3) cannot be expected to catch a
# regression by reading C code.
#
# R0410 (ADR-0026) adds a THIRD check, and unlike the first two it
# guards a property that only just became BREAKABLE. Until R0410 the
# call chain Memory -> Bus -> Chipset -> Memory could not form at all;
# the bitplane fetch engine makes it form on every fetch, and it is safe
# only because the chipset's last edge lands in the UNTIMED storage
# sextet, which cannot re-enter the bus. One timed accessor or one
# am_bus_* call inside a participant translation unit would turn a
# terminating chain into an unbounded one. The two headers' wording
# changed from "impossible" to "terminates" in the same release; this
# check is what makes the new word true.

# R0416 (ADR-0031) adds a FOURTH check, and like the third it guards a
# property on the day it becomes breakable - but this time the property
# is one the COMPILER used to hold. ADR-0026 Decision 4 typed the
# chipset's threaded storage view `const`, so "no participant writes
# storage" was a type fact. The disk controller is the model's first
# memory-WRITING DMA channel, the view is non-const from this release
# on, and the fact survives only as a discipline. Check (4) is that
# discipline's whole enforcement.

# R0462 (ADR-0061 D4.4) adds a THIRD PARTICIPANT TRANSLATION UNIT to
# checks (2) and (3): src/machine/am_drive.c, the internal floppy drive,
# which enter_one_cck enters after the chipset - since R0467 (ADR-0061
# Amendment A1) at a colour clock the drive SCHEDULES ITSELF rather than
# once per colour clock. That changes WHEN it is entered and nothing
# else, so these two participant lists are UNCHANGED: am_drive.c is still
# called from enter_one_cck, and still calls no am_bus_* or am_cia_*
# function and dereferences no am_chipset_t field. The
# lists are explicit precisely so this is a deliberate act - the moment
# to ask what a new participant may reach. The drive may reach memory
# through nothing at all (it moves no words itself; the controller's DMA
# slots do), and it reaches the chip side only through five named
# chipset entries, so both checks hold for it as written.

# R0451 (ADR-0024 Amendment A1, A1.2.2) adds a SEVENTH entry to the
# timed path - am_memory_iack_cycle, the autovectored interrupt
# acknowledge - and teaches this script to SEE it. Before that change
# the script passed only because it could not see the function, which is
# a blind spot, not compliance. Check (3)'s pattern learns the name, and
# check (7) confines its calls within src/machine/ to am_cpu.c.

set -u
FAIL=0
CHECK4_FAIL=0
CHECK5_FAIL=0
CHECK6_FAIL=0
CHECK7_FAIL=0

echo "=== Checking bus-path structural discipline (ADR-0015 Decision 13) ==="

# (1) ADR-0015 Decision 13(i) - the timed-path guarantee's second half,
#     as AMENDED by ADR-0035 (the prefetch model) for the opcode fetch.
#
# Every CPU OPERAND access must be a TIMED one. The untimed storage
# sextet (am_memory_storage_*) exists for DMA participants, test seeding
# and observation; if am_cpu.c called it for an access, that access would
# consume no bus slot and no machine time, and the instruction would
# silently cost less than its documented n with nothing to say so. That
# remains forbidden.
#
# ADR-0035 AMENDS D13(i) for ONE access, the OPCODE fetch: the prefetch
# model reads the opcode VALUE with am_memory_prefetch_read16 (untimed,
# but overlay-aware) and places the fetch's OWN bus/slot cost separately
# as the tail fetch-ahead (a timed am_memory_read16). So the opcode's bus
# time IS charged - just at the tail, not at consume. am_memory_prefetch_
# read16 is therefore PERMITTED in am_cpu.c; am_memory_storage_* is not.
# [R0586 / ADR-0035 Amendment A1, Text 4 as EXTENDED 2026-12-12 by his
# answer "a: permetto quella sola chiamata (Recommended)"
# (releases/R0586_CPU_Prefetch_Queue/docs/gate3/risposte_stop.txt).
# R0586: was "grep -n 'am_memory_storage_' src/machine/am_cpu.c" with no
# exception, CC-51. The prefetch queue's pq_peek asks the untimed storage
# word read whether an address is storage (chip RAM, slow RAM, ROM) before
# it holds the word there; only the STATUS is used, never the value, so
# no operand access becomes untimed. That ONE call is allowed, and only
# while pq_peek is, byte for byte, the ratified function pinned below: its
# signature, its body and its closing brace. Any other line naming
# am_memory_storage_ in am_cpu.c - another call, another accessor of the
# sextet, the same line anywhere else, a second copy inside pq_peek, a
# mention in a comment, or the allowed line in a pq_peek whose body has
# changed (for instance to use the value) - still FAILS. Both trees are
# checked: the Reference's am_cpu.c carries the same text (the twelfth
# correction). releases/R0586_CPU_Prefetch_Queue/tests/host/
# check_bus_discipline_r0586.sh proves the allowance by fail-first and
# mutation.]
R0586_PQ_PEEK='static int pq_peek(const am_memory_t *memory, uint32_t address, uint16_t *out_word)
{
    uint16_t unused;

    if ((address & 1u) != 0u || am_memory_storage_read16(memory, address, &unused) != AM_OK) {
        return 0;
    }
    return am_memory_prefetch_read16(memory, address, out_word) == AM_OK;
}'
CHECK1_BAD=0
for f in src/machine/am_cpu.c reference/src/machine/am_cpu.c; do
    [ -f "$f" ] || continue
    BADLINES=$(PQ="${R0586_PQ_PEEK}" awk '
        BEGIN { n = split(ENVIRON["PQ"], want, "\n"); sig = want[1] }
        $0 == sig && k == 0 { k = 1; start = NR; body[1] = $0; next }
        k >= 1 && k < n { k++; body[k] = $0; if ($0 ~ /am_memory_storage_/) { cand[NR] = $0 } ; if (k == n) { done = 1 } ; next }
        /am_memory_storage_/ { print NR ": " $0 }
        END {
            same = done
            for (i = 1; i <= n && same; i++) { if (body[i] != want[i]) { same = 0 } }
            for (r in cand) {
                if (!same) { print r ": " cand[r] "   (pq_peek is not the pinned text)" }
            }
        }' "$f")
    ALLOWED=$(grep -c 'am_memory_storage_' "$f")
    if [ -n "${BADLINES}" ]; then
        printf '%s\n' "${BADLINES}" | sed "s|^|$f:|"
        CHECK1_BAD=1
    elif [ "${ALLOWED}" -gt 1 ]; then
        grep -n 'am_memory_storage_' "$f" | sed "s|^|$f:|"
        CHECK1_BAD=1
    fi
done
if [ "${CHECK1_BAD}" -ne 0 ]; then
    echo "  [FAIL] am_cpu.c calls the UNTIMED storage path (see matches above) - every CPU"
    echo "         operand access must go through the timed accessors (ADR-0015 Decision 13(i));"
    echo "         the one allowed call is pq_peek's status-only class probe, in the pinned"
    echo "         pq_peek text only (ADR-0035 A1, Text 4 as extended 2026-12-12)"
    FAIL=1
else
    echo "  [PASS] am_cpu.c, in both trees, names am_memory_storage_* only in pq_peek's"
    echo "         status-only class probe, pq_peek byte-identical to its pinned text"
    echo "         (ADR-0035 A1, Text 4 as extended 2026-12-12); every operand access is a"
    echo "         timed bus cycle; the opcode consume, extension word 1 and the held-word"
    echo "         snapshots read their VALUE with am_memory_prefetch_read16, whose bus cost"
    echo "         is the tail fetch-ahead and the unchanged timed reads (ADR-0035 and its A1)"
fi

# (2) ADR-0013 Decision 5's structural confirmation, traced in code.
#
# No participant reachable from the per-CCK catch-up loop may have any
# path to am_cpu_t. That is what lets `pc` remain the architectural PC
# at every machine-observable boundary without any new CPU state: under
# the atomic-handler execution model no participant can observe the CPU
# between two accesses of the same instruction, and this check is why
# that stays true as participants become real.
# R0406 extends this to EVERY participant translation unit. Until now the
# chipset was one file, so one grep covered it; ADR-0022 gives the chipset
# real device state in a second TU (am_cia.c), which the file-scoped grep
# would have let escape silently. The list is explicit rather than a
# wildcard: a new participant file must be ADDED here deliberately, which
# is the moment to think about whether it may reach the CPU.
for participant_tu in src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_drive.c src/machine/am_denise.c src/machine/am_paula.c src/machine/am_den_neon.S src/machine/am_pa_neon.S src/machine/am_den_neon_layout.h src/machine/am_pa_neon_layout.h src/machine/am_pa_coef.h; do   # R0518: Denise's process (ADR-0066 D5: the replay reaches only am_denise_t and the record); R0519: Paula's output (ADR-0067 D5); R0583 (ADR-0094 Amends row 14): Denise's and Paula's second units (the NEON kernels) and their private headers, named here deliberately
    if grep -n 'am_cpu' "$participant_tu"; then
        echo "  [FAIL] $participant_tu references the CPU (see matches above) - a clocked"
        echo "         participant must have no path to am_cpu_t (ADR-0013 Decision 5)"
        FAIL=1
    else
        echo "  [PASS] $participant_tu contains zero references to am_cpu - the catch-up"
        echo "         loop's participants cannot reach CPU state"
    fi
done

# (3) ADR-0026's guard on the "terminates" downgrade.
#
# A PARTICIPANT TRANSLATION UNIT may reach memory through the UNTIMED
# storage sextet and through nothing else. Two things are therefore
# forbidden in code: any TIMED accessor (am_memory_read8/16/32,
# am_memory_write8/16/32), which would ask the bus for a slot the
# arbiter has already granted and charge the same cycle twice; and any
# am_bus_* call at all, which is the edge that would close the loop.
#
# R0451 (ADR-0024 A1.2.2): the pattern also names am_memory_iack_cycle,
# the seventh timed entry. It issues a timed bus cycle exactly as the six
# accessors do, so a participant calling it would re-enter the bus in the
# same way - and until this release the grep below could not see it.
#
# COMMENTS ARE STRIPPED BEFORE THE GREP, and that is not fastidiousness:
# am_chipset.c's own prose names am_bus_reset four times while
# explaining why the chipset does NOT reset the bus's fields, and
# am_memory_read16 appears in explanations too. A check that fired on
# documentation would be deleted within a release. `cc -fpreprocessed
# -dD -E` removes comments and leaves directives and code alone; if the
# stripper is unavailable the check FAILS LOUDLY rather than passing on
# unstripped text, because a guard that silently degrades is worse than
# none (R0387's rule).
#
# The list is explicit for the same reason check (2)'s is: a new
# participant file must be ADDED here deliberately, which is the moment
# to think about what it may reach.
STRIP_CC="${CC:-cc}"
for participant_tu in src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_drive.c src/machine/am_denise.c src/machine/am_paula.c src/machine/am_den_neon.S src/machine/am_pa_neon.S src/machine/am_den_neon_layout.h src/machine/am_pa_neon_layout.h src/machine/am_pa_coef.h; do   # R0519: Paula's output (ADR-0067 D5); R0583 (ADR-0094 Amends row 14): the kernels and their headers (the stripper reads a .S's C comments and // lines as C's)
    code=$("$STRIP_CC" -fpreprocessed -dD -E "$participant_tu" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $participant_tu with"
        echo "         '$STRIP_CC -fpreprocessed -dD -E' - the check cannot run, and"
        echo "         is reported as failed rather than silently skipped"
        FAIL=1
        continue
    fi
    if printf '%s\n' "$code" \
            | grep -nE 'am_memory_(read|write)(8|16|32)[[:space:]]*\(|am_memory_iack_cycle[[:space:]]*\(|am_bus_[a-z_]+[[:space:]]*\('; then
        echo "  [FAIL] $participant_tu contains a CODE call to a timed memory accessor"
        echo "         (the six, or am_memory_iack_cycle) or to am_bus_* (see matches"
        echo "         above) - a clocked participant may"
        echo "         use only am_memory_storage_*, which is what makes the"
        echo "         Memory -> Bus -> Chipset -> Memory chain TERMINATE (ADR-0026)"
        FAIL=1
    else
        echo "  [PASS] $participant_tu calls no timed accessor (the six, nor"
        echo "         am_memory_iack_cycle) and no am_bus_* function - the chipset"
        echo "         reaches storage only through the untimed sextet"
    fi
done

# (4) ADR-0031 Decision 9's guard - the READ-ONLY-BY-DISCIPLINE residual.
#
# R0416 retires a TYPE property and keeps it as a DISCIPLINE, so the
# discipline needs a guard on the day it becomes the only thing holding.
# Until this release the chipset's threaded storage view was
# `const struct am_memory *` (ADR-0026 Decision 4), and "no participant
# writes storage" was enforced by the compiler. The disk controller is
# the model's first memory-WRITING DMA channel; the view is now
# non-const across FOURTEEN signatures, and any file in src/machine/
# could call am_memory_storage_write* without the compiler objecting.
#
# WHAT IS FORBIDDEN: a CALL to am_memory_storage_write8/16/32 anywhere
# in src/machine/ except am_chipset.c, which is where ADR-0031 D3 puts
# the one licensed writer. am_bus.c and am_machine.c are inside this
# sweep and that is the point of sweeping the DIRECTORY rather than the
# participant list checks (2) and (3) use (M-19): the fold puts new
# non-const storage views in exactly those two files, and a list would
# have left them unguarded until someone remembered to add them.
#
# am_memory.c IS EXCLUDED, and the exclusion is not a loophole (M-25):
# it is the DEFINING translation unit, and the three occurrences it
# carries are the definitions of the sextet's write half. A guard that
# fired on the definition of the thing it guards would have to be
# deleted or defanged within a release.
#
# COMMENTS ARE STRIPPED and CALL SHAPE is matched, both exactly as
# check (3) does and for its two reasons: am_chipset.h's and
# am_memory.h's prose name these functions while explaining the
# discipline, and this file's own reasoning would otherwise trip it. If
# the stripper is unavailable the check FAILS LOUDLY rather than
# passing on unstripped text (R0387's rule).
for tu in src/machine/*.c; do
    case "$tu" in
        src/machine/am_memory.c) continue ;;   # the defining TU - M-25
        src/machine/am_chipset.c) continue ;;  # the one licensed writer
    esac
    code=$("$STRIP_CC" -fpreprocessed -dD -E "$tu" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $tu with"
        echo "         '$STRIP_CC -fpreprocessed -dD -E' - the check cannot run, and"
        echo "         is reported as failed rather than silently skipped"
        FAIL=1
        CHECK4_FAIL=1
        continue
    fi
    if printf '%s\n' "$code" \
            | grep -nE 'am_memory_storage_write(8|16|32)[[:space:]]*\('; then
        echo "  [FAIL] $tu calls am_memory_storage_write* (see matches above) - after"
        echo "         ADR-0031 Decision 9 the threaded storage view is NON-CONST, and"
        echo "         'only the chipset writes storage' is held by THIS CHECK alone."
        echo "         A second storage-writing participant re-argues D9; it does not"
        echo "         simply appear"
        FAIL=1
        CHECK4_FAIL=1
    fi
done
# Reported on CHECK (4)'s OWN result, never on the script's: a check
# whose PASS line disappears because an unrelated check failed is a
# check nobody can read the output of.
if [ "$CHECK4_FAIL" -eq 0 ]; then
    echo "  [PASS] src/machine/ outside am_chipset.c contains zero CODE calls to"
    echo "         am_memory_storage_write* - the disk channel and the blitter are"
    echo "         still the model's ONLY storage-writing participants, and both"
    echo "         live in am_chipset.c (ADR-0031 D9 as amended by ADR-0036 D5:"
    echo "         'one licensed writer' became 'two licensed writers, both in"
    echo "         am_chipset.c'). This check sweeps by TRANSLATION UNIT, so the"
    echo "         second writer needed no change to its logic - and that is also"
    echo "         why keeping the blitter in am_chipset.c is load-bearing"
fi

# (5) R0436 (ADR-0044 D6, condition C2) - the display-sink OUTWARD edge.
#
# R0436 adds the Platform Output boundary: the bus hands each completed
# scan line to a HAL display sink. The sink is invoked through a FUNCTION
# POINTER (sink->on_line(...)), which a comment-stripped grep cannot
# match by name - so a guard phrased against the call itself would be
# vacuous (ADR-0044 Gate 2 attempt 2, N2/C2). What IS greppable and
# load-bearing is the sink's one DATA SOURCE: am_chipset_display_line,
# the accessor that reads the completed line out of Denise's buffers.
#
# THE PREDICATE: am_chipset_display_line( appears in src/machine/*.c only
# in am_bus.c. That accessor had ZERO src/ callers before this release
# (its only callers were the tests/ suites); the bus call site is its
# ONE licensed src/ caller. A participant TU reaching for the line to
# forward it outward - the §14.3 layer inversion ADR-0044 D2 rejects,
# a participant reaching a HAL sink - would call this accessor, and this
# check fails the moment it does.
#
# COMMENTS ARE STRIPPED and CALL SHAPE is matched, both exactly as checks
# (3) and (4) do and for their two reasons: am_chipset.h/am_bus.c prose
# names the accessor while explaining the discipline, and this file's own
# reasoning would otherwise trip it. If the stripper is unavailable the
# check FAILS LOUDLY rather than passing on unstripped text (R0387).
#
# The DIRECTORY is swept (like check (4), not the participant LIST of
# checks (2)/(3)): the licensed caller is the bus coordinator, and a new
# machine-layer TU that reached the accessor must be caught without
# anyone remembering to add it to a list.
echo ""
echo "=== Checking display-sink boundary discipline (ADR-0044 D6 / C2, as amended by ADR-0066) ==="
# R0518 (ADR-0066 D7, its Amends of ADR-0044 D2): the accessor
# am_chipset_display_line is retired for the new machine. The sink's data
# source is now the row ring, and the predicate is retargeted to it:
#   - am_denise_ring_peek( and am_denise_ring_release( - the ring's two bus-side
#     functions (ADR-0066 Amendment A1, R0526: the pop, whose body released
#     at the read, is removed) - are each called in src/machine/ from
#     am_bus.c alone (am_denise.c defines them); am_denise_ring_pop( is
#     called nowhere in src/machine/ (the order inside am_bus_deliver_rows
#     is check_component_observation.sh's R14 (a), not this check's);
#   - am_bus_deliver_rows( - the call site that hands rows to the sink - is
#     called from am_bus.c and am_machine.c alone (the hpos-0 hook and the
#     barrier);
#   - am_denise_last_row( - the TEST-ONLY peek, which pops nothing and
#     reaches no sink - is called only inside am_machine.c's
#     am_machine_last_row, the test helper am_machine.h declares;
#   - am_chipset_display_line( appears nowhere in src/machine/.
# Same stripping and call-shape discipline as before (R0387).
c5_fn() {  # file pattern -> "fn1 fn2 " of the functions containing it
    "$STRIP_CC" -fpreprocessed -dD -E "$1" 2>/dev/null | grep -v '^# [0-9]' \
        | awk -v pat="$2" '/^[a-zA-Z_].*\(/ { fn=$0; sub(/\(.*/,"",fn); n=split(fn,a,/[ *]+/); fn=a[n] } $0 ~ pat { print fn }' | sort -u | tr '\n' ' '
}
pop_tus=""; peek_ring_tus=""; release_tus=""; deliver_tus=""; peek_tus=""; old_tus=""
for tu in src/machine/*.c; do
    code=$("$STRIP_CC" -fpreprocessed -dD -E "$tu" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $tu - reported as failed, not skipped"
        FAIL=1; CHECK5_FAIL=1; continue
    fi
    b=$(basename "$tu")
    printf '%s\n' "$code" | grep -qE '(^|[^a-zA-Z_])am_denise_ring_pop[[:space:]]*\(' && pop_tus="$pop_tus $b"
    [ "$b" != "am_denise.c" ] && printf '%s\n' "$code" | grep -qE '(^|[^a-zA-Z_])am_denise_ring_peek[[:space:]]*\(' && peek_ring_tus="$peek_ring_tus $b"
    [ "$b" != "am_denise.c" ] && printf '%s\n' "$code" | grep -qE '(^|[^a-zA-Z_])am_denise_ring_release[[:space:]]*\(' && release_tus="$release_tus $b"
    printf '%s\n' "$code" | grep -vE '^void am_bus_deliver_rows' | grep -qE '(^|[^a-zA-Z_])am_bus_deliver_rows[[:space:]]*\(' && deliver_tus="$deliver_tus $b"
    [ "$b" != "am_denise.c" ] && printf '%s\n' "$code" | grep -qE '(^|[^a-zA-Z_])am_denise_last_row[[:space:]]*\(' && peek_tus="$peek_tus $b"
    printf '%s\n' "$code" | grep -qE 'am_chipset_display_line[[:space:]]*\(' && old_tus="$old_tus $b"
done
peek_fns=$(c5_fn src/machine/am_machine.c '(^|[^a-zA-Z_])am_denise_last_row[[:space:]]*\(')
if [ "$CHECK5_FAIL" -eq 0 ] && [ -z "$pop_tus" ] && [ "$peek_ring_tus" = " am_bus.c" ] && [ "$release_tus" = " am_bus.c" ] && [ "$deliver_tus" = " am_bus.c am_machine.c" ] \
   && [ "$peek_tus" = " am_machine.c" ] && [ "$peek_fns" = "am_machine_last_row " ] && [ -z "$old_tus" ]; then
    echo "  [PASS] the row ring's am_denise_ring_peek and am_denise_ring_release are each"
    echo "         called in src/machine/ from am_bus.c alone (am_denise_ring_pop is called"
    echo "         nowhere), am_bus_deliver_rows from am_bus.c"
    echo "         and am_machine.c alone, the test-only peek am_denise_last_row only"
    echo "         inside am_machine_last_row, and the retired am_chipset_display_line"
    echo "         nowhere - the display sink's single licensed data source (ADR-0044"
    echo "         C2, retargeted by ADR-0066 D7)"
else
    echo "  [FAIL] display-sink boundary: ring_pop callers [$pop_tus] (want none), ring_peek callers"
    echo "         [$peek_ring_tus] and ring_release callers [$release_tus] (want am_bus.c each),"
    echo "         deliver_rows callers [$deliver_tus] (want am_bus.c am_machine.c),"
    echo "         last_row callers [$peek_tus] in [$peek_fns] (want am_machine.c,"
    echo "         am_machine_last_row), am_chipset_display_line callers [$old_tus] (want none)"
    FAIL=1
fi

# (6) R0438 (ADR-0046 D6, condition C7) - the audio-sink OUTWARD edge,
#     RETARGETED by R0519 (ADR-0067 D5, amending ADR-0046 D6).
#
# R0438 guarded the sink's one DATA SOURCE, the accessor
# am_chipset_audio_output, called from am_bus.c alone. R0519 retires that
# accessor for the new machine: the bus appends the stage's inputs to the
# line record, Paula's output (am_paula.c) computes the sample, and the bus
# hands it to the sink from Paula's ring. The greppable, load-bearing
# predicates are now:
#   - am_bus_deliver_samples( - the call site that hands samples to the
#     sink - is called in src/machine/ from am_bus.c and am_machine.c alone
#     ("only from", ADR-0067 D5: am_bus.c must call it; am_machine.c may,
#     and today reaches it through am_bus_paula_sync at the step's end and
#     the reset's end, so its own list is empty);
#   - am_chipset_audio_inputs( - the bus's only read of audio state - is
#     called from am_bus.c alone, inside enter_one_cck (the TAP append), and
#     is defined in am_chipset.c;
#   - am_chipset_audio_output( and am_chipset_audio_filter( are neither
#     defined nor called anywhere in src/machine/.
# COMMENTS ARE STRIPPED and CALL SHAPE is matched, as checks (3)-(5) do;
# definition lines are excluded by their return type. A TU that fails to
# strip FAILS the check rather than being skipped (R0387).
echo ""
echo "=== Checking audio-sink boundary discipline (ADR-0046 D6 / C7, as retargeted by ADR-0067 D5) ==="
dsamp_tus=""; inputs_tus=""; old_audio_tus=""
for tu in src/machine/*.c; do
    code=$("$STRIP_CC" -fpreprocessed -dD -E "$tu" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $tu - reported as failed, not skipped"
        FAIL=1; CHECK6_FAIL=1; continue
    fi
    b=$(basename "$tu")
    printf '%s\n' "$code" | grep -vE '^void am_bus_deliver_samples' | grep -qE '(^|[^a-zA-Z_])am_bus_deliver_samples[[:space:]]*\(' && dsamp_tus="$dsamp_tus $b"
    printf '%s\n' "$code" | grep -vE '^am_status_t am_chipset_audio_inputs' | grep -qE '(^|[^a-zA-Z_])am_chipset_audio_inputs[[:space:]]*\(' && inputs_tus="$inputs_tus $b"
    printf '%s\n' "$code" | grep -qE '(^|[^a-zA-Z_])am_chipset_audio_(output|filter)[[:space:]]*\(' && old_audio_tus="$old_audio_tus $b"
done
inputs_fns=$(c5_fn src/machine/am_bus.c '(^|[^a-zA-Z_])am_chipset_audio_inputs[[:space:]]*\(')
inputs_def=$("$STRIP_CC" -fpreprocessed -dD -E src/machine/am_chipset.c 2>/dev/null | grep -cE '^am_status_t am_chipset_audio_inputs[[:space:]]*\(')
if [ "$CHECK6_FAIL" -eq 0 ] && { [ "$dsamp_tus" = " am_bus.c am_machine.c" ] || [ "$dsamp_tus" = " am_bus.c" ]; } && [ "$inputs_tus" = " am_bus.c" ] \
   && [ "$inputs_fns" = "enter_one_cck " ] && [ "$inputs_def" -eq 1 ] && [ -z "$old_audio_tus" ]; then
    echo "  [PASS] am_bus_deliver_samples is called in src/machine/ from am_bus.c and"
    echo "         am_machine.c alone, am_chipset_audio_inputs from am_bus.c's"
    echo "         enter_one_cck alone (defined in am_chipset.c), and the retired"
    echo "         am_chipset_audio_output / am_chipset_audio_filter nowhere - the audio"
    echo "         sink's licensed path (ADR-0046 C7, retargeted by ADR-0067 D5)"
else
    echo "  [FAIL] audio-sink boundary: deliver_samples callers [$dsamp_tus] (want am_bus.c,"
    echo "         optionally am_machine.c), audio_inputs callers [$inputs_tus] in [$inputs_fns]"
    echo "         (want am_bus.c, enter_one_cck), definitions in am_chipset.c [$inputs_def]"
    echo "         (want 1), retired accessor/filter in [$old_audio_tus] (want none)"
    FAIL=1
fi

# ---------------------------------------------------------------------
# CHECK (8) - THE OUTPUT STAGE'S ONE MUTATOR (R0498, ADR-0045 A1),
#     RETARGETED by R0519 (ADR-0067 D5).
#
# NUMBERED (8) AND NOT (7), and the variable is CHECK8_FAIL, because (7)
# and CHECK7_FAIL are the ADR-0024 A1.2.2 interrupt-acknowledge guard's
# below (blind Gate 2 of A1, attempt 3, C-4: a guard that silences another
# guard is worse than no guard).
#
# R0498 guarded a DOUBLE STEP: the filter advanced from one site, once per
# cadence clock. Since R0519 the filter, its state and the stage's
# arithmetic live in am_paula.c, and the cadence in the bus's TAP append.
# The predicates:
#   (a) the stage's arithmetic (pa_stage_output) and the filter (pa_filter)
#       are each called EXACTLY ONCE in am_paula.c, inside am_paula_process
#       (once per TAP) - COUNTING CALLS, NOT LINES (attempt 3, M-1);
#   (b) within src/machine/*.c and include/aminds/*.h, the filter state
#       aud_flt_* appears in CODE only in am_paula.c and am_paula.h;
#   (c) the TAP append sits in enter_one_cck AFTER the chipset tick, the
#       drive and the hpos-0 delivery (samples, then rows), under
#       cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0 - the Reference's tap
#       point, read as the order of those lines in the function's body;
#   (d) the test-only surface (am_paula_test_append, am_paula_test_shrink_ring)
#       is called nowhere in src/ - it is defined in am_paula.c and reached
#       from tests/ and releases/ only.
# Same stripping discipline; a failed strip fails the check.
echo ""
echo "=== Checking audio output stage discipline (ADR-0045 A1, as retargeted by ADR-0067 D5) ==="
CHECK8_FAIL=0
pa_code=$("$STRIP_CC" -fpreprocessed -dD -E src/machine/am_paula.c 2>/dev/null | grep -v '^# [0-9]')
bus_code=$("$STRIP_CC" -fpreprocessed -dD -E src/machine/am_bus.c 2>/dev/null | grep -v '^# [0-9]')
if [ -z "$pa_code" ] || [ -z "$bus_code" ]; then
    echo "  [FAIL] could not strip comments from am_paula.c or am_bus.c - reported as failed, not skipped"
    FAIL=1; CHECK8_FAIL=1
else
    # [Amended by R0583 (ADR-0094 D2.2, D3, Amends row 14; RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; Gate 3, 2026-12-08):
    #  the TAP branch's three statements (the stage, the mix, the filter) MOVED VERBATIM into pa_tap_scalar, the contract of the NEON kernel
    #  am_pa_tap_neon (src/machine/am_pa_neon.S); am_paula_process calls the kernel under #ifdef AM_SIMD_NEON and pa_tap_scalar under its
    #  #else. The double-step guard is kept and follows the move: pa_stage_output and pa_filter each called exactly once, inside pa_tap_scalar;
    #  pa_tap_scalar and am_pa_tap_neon each called exactly once, inside am_paula_process, as the two branches of ONE #ifdef AM_SIMD_NEON
    #  (so no build steps the filter twice). Was: pa_stage_output and pa_filter each called exactly once, inside am_paula_process.]
    n_stage=$(printf '%s\n' "$pa_code" | grep -vE '^static void pa_stage_output' | grep -oE '(^|[^a-zA-Z_])pa_stage_output[[:space:]]*\(' | wc -l)
    n_filt=$(printf '%s\n' "$pa_code" | grep -vE '^static void pa_filter' | grep -oE '(^|[^a-zA-Z_])pa_filter[[:space:]]*\(' | wc -l)
    n_tap=$(printf '%s\n' "$pa_code" | grep -vE '^static void pa_tap_scalar' | grep -oE '(^|[^a-zA-Z_])pa_tap_scalar[[:space:]]*\(' | wc -l)
    n_neon=$(printf '%s\n' "$pa_code" | grep -oE '(^|[^a-zA-Z_])am_pa_tap_neon[[:space:]]*\(' | wc -l)
    f_stage=$(c5_fn src/machine/am_paula.c '[^a-zA-Z_]pa_stage_output[[:space:]]*\(e')
    f_filt=$(c5_fn src/machine/am_paula.c '[^a-zA-Z_]pa_filter[[:space:]]*\(p,')
    f_tap=$(c5_fn src/machine/am_paula.c '[^a-zA-Z_]pa_tap_scalar[[:space:]]*\(p,')
    f_neon=$(c5_fn src/machine/am_paula.c '[^a-zA-Z_]am_pa_tap_neon[[:space:]]*\(&')
    br=$(printf '%s\n' "$pa_code" | sed -n '/^am_status_t am_paula_process(/,/^}/p' \
        | grep -E '^#(ifdef|else|endif)|(^|[^a-zA-Z_])(am_pa_tap_neon|pa_tap_scalar)[[:space:]]*\(' | sed -E 's/^[[:space:]]+//; s/\(.*//' | tr '\n' '|')
    if [ "$n_stage" -eq 1 ] && [ "$n_filt" -eq 1 ] && [ "$f_stage" = "pa_tap_scalar " ] && [ "$f_filt" = "pa_tap_scalar " ] \
       && [ "$n_tap" -eq 1 ] && [ "$n_neon" -eq 1 ] && [ "$f_tap" = "am_paula_process " ] && [ "$f_neon" = "am_paula_process " ] \
       && [ "$br" = "#ifdef AM_SIMD_NEON|am_pa_tap_neon|#else|pa_tap_scalar|#endif|" ]; then
        echo "  [PASS] (a) the stage's arithmetic and the filter are each called exactly once,"
        echo "         inside pa_tap_scalar; pa_tap_scalar and the kernel am_pa_tap_neon each once,"
        echo "         inside am_paula_process, as the two branches of one #ifdef AM_SIMD_NEON"
        echo "         (once per TAP, in either build; R0583)"
    else
        echo "  [FAIL] (a) pa_stage_output calls $n_stage in [$f_stage], pa_filter calls $n_filt in"
        echo "         [$f_filt] (want 1 each, in pa_tap_scalar); pa_tap_scalar $n_tap in [$f_tap],"
        echo "         am_pa_tap_neon $n_neon in [$f_neon] (want 1 each, in am_paula_process); the"
        echo "         branches [$br] - a double step (ADR-0045 A1, ADR-0094 D2.2)"
        FAIL=1; CHECK8_FAIL=1
    fi
    # [Amended by R0583 (ADR-0094 0094.T T8, Amends row 14; spec neon_paths.md NP-5.8; RATIFIED by Francesco 2026-12-08; Gate 3, 2026-12-08): the
    #  sweep ALSO reads src/machine/*.h (the private headers, which it did not read before) and admits there exactly one more file,
    #  am_pa_neon_layout.h, whose _Static_asserts name aud_flt_* inside offsetof to pin the kernel's offsets (NP-5.8); and the assembly a
    #  name-based rule cannot parse is held to NAME NO filter member AT ALL, comments included: no src/machine/*.S holds the text aud_flt_
    #  (the kernel receives the state's base address; check_r0583_structure.py N2 holds every state member's name out of the .S). Was: the
    #  sweep of src/machine/*.c and include/aminds/*.h, wanting am_paula.c and am_paula.h only.]
    flt_tus=""
    for f in src/machine/*.c include/aminds/*.h src/machine/*.h; do
        c=$("$STRIP_CC" -fpreprocessed -dD -E "$f" 2>/dev/null)
        if [ -z "$c" ]; then echo "  [FAIL] could not strip comments from $f"; FAIL=1; CHECK8_FAIL=1; continue; fi
        printf '%s\n' "$c" | grep -v '^# [0-9]' | grep -qE 'aud_flt_' && flt_tus="$flt_tus $(basename "$f")"
    done
    flt_s=""
    for f in src/machine/*.S; do
        [ -f "$f" ] || continue
        grep -q 'aud_flt_' "$f" && flt_s="$flt_s $(basename "$f")"
    done
    flt_sorted=$(printf '%s\n' $flt_tus | sort | tr '\n' ' ')
    if [ "$flt_sorted" = "am_pa_neon_layout.h am_paula.c am_paula.h " ] && [ -z "$flt_s" ]; then
        echo "  [PASS] (b) the filter state aud_flt_* appears in code only in am_paula.c and am_paula.h,"
        echo "         and in am_pa_neon_layout.h's offset pins (R0583); no .S names it"
    else
        echo "  [FAIL] (b) aud_flt_* appears in code in [$flt_tus] (want am_paula.c am_paula.h and"
        echo "         am_pa_neon_layout.h only); in assembly in [$flt_s] (want none)"
        FAIL=1; CHECK8_FAIL=1
    fi
    # [R0570 (ADR-0091 D4.7, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; spec 12.10, review N2-6), amended where it
    #  lives: the drive's pattern is widened to am_drive_word_boundary(_ex)?\( so the XD build's call at the merged word's match (under
    #  AM_EXT_DRIVES, its #else the default call) is seen; both branches sit between the chipset tick and the hpos-0 delivery, so the
    #  order string carries the drive twice in a tree that has the XD branch, once otherwise. Was: am_drive_word_boundary\( alone.]
    order=$(printf '%s\n' "$bus_code" | sed -n '/^static am_status_t enter_one_cck(/,/^}/p' \
        | grep -noE 'am_chipset_tick\(|am_drive_word_boundary(_ex)?\(|am_bus_deliver_samples\(|am_bus_deliver_rows\(|AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK\) == 0u|am_chipset_audio_inputs\(|am_pa_record_append\(' \
        | sed -E 's/^[0-9]+://' | tr '\n' ' ')
    want='am_chipset_tick( am_drive_word_boundary( am_bus_deliver_samples( am_bus_deliver_rows( AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK) == 0u am_chipset_audio_inputs( am_pa_record_append( '
    # the XD form is recognised by the merged word's compare in enter_one_cck, not by the call itself, so a deleted XD call fails
    printf '%s\n' "$bus_code" | sed -n '/^static am_status_t enter_one_cck(/,/^}/p' | grep -q 'bus->timing->cck == bus->drv_next' \
        && want='am_chipset_tick( am_drive_word_boundary_ex( am_drive_word_boundary( am_bus_deliver_samples( am_bus_deliver_rows( AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK) == 0u am_chipset_audio_inputs( am_pa_record_append( '
    if [ "$order" = "$want" ]; then
        echo "  [PASS] (c) the TAP append sits in enter_one_cck after the chipset tick, the"
        echo "         drive and the hpos-0 delivery (samples, then rows), under the cadence"
    else
        echo "  [FAIL] (c) enter_one_cck's order is [$order]"
        echo "         want [$want]"
        FAIL=1; CHECK8_FAIL=1
    fi
    test_tus=""
    for f in $(find src -name '*.c'); do
        c=$("$STRIP_CC" -fpreprocessed -dD -E "$f" 2>/dev/null)
        [ -z "$c" ] && continue   # not every src/ file preprocesses standalone; the src/machine ones are covered above
        printf '%s\n' "$c" | grep -v '^# [0-9]' | grep -vE '^am_status_t am_paula_test_' \
            | grep -qE '(^|[^a-zA-Z_])am_paula_test_(append|shrink_ring)[[:space:]]*\(' && test_tus="$test_tus $f"
    done
    if [ -z "$test_tus" ]; then
        echo "  [PASS] (d) the test-only surface am_paula_test_* is called nowhere in src/"
    else
        echo "  [FAIL] (d) am_paula_test_* is called in [$test_tus] - a test-only entry in the model"
        FAIL=1; CHECK8_FAIL=1
    fi
fi

# (7) R0451 (ADR-0024 Amendment A1, A1.2.2) - the interrupt acknowledge's
#     ONE legitimate call site.
#
# am_memory_iack_cycle issues the autovectored interrupt-acknowledge bus
# cycle: one CPU-space word read, class ESYNC, with no window and no
# transfer. The A500 issues exactly one such cycle, at an autovectored
# interrupt entry, so exactly one caller is legitimate:
# am_cpu_request_autovector_interrupt in am_cpu.c. A call anywhere else
# in src/machine/ would put a timed acknowledge on the bus where no
# interrupt is being acknowledged - machine time and a bus-trace record
# with no entry behind them.
#
# SHAPED LIKE CHECK (4), for its reasons: the DIRECTORY is swept, so a
# new machine-layer TU is covered without anyone remembering to add it
# to a list; am_memory.c is EXCLUDED as the DEFINING translation unit
# (M-25 - a guard that fired on the definition of the thing it guards
# would be deleted within a release); COMMENTS ARE STRIPPED and CALL
# SHAPE is matched, because am_cpu.c's, am_memory.c's and this file's
# prose name the function; and if the stripper is unavailable the check
# FAILS LOUDLY rather than passing on unstripped text (R0387's rule).
# tests/ is outside the sweep: A1.5's validation suite calls the
# function directly, which is what a test is for.
echo ""
echo "=== Checking interrupt-acknowledge confinement (ADR-0024 A1.2.2) ==="
for tu in src/machine/*.c; do
    case "$tu" in
        src/machine/am_memory.c) continue ;;   # the defining TU - M-25
        src/machine/am_cpu.c) continue ;;      # the one legitimate call site
    esac
    code=$("$STRIP_CC" -fpreprocessed -dD -E "$tu" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $tu with"
        echo "         '$STRIP_CC -fpreprocessed -dD -E' - the check cannot run, and"
        echo "         is reported as failed rather than silently skipped"
        FAIL=1
        CHECK7_FAIL=1
        continue
    fi
    if printf '%s\n' "$code" \
            | grep -nE 'am_memory_iack_cycle[[:space:]]*\('; then
        echo "  [FAIL] $tu calls am_memory_iack_cycle (see matches above) - the"
        echo "         autovectored interrupt acknowledge is performed by"
        echo "         am_cpu_request_autovector_interrupt in am_cpu.c ALONE"
        echo "         (ADR-0024 A1.2.2). A second caller would put an acknowledge"
        echo "         cycle on the bus with no interrupt entry behind it"
        FAIL=1
        CHECK7_FAIL=1
    fi
done
# Reported on CHECK (7)'s OWN result, never on the script's, like check (4).
if [ "$CHECK7_FAIL" -eq 0 ]; then
    echo "  [PASS] src/machine/ outside am_cpu.c (and am_memory.c, which defines it)"
    echo "         contains zero CODE calls to am_memory_iack_cycle - the interrupt"
    echo "         acknowledge has one call site, the autovectored entry"
fi

exit $FAIL
