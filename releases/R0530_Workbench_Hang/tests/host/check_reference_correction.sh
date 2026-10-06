#!/usr/bin/env bash
# R0530 (ADR-0023 Amendment A1, A1.D5 / R-0023-REFID, spec section 3.6): tests/check_reference_frozen.sh is shown able to FAIL.
# It runs the retargeted guard on the tree as it is (must pass) and on tampered COPIES in a scratch directory (each must fail):
#   one byte changed in a reference/ file; the patch deleted; the patch edited; an extra file under reference/src;
#   the README's correction list edited (a hash changed; an entry removed; a stale entry added);
#   a second patch added to reference/corrections/ without a README entry;
#   the patch, the manifest and the reference/ files changed TOGETHER and consistently, the README untouched;
# and strict application: the patch against a base copy with one context line altered must be refused.
# Nothing in the repository is modified: every tamper is made in a mktemp -d copy and removed on exit.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
PATCH=reference/corrections/R0530_level_latch.patch
[ -f "$PATCH" ] || { echo "check_reference_correction: no $PATCH"; exit 2; }
S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT

# the guard on the tree as it is
if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is ($(tail -1 "$S/pristine.log" | cut -c1-110))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi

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

fresh; printf '/* tamper */\n' >> "$S/w/reference/src/machine/am_cia.c";                                   must_fail "one byte-level change in a reference/ file"
fresh; rm "$S/w/$PATCH" 2>/dev/null || rm "$S/w/reference/corrections/R0530_level_latch.patch";             must_fail "the patch deleted"
fresh; printf '\n' >> "$S/w/reference/corrections/R0530_level_latch.patch";                                  must_fail "the patch edited (a trailing line)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                         must_fail "an extra file under reference/src"

fresh; sed -i 's/^\(| `corrections\/R0530_level_latch.patch` | `\)[0-9a-f]\{4\}/\10000/' "$S/w/reference/README.md"; must_fail "the README's correction list: a hash changed"
fresh; sed -i '/^| `corrections\/R0530_level_latch.patch`/d' "$S/w/reference/README.md";                     must_fail "the README's correction list: an entry removed"
fresh; sed -i '/^| `corrections\/R0530_level_latch.patch`/a | `corrections/R9999_stale.patch` | `'"$(printf '%064d' 0)"'` | R9999 | none |' "$S/w/reference/README.md"; must_fail "the README's correction list: a stale entry added"

fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest;   must_fail "a second patch added without a README entry (manifest regenerated)"

# the patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
rm -rf "$S/base"; mkdir -p "$S/base"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/base"
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_chipset.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { for f in src/machine/am_chipset.c include/aminds/am_chipset.h; do diff -u --label "a/$f" --label "b/$f" "a/$f" "b/$f"; done; } > w/reference/corrections/R0530_level_latch.patch )
regen_manifest
must_fail "the patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application: the patch against a base copy with one context line altered must be refused
rm -rf "$S/strict"; mkdir -p "$S/strict"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict"
# alter ONE context line of the patch's first hunk in the base copy (a line that occurs exactly once in its file)
python3 - "$ROOT/$PATCH" "$S/strict" <<'PY'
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
[ $? = 0 ] && ok "one context line of the first hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$PATCH" ) >/dev/null 2>&1; then
    bad "strict application: the patch applied to a base with an altered context line"
else
    ok "strict application: the patch is REFUSED against a base copy with one context line altered"
fi
rm -rf "$S/strict2"; mkdir -p "$S/strict2"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/strict2"
( cd "$S/strict2" && env -u GIT_DIR git apply --check "$ROOT/$PATCH" ) >/dev/null 2>&1 && ok "...and is accepted against the unaltered base (the control)" || bad "the patch is refused by the unaltered base"

if [ $fail = 0 ]; then echo "check_reference_correction: PASS"; else echo "check_reference_correction: FAIL"; fi
exit $fail
