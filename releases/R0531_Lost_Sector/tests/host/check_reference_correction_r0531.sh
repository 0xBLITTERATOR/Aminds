#!/usr/bin/env bash
# R0531 T-REFGUARD (ADR-0061 Amendment A2.D3, specs/lost_sector.md section 5; trigger of R-0023-REFID): tests/check_reference_frozen.sh, now over TWO
# patches, is shown able to FAIL. This is R0530's harness (releases/R0530_Workbench_Hang/tests/host/check_reference_correction.sh) extended to the
# second patch, in this release's own file. It runs the guard on the tree as it is (must pass: two patches) and on tampered COPIES in a scratch
# directory (each must fail):
#   one byte changed in reference/src/machine/am_drive.c; the second patch deleted; the second patch edited; an extra file under reference/src;
#   the README's row for the second patch: its hash changed; the row removed; a stale row added; a third patch added without a README row (the
#   manifest regenerated); the second patch, the manifest and reference/ changed TOGETHER and consistently, the README untouched;
# and strict application: the second patch against a base (the named commit plus R0530_level_latch.patch) with one context line altered must be
# REFUSED, and ACCEPTED against the unaltered base plus R0530_level_latch.patch (applied in file-name order).
# Nothing in the repository is modified: every tamper is made in a mktemp -d copy and removed on exit.
# [R0565 (ADR-0023 A1 procedure; spec I, the eighth correction): amended where it lives - the guard now counts eight
#  corrections and every "base + patches" fact applies R0565_games_corrections.patch after R0563's.]
# [R0580 (ADR-0023 A1 procedure; specs/right_edge.txt RE-12.4, the ninth correction, ADR-0037 A3 RATIFIED by Francesco 2026-12-04, "a: ratifico
#  (Recommended)"): amended where it lives - the guard now counts nine corrections and every "base + patches" fact applies
#  R0580_right_edge.patch after R0565's.]
# [R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4; the tenth correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts ten
#  corrections (R0584: was nine) and the one "base + patches == file" fact applies R0584_games_campaign_corrections.patch (am_drive.c only: --include) after R0531's]
# [R0585 (ADR-0027 A2, CC-50; the eleventh correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts eleven
#  corrections (R0585: was ten); R0585's patch touches am_chipset.c only, so the one am_drive.c fact is unchanged]
# [R0586 (ADR-0035 A1, CC-51; the twelfth correction, RATIFIED by Francesco 2026-12-12): amended where it lives - the guard now counts twelve
#  corrections (R0586: was eleven) and R0586's patch touches am_cpu.c and am_cpu.h only, so the one am_drive.c fact is unchanged]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
P1=reference/corrections/R0530_level_latch.patch
P2=reference/corrections/R0531_last_sector.patch
[ -f "$P1" ] && [ -f "$P2" ] || { echo "check_reference_correction_r0531: missing $P1 or $P2"; exit 2; }
S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT

if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is, the patches ($(tail -1 "$S/pristine.log" | cut -c1-150))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi
# [R0549 / ADR-0036 Amendment A3 (Francesco 2026-11-01): the guard now counts THREE corrections (R0549_blitter_idle.patch); amended where it
# lives because a ratified correction added a patch. Was: "plus 2 correction". R0549's own guard (check_reference_correction_r0549.sh) tampers
# the third patch; this file keeps tampering the second.]
# [R0551 / ADR-0037 Amendment A1 (Francesco 2026-11-02): the guard now counts FOUR corrections (R0551_scroll_delayed_load.patch); amended where
# it lives because a ratified correction added a patch. Was: "plus 3 correction" (R0549), "plus 2 correction" before it.]
# [R0556 / ADR-0036 Amendment A4, ADR-0026/ADR-0037 Amendments A2 (Francesco 2026-11-08): the guard now counts FIVE corrections
# (R0556_spooky_pictures.patch); amended where it lives because a ratified correction added a patch. Was: "plus 4 correction" (R0551).]
# [R0557 / ADR-0028 Amendment A1 (Francesco 2026-11-10): a sixth correction (R0557_sprite_control_line.patch) changes am_chipset.c after R0556's; amended where it lives. The count reads six, and the "base + patches" fact below (where there is one) applies the sixth too. Was: "plus 5 correction".]
# [R0563 / ADR-0023 Amendment A2 (Francesco 2026-11-18): a seventh correction (R0563_register_write_latency.patch) changes six files
# after R0557's; amended where it lives. The count reads seven, and the "base + patches" facts below apply the seventh too. Was: "plus 6 correction".]
grep -q "plus 13 correction" "$S/pristine.log" && ok "the guard counted thirteen corrections (R0591: was twelve; R0586: was eleven; R0585: was ten; R0584: was nine; R0580: was eight; R0565: was seven; R0563: was six; R0557: was five; R0556: was four; R0551: was three; R0549: was two)" || bad "the guard did not report thirteen corrections"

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

fresh; printf '/* tamper */\n' >> "$S/w/reference/src/machine/am_drive.c";                                  must_fail "one byte-level change in reference/src/machine/am_drive.c"
fresh; rm "$S/w/$P2";                                                                                         must_fail "the second patch deleted"
fresh; printf '\n' >> "$S/w/$P2";                                                                             must_fail "the second patch edited (a trailing line)"
fresh; sed -i 's/seam clause alone decides/seam clause alone decide/' "$S/w/$P2";                              must_fail "the second patch edited (one word of its comment)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                          must_fail "an extra file under reference/src"

fresh; sed -i 's/^\(| `corrections\/R0531_last_sector.patch` | `\)[0-9a-f]\{4\}/\10000/' "$S/w/reference/README.md"; must_fail "the README's row for the second patch: its hash changed"
fresh; sed -i '/^| `corrections\/R0531_last_sector.patch`/d' "$S/w/reference/README.md";                       must_fail "the README's row for the second patch removed"
fresh; sed -i '/^| `corrections\/R0531_last_sector.patch`/a | `corrections/R9999_stale.patch` | `'"$(printf '%064d' 0)"'` | R9999 | none |' "$S/w/reference/README.md"; must_fail "a stale README row added"

fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest;   must_fail "a third patch added without a README row (manifest regenerated)"

# the second patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
rm -rf "$S/base"; mkdir -p "$S/base"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/base"
( cd "$S/base" && env -u GIT_DIR git apply "$ROOT/$P1" )                      # base + the first patch
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_drive.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { diff -u --label "a/src/machine/am_drive.c" --label "b/src/machine/am_drive.c" "a/src/machine/am_drive.c" "b/src/machine/am_drive.c"; } > w/reference/corrections/R0531_last_sector.patch )
regen_manifest
must_fail "the second patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application: the second patch against a base (named commit + R0530) with one context line altered must be refused
rm -rf "$S/strict"; mkdir -p "$S/strict"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict"
( cd "$S/strict" && env -u GIT_DIR git apply "$ROOT/$P1" ) || bad "the first patch does not apply to the named commit"
python3 -I - "$ROOT/$P2" "$S/strict" <<'PY'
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
[ $? = 0 ] && ok "one context line of the second patch's hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$P2" ) >/dev/null 2>&1; then
    bad "strict application: the second patch applied to a base with an altered context line"
else
    ok "strict application: the second patch is REFUSED against a base copy with one context line altered"
fi
rm -rf "$S/strict2"; mkdir -p "$S/strict2"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict2"
( cd "$S/strict2" && env -u GIT_DIR git apply --check "$ROOT/$P1" && env -u GIT_DIR git apply "$ROOT/$P1" && env -u GIT_DIR git apply --check "$ROOT/$P2" ) >/dev/null 2>&1 \
    && ok "...and is accepted against the unaltered base plus R0530_level_latch.patch (the control)" || bad "the second patch is refused by the unaltered base plus the first patch"
# the order matters in the other direction only if the patches overlap: they do not (R0530: am_chipset; R0531: am_drive), recorded here as a fact
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P2" && env -u GIT_DIR git apply --include=src/machine/am_drive.c "$ROOT/reference/corrections/R0584_games_campaign_corrections.patch" && diff -q src/machine/am_drive.c "$ROOT/reference/src/machine/am_drive.c" ) >/dev/null 2>&1 \
    && ok "base + both patches gives reference/src/machine/am_drive.c exactly" || bad "base + both patches differs from reference/src/machine/am_drive.c"

if [ $fail = 0 ]; then echo "check_reference_correction_r0531: PASS"; else echo "check_reference_correction_r0531: FAIL"; fi
exit $fail
