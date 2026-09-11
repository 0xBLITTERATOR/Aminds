#!/usr/bin/env bash
#
# R0451 Gate 3/4 - ADR-0024 A1.5 item 13: tests/check_bus_discipline.sh's
# two R0451 guards, PROVED BY MUTATION on a scratch copy.
#
#   - check (3) must fire on a PARTICIPANT translation unit (am_chipset.c,
#     am_cia.c) that calls am_memory_iack_cycle;
#   - check (7) must fire on a call in any src/machine/*.c other than
#     am_cpu.c and am_memory.c;
#   - neither may fire on the unmutated tree, nor on a mention in a
#     COMMENT (both strip comments first), nor on am_cpu.c's legitimate
#     call.
#
# The repository is never modified: src/machine/ and the script are
# copied into a temporary directory, one mutation at a time, and the copy
# is deleted on exit. Usage (from anywhere):
#     bash releases/R0451_IACK_ESYNC/tests/host/mutate_bus_discipline.sh <repo-root>
# Exit 0 iff every expectation held.

set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0451_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
BAD=0
CALL='static void r0451_mutation(void) { (void)am_memory_iack_cycle((am_memory_t *)0, 1u); }'
NOTE='/* r0451 mutation: am_memory_iack_cycle(memory, 1) named in a comment only */'

fresh_copy() {
    rm -rf "$WORK/t"
    mkdir -p "$WORK/t/src" "$WORK/t/tests"
    cp -r "$ROOT/src/machine" "$WORK/t/src/machine"
    cp "$ROOT/tests/check_bus_discipline.sh" "$WORK/t/tests/"
}

# run <label> <expect-rc> <grep-pattern-that-must-appear-or-empty>
run() {
    local label="$1" want="$2" must="$3" out rc
    out="$(cd "$WORK/t" && bash tests/check_bus_discipline.sh 2>&1)"
    rc=$?
    if [ "$rc" -ne "$want" ]; then
        echo "  [UNEXPECTED] $label: exit $rc, expected $want"
        BAD=1
    elif [ -n "$must" ] && ! printf '%s\n' "$out" | grep -qE "$must"; then
        echo "  [UNEXPECTED] $label: exit $rc as expected, but no line matched /$must/"
        BAD=1
    else
        echo "  [AS EXPECTED] $label: exit $rc${must:+, and /$must/ reported}"
    fi
    printf '%s\n' "$out" | grep -E '^\s+\[FAIL\]' | sed 's/^/        /'
}

echo "=== R0451 A1.5 item 13: check_bus_discipline.sh mutation run ==="

fresh_copy
run "control - the unmutated tree" 0 "Checking interrupt-acknowledge confinement"

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_chipset.c"
run "check (3): a CALL in participant am_chipset.c" 1 \
    "\[FAIL\] src/machine/am_chipset.c contains a CODE call to a timed memory accessor"

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_cia.c"
run "check (3): a CALL in participant am_cia.c" 1 \
    "\[FAIL\] src/machine/am_cia.c contains a CODE call to a timed memory accessor"

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_machine.c"
run "check (7): a CALL in am_machine.c (not a participant)" 1 \
    "\[FAIL\] src/machine/am_machine.c calls am_memory_iack_cycle"

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_bus.c"
run "check (7): a CALL in am_bus.c" 1 \
    "\[FAIL\] src/machine/am_bus.c calls am_memory_iack_cycle"

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_r0451_new_tu.c"
run "check (7): a CALL in a NEW src/machine TU (the directory is swept)" 1 \
    "\[FAIL\] src/machine/am_r0451_new_tu.c calls am_memory_iack_cycle"

fresh_copy
printf '\n%s\n' "$NOTE" >> "$WORK/t/src/machine/am_machine.c"
printf '\n%s\n' "$NOTE" >> "$WORK/t/src/machine/am_chipset.c"
run "comments only, in am_machine.c and am_chipset.c (stripped: no fire)" 0 ""

fresh_copy
printf '\n%s\n' "$CALL" >> "$WORK/t/src/machine/am_cpu.c"
run "a second call in am_cpu.c, the licensed TU (no fire)" 0 ""

fresh_copy
run_stripless() {
    local out rc
    out="$(cd "$WORK/t" && CC=/nonexistent/cc bash tests/check_bus_discipline.sh 2>&1)"
    rc=$?
    if [ "$rc" -eq 1 ] && printf '%s\n' "$out" | grep -q "could not strip comments"; then
        echo "  [AS EXPECTED] no comment stripper: the checks FAIL LOUDLY (exit 1)"
    else
        echo "  [UNEXPECTED] no comment stripper: exit $rc"
        BAD=1
    fi
}
run_stripless

if [ "$BAD" -eq 0 ]; then
    echo "=== every expectation held ==="
else
    echo "=== AT LEAST ONE EXPECTATION FAILED ==="
fi
exit $BAD
