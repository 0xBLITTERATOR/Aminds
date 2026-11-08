#!/usr/bin/env bash
# R0553 mutants (ADR-0042 Amendment A1, A1.5 items 2 and 4; A1.3). R0551's mutate_scroll_delayed_load.sh pattern, reduced to the one
# file R0553 changes: each variant is a SCRATCH copy of src/machine/am_denise.c (never the repository's), edited by pattern (exit 3 if
# the pattern is absent: a vacuous mutant is an error), and test_denise_sprq.c - always the repository's - is built against it with the
# libraries' flags. M0 (no edit) must pass; every other mutant must FAIL, and on the case named for it. The measured kill set of every
# mutant is printed for the record (docs/gate3_implementation_notes.md).
#
# SELFTEST-NEUTRAL (D3-A1, "the default build is byte-identical to the A1 build"): the object compiled from am_denise.c without
# AM_DENISE_SPRQ_SELFTEST equals the object compiled from a copy with the self-test blocks stripped as the structural check strips them.
#   mutate_denise_sprq.sh [mutant-id ...]      (no argument: all)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
CF="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
cd "$REPO" || exit 2

edit() {      # <file> <old> <new> : by pattern, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
move_top() {  # <file>: the sprite re-derivation moved from the end of den_tick to its top, after the hpos 0 rotation
    python3 -I - "$1" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f = sys.argv[1]
t = open(f, encoding='utf-8').read()
a = t.find('    if (hpos == 0u && den->den_spr_quiet == 0u) {')
b = t.find('\n    }\n}\n', a)
anchor = '        den->den_line_vpos = (uint16_t)vpos;\n    }\n'
c = t.find(anchor)
if a < 0 or b < 0 or c < 0 or c > a: sys.exit(1)
block = t[a:b + len('\n    }\n')]
t = t[:a] + t[b + len('\n    }\n'):]
c = t.find(anchor) + len(anchor)
open(f, 'w', encoding='utf-8').write(t[:c] + block + t[c:])
PY
}

PRED_OLD='den->spr_out[n] != 0u || den->spr_sr_a[n] != 0u || den->spr_sr_b[n] != 0u
                    || (den->spr_armed[n] != 0u && (den->spr_data[n] != 0u || den->spr_datb[n] != 0u))'
m_M0()      { :; }
m_DATA()    { edit "$1" '(den->spr_data[n] != 0u || den->spr_datb[n] != 0u)' '0'; }
m_DATB()    { edit "$1" '(den->spr_data[n] != 0u || den->spr_datb[n] != 0u)' '(den->spr_data[n] != 0u)'; }
m_SHIFT()   { edit "$1" ' || den->spr_sr_a[n] != 0u || den->spr_sr_b[n] != 0u' ''; }
m_OUT()     { edit "$1" 'den->spr_out[n] != 0u || den->spr_sr_a[n] != 0u' 'den->spr_sr_a[n] != 0u'; }
m_EVERY()   { edit "$1" 'if (hpos == 0u && den->den_spr_quiet == 0u) {' 'if (den->den_spr_quiet == 0u) {'; }
m_TOP()     { move_top "$1"; }
m_D1()      { edit "$1" "$PRED_OLD" 'den->spr_armed[n] != 0u || den->spr_sr_left[n] != 0u || den->spr_out[n] != 0u'; }
m_COLLTAB() { edit "$1" '{ 0u, 1u, 28u, 2u,' '{ 0u, 28u, 1u, 2u,'; }
m_COLLBIT() { edit "$1" 'uint32_t hm = hits;' 'uint32_t hm = hits & 0xFFFEu;'; }

variant() {   # <id> <description> <killer case names...>
    local id="$1" desc="$2"; shift 2
    local d="$W/$id" k missing=""
    mkdir -p "$d/src/machine"
    cp src/machine/am_denise.c "$d/src/machine/"
    "m_$id" "$d/src/machine/am_denise.c" || exit 3
    gcc $CF -I"$d/src/machine" -Iinclude "$HERE/test_denise_sprq.c" -o "$d/t" > "$d/build.log" 2>&1 \
        || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/t" > "$d/out" 2>&1; local r=$?
    if [ "$id" = M0 ]; then
        [ $r = 0 ] && ok "M0 ($desc): passes" || bad "M0 FAILS ($r)"
        return
    fi
    local kills
    kills=$(sed -n 's/^  \[FAIL\] \([A-Z0-9]*\):.*/\1/p' "$d/out" | sort -u | tr '\n' ' ' | sed 's/ $//')
    for k in "$@"; do case " $kills " in *" $k "*) ;; *) missing="$missing $k";; esac; done
    if [ $r != 0 ] && [ -z "$missing" ]; then ok "$id ($desc): killed by [$kills]"
    else bad "$id ($desc): exit $r, kill set [$kills], named killers not failing:[$missing]"; fi
}

selftest_neutral() {
    local d="$W/neutral"
    mkdir -p "$d"
    sed '/^#ifdef AM_[A-Z_]*_SELFTEST/,/^#endif/d' src/machine/am_denise.c > "$d/am_denise.c"
    gcc $CF -Iinclude -Isrc/machine -c src/machine/am_denise.c -o "$d/a.o" || { bad "SELFTEST-NEUTRAL: build"; return; }
    gcc $CF -Iinclude -Isrc/machine -c "$d/am_denise.c" -o "$d/b.o" || { bad "SELFTEST-NEUTRAL: build of the stripped copy"; return; }
    objcopy -O binary --only-section=.text "$d/a.o" "$d/a.text"; objcopy -O binary --only-section=.text "$d/b.o" "$d/b.text"
    objcopy -O binary --only-section=.rodata "$d/a.o" "$d/a.ro"; objcopy -O binary --only-section=.rodata "$d/b.o" "$d/b.ro"
    if cmp -s "$d/a.text" "$d/b.text" && cmp -s "$d/a.ro" "$d/b.ro"; then
        ok "SELFTEST-NEUTRAL: am_denise.c's .text and .rodata are byte-identical with the self-test blocks stripped (D3-A1)"
    else
        bad "SELFTEST-NEUTRAL: the default build differs from the stripped copy"
    fi
}

echo "R0553 mutants of the machine's sprite predicate and the collision walk (ADR-0042 Amendment A1)"
ALL="M0 DATA DATB SHIFT OUT EVERY TOP D1 COLLTAB COLLBIT"
[ $# -gt 0 ] && ALL="$*"
for id in $ALL; do
    case $id in
    M0)      variant M0 "no edit" ;;
    DATA)    variant DATA "the data terms dropped: an armed channel is admitted whatever its data" STATICDATA STATICDATB ;;
    DATB)    variant DATB "the single-word mutant: only SPRxDATA tested" STATICDATB ;;
    SHIFT)   variant SHIFT "the shifter terms dropped" DISARMWRAP ;;
    OUT)     variant OUT "spr_out dropped (state and SAFETY only)" OUTWITNESS ;;
    EVERY)   variant EVERY "placement: re-derived at every clock" MIDLINE ;;
    TOP)     variant TOP "placement: re-derived at the top of the hpos 0 tick" TOPWITNESS ;;
    D1)      variant D1 "the pre-R0553 predicate (ADR-0042 D1): safe, but A1 never fires" ARMEDZERO ;;
    COLLTAB) variant COLLTAB "A1.3: two de Bruijn entries swapped" COLLWALK ;;
    COLLBIT) variant COLLBIT "A1.3: the walk skips bit 0 (PF1-PF2)" COLLWALK ;;
    *) echo "unknown mutant $id"; exit 2 ;;
    esac
done
[ $# -eq 0 ] && selftest_neutral
[ $fail = 0 ] && echo "ALL PASS" || echo "SOME FAILED"
exit $fail
