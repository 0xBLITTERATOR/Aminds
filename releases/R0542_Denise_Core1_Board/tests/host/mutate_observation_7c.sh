#!/usr/bin/env bash
#
# mutate_observation_7c.sh - R0542 (ADR-0081 D17.6, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 5.5.3): THE MUTANTS OF ROW (7c)'s EXTENSION. Row (7c) of tests/check_component_observation.sh runs all of row
# (17) in the cores view and requires exactly ADR-0081 D17.4's list. Each mutant below is an edit of a scratch copy of the tree (the working
# tree is never edited), placed under an AM_CORES* conditional so that the OFF view - rows (1)-(17), the default images' text - is the
# base's; the mutant is KILLED when (7c) FAILs and rows (1)-(17) still PASS (the extension sees what the OFF view cannot). Every mutant must
# be killed; the identity case (no edit) must pass every row.
#   M1 rev 1's standalone hashing sink passed as disp in the H image (R16 (g) (ii))
#   M2 a machine read added to ks_on_status (R18 (c))
#   M3 a copy written atomic_load_explicit(&m->...) (R18 (b): one more &m->)
#   M4 a fourth kind of m-> read added to the stage's cores: block (R18 (a): an undeclared path) - "an extra read"
#   M5 a fourth stall-record copy (R18 (a): bus.stall at 4 sites, declared 3)
#   M6 the step's stall copy removed (R18 (a): bus.stall at 2 sites) - "a missing declared item"
#   M7 the window call restored in the H/W branch (R17 (e) (2)'s two declared findings gone)
#   M8 the quiesce removed from the status block (R18 (a) bus gone and R18 (b)'s &m-> count back to 3)
# Usage: bash mutate_observation_7c.sh      prints "n/n killed"; exit 0 iff every mutant is killed and the identity passes
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_m7c.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
fresh() {
    rm -rf "${X}/t"; mkdir -p "${X}/t"
    ( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard -- src include tools tests/check_component_observation.sh | tar --null -T - -c ) | tar -x -C "${X}/t"
}
edit() {   # edit <file> <old> <new>: the first occurrence, which must exist
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:60]); open(p,"w").write(t.replace(o,n,1))' "${X}/t/$1" "$2" "$3"
}
verdict() {   # -> "<7c PASS|FAIL> <number of FAIL lines among rows (1)-(17)>"
    local out c7 off
    out="$(bash "${X}/t/tests/check_component_observation.sh" 2>&1)"
    if printf '%s\n' "${out}" | grep -q '^\s*\[PASS\] (7c) '; then c7=PASS; else c7=FAIL; fi
    off=$(printf '%s\n' "${out}" | grep -E '^\s*\[FAIL\] \(([0-9]|1[0-7])\) ' | wc -l)
    printf '%s\n' "${out}" | grep -E '^\s*\[FAIL\] \(7c\)' | sed 's/^\s*\[FAIL\] (7c) //; s/^\(.\{0,300\}\).*/\1/' > "${X}/why"
    echo "${c7} ${off}"
}
KILLED=0; TOTAL=0; BAD=0
echo "=== R0542 mutate_observation_7c.sh: row (7c)'s extension (ADR-0081 D17.6) against eight mutants of the cores view ==="
fresh
read -r C7 OFF < <(verdict)
if [ "${C7}" = PASS ] && [ "${OFF}" -eq 0 ]; then echo "  [PASS] identity: (7c) and rows (1)-(17) pass on the tree as it is"
else echo "  [FAIL] identity: (7c) ${C7}, ${OFF} OFF-view row(s) failing"; BAD=1; fi
mut() {   # mut <id> <description>; the edits already applied to a fresh copy
    local c7 off
    TOTAL=$((TOTAL + 1))
    read -r c7 off < <(verdict)
    if [ "${c7}" = FAIL ] && [ "${off}" -eq 0 ]; then KILLED=$((KILLED + 1)); echo "  [PASS] $1 killed by (7c), rows (1)-(17) unchanged: $2"; echo "        (7c): $(head -c 300 "${X}/why")"
    else echo "  [FAIL] $1 survives or leaks into the OFF view ((7c) ${c7}, ${off} OFF row(s) failing): $2"; fi
}
fresh; edit src/hal/rpi4/main.c '        ks = guest_run_kickstart(&g_machine, &g_fb_sink, &g_audio_sink,' '#ifdef AM_CORES_FRAME_HASH
        ks = guest_run_kickstart(&g_machine, bh_frame_sink(), &g_audio_sink,
#else
        ks = guest_run_kickstart(&g_machine, &g_fb_sink, &g_audio_sink,
#endif'
mut M1 "rev 1's bh_frame_sink() as disp (R16 (g) (ii))"
fresh; edit src/hal/rpi4/main.c 'static void ks_on_status(void *ctx, uint64_t seconds)
{' 'static void ks_on_status(void *ctx, uint64_t seconds)
{
#ifdef AM_CORES_FRAME_HASH
    put_dec(g_machine.bus.fqw);
#endif'
mut M2 "a machine read in ks_on_status (R18 (c))"
fresh; edit src/hal/rpi4/guest.c '                o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;
                board_cores_status_print(&o);' '                o.pub = atomic_load_explicit(&m->cores.P.pub, memory_order_seq_cst); o.repl = m->denise.replayed_serial;
                board_cores_status_print(&o);'
mut M3 "a copy written atomic_load_explicit(&m->...) (R18 (b))"
fresh; edit src/hal/rpi4/guest.c '                o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;
                board_cores_status_print(&o);' '                o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial;
                o.mw = m->bus.spins;
                board_cores_status_print(&o);'
mut M4 "an extra read, a path not on the list (R18 (a))"
fresh; edit src/hal/rpi4/guest.c '                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);' '                board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);
                sr = m->bus.stall;'
mut M5 "a fourth read of the stall record (R18 (a): 4 sites, declared 3)"
fresh; edit src/hal/rpi4/guest.c 'the printer takes it, not m */
                am_cores_stall_t sr = m->bus.stall;' 'the printer takes it, not m */
                am_cores_stall_t sr = { 0 };   /* MUTANT M6 */'
mut M6 "a missing declared item: the step's stall copy gone (R18 (a): 2 sites, declared 3)"
fresh; edit src/hal/rpi4/main.c '#ifndef AM_CORES_FRAME_HASH   /* R0542 (ADR-0081 D8.3, R-BF-WINDOW)' '#if 1   /* MUTANT M7: the window call restored in the H and W images (ADR-0081 D8.3, R-BF-WINDOW)'
mut M7 "the window call restored in the H/W branch (R17 (e) (2) gone)"
fresh; edit src/hal/rpi4/guest.c '            if (am_bus_cores_quiesce(&m->bus) != AM_OK) {' '            if (0) {'
mut M8 "the quiesce removed (R18 (a) bus gone, R18 (b) &m-> back to 3)"
echo "mutate_observation_7c: ${KILLED}/${TOTAL} killed"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${BAD}" -eq 0 ]
