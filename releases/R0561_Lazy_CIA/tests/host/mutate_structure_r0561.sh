#!/usr/bin/env bash
#
# mutate_structure_r0561.sh - R0561 T4, THE STRUCTURAL CHECK'S MUTANTS (ADR-0022 Amendment A1 D6, D8 T4, RATIFIED by Francesco 2026-11-15).
# R0559's runner shape (mutate_structure_r0559.sh, read, not edited): each mutant is an edit, by pattern (exit 3 if absent: a vacuous mutant is an
# error), of a SCRATCH copy of src/, include/, tools/, tests/ and releases/*/tests/ (never the repository); tests/check_cia_lazy_structure.sh is then
# run on the copy (R0561_CHECK_ROOT) and MUST FAIL, and the clauses that fail are printed. M0 (no edit) must PASS. D6's list: (a) a reader of
# ta.counter in a new function of src/, in am_chipset.c, and in a tests/ file; (b) a second am_cia_e_tick( call in am_chipset.c; (c) a second
# am_cia_advance( outside cia_lazy_pay / am_chipset_cia_exact; (d) a fourth cia_lazy_pay( site; (e) the pay removed from am_chipset_cia_read, and
# from am_chipset_cia_write; (f) the pay moved after am_cia_write(; (g) a direct am_cia_read( and am_cia_write( call in am_memory.c (the old
# path); (h) a writer of icr_mask, and of cra, in a new function; (i) a memcpy( of a chipset in src/ under an unlisted spelling, and an fwrite( in
# tools/; (j) line_barrier passing &cs->cia_a to hash_cia; (k) a count's stated number dropped from the script; (l) cia_lazy_debt mentioned
# before the pay in am_chipset_tick; (m) am_chipset_tick split; (n) a second caller of am_cia_port_b_pin( with bit 7; (o) a member inserted
# between aud_lazy_left and cia_lazy_debt, and after cia_lazy_left; (p) am_chipset_state_equal ending its last range at cia_lazy_debt, and
# naming cia_lazy_*; (q) am_chipset_cia_read and am_chipset_cia_write taking an am_cia_t * in place of the index; (r) a cia_a / cia_b mention
# in src/ outside D6 (a)'s allow-list.
# Usage: TMPDIR=<outside every work tree> bash mutate_structure_r0561.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0561_smut.XXXXXX"); trap 'rm -rf "$W"' EXIT
fail=0
edit() {      # <file> <old> <new> : the first occurrence, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
append() { printf '%s\n' "$2" >> "$1"; }
mk() {        # mk <id> <description> <edit commands...> (run in the copy's root)
    local id="$1" desc="$2"; shift 2
    local d="$W/$id"
    mkdir -p "$d"
    ( cd "$REPO" && tar -c src include tools tests releases/*/tests 2>/dev/null ) | tar -x -C "$d"
    ( cd "$d" && eval "$*" ) || exit 3
    R0561_CHECK_ROOT="$d" bash "$d/tests/check_cia_lazy_structure.sh" > "$d.out" 2>&1; local r=$?
    local cl; cl=$(sed -n 's/^  \[FAIL\] \(([a-d])\).*/\1/p' "$d.out" | sort | uniq -c | awk '{printf "%s%s", (NR>1?", ":""), $2 ($1>1?" x"$1:"")}')
    if [ "$id" = M0 ]; then
        [ "$r" = 0 ] && echo "  [PASS] M0 ($desc): the check passes on the unmutated copy" || { echo "  [FAIL] M0: the check fails on the unmutated copy"; fail=1; }
    elif [ "$r" != 0 ]; then echo "  [PASS] $id ($desc): KILLED - the check fails at $cl"
    else echo "  [FAIL] $id ($desc): SURVIVES - the check passes"; fail=1; fi
    rm -rf "$d"
}
C=src/machine/am_chipset.c; MC=src/machine/am_machine.c; MM=src/machine/am_memory.c; CI=src/machine/am_cia.c; H=include/aminds/am_chipset.h
S=tests/check_cia_lazy_structure.sh
echo "=== R0561 T4: the structural check's mutants (tests/check_cia_lazy_structure.sh on scratch copies) ==="
mk M0 "no edit" "true"
mk a1 "a reader of ta.counter in a new function of src/ (am_bus.c)" "append src/machine/am_bus.c 'uint16_t r0561_mut_a1(const am_cia_t *c) { return c->ta.counter; }'"
mk a2 "a reader of ta.counter in a new function of am_chipset.c" "append $C 'uint16_t r0561_mut_a2(const am_chipset_t *c) { return c->cia_a.ta.counter; }'"
mk a3 "a reader of a chipset CIA's ta.counter in a tests/ file" "append tests/machine/test_machine_cia.c 'static unsigned r0561_mut_a3(const am_machine_t *m) { return m->chipset.cia_a.ta.counter; }'"
mk b "a second am_cia_e_tick( call in am_chipset.c" "edit $C '    return am_cia_flag_input(&chipset->cia_b);' '    (void)am_cia_e_tick(&chipset->cia_b);
    return am_cia_flag_input(&chipset->cia_b);'"
mk c "a second am_cia_advance( outside cia_lazy_pay / am_chipset_cia_exact (in cia_lazy_arm)" "edit $C '    uint32_t h = (ha < hb) ? ha : hb;
' '    uint32_t h = (ha < hb) ? ha : hb;
    am_cia_advance(&chipset->cia_a, 0u);
'"
mk d "a fourth cia_lazy_pay( site (am_chipset_disk_index)" "edit $C '    return am_cia_flag_input(&chipset->cia_b);' '    cia_lazy_pay(chipset);
    return am_cia_flag_input(&chipset->cia_b);'"
mk e1 "the pay removed from am_chipset_cia_read" "edit $C '    cia_lazy_pay(chipset);
    return am_cia_read(' '    return am_cia_read('"
mk e2 "the pay removed from am_chipset_cia_write" "edit $C '    cia_lazy_pay(chipset);
    status = am_cia_write(' '    status = am_cia_write('"
mk f "the pay moved after am_cia_write(" "edit $C '    cia_lazy_pay(chipset);
    status = am_cia_write((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, value);' '    status = am_cia_write((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, value);
    cia_lazy_pay(chipset);'"
mk g1 "a direct am_cia_read( call in am_memory.c (the old path)" "append $MM 'void r0561_mut_g1(am_memory_t *m) { uint8_t v; (void)am_cia_read(&m->chipset->cia_a, 0u, &v); }'"
mk g2 "a direct am_cia_write( call in am_memory.c (the old path)" "append $MM 'void r0561_mut_g2(am_memory_t *m) { (void)am_cia_write(&m->chipset->cia_b, 14u, 1u); }'"
mk h1 "a writer of icr_mask in a new function" "append $CI 'void r0561_mut_h1(am_cia_t *c) { c->icr_mask = 0u; }'"
mk h2 "a writer of cra in a new function" "append $CI 'void r0561_mut_h2(am_cia_t *c) { c->cra = 1u; }'"
mk i1 "a memcpy( of a chipset in src/ under an unlisted spelling (s->m style)" "append src/machine/am_bus.c 'void r0561_mut_i1(am_bus_t *s, am_chipset_t *m) { memcpy(m, s->chipset, sizeof *m); }'"
mk i2 "an fwrite( in tools/" "append tools/oracle/oracle.c 'static void r0561_mut_i2(FILE *f, const void *p) { (void)fwrite(p, 1, 8, f); }'"
mk j "line_barrier passing &cs->cia_a to hash_cia" "edit $MC '        hash_cia(&h, &cia_a_exact);' '        hash_cia(&h, &cs->cia_a);'"
mk k "a count's stated number dropped from the script" "edit $S '\"src/machine/am_chipset.c:cia_lazy_arm 2 \"' '\"src/machine/am_chipset.c:cia_lazy_arm \"'"
mk l "cia_lazy_debt mentioned before the pay in am_chipset_tick's evaluated branch" "edit $C '        } else {
            /* the EVALUATED E tick' '        } else {
            (void)chipset->cia_lazy_debt;
            /* the EVALUATED E tick'"
mk m "am_chipset_tick split" "append $C 'static void am_chipset_tick_cia(am_chipset_t *chipset) { (void)chipset; }'"
mk n "a second caller of am_cia_port_b_pin( with bit 7" "append $C 'int r0561_mut_n(const am_chipset_t *c) { return am_cia_port_b_pin(&c->cia_b, 7u); }'"
mk o1 "a member inserted between aud_lazy_left and cia_lazy_debt" "edit $H '    uint32_t aud_lazy_left;
' '    uint32_t aud_lazy_left;
    uint32_t r0561_mut_o1;
'"
mk o2 "a member inserted after cia_lazy_left" "edit $H '    uint32_t cia_lazy_left;
} am_chipset_t;' '    uint32_t cia_lazy_left;
    uint32_t r0561_mut_o2;
} am_chipset_t;'"
mk p1 "am_chipset_state_equal's last range ending at cia_lazy_debt" "edit $MC '    size_t t0 = offsetof(am_chipset_t, aud_lazy_debt);' '    size_t t0 = offsetof(am_chipset_t, cia_lazy_debt);'"
mk p2 "am_chipset_state_equal naming cia_lazy_* (comparing the debts)" "edit $MC '    for (which = 0u; which < 2u; which++) {' '    if (a->cia_lazy_debt != b->cia_lazy_debt) return 0;
    for (which = 0u; which < 2u; which++) {'"
mk q1 "am_chipset_cia_read taking an am_cia_t * in place of the index" "edit $H 'am_status_t am_chipset_cia_read(am_chipset_t *chipset, unsigned which, uint8_t reg, uint8_t *out);' 'am_status_t am_chipset_cia_read(am_chipset_t *chipset, am_cia_t *cia, uint8_t reg, uint8_t *out);'"
mk q2 "am_chipset_cia_write taking an am_cia_t * in place of the index (and the memory passing one)" "edit $MM 'am_chipset_cia_write(memory->chipset, (unsigned)cia, reg, value)' 'am_chipset_cia_write(memory->chipset, &memory->chipset->cia_b, reg, value)'"
mk r "a cia_a mention in src/ outside D6 (a)'s allow-list (am_drive.c)" "append src/machine/am_drive.c 'uint8_t r0561_mut_r(const am_chipset_t *c) { return c->cia_a.pra; }'"
[ "$fail" = 0 ] && echo "R0561 T4: every mutant is killed by the check, and M0 passes" || echo "R0561 T4: FAIL"
exit $fail
