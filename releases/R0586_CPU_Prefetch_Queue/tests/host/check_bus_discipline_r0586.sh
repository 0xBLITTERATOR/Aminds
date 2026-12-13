#!/usr/bin/env bash
#
# R0586 Gate 3 - tests/check_bus_discipline.sh check (1), the one allowed storage call (ADR-0035 Amendment A1, Text 4 as extended
# 2026-12-12 by his answer "a: permetto quella sola chiamata (Recommended)", docs/gate3/risposte_stop.txt), PROVED by fail-first and by
# mutation on a scratch copy.
#
#   FAIL-FIRST   F1  the guard as it stood at the base (git show <base>:tests/check_bus_discipline.sh) FAILS check (1) on this tree:
#                    the allowance is what lets pq_peek's call through, nothing else does.
#                F2  the amended guard PASSES on the base's own src/machine (no pq_peek, no call): the amendment refuses nothing the
#                    base had.
#   CONTROL      G0  the amended guard PASSES on this tree, unmutated.
#   MUTANTS      each must make check (1) FAIL:
#                G1  another storage accessor called in another function of am_cpu.c
#                G2  pq_peek's exact allowed line copied into another function
#                G3  pq_peek changed to use the probe's value (the allowed line itself untouched)
#                G4  a second copy of the allowed line inside pq_peek
#                G5  a comment naming am_memory_storage_write16
#                G6  a call added to the Reference's am_cpu.c only
#                G7  the allowed line's accessor changed (storage_read16 to storage_read32)
#                G8  pq_peek renamed (the allowed line now sits in an unpinned function)
#
# The repository is never modified. The scratch copy lives at one fixed path, overwritten on every run and never deleted by this
# script (the project's rule: no rm by variable). Usage: bash <this> <repo-root> [<base-commit>]   (base default 0a8c220d)
# Exit 0 iff every expectation held.

set -u
ROOT="$(cd "${1:-.}" && pwd)"
BASE="${2:-0a8c220d}"
W="${TMPDIR:-/tmp}/r0586_bus_discipline_scratch"
BAD=0
ALLOWED='    if ((address & 1u) != 0u || am_memory_storage_read16(memory, address, &unused) != AM_OK) {'

fresh() {
    mkdir -p "$W/src/machine" "$W/reference/src/machine" "$W/tests" "$W/include"
    cp -r "$ROOT/include/." "$W/include/"
    cp -r "$ROOT/src/machine/." "$W/src/machine/"
    cp -r "$ROOT/reference/src/machine/." "$W/reference/src/machine/"
    cp "$ROOT/tests/check_bus_discipline.sh" "$W/tests/check_bus_discipline.sh"
}

# run <label> <expect-rc> <expect check (1) FAIL: 1|0>
run() {
    local label="$1" want="$2" want1="$3" out rc got1=0
    out="$(cd "$W" && bash tests/check_bus_discipline.sh 2>&1)"
    rc=$?
    printf '%s\n' "$out" | grep -q '\[FAIL\] am_cpu.c calls the UNTIMED storage path' && got1=1
    if [ "$rc" -ne "$want" ] || [ "$got1" -ne "$want1" ]; then
        echo "  [UNEXPECTED] $label: exit $rc (expected $want), check (1) FAIL=$got1 (expected $want1)"
        printf '%s\n' "$out" | grep -E '\[FAIL\]' | sed 's/^/        /'
        BAD=1
    else
        echo "  [AS EXPECTED] $label: exit $rc, check (1) FAIL=$got1"
    fi
}

# edit <file> <python expression over s>: a literal-string edit, asserted to apply
edit() {
    python3 -I - "$1" "$2" <<'PY'
import sys
p, expr = sys.argv[1], sys.argv[2]
s = open(p).read()
t = eval(expr, {"s": s})
assert t != s, "mutation did not apply"
open(p, "w").write(t)
PY
}

echo "=== R0586: check_bus_discipline.sh check (1), the one allowed storage call - fail-first and mutation ==="
grep -qxF "$ALLOWED" "$ROOT/src/machine/am_cpu.c" || { echo "  [UNEXPECTED] the allowed line is not in src/machine/am_cpu.c"; exit 1; }

fresh
git -C "$ROOT" show "$BASE:tests/check_bus_discipline.sh" > "$W/tests/check_bus_discipline.sh"
run "F1 the base's guard on this tree" 1 1

fresh
git -C "$ROOT" archive "$BASE" src/machine | tar -x -C "$W"
git -C "$ROOT" archive "$BASE" reference/src/machine | tar -x -C "$W"
git -C "$ROOT" archive "$BASE" include | tar -x -C "$W"
run "F2 the amended guard on the base's src/machine, reference and include" 0 0

fresh
run "G0 control: this tree, unmutated" 0 0

fresh
printf '\nstatic void r0586_g1(const am_memory_t *m) { uint8_t b; (void)am_memory_storage_read8(m, 0u, &b); }\n' >> "$W/src/machine/am_cpu.c"
run "G1 another accessor in another function" 1 1

fresh
printf '\nstatic int r0586_g2(const am_memory_t *memory, uint32_t address)\n{\n    uint16_t unused;\n\n%s\n        return 0;\n    }\n    return 1;\n}\n' "$ALLOWED" >> "$W/src/machine/am_cpu.c"
run "G2 the allowed line copied into another function" 1 1

fresh
edit "$W/src/machine/am_cpu.c" 's.replace("        return 0;\n    }\n    return am_memory_prefetch_read16(memory, address, out_word) == AM_OK;", "        return 0;\n    }\n    *out_word = unused;\n    return am_memory_prefetch_read16(memory, address, out_word) == AM_OK;", 1)'
run "G3 pq_peek uses the probe's value" 1 1

fresh
python3 -I - "$W/src/machine/am_cpu.c" "$ALLOWED" <<'PY'
import sys
p, a = sys.argv[1], sys.argv[2]
s = open(p).read()
blk = a + "\n        return 0;\n    }\n"
assert s.count(blk) == 1
open(p, "w").write(s.replace(blk, blk + blk, 1))
PY
run "G4 a second copy of the allowed line inside pq_peek" 1 1

fresh
printf '\n/* r0586 mutation: am_memory_storage_write16 named in a comment */\n' >> "$W/src/machine/am_cpu.c"
run "G5 a comment naming the storage sextet" 1 1

fresh
printf '\nstatic void r0586_g6(am_memory_t *m) { (void)am_memory_storage_write16(m, 0u, 0u); }\n' >> "$W/reference/src/machine/am_cpu.c"
run "G6 a call in the Reference's am_cpu.c only" 1 1

fresh
python3 -I - "$W/src/machine/am_cpu.c" "$ALLOWED" <<'PY'
import sys
p, a = sys.argv[1], sys.argv[2]
s = open(p).read()
assert s.count(a) == 1
open(p, "w").write(s.replace(a, a.replace("am_memory_storage_read16(memory, address, &unused)", "am_memory_storage_read32(memory, address, (uint32_t *)0)"), 1))
PY
run "G7 the allowed line's accessor changed" 1 1

fresh
edit "$W/src/machine/am_cpu.c" 's.replace("static int pq_peek(const am_memory_t *memory, uint32_t address, uint16_t *out_word)\n{", "static int pq_peek_x(const am_memory_t *memory, uint32_t address, uint16_t *out_word)\n{", 1)'
run "G8 pq_peek renamed" 1 1

if [ "$BAD" -eq 0 ]; then
    echo "R0586 BUS DISCIPLINE ALLOWANCE: PASS (F1, F2, G0, G1-G8 as expected)"
else
    echo "R0586 BUS DISCIPLINE ALLOWANCE: FAIL"
fi
exit $BAD
