#!/usr/bin/env bash
# R0551 T-REFGUARD (ADR-0037 Amendment A1, RATIFIED by Francesco 2026-11-02; specs/scroll_delayed_load.md section 3; the trigger of
# R-0023-REFID): tests/check_reference_frozen.sh, now over FOUR patches, is shown able to FAIL. This is R0549's harness
# (releases/R0549_Blitter_Idle_Correction/tests/host/check_reference_correction_r0549.sh) extended to the fourth patch, which touches TWO
# files (src/machine/am_chipset.c and include/aminds/am_chipset.h), in this release's own file. It runs the guard on the tree as it is (must
# pass: four patches) and on tampered COPIES in a scratch directory (each must fail):
#   one byte changed in reference/src/machine/am_chipset.c; one in reference/include/aminds/am_chipset.h; the fourth patch deleted; the fourth
#   patch edited (a trailing line; one word of its comment); an extra file under reference/src; the README's row for the fourth patch: its hash
#   changed; the row removed; a stale row added; a fifth patch added without a README row (the manifest regenerated); the fourth patch, the
#   manifest and reference/ changed TOGETHER and consistently, the README untouched;
# and strict application: the fourth patch against a base (the named commit plus R0530, R0531 and R0549) with one context line altered must
# be REFUSED, and ACCEPTED against the unaltered base plus the first three (applied in file-name order).
# Nothing in the repository is modified: every tamper is made in a mktemp -d copy and removed on exit.
# [R0565 (ADR-0023 A1 procedure; spec I, the eighth correction): amended where it lives - the guard now counts eight
#  corrections and every "base + patches" fact applies R0565_games_corrections.patch after R0563's.]
# [R0580 (ADR-0023 A1 procedure; specs/right_edge.txt RE-12.4, the ninth correction, ADR-0037 A3 RATIFIED by Francesco 2026-12-04, "a: ratifico
#  (Recommended)"): amended where it lives - the guard now counts nine corrections and every "base + patches" fact applies
#  R0580_right_edge.patch after R0565's.]
# [R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4; the tenth correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts ten
#  corrections (R0584: was nine) and every "base + patches" fact applies R0584_games_campaign_corrections.patch after R0580's]
# [R0585 (ADR-0027 A2, CC-50; the eleventh correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts eleven
#  corrections (R0585: was ten) and every "base + patches" fact applies R0585_copper_skip_halt.patch after R0584's]
# [R0586 (ADR-0035 A1, CC-51; the twelfth correction, RATIFIED by Francesco 2026-12-12): amended where it lives - the guard now counts twelve
#  corrections (R0586: was eleven) and every "base + patches" fact applies R0586_cpu_prefetch_queue.patch after R0585's]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
P1=reference/corrections/R0530_level_latch.patch
P2=reference/corrections/R0531_last_sector.patch
P3=reference/corrections/R0549_blitter_idle.patch
P4=reference/corrections/R0551_scroll_delayed_load.patch
[ -f "$P1" ] && [ -f "$P2" ] && [ -f "$P3" ] && [ -f "$P4" ] || { echo "check_reference_correction_r0551: missing $P1, $P2, $P3 or $P4"; exit 2; }
S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT

if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is, four patches ($(tail -1 "$S/pristine.log" | cut -c1-150))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi
# [R0556 / ADR-0036 Amendment A4, ADR-0026/ADR-0037 Amendments A2 (Francesco 2026-11-08): a fifth correction (R0556_spooky_pictures.patch)
# changes am_chipset.c after this one; amended where it lives. The count reads five, and the "base + patches" fact below applies the fifth
# too. Was: "plus 4 correction", and base + the four patches == the Reference's two files.]
# [R0557 / ADR-0028 Amendment A1 (Francesco 2026-11-10): a sixth correction (R0557_sprite_control_line.patch) changes am_chipset.c after R0556's; amended where it lives. The count reads six, and the "base + patches" fact below (where there is one) applies the sixth too. Was: "plus 5 correction".]
# [R0563 / ADR-0023 Amendment A2 (Francesco 2026-11-18): a seventh correction (R0563_register_write_latency.patch) changes six files
# after R0557's; amended where it lives. The count reads seven, and the "base + patches" facts below apply the seventh too. Was: "plus 6 correction".]
grep -q "plus 13 correction" "$S/pristine.log" && ok "the guard counted thirteen corrections (R0591: was twelve; R0586: was eleven; R0585: was ten; R0584: was nine; R0580: was eight; R0565: was seven; R0563: was six; R0557: was five; R0556: was four)" || bad "the guard did not report thirteen corrections"

fresh() {                                           # a fresh scratch copy: $S/w/tests/check_reference_frozen.sh and $S/w/reference
    rm -rf "$S/w"; mkdir -p "$S/w/tests"
    cp tests/check_reference_frozen.sh "$S/w/tests/"
    cp -r reference "$S/w/reference"
}
guard() { ( cd "$S/w" && GIT_DIR="$ROOT/.git" bash tests/check_reference_frozen.sh ) >"$S/w.log" 2>&1; }
must_fail() {                                       # $1 = description, the tamper has been made in $S/w already
    if guard; then bad "$1: the guard PASSED a tampered copy"; else ok "$1: the guard fails ($(head -1 "$S/w.log" | cut -c1-100))"; fi
}
regen_manifest() { ( cd "$S/w/reference" && find corrections src include -type f | LC_ALL=C sort | while read -r f; do sha256sum "$f"; done > MANIFEST.sha256 ); }

fresh; guard && ok "the guard passes on an untampered scratch copy (the harness is sound)" || bad "the guard fails on an untampered scratch copy: $(head -2 "$S/w.log")"

fresh; printf '/* tamper */\n' >> "$S/w/reference/src/machine/am_chipset.c";                                must_fail "one byte-level change in reference/src/machine/am_chipset.c"
fresh; printf '/* tamper */\n' >> "$S/w/reference/include/aminds/am_chipset.h";                              must_fail "one byte-level change in reference/include/aminds/am_chipset.h"
fresh; rm "$S/w/$P4";                                                                                         must_fail "the fourth patch deleted"
fresh; printf '\n' >> "$S/w/$P4";                                                                             must_fail "the fourth patch edited (a trailing line)"
fresh; sed -i 's/THE TRIGGER QUEUES, IT NO LONGER LOADS/THE TRIGGER QUEUEZ, IT NO LONGER LOADS/' "$S/w/$P4"; must_fail "the fourth patch edited (one word of its comment)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                          must_fail "an extra file under reference/src"

fresh; sed -i 's/^\(| `corrections\/R0551_scroll_delayed_load.patch` | `\)[0-9a-f]\{4\}/\10000/' "$S/w/reference/README.md"; must_fail "the README's row for the fourth patch: its hash changed"
fresh; sed -i '/^| `corrections\/R0551_scroll_delayed_load.patch`/d' "$S/w/reference/README.md";                        must_fail "the README's row for the fourth patch removed"
fresh; sed -i '/^| `corrections\/R0551_scroll_delayed_load.patch`/a | `corrections/R9999_stale.patch` | `'"$(printf '%064d' 0)"'` | R9999 | none |' "$S/w/reference/README.md"; must_fail "a stale README row added"

fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest;   must_fail "a fifth patch added without a README row (manifest regenerated)"

# the fourth patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
rm -rf "$S/base"; mkdir -p "$S/base"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/base"
( cd "$S/base" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" )   # base + the first three patches
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_chipset.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { diff -u --label "a/src/machine/am_chipset.c" --label "b/src/machine/am_chipset.c" "a/src/machine/am_chipset.c" "b/src/machine/am_chipset.c"; \
       diff -u --label "a/include/aminds/am_chipset.h" --label "b/include/aminds/am_chipset.h" "a/include/aminds/am_chipset.h" "b/include/aminds/am_chipset.h"; } > w/reference/corrections/R0551_scroll_delayed_load.patch )
regen_manifest
must_fail "the fourth patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application: the fourth patch against a base (named commit + R0530 + R0531 + R0549) with one context line altered must be refused
rm -rf "$S/strict"; mkdir -p "$S/strict"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict"
( cd "$S/strict" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" ) || bad "the first three patches do not apply to the named commit"
python3 -I - "$ROOT/$P4" "$S/strict" <<'PY'
import sys
patch, base = sys.argv[1], sys.argv[2]
cur, done = None, False
for l in open(patch, encoding='utf-8').read().split('\n'):
    if l.startswith('+++ b/'):
        cur = l[6:]
    elif l.startswith(' ') and len(l.strip()) > 8 and cur and not done:
        f = base + '/' + cur
        t = open(f, encoding='utf-8').read()
        if t.count(l[1:] + '\n') == 1:
            open(f, 'w', encoding='utf-8').write(t.replace(l[1:] + '\n', l[1:] + ' /* altered */\n'))
            print('altered one context line in ' + cur)
            done = True
sys.exit(0 if done else 1)
PY
[ $? = 0 ] && ok "one context line of the fourth patch's hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$P4" ) >/dev/null 2>&1; then
    bad "strict application: the fourth patch applied to a base with an altered context line"
else
    ok "strict application: the fourth patch is REFUSED against a base copy with one context line altered"
fi
rm -rf "$S/strict2"; mkdir -p "$S/strict2"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict2"
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" && env -u GIT_DIR git apply --check "$ROOT/$P4" ) >/dev/null 2>&1 \
    && ok "...and is accepted against the unaltered base plus R0530, R0531 and R0549 (the control)" || bad "the fourth patch is refused by the unaltered base plus the first three"
# R0530, R0549 and R0551 all touch am_chipset.c, in hunks that do not overlap (R0530 at the CIA level latch, R0549 at blt_tick, R0551 at
# Denise's load, step, oracle, predicate and reset); R0551 is cut against the named commit plus the first three and applies after them with
# exact context - recorded here as a fact
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P4" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0556_spooky_pictures.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0557_sprite_control_line.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0563_register_write_latency.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0565_games_corrections.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0580_right_edge.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0584_games_campaign_corrections.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0585_copper_skip_halt.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0586_cpu_prefetch_queue.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0591_custom_mirror.patch" \
  && diff -q src/machine/am_chipset.c "$ROOT/reference/src/machine/am_chipset.c" \
  && diff -q include/aminds/am_chipset.h "$ROOT/reference/include/aminds/am_chipset.h" ) >/dev/null 2>&1 \
    && ok "base + the four patches, then R0556's, R0557's and R0563's, gives reference/src/machine/am_chipset.c and reference/include/aminds/am_chipset.h exactly" || bad "base + the four patches, R0556's, R0557's and R0563's differs from the Reference's two files"
( rm -rf "$S/alone" && mkdir -p "$S/alone" && git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/alone" && cd "$S/alone" && env -u GIT_DIR git apply --check "$ROOT/$P4" ) >/dev/null 2>&1 \
    && ok "the fourth patch also applies to a clean extract of the named commit, with an offset (README step 2)" || bad "the fourth patch does not apply to the named commit alone"

if [ $fail = 0 ]; then echo "check_reference_correction_r0551: PASS"; else echo "check_reference_correction_r0551: FAIL"; fi
exit $fail
