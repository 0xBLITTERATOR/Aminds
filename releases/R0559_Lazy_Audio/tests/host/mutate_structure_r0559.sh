#!/usr/bin/env bash
#
# mutate_structure_r0559.sh - R0559 T4, THE STRUCTURAL CHECK'S MUTANTS (ADR-0041 Amendment A1 D6, D8 T4, RATIFIED by Francesco 2026-11-15).
# Each mutant is an edit, by pattern (exit 3 if absent), of a SCRATCH copy of src/, include/, tools/, tests/ and releases/*/tests/ (never the
# repository); tests/check_audio_lazy_structure.sh is then run on the copy (R0559_CHECK_ROOT) and MUST FAIL, and the clauses that fail are
# printed. M0 (no edit) must PASS. D6's list: (a) a reader of aud_percnt_stored in a new function, and in a tests/ file; (b) a second aud_arc(
# call; (c) a second aud_requiet( caller; (d) a second aud_lazy_pay( call site; (e) the pay removed from the AUDx case; (f) the pay moved after
# the aud_quiet assignment in the DMACON clause and in the AUDx case; (g) a writer of aud_state in a new function; (h) a writer of aud_quiet in
# a new function; (i) a memcpy( of a chipset in src/ under an unlisted spelling, and an fwrite( in tools/; (j) ->aud_percnt_stored named in
# line_barrier; (k) a count's stated number dropped from the script; (l) aud_percnt_stored mentioned before the pay in aud_tick; (m) aud_tick
# split in two; (n) aud_per written in a new function.
# (o) [added 2026-11-15, R0559's rework after the board visit of 2026-11-15, Francesco's "Q1 a"] P1's early exit removed from aud_tick's
# horizon pass (the check's clause (e)): behaviourally equivalent (T2 family P reads the same trace), so only the check can see it.
# Usage: TMPDIR=<outside every work tree> bash mutate_structure_r0559.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0559_smut.XXXXXX"); trap 'rm -rf "$W"' EXIT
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
    R0559_CHECK_ROOT="$d" bash "$d/tests/check_audio_lazy_structure.sh" > "$d.out" 2>&1; local r=$?
    local cl; cl=$(sed -n 's/^  \[FAIL\] \(([a-e][0-9]*)\).*/\1/p' "$d.out" | sort | uniq -c | awk '{printf "%s%s", (NR>1?", ":""), $2 ($1>1?" x"$1:"")}')
    if [ "$id" = M0 ]; then
        [ "$r" = 0 ] && echo "  [PASS] M0 ($desc): the check passes on the unmutated copy" || { echo "  [FAIL] M0: the check fails on the unmutated copy"; fail=1; }
    elif [ "$r" != 0 ]; then echo "  [PASS] $id ($desc): KILLED - the check fails at $cl"
    else echo "  [FAIL] $id ($desc): SURVIVES - the check passes"; fail=1; fi
    rm -rf "$d"
}
C=src/machine/am_chipset.c; MC=src/machine/am_machine.c; S=tests/check_audio_lazy_structure.sh
echo "=== R0559 T4: the structural check's mutants (tests/check_audio_lazy_structure.sh on scratch copies) ==="
mk M0 "no edit" "true"
mk a1 "a reader of aud_percnt_stored in a new function in src/" "append $C 'uint16_t r0559_mut_a(const am_chipset_t *c) { return c->aud_percnt_stored[0]; }'"
mk a2 "a reader of aud_percnt_stored in a tests/ file" "append tests/machine/test_audio_dma.c 'static unsigned r0559_mut_a2(const am_chipset_t *c) { return c->aud_percnt_stored[0]; }'"
mk b "a second aud_arc( call" "edit $C '        aud_arc(chipset, channel, changed);
        aud_requiet(chipset, channel);' '        aud_arc(chipset, channel, changed);
        aud_requiet(chipset, channel);
        if (channel == 9u) { aud_arc(chipset, channel, changed); }'"
mk c "a second aud_requiet( caller" "edit $C '    chipset->aud_lazy_debt = 0u;
    chipset->aud_lazy_left = 0u;
    chipset->adkcon = 0u;' '    chipset->aud_lazy_debt = 0u;
    chipset->aud_lazy_left = 0u;
    aud_requiet(chipset, 0u);
    chipset->adkcon = 0u;'"
mk d "a second aud_lazy_pay( call site (am_chipset_tick)" "edit $C '    aud_tick(chipset, timing, storage, &changed);' '    aud_lazy_pay(chipset);
    aud_tick(chipset, timing, storage, &changed);'"
mk e "the pay removed from the AUDx case" "edit $C '        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);' '        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);'"
mk f1 "the pay after the aud_quiet assignment in the DMACON clause" "edit $C '        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;' '        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;
        aud_lazy_pay(chipset);'"
mk f2 "the pay after the aud_quiet assignment in the AUDx case" "edit $C '        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);' '        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);
        aud_lazy_pay(chipset);'"
mk g "a writer of aud_state in a new function" "append $C 'void r0559_mut_g(am_chipset_t *c) { c->aud_state[0] = 0u; }'"
mk h "a writer of aud_quiet in a new function" "append $C 'void r0559_mut_h(am_chipset_t *c) { c->aud_quiet = 0u; }'"
mk i1 "a memcpy( of a chipset in src/ under an unlisted spelling (s->m style)" "append src/machine/am_bus.c 'void r0559_mut_i(am_bus_t *s, am_chipset_t *m) { memcpy(m, s->chipset, sizeof *m); }'"
mk i2 "an fwrite( in tools/" "append tools/oracle/oracle.c 'static void r0559_mut_w(FILE *f, const void *p) { (void)fwrite(p, 1, 8, f); }'"
mk j "->aud_percnt_stored named in line_barrier" "edit $MC 'aud_percnt_exact[ch] = am_chipset_aud_percnt(cs, ch);' 'aud_percnt_exact[ch] = cs->aud_percnt_stored[ch];'"
mk k "a count's stated number dropped from the script" "edit $S '\"\$(calls_only \"\${CHIP}\" aud_arc)\" \"aud_tick 1\"' '\"\$(calls_only \"\${CHIP}\" aud_arc)\" \"aud_tick\"'"
mk l "aud_percnt_stored mentioned before the pay in aud_tick" "edit $C '    aud_lazy_pay(chipset);          /* O1: the debt, now (A1 D4) */' '    (void)chipset->aud_percnt_stored[0];
    aud_lazy_pay(chipset);          /* O1: the debt, now (A1 D4) */'"
mk m "aud_tick split in two" "append $C 'static void aud_tick_slow(am_chipset_t *chipset) { (void)chipset; }'"
mk n "aud_per written in a new function" "append $C 'void r0559_mut_n(am_chipset_t *c) { c->aud_per[0] = 1u; }'"
mk o "P1's early exit removed from aud_tick's horizon pass" "edit $C '            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (horizon == 0u) {' '            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (0) {'"
[ "$fail" = 0 ] && echo "R0559 T4: every mutant is killed by the check, and M0 passes" || echo "R0559 T4: FAIL"
exit $fail
