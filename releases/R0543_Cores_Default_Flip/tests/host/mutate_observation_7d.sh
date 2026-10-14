#!/usr/bin/env bash
#
# mutate_observation_7d.sh - R0543 (ADR-0082 D10, RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.";
# specs/cores_default_flip.md 5.3): THE MUTANTS OF ROW (7d), image C's inventory (the 'C' configuration view: AM_CORES alone). The form of R0542's
# mutate_observation_7c.sh: each mutant is an edit of a scratch copy of the tree (the working tree is never edited), placed under an AM_CORES*
# conditional so that the OFF view - rows (1)-(17), the default images' text of the host machine - is the base's; a mutant is KILLED when (7d)
# FAILs and rows (1)-(17) still PASS. The identity (no edit) must pass every row. Two cases are NEGATIVE (7d must stay PASS), and four are
# evaluator cases (the view fails closed: a `die` naming cores_view_c, never a silent pass).
#   m1  the cores: block's guard widened to #ifdef AM_CORES (its H/W/K reads reach C) - (7c) cannot see it       m2  a new read under AM_CORES
#   m3  the quiesce's guard narrowed to AM_CORES_SWITCH (a declared C item gone)                                  m4  a new bare-m call under AM_CORES
#   m5  main.c's window skip widened to #ifndef AM_CORES                                                          m6/m7 the view defined with SWITCH / FRAME_HASH
#   m8  the view defined empty                                                                                    m9  a declared R18 (a) key misspelt in the row's list
#   m10 (N5) a K-only block (the field-end read) widened to AM_CORES      m11 (N5) a third m->bus.stall copy      m12 (N5) a read under defined(AM_CORES) && !defined(AM_CORES_FRAME_HASH)
#   n1  NEGATIVE (N5): a read under defined(AM_CORES_FRAME_HASH) only is not in C: (7d) must stay PASS
#   e1  a defined() operator the evaluator does not know (a conditional it cannot evaluate: the die)           e2  an #elif that names no AM_CORES* macro inside an AM_CORES* conditional
#   e3  an unbalanced #endif                                                                                      e4  `#if !defined(AM_CORES_SWITCH)` resolved ON in the C view (a read in it is seen)
#   n2  NEGATIVE: a read under `#if defined(AM_CORES) && defined(AM_CORES_SWITCH)` is not in C (resolved OFF): (7d) PASS
#   e5  an `#elif defined(AM_CORES)` after an `#if defined(AM_CORES_SWITCH)` is taken in C (a read in it is seen)
# Usage: bash mutate_observation_7d.sh [repo-root]      prints "n/n killed"; exit 0 iff every case behaves and the identity passes
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
X="$(mktemp -d "${M7D_TMP:-${TMPDIR:-/tmp}}/r0543_m7d.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
fresh() {
    rm -rf "${X}/t"; mkdir -p "${X}/t"
    ( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard -- src include tools tests/check_component_observation.sh | tar --null -T - -c ) | tar -x -C "${X}/t"
}
edit() {   # edit <file> <old> <new>: the first occurrence, which must exist
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:60]); open(p,"w").write(t.replace(o,n,1))' "${X}/t/$1" "$2" "$3"
}
verdict() {   # -> "<7d PASS|FAIL|NONE> <number of FAIL lines among rows (1)-(17)> <die 0|1>"
    local out d7 off die
    out="$(bash "${X}/t/tests/check_component_observation.sh" 2>&1)"
    if printf '%s\n' "${out}" | grep -q '^\s*\[PASS\] (7d) '; then d7=PASS; elif printf '%s\n' "${out}" | grep -q '^\s*\[FAIL\] (7d) '; then d7=FAIL; else d7=NONE; fi
    off=$(printf '%s\n' "${out}" | grep -E '^\s*\[FAIL\] \(([0-9]|1[0-7])\) ' | wc -l)
    if printf '%s\n' "${out}" | grep -q 'cores_view_c'; then die=1; else die=0; fi
    printf '%s\n' "${out}" | grep -E 'cores_view_c|^\s*\[FAIL\] \(7d\)' | head -2 | sed 's/^\s*\[FAIL\] (7d) //; s/^\(.\{0,260\}\).*/\1/' > "${X}/why"
    echo "${d7} ${off} ${die}"
}
KILLED=0; TOTAL=0; BAD=0
echo "=== R0543 mutate_observation_7d.sh: row (7d)'s C view (ADR-0082 D10) against its mutants ==="
fresh
read -r D7 OFF DIE < <(verdict)
if [ "${D7}" = PASS ] && [ "${OFF}" -eq 0 ]; then echo "  [PASS] identity: (7d) and rows (1)-(17) pass on the tree as it is"
else echo "  [FAIL] identity: (7d) ${D7}, ${OFF} OFF-view row(s) failing"; BAD=1; fi
mut() {   # mut <id> <description>   : killed = (7d) FAIL and rows (1)-(17) unchanged
    local d7 off die
    TOTAL=$((TOTAL + 1)); read -r d7 off die < <(verdict)
    if [ "${d7}" = FAIL ] && [ "${off}" -eq 0 ]; then KILLED=$((KILLED + 1)); echo "  [PASS] $1 killed by (7d), rows (1)-(17) unchanged: $2"; echo "        (7d): $(head -c 260 "${X}/why" | head -1)"
    else echo "  [FAIL] $1 survives or leaks into the OFF view ((7d) ${d7}, ${off} OFF row(s) failing): $2"; fi
}
neg() {   # neg <id> <description>   : the case must leave (7d) PASS and rows (1)-(17) unchanged
    local d7 off die
    TOTAL=$((TOTAL + 1)); read -r d7 off die < <(verdict)
    if [ "${d7}" = PASS ] && [ "${off}" -eq 0 ]; then KILLED=$((KILLED + 1)); echo "  [PASS] $1 (negative case) leaves (7d) PASS, as it must: $2"
    else echo "  [FAIL] $1 (negative case): (7d) ${d7}, ${off} OFF row(s) failing: $2"; fi
}
die_() {  # die_ <id> <description>   : the view fails closed - (7d) is not PASS, the message names cores_view_c, rows (1)-(17) are unchanged
    local d7 off die
    TOTAL=$((TOTAL + 1)); read -r d7 off die < <(verdict)
    if [ "${d7}" != PASS ] && [ "${die}" -eq 1 ] && [ "${off}" -eq 0 ]; then KILLED=$((KILLED + 1)); echo "  [PASS] $1 fails closed ((7d) ${d7}, cores_view_c named), rows (1)-(17) unchanged: $2"; echo "        $(head -c 200 "${X}/why" | head -1)"
    else echo "  [FAIL] $1 does not fail closed ((7d) ${d7}, die ${die}, ${off} OFF row(s) failing): $2"; fi
}
G=src/hal/rpi4/guest.c; M=src/hal/rpi4/main.c; K=tests/check_component_observation.sh
START='        if (am_machine_cores_start(m, &clk) != AM_OK) {'
fresh; edit $G '#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)
            {   /* R0542 (ADR-0081 D7.1-D7.2' '#ifdef AM_CORES
            {   /* R0542 (ADR-0081 D7.1-D7.2'
mut m1 "the cores: block's guard widened to AM_CORES (its H/W/K reads reach C; (7c) cannot see it)"
fresh; edit $G "${START}" "        { unsigned long zz = m->bus.den_serial; (void)zz; }
${START}"
mut m2 "a new read m->bus.den_serial under AM_CORES"
fresh; edit $G '#ifdef AM_CORES
            /* R0542 (ADR-0080 D3.5 (2), D15.6; ADR-0081 D17.3 (c)): the drain behind' '#ifdef AM_CORES_SWITCH
            /* R0542 (ADR-0080 D3.5 (2), D15.6; ADR-0081 D17.3 (c)): the drain behind'
mut m3 "the quiesce's guard narrowed to AM_CORES_SWITCH (a declared C item gone)"
fresh; edit $G "${START}" "        (void)am_machine_cores_peek(m);
${START}"
mut m4 "a new bare-m call under AM_CORES"
fresh; edit $M '#ifndef AM_CORES_FRAME_HASH   /* R0542' '#ifndef AM_CORES   /* R0542'
mut m5 "main.c's window skip widened to #ifndef AM_CORES (R17 (e) (2) appears in C)"
fresh; edit $K 'C => { AM_CORES => 1 }' 'C => { AM_CORES => 1, AM_CORES_SWITCH => 1 }'
mut m6 "the view defined with AM_CORES_SWITCH"
fresh; edit $K 'C => { AM_CORES => 1 }' 'C => { AM_CORES => 1, AM_CORES_FRAME_HASH => 1 }'
mut m7 "the view defined with AM_CORES_FRAME_HASH"
fresh; edit $K 'C => { AM_CORES => 1 }' 'C => { }'
mut m8 "the view defined empty (every declared item gone)"
fresh; edit $K "quiesce(&m->bus) != AM_OK)'\"
            => [1," "quiesce_X(&m->bus) != AM_OK)'\"
            => [1,"
mut m9 "a declared R18 (a) key misspelt in the row's list"
fresh; edit $G '#ifdef AM_CORES_SWITCH
                    {   /* R0542 (ADR-0081 D10.2 (c)' '#ifdef AM_CORES
                    {   /* R0542 (ADR-0081 D10.2 (c)'
mut m10 "a K-only block (the field-end read) widened to AM_CORES"
fresh; edit $G '                am_cores_stall_t sr = m->bus.stall;
                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);' '                am_cores_stall_t sr = m->bus.stall;
                am_cores_stall_t sr3 = m->bus.stall; (void)sr3;
                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);'
mut m11 "a third m->bus.stall copy under AM_CORES (R18 (a): 3 sites, declared 2)"
fresh; edit $G "${START}" "#if defined(AM_CORES) && !defined(AM_CORES_FRAME_HASH)
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
mut m12 "a read under defined(AM_CORES) && !defined(AM_CORES_FRAME_HASH)"
fresh; edit $G "${START}" "#if defined(AM_CORES_FRAME_HASH)
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
neg n1 "a read under defined(AM_CORES_FRAME_HASH) only (not in C)"
fresh; edit $G "${START}" "#if defined(AM_CORES) && sizeof(int) == 4
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
die_ e1 "a conditional the evaluator cannot evaluate (sizeof) inside an AM_CORES* conditional"
fresh; edit $G "${START}" "#ifdef AM_CORES
#else
#elif 1
#endif
${START}"
die_ e2 "an #elif that names no AM_CORES* macro inside an AM_CORES* conditional"
fresh; edit $G "${START}" "#ifdef AM_CORES
#endif
#endif
${START}"
die_ e3 "an unbalanced #endif (no open conditional)"
fresh; printf '#ifdef AM_CORES\n' >> "${X}/t/${G}"
die_ e3b "an unclosed AM_CORES conditional at the end of a file"
fresh; edit $G "${START}" "#if !defined(AM_CORES_SWITCH)
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
mut e4 "#if !defined(AM_CORES_SWITCH) is resolved ON in the C view (the read in it is seen)"
fresh; edit $G "${START}" "#if defined(AM_CORES) && defined(AM_CORES_SWITCH)
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
neg n2 "a read under defined(AM_CORES) && defined(AM_CORES_SWITCH) is resolved OFF in the C view"
fresh; edit $G "${START}" "#if defined(AM_CORES_SWITCH)
#elif defined(AM_CORES)
        { unsigned long zz = m->bus.spins; (void)zz; }
#endif
${START}"
mut e5 "an #elif defined(AM_CORES) after an #if defined(AM_CORES_SWITCH) is taken in C (the read in it is seen)"
echo "mutate_observation_7d: ${KILLED}/${TOTAL} killed"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${BAD}" -eq 0 ]
