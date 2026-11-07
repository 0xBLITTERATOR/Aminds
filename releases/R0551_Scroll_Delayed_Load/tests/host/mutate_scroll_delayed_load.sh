#!/usr/bin/env bash
# R0551 mutants (specs/scroll_delayed_load.md section 2; ADR-0037 Amendment A1). R0549's mutate_idle_claim.sh pattern: each variant is
# built from a SCRATCH copy of src/, include/ and reference/ (never the repository); the same edit is made to the machine's Denise
# (src/machine/am_denise.c, include/aminds/am_denise.h) and to the Reference's (reference/src/machine/am_chipset.c,
# reference/include/aminds/am_chipset.h), by pattern ('@' in a pattern is the tree's state prefix: "den->" in the machine, "chipset->" in
# the Reference; '%' is the step's first parameter), exit 3 if a pattern is absent (a vacuous mutant is an error). test_scroll_delayed_load.c
# - always the repository's - is built against each tree's library sources with the libraries' flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra
# -Werror; the Reference adds -Wframe-larger-than=4500000). M0 (no edit) must pass in both trees; every other mutant must FAIL in both, and
# on every case named for it. M10 is the unchanged tree (the four files at the commit before R0551's code, a22216d9). M-HIST is the cores
# layout's (machine only: the Reference has no cores layout): its killer is R0541's T-LAYOUT, built with AM_CORES. The measured kill set of
# every mutant in each tree is printed for the record (docs/gate3_implementation_notes.md).
#   mutate_scroll_delayed_load.sh [mutant-id ...]      (no argument: all)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
BASE_COMMIT=a22216d9
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
CF="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
CFR="$CF -Wframe-larger-than=4500000"
ATOM=""
case "$(uname -m)" in aarch64|arm64) ATOM="-mno-outline-atomics";; esac
cd "$REPO" || exit 2

edit() {      # <file> <tree: m|r> <old> <new> : by pattern, exit 3 if absent
    python3 -I - "$1" "$2" "$3" "$4" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, tree, old, new = sys.argv[1:5]
pre, par = ('den->', 'am_denise_t *den') if tree == 'm' else ('chipset->', 'am_chipset_t *chipset')
old = old.replace('@', pre).replace('%', par); new = new.replace('@', pre).replace('%', par)
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
replace_fn() { # <file> <tree> <new function text>: den_shift_cck's definition up to the self-test block, replaced
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, tree, new = sys.argv[1:4]
pre, par = ('den->', 'am_denise_t *den') if tree == 'm' else ('chipset->', 'am_chipset_t *chipset')
new = new.replace('@', pre).replace('%', par)
t = open(f, encoding='utf-8').read()
a = t.find('static void den_shift_cck(' + par)
b = t.find('#ifdef AM_DENISE_HOISTS_SELFTEST', a)
if a < 0 or b < 0: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t[:a] + new + '\n' + t[b:])
PY
}
build() {     # <tree> <out>: both trees' library objects and the two test binaries
    local t="$1" o="$2" f
    mkdir -p "$o"
    for f in "$t"/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CF -I'$t/include' -c '{}' -o '$o/new_'\$(basename {} .c).o" || return 1
    for f in "$t"/reference/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CFR -I'$t/reference/include' -c '{}' -o '$o/ref_'\$(basename {} .c).o" || return 1
    gcc $CF -I"$t/include" "$HERE/test_scroll_delayed_load.c" "$o"/new_*.o -lm -o "$o/tsd" || return 1
    gcc $CF -DR0551_TREE_REFERENCE -I"$t/reference/include" "$HERE/test_scroll_delayed_load.c" "$o"/ref_*.o -lm -o "$o/tsd_ref" || return 1
}
build_layout() { # <tree> <out>: the cores library (AM_CORES) and R0541's T-LAYOUT
    local t="$1" o="$2" f R41="$REPO/releases/R0541_Denise_Core1/tests/host" R28="$REPO/releases/R0528_Presentation/tests/host"
    mkdir -p "$o"
    for f in "$t"/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CF -DAM_CORES $ATOM -I'$t/include' -c '{}' -o '$o/cores_'\$(basename {} .c).o" || return 1
    gcc $CF -DAM_CORES -I"$t/include" -I"$R28" -I"$R41" "-DR0541_LIB_FLAGS=\"mutant M-HIST: AM_CORES\"" "-DR0541_SRC=\"$t\"" \
        "$R41/test_cores_layout.c" "$o"/cores_*.o -lm -lpthread -o "$o/layout" || return 1
}
kills() {     # <output file>: the case names that failed, one line
    sed -n 's/^  \[FAIL\] \([^:]*\):.*/\1/p' "$1" | sort -u | tr '\n' ';' | sed 's/;$//; s/;/; /g'
}
variant() {   # <id> <description> <edit function> <killer case names...>
    local id="$1" desc="$2" fn="$3"; shift 3
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    "$fn" "$d/tree" || exit 3
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/bin/tsd" > "$d/out" 2>&1; local r1=$?
    "$d/bin/tsd_ref" > "$d/out_ref" 2>&1; local r2=$?
    if [ "$id" = M0 ]; then
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "M0 ($desc): passes in both trees" || bad "M0 FAILS (machine $r1, reference $r2)"
        return
    fi
    local k missing=""
    for k in "$@"; do
        grep -qF "[FAIL] $k:" "$d/out" || missing="$missing machine:'$k'"
        grep -qF "[FAIL] $k:" "$d/out_ref" || missing="$missing reference:'$k'"
    done
    if [ $r1 != 0 ] && [ $r2 != 0 ] && [ -z "$missing" ]; then
        ok "$id ($desc): KILLED in both trees by the named cases"
    else
        bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing)"
    fi
    echo "         measured, machine:   $(kills "$d/out")"
    echo "         measured, Reference: $(kills "$d/out_ref")"
}
both() {      # <tree root> <edit-args...>: the same edit in the machine's Denise file and the Reference's
    local t="$1" which="$2"; shift 2
    case "$which" in
        c) edit "$t/src/machine/am_denise.c" m "$@" && edit "$t/reference/src/machine/am_chipset.c" r "$@" ;;
        h) edit "$t/include/aminds/am_denise.h" m "$@" && edit "$t/reference/include/aminds/am_chipset.h" r "$@" ;;
    esac
}

# --- the patterns (the shipped text, exactly) ---
DEPTH_IF='    if (@den_dl.n == AM_DEN_DL_DEPTH) {
        for (j = 1u;'
HMASK='                if (hires) {
                    d &= 7u;                                  /* C-DN12 (D2 a): in hires only bits 2-0 act */
                }'
LOADCOND='                            && a >= T && ((a - T) & (W - 1u)) == 0u) {'
AGEQ0='                    unsigned a = (unsigned)@den_dl.age[j] + q0[P];
'
DROPLOOP='                    for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry: no longer pending for P */
                        @den_dl.pend[j] = (uint8_t)(@den_dl.pend[j] & (uint8_t)~(1u << P));'
BQOUT='    bq[0] = (uint8_t)(lanes & 0xFFu);
    bq[1] = (uint8_t)((lanes >> 8) & 0xFFu);'

m0()  { :; }
# M1 and M1b move the load offset and put the difference back as a DELAY LINE after the serializer (the instrument's history tap, Gate 1's
# DL_PHI): two (M1) or six (M1b) periods, kept in two words of the colour clock's output lanes. The delay line is STATE, as the instrument's
# den_hist was: the quiescence predicate waits for it to drain and the reset clears it (without that, a quiet run would cut a word's tail
# and a stale carry would leak between machines - an artifact, not the mutant). The two words are file-scope tentative definitions,
# declared before the step and before the reset (C allows the repetition).
M1DECL='static uint32_t m1_p1, m1_p2;   /* MUTANT M1/M1b: the delay line after the load (two clocks of output lanes) */
'
m1common() {
    both "$1" c 'static void den_shift_cck(%, int hires, uint8_t bpu,' "${M1DECL}static void den_shift_cck(%, int hires, uint8_t bpu," &&
    both "$1" c 'static const am_den_dl_t k_den_dl_reset;' "static const am_den_dl_t k_den_dl_reset;
${M1DECL}" &&
    both "$1" c '
            && @den_dl.n == 0u) {' '
            && @den_dl.n == 0u && m1_p1 == 0u && m1_p2 == 0u) {' &&
    both "$1" c '    @den_dl = k_den_dl_reset;' '    @den_dl = k_den_dl_reset; m1_p1 = 0u; m1_p2 = 0u;'
}
m1()  { both "$1" h '#define AM_DEN_DL_OFFSET 6u' '#define AM_DEN_DL_OFFSET 4u' && m1common "$1" &&
        both "$1" c "$BQOUT" "    { uint32_t m1_cur = lanes; lanes = (m1_p1 >> 16) | (m1_cur << 16); m1_p1 = m1_cur; }
$BQOUT"; }
m1b() { both "$1" h '#define AM_DEN_DL_OFFSET 6u' '#define AM_DEN_DL_OFFSET 0u' && m1common "$1" &&
        both "$1" c "$BQOUT" "    { uint32_t m1_cur = lanes; lanes = (m1_p2 >> 16) | (m1_p1 << 16); m1_p2 = m1_p1; m1_p1 = m1_cur; }
$BQOUT"; }
m2c() { both "$1" c "$LOADCOND" '                            && a >= T) { (void)W;'; }
m3()  { both "$1" c "$DEPTH_IF" '    if (@den_dl.n == 1u) {
        for (j = 1u;'; }
m4()  { both "$1" c 'unsigned d = (P == 0u) ? (unsigned)pf1h : (unsigned)pf2h;' 'unsigned d = (unsigned)pf1h + 0u * (unsigned)pf2h;'; }
m5()  { both "$1" c "$HMASK" ''; }
m6()  { both "$1" c "$AGEQ0" "$AGEQ0                    if (((@den_dl.pend[j] >> P) & 1u) != 0u && a > T && ((a - T) & (W - 1u)) != 0u) { @den_dl.pend[j] = (uint8_t)(@den_dl.pend[j] & (uint8_t)~(1u << P)); }
"; }
m8()  { both "$1" c "$DEPTH_IF" '    if (@den_dl.n == AM_DEN_DL_DEPTH) {
        return;
        for (j = 1u;'; }
m9()  { both "$1" c "$HMASK" '                d &= 7u;'; }
m10() { git show "$BASE_COMMIT:src/machine/am_denise.c" > "$1/src/machine/am_denise.c" &&
        git show "$BASE_COMMIT:include/aminds/am_denise.h" > "$1/include/aminds/am_denise.h" &&
        git show "$BASE_COMMIT:reference/src/machine/am_chipset.c" > "$1/reference/src/machine/am_chipset.c" &&
        git show "$BASE_COMMIT:reference/include/aminds/am_chipset.h" > "$1/reference/include/aminds/am_chipset.h"; }
# The per-period form of R2 (the specification's own text, written out; test_denise_hoists proves the shipped clock form equal to it):
# the mutants whose definition is per period (M2's level compare, M11's late rate) replace den_shift_cck by this text, one expression edited.
PPFN='static void den_shift_cck(%, int hires, uint8_t bpu,
                          uint8_t pf1h, uint8_t pf2h, uint8_t bq[4])
{
    /* MUTANT (the per-period form of R2): MUTANT_NOTE */
    static uint32_t m11_hh;
    am_den_dl_t *dl = &@den_dl;
    unsigned q;

    for (q = 0u; q < 4u; q++) {
        unsigned i, j, P, hr;
        uint8_t b = 0u;

        m11_hh = (m11_hh << 1) | (hires ? 1u : 0u);
        hr = RATE_EXPR;
        if (@den_pf_quiet == 0u) {
            unsigned W = hr ? 16u : 32u;
            for (P = 0u; P < 2u; P++) {
                unsigned d = (P == 0u) ? (unsigned)pf1h : (unsigned)pf2h, T;
                if (hr) d &= 7u;
                T = AM_DEN_DL_OFFSET + 2u * d;
                for (j = 0u; j < (unsigned)dl->n; j++) {
                    unsigned a = (unsigned)dl->age[j];
                    if (((dl->pend[j] >> P) & 1u) != 0u && LOAD_EXPR) {
                        unsigned o;
                        for (i = P; i < 6u; i += 2u) @den_sr[i] = dl->w[j][i];
                        dl->left[P] = 16u;
                        for (o = 0u; o <= j; o++) dl->pend[o] = (uint8_t)(dl->pend[o] & (uint8_t)~(1u << P));
                    }
                }
            }
            if (hr || (q & 1u) == 0u) {
                uint8_t out = 0u;
                for (i = 0u; i < 6u; i++) {
                    P = i & 1u;
                    if (dl->left[P] > 0u) { out = (uint8_t)(out | (uint8_t)(((@den_sr[i] >> 15) & 1u) << i)); @den_sr[i] = (uint16_t)(@den_sr[i] << 1); }
                }
                for (P = 0u; P < 2u; P++) if (dl->left[P] > 0u) dl->left[P]--;
                @den_out = out;
            }
            for (i = 0u; i < 6u; i++) if (bpu != 7u && (unsigned)(i + 1u) <= (unsigned)bpu) b = (uint8_t)(b | (uint8_t)(((@den_out >> i) & 1u) << i));
            {
                unsigned r = 0u;
                for (j = 0u; j < (unsigned)dl->n; j++) {
                    dl->age[j]++;
                    if (dl->pend[j] != 0u && dl->age[j] <= AM_DEN_DL_STALE) {
                        if (r != j) { for (i = 0u; i < 6u; i++) dl->w[r][i] = dl->w[j][i]; dl->age[r] = dl->age[j]; dl->pend[r] = dl->pend[j]; }
                        r++;
                    }
                }
                dl->n = (uint8_t)r;
            }
            @den_sr_left = (dl->left[0] > dl->left[1]) ? dl->left[0] : dl->left[1];
        }
        bq[q] = b;
    }
}
'
pp() { local t="$1" note="$2" rate="$3" cond="$4"
       local f="${PPFN//MUTANT_NOTE/"$note"}"; f="${f//RATE_EXPR/"$rate"}"; f="${f//LOAD_EXPR/"$cond"}"   # quoted: no '&' substitution (bash 5.2)
       replace_fn "$t/src/machine/am_denise.c" m "$f" && replace_fn "$t/reference/src/machine/am_chipset.c" r "$f"; }
m11() { pp "$1" "M11: the shift rate (and everything that follows HIRES in the period) six periods late" '(m11_hh >> 6) & 1u' 'a >= T && ((a - T) & (W - 1u)) == 0u'; }   # W is 16 or 32: the shipped spelling ('%' is the edit helpers' parameter placeholder)
m2()  { pp "$1" "M2: a level compare - a pending word loads as soon as its age has reached the target, no waiting a whole word" '(hires ? 1u : 0u) + 0u * m11_hh' 'a >= T + 0u * W'; }
m12()  { both "$1" h '#define AM_DEN_DL_STALE  68u' '#define AM_DEN_DL_STALE  128u'; }
m12b() { both "$1" h '#define AM_DEN_DL_STALE  68u' '#define AM_DEN_DL_STALE  67u'; }
m13()  { both "$1" c '                        load[P] = j;
' '                        load[P] = j;
                        @den_dl.pend[j] = (uint8_t)(@den_dl.pend[j] & (uint8_t)~(1u << P));
' && both "$1" c 'for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry' 'for (j = load[P]; j <= load[P]; j++) {         /* the loader and every older entry'; }
m14()  { both "$1" c 'for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry' 'for (j = 0u; j < load[P] && j < AM_DEN_DL_DEPTH; j++) { @den_dl.pend[j] = 0u; }   /* MUTANT M14: an older entry loses BOTH parities */
                    for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry'; }
m14b() { both "$1" c 'for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry' 'for (j = (load[P] > 0u) ? load[P] - 1u : 0u; j <= load[P]; j++) {         /* the loader and every older entry'; }
mquiet() { both "$1" c '
            && @den_dl.n == 0u) {' ') {'; }
mreset() { both "$1" c '    @den_dl = k_den_dl_reset;' '    @den_dl.left[0] = 0u; @den_dl.left[1] = 0u; (void)k_den_dl_reset;'; }

run_mhist() {
    local d="$W/M-HIST"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    edit "$d/tree/include/aminds/am_denise.h" m '    am_den_dl_t den_dl;          /* R0551 (ADR-0037 A1, D7-A1): replaces den_hist[6] in place; the Reference keeps den_hist unwritten (R-DNHIST-REF) */
' '' || exit 3
    edit "$d/tree/include/aminds/am_denise.h" m '        _Alignas(128) _Atomic uint32_t ring_r;
' '        _Alignas(128) _Atomic uint32_t ring_r;
        am_den_dl_t den_dl;   /* MUTANT M-HIST: the pending-load state in cell R (core 0 writes ring_r here) */
' || exit 3
    build_layout "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "M-HIST: the cores build failed (a compile-time kill is a kill):"; tail -3 "$d/build.log"; ok "M-HIST (the state in cell R): KILLED at compile time"; return; }
    "$d/bin/layout" > "$d/out" 2>&1; local r=$?
    if [ $r != 0 ] && grep -q '\[FAIL\] (2)' "$d/out"; then
        ok "M-HIST (the machine's pending-load state moved into cell R): KILLED by T-LAYOUT (2), a 64-byte line holding words of two owners"
    else
        bad "M-HIST survives T-LAYOUT (rc $r)"
    fi
    grep -E '\[FAIL\]|line @' "$d/out" | head -3 | sed 's/^/         /'
}

want() { [ $# -eq 0 ] && return 0; local x; for x in "${SEL[@]}"; do [ "$x" = "$1" ] && return 0; done; return 1; }
SEL=("$@")
sel() { [ ${#SEL[@]} -eq 0 ] || want "$1"; }

echo "== R0551 mutants of the delayed load (both trees)"
sel M0   && variant M0   "the unedited copy, the control" m0
sel M1   && variant M1   "load offset 4, the output delayed 2 periods" m1 "T-DEC-MISS (high edge)" "T-HSW-UP d0" "T-HSW-UP d5" "T-HSW-DOWN d0" "T-STALE" "T-STALE-EDGE"
sel M1b  && variant M1b  "load offset 0 (at the landing), the output delayed 6" m1b "T-INC-WINDOW" "T-DEC-EARLY" "T-DEC-LAST" "T-QUEUE-FOUR" "T-LOST" "T-REMOVE" "T-HSW-UP d0" "T-HSW-UP d5" "T-HSW-DOWN d0" "T-STALE" "T-STALE-EDGE" "T-DROP-TWO"
sel M2   && variant M2   "a level compare: no waiting a whole word" m2 "T-DEC-MISS (low edge)" "T-DEC-MISS (high edge)" "T-DEC-LAST" "T-QUEUE-FOUR" "T-LOST" "T-REMOVE" "T-STALE" "T-STALE-EDGE" "T-DROP-TWO"
sel M2c  && variant M2c  "M2's edit made in the shipped clock form (compared at q0 only: weaker than the per-period M2, recorded)" m2c "T-DEC-MISS (low edge)" "T-DEC-MISS (high edge)" "T-DEC-LAST" "T-QUEUE-FOUR" "T-LOST" "T-REMOVE" "T-STALE" "T-STALE-EDGE"
sel M3   && variant M3   "one pending word instead of three" m3 "T-CONST d15" "T-HIRES-INC" "T-OVERFLOW"
sel M4   && variant M4   "the even planes read PF1H" m4 "T-ODDEVEN"
sel M5   && variant M5   "hires bit 3 not masked (C-DN12 dropped)" m5 "T-HIRES-MASK d8"
sel M6   && variant M6   "a missed word is dropped at once" m6 "T-DEC-LAST" "T-STALE-EDGE"
sel M8   && variant M8   "the fourth landing dropped instead of the oldest" m8 "T-OVERFLOW"
sel M9   && variant M9   "a lores delay masked to three bits" m9 "T-CONST d12" "T-CONST d15" "T-OVERFLOW" "T-STALE" "T-STALE-EDGE" "T-ACROSS-HPOS0"
sel M10  && variant M10  "the old tap restored: the four files at $BASE_COMMIT" m10 "T-DASH" "T-INC-BEFORE" "T-INC-WINDOW" "T-INC-AFTER" "T-DEC-MISS (low edge)" "T-DEC-MISS (high edge)" "T-DEC-LATE" "T-DEC-LAST" "T-ODDEVEN" "T-HIRES-INC" "T-HIRES-MASK d8" "T-NOLOAD" "T-OVERFLOW" "T-QUEUE-FOUR" "T-LOST" "T-REMOVE" "T-HSW-UP d0" "T-HSW-UP d5" "T-HSW-DOWN d0" "T-STALE" "T-STALE-EDGE" "T-DROP-TWO"
sel M11  && variant M11  "the shift rate follows HIRES six periods late" m11 "T-HSW-UP d0" "T-HSW-UP d5" "T-HSW-DOWN d0"
sel M12  && variant M12  "the stale cut at 128 instead of 68" m12 "T-STALE"
sel M12b && variant M12b "the stale cut at 67: no load at age 68" m12b "T-STALE-EDGE"
sel M13  && variant M13  "an older pending entry survives a younger load (draft 1)" m13 "T-LOST" "T-DROP-TWO"
sel M14  && variant M14  "a load drops the older entries of both parities" m14 "T-OVERFLOW"
sel M14b && variant M14b "a load drops only the next-older entry" m14b "T-DROP-TWO"
sel M-QUIET && variant M-QUIET "the quiescence predicate without 'no word pending'" mquiet "T-QUIET"
sel M-RESET && variant M-RESET "am_denise_reset leaves the queue" mreset "T-RESET-MID"
sel M-HIST && run_mhist
if [ $fail = 0 ]; then echo "R0551 MUTANTS: ALL KILLED, CONTROL PASSES"; else echo "R0551 MUTANTS: FAIL"; fi
exit $fail
