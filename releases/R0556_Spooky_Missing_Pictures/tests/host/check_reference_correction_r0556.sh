#!/usr/bin/env bash
# R0556 T-REFGUARD (ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2, RATIFIED by Francesco 2026-11-08, "R0556: R1 a, R2 a, R3 a,
# R4 a, R5 a, R6 a»"; specs/spooky_pictures.md section 6; the trigger of R-0023-REFID): tests/check_reference_frozen.sh, now over FIVE
# patches, is shown able to FAIL. This is R0551's harness (releases/R0551_Scroll_Delayed_Load/tests/host/check_reference_correction_r0551.sh)
# extended to the fifth patch, which touches ONE file (src/machine/am_chipset.c), in this release's own file. It runs the guard on the tree
# as it is (must pass: five patches) and on tampered COPIES in a scratch directory (each must fail):
#   one byte changed in reference/src/machine/am_chipset.c; the fifth patch deleted; the fifth patch edited (a trailing line; one word of its
#   comment); an extra file under reference/src; the README's row for the fifth patch: its hash changed; the row removed; a stale row added;
#   a sixth patch added without a README row (the manifest regenerated); the fifth patch, the manifest and reference/ changed TOGETHER and
#   consistently, the README untouched;
# and strict application: the fifth patch against a base (the named commit plus R0530, R0531, R0549 and R0551) with one context line altered
# must be REFUSED, and ACCEPTED against the unaltered base plus the first four (applied in file-name order); GNU patch --fuzz=0 applies it
# after them leaving no .orig (R0549's lesson). Unlike R0549's and R0551's patches, the fifth does NOT apply to the named commit alone: two
# of its hunks change lines R0551 introduced (den_shift_cck's mask and its self-test copy) - recorded here as a fact (it must be refused).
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
P5=reference/corrections/R0556_spooky_pictures.patch
[ -f "$P1" ] && [ -f "$P2" ] && [ -f "$P3" ] && [ -f "$P4" ] && [ -f "$P5" ] || { echo "check_reference_correction_r0556: missing $P1, $P2, $P3, $P4 or $P5"; exit 2; }
S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT

if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is, five patches ($(tail -1 "$S/pristine.log" | cut -c1-150))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi
# [R0557 / ADR-0028 Amendment A1 (Francesco 2026-11-10): a sixth correction (R0557_sprite_control_line.patch) changes am_chipset.c after this one;
# amended where it lives. The count reads six, and the "base + patches" facts below apply the sixth too. Was: "plus 5 correction".]
# [R0563 / ADR-0023 Amendment A2 (Francesco 2026-11-18): a seventh correction (R0563_register_write_latency.patch) changes six files
# after R0557's; amended where it lives. The count reads seven, and the "base + patches" facts below apply the seventh too. Was: "plus 6 correction".]
grep -q "plus 13 correction" "$S/pristine.log" && ok "the guard counted thirteen corrections (R0591: was twelve; R0586: was eleven; R0585: was ten; R0584: was nine; R0580: was eight; R0565: was seven; R0563: was six; R0557: was five)" || bad "the guard did not report thirteen corrections"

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
fresh; rm "$S/w/$P5";                                                                                         must_fail "the fifth patch deleted"
fresh; printf '\n' >> "$S/w/$P5";                                                                             must_fail "the fifth patch edited (a trailing line)"
fresh; sed -i 's/THE D POINTER TAKES C'"'"'s/THE D POINTER TAKEZ C'"'"'s/' "$S/w/$P5"; grep -q "TAKEZ" "$S/w/$P5" || bad "the comment tamper did not apply (vacuous)"; must_fail "the fifth patch edited (one word of its comment)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                          must_fail "an extra file under reference/src"

fresh; sed -i 's/^\(| `corrections\/R0556_spooky_pictures.patch` | `\)[0-9a-f]\{4\}/\10000/' "$S/w/reference/README.md"; must_fail "the README's row for the fifth patch: its hash changed"
fresh; sed -i '/^| `corrections\/R0556_spooky_pictures.patch`/d' "$S/w/reference/README.md";                              must_fail "the README's row for the fifth patch removed"
fresh; sed -i '/^| `corrections\/R0556_spooky_pictures.patch`/a | `corrections/R9999_stale.patch` | `'"$(printf '%064d' 0)"'` | R9999 | none |' "$S/w/reference/README.md"; must_fail "a stale README row added"

fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest;   must_fail "a sixth patch added without a README row (manifest regenerated)"

# the fifth patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
rm -rf "$S/base"; mkdir -p "$S/base"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/base"
( cd "$S/base" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" && env -u GIT_DIR git apply "$ROOT/$P4" )   # base + the first four patches
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_chipset.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { diff -u --label "a/src/machine/am_chipset.c" --label "b/src/machine/am_chipset.c" "a/src/machine/am_chipset.c" "b/src/machine/am_chipset.c"; } > w/reference/corrections/R0556_spooky_pictures.patch )
regen_manifest
must_fail "the fifth patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application: the fifth patch against a base (named commit + R0530 + R0531 + R0549 + R0551) with one context line altered must be refused
rm -rf "$S/strict"; mkdir -p "$S/strict"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict"
( cd "$S/strict" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" && env -u GIT_DIR git apply "$ROOT/$P4" ) || bad "the first four patches do not apply to the named commit"
python3 -I - "$ROOT/$P5" "$S/strict" <<'PY'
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
[ $? = 0 ] && ok "one context line of the fifth patch's hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$P5" ) >/dev/null 2>&1; then
    bad "strict application: the fifth patch applied to a base with an altered context line"
else
    ok "strict application: the fifth patch is REFUSED against a base copy with one context line altered"
fi
rm -rf "$S/strict2"; mkdir -p "$S/strict2"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict2"
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply "$ROOT/$P3" && env -u GIT_DIR git apply "$ROOT/$P4" && env -u GIT_DIR git apply --check "$ROOT/$P5" ) >/dev/null 2>&1 \
    && ok "...and is accepted against the unaltered base plus R0530, R0531, R0549 and R0551 (the control)" || bad "the fifth patch is refused by the unaltered base plus the first four"
# R0530, R0549, R0551 and R0556 all touch am_chipset.c, in hunks that do not overlap; R0556 is cut against the named commit plus the first
# four and applies after them with exact context - recorded here as a fact
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P5" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0557_sprite_control_line.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0563_register_write_latency.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0565_games_corrections.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0580_right_edge.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0584_games_campaign_corrections.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0585_copper_skip_halt.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0586_cpu_prefetch_queue.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0591_custom_mirror.patch" && diff -q src/machine/am_chipset.c "$ROOT/reference/src/machine/am_chipset.c" \
  && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "base + the five patches, then R0557's and R0563's, gives reference/src and reference/include exactly" || bad "base + the five patches, R0557's and R0563's differs from the Reference"
rm -rf "$S/gnu"; mkdir -p "$S/gnu"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/gnu"
( cd "$S/gnu" && for p in "$P1" "$P2" "$P3" "$P4" "$P5" reference/corrections/R0557_sprite_control_line.patch reference/corrections/R0563_register_write_latency.patch reference/corrections/R0565_games_corrections.patch reference/corrections/R0580_right_edge.patch reference/corrections/R0584_games_campaign_corrections.patch reference/corrections/R0585_copper_skip_halt.patch reference/corrections/R0586_cpu_prefetch_queue.patch reference/corrections/R0591_custom_mirror.patch; do patch -s -p1 --fuzz=0 < "$ROOT/$p" || exit 1; done; [ -z "$(find . -name '*.orig' -o -name '*.rej')" ] \
  && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "GNU patch -p1 --fuzz=0 applies the five in order, leaves no .orig or .rej, and gives the Reference exactly" || bad "GNU patch --fuzz=0 does not reproduce the Reference cleanly"
( rm -rf "$S/alone" && mkdir -p "$S/alone" && git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/alone" && cd "$S/alone" && env -u GIT_DIR git apply --check "$ROOT/$P5" ) >/dev/null 2>&1 \
    && bad "the fifth patch applies to the named commit alone, which its hunks on R0551's lines should make impossible (is it cut against the wrong base?)" \
    || ok "the fifth patch is refused by the named commit alone (two hunks change lines R0551 introduced; it is exact for the sequential application only)"

if [ $fail = 0 ]; then echo "check_reference_correction_r0556: PASS"; else echo "check_reference_correction_r0556: FAIL"; fi
exit $fail
