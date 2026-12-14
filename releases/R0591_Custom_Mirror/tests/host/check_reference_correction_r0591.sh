#!/usr/bin/env bash
# R0591 T-REFGUARD (ADR-0016 Amendment A3, CC-52, RATIFIED by Francesco 2026-12-14; ADR-0023 A1's base-plus-patch procedure): the Frozen Reference's THIRTEENTH
# correction, reference/corrections/R0591_custom_mirror.patch (the custom registers repeat across the $DF bank; ONE patch, one file, two hunks).
# R0586's harness (releases/R0586_CPU_Prefetch_Queue/tests/host/check_reference_correction_r0586.sh) extended to the thirteenth patch, in this release's own file. It asserts:
#   - tests/check_reference_frozen.sh passes on the tree (thirteen patches, "plus 13 correction(s)") and FAILS on each tampered copy: a byte in reference/src, the thirteenth
#     patch deleted, edited (a trailing line; the decode gate's mask changed), an extra file, the README row's hash changed, the row removed, a stale row added, a
#     thirteenth patch without a row, the patch + manifest + tree changed together consistently with the README untouched;
#   - strict application: the thirteenth patch is REFUSED against a base (the named commit plus the twelve) with one context line altered, ACCEPTED against the
#     unaltered base, and base + thirteen = reference/ exactly; GNU patch --fuzz=0 likewise, no .orig/.rej;
#   - it touches exactly the one file of the plan, a/src/machine/am_memory.c (specs/reference_correction_plan.md section 1);
#   - the rule's signature lines are present in reference/ exactly once (the table row, the decode gate);
#   - the twin check (check_r0591_twins.sh) holds.
# Nothing in the repository is modified: every tamper is made in a mktemp -d copy and removed on exit.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
PREV="reference/corrections/R0530_level_latch.patch reference/corrections/R0531_last_sector.patch reference/corrections/R0549_blitter_idle.patch reference/corrections/R0551_scroll_delayed_load.patch reference/corrections/R0556_spooky_pictures.patch reference/corrections/R0557_sprite_control_line.patch reference/corrections/R0563_register_write_latency.patch reference/corrections/R0565_games_corrections.patch reference/corrections/R0580_right_edge.patch reference/corrections/R0584_games_campaign_corrections.patch reference/corrections/R0585_copper_skip_halt.patch reference/corrections/R0586_cpu_prefetch_queue.patch"
P12=reference/corrections/R0591_custom_mirror.patch
for p in $PREV $P12; do [ -f "$p" ] || { echo "check_reference_correction_r0591: missing $p"; exit 2; }; done
S=$(mktemp -d "${TMPDIR:-/tmp}/r0591_refguard.XXXXXX")
trap 'rm -rf "$S"' EXIT

if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is, thirteen patches ($(tail -1 "$S/pristine.log" | cut -c1-120))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi
grep -q "plus 13 correction" "$S/pristine.log" && ok "the guard counted thirteen corrections" || bad "the guard did not report thirteen corrections"

fresh() { rm -rf "$S/w"; mkdir -p "$S/w/tests"; cp tests/check_reference_frozen.sh "$S/w/tests/"; cp -r reference "$S/w/reference"; }
guard() { ( cd "$S/w" && GIT_DIR="$ROOT/.git" bash tests/check_reference_frozen.sh ) >"$S/w.log" 2>&1; }
must_fail() { if guard; then bad "$1: the guard PASSED a tampered copy"; else ok "$1: the guard fails ($(head -1 "$S/w.log" | cut -c1-90))"; fi; }
regen_manifest() { ( cd "$S/w/reference" && find corrections src include -type f | LC_ALL=C sort | while read -r f; do sha256sum "$f"; done > MANIFEST.sha256 ); }
base_twelve() {   # $1 = a directory: the named commit plus the twelve earlier patches, applied strictly in file-name order
    rm -rf "$1"; mkdir -p "$1"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$1"
    ( cd "$1" && for p in $PREV; do env -u GIT_DIR git apply "$ROOT/$p" || exit 1; done )
}

fresh; guard && ok "the guard passes on an untampered scratch copy (the harness is sound)" || bad "the guard fails on an untampered scratch copy: $(head -2 "$S/w.log")"
fresh; printf '/* tamper */\n' >> "$S/w/reference/src/machine/am_memory.c";                                     must_fail "one byte-level change in reference/src/machine/am_memory.c"
fresh; rm "$S/w/$P12";                                                                                         must_fail "the thirteenth patch deleted"
fresh; printf '\n' >> "$S/w/$P12";                                                                             must_fail "the thirteenth patch edited (a trailing line)"
fresh; python3 -I - "$S/w/$P12" <<'PY' || bad "the constant tamper did not apply (vacuous)"
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
old = '+    if ((masked & 0x00FF0000u) != 0x00DF0000u) {'
if t.count(old) != 1: sys.exit(1)
open(p, 'w', encoding='utf-8').write(t.replace(old, '+    if ((masked & 0x00FE0000u) != 0x00DE0000u) {'))
PY
must_fail "the thirteenth patch edited (the decode gate's mask changed)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                          must_fail "an extra file under reference/src"
fresh; python3 -I - "$S/w/reference/README.md" <<'PY'
import sys, re
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
open(p, 'w', encoding='utf-8').write(re.sub(r'^(\| `corrections/R0591_custom_mirror\.patch` \| `)[0-9a-f]{4}', r'\g<1>0000', t, count=1, flags=re.M))
PY
must_fail "the README's row for the thirteenth patch: its hash changed"
fresh; python3 -I - "$S/w/reference/README.md" <<'PY'
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read().split('\n')
open(p, 'w', encoding='utf-8').write('\n'.join(l for l in t if not l.startswith('| `corrections/R0591_custom_mirror.patch`')))
PY
must_fail "the README's row for the thirteenth patch removed"
fresh; python3 -I - "$S/w/reference/README.md" <<'PY'
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read().split('\n'); out = []
for l in t:
    out.append(l)
    if l.startswith('| `corrections/R0591_custom_mirror.patch`'):
        out.append('| `corrections/R9999_stale.patch` | `' + '0' * 64 + '` | R9999 | none |')
open(p, 'w', encoding='utf-8').write('\n'.join(out))
PY
must_fail "a stale README row added"
fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest; must_fail "a fourteenth patch added without a README row (manifest regenerated)"

# the thirteenth patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
base_twelve "$S/base" || bad "the twelve earlier patches do not apply to the named commit"
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_memory.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { diff -ruN a b | sed -E 's#^(\+\+\+|---) ([ab]/[^\t]*)\t.*$#\1 \2#'; } > w/reference/corrections/R0591_custom_mirror.patch )
regen_manifest
must_fail "the thirteenth patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application
base_twelve "$S/strict" || bad "the twelve earlier patches do not apply to the named commit"
python3 -I - "$ROOT/$P12" "$S/strict" <<'PY'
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
[ $? = 0 ] && ok "one context line of the thirteenth patch's first hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$P12" ) >/dev/null 2>&1; then
    bad "strict application: the thirteenth patch applied to a base with an altered context line"
else
    ok "strict application: the thirteenth patch is REFUSED against a base copy with one context line altered"
fi
base_twelve "$S/strict2" && ( cd "$S/strict2" && env -u GIT_DIR git apply --check "$ROOT/$P12" ) >/dev/null 2>&1 \
    && ok "...and is accepted against the unaltered base plus the twelve (the control)" || bad "the thirteenth patch is refused by the unaltered base plus the twelve"
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P12" && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "base + the thirteen patches gives reference/src and reference/include exactly" || bad "base + the thirteen patches differ from the Reference"
rm -rf "$S/gnu"; mkdir -p "$S/gnu"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/gnu"
( cd "$S/gnu" && for p in $PREV $P12; do patch -s -p1 --fuzz=0 < "$ROOT/$p" || exit 1; done; [ -z "$(find . -name '*.orig' -o -name '*.rej')" ] \
  && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "GNU patch -p1 --fuzz=0 applies the thirteen in order, leaves no .orig or .rej, and gives the Reference exactly" || bad "GNU patch --fuzz=0 does not reproduce the Reference cleanly"

# the two files, and only the two trees
files=$(sed -n 's#^+++ b/##p' "$P12" | LC_ALL=C sort | tr '\n' ' ')
want="src/machine/am_memory.c "
[ "$files" = "$want" ] && ok "the patch touches exactly the one file of the plan" || bad "the patch touches: $files"
grep -E '^(\+\+\+|---) ' "$P12" | grep -vqE '^(\+\+\+ b|--- a)/(src/machine|include/aminds)/' && bad "a path outside a/src/machine and a/include/aminds" || ok "every path is under src/machine or include/aminds"
echo "  (hunks: $(grep -c '^@@' "$P12"))"

# the signature lines in the Reference (each EXACTLY ONCE in the file)
sig() { n=$(grep -cF -- "$2" "reference/$1"); [ "$n" = 1 ] && ok "signature in reference/$1 (once): $2" || bad "signature in reference/$1 present $n times (expected 1): $2"; }
sig src/machine/am_memory.c '    { 0xDF0000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },'
sig src/machine/am_memory.c '    if ((masked & 0x00FF0000u) != 0x00DF0000u) {'

bash "$ROOT/releases/R0591_Custom_Mirror/tests/host/check_r0591_twins.sh" >"$S/twins.log" 2>&1 && ok "the twin check holds ($(tail -1 "$S/twins.log"))" || { bad "the twin check FAILS"; cat "$S/twins.log"; }

if [ $fail = 0 ]; then echo "check_reference_correction_r0591: PASS"; else echo "check_reference_correction_r0591: FAIL"; fi
exit $fail
