#!/usr/bin/env bash
# R0586 (specs/reference_correction_plan.md section 2, steps 1-6; R0585's recut_patch_r0585.sh, re-titled for the twelfth; ADR-0023 Amendment A1, reference/README.md "The procedure"): THE RECIPE of the Frozen
# Reference's TWELFTH correction. The change is written in the Reference tree's working copy (reference/src/machine, reference/include/aminds: the spec's text);
# this script then (1) extracts the named commit with the eleven earlier patches applied strictly, in file-name order, into a clean directory under
# /home/francesco/aminds-build/, (2) cuts reference/corrections/R0586_cpu_prefetch_queue.patch as `diff -ruN a b` of that extract against the working
# copy (the paths a/src/machine..., a/include/aminds... only; the timestamps stripped so the bytes are reproducible), (3) applies the eleven and the twelfth to a second
# clean extract with `git apply --check` then `git apply` and requires the result to equal the working copy byte for byte, (4) regenerates MANIFEST.sha256, (5) prints
# the patch's sha256 and hunk count, the values of the README's row (which is written by hand: it carries his words). With --check it only verifies (1)-(3) and
# that the patch on disk equals the cut. Nothing but reference/corrections/ and reference/MANIFEST.sha256 is written. Usage: bash recut_patch_r0586.sh [--check]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
PREV="R0530_level_latch R0531_last_sector R0549_blitter_idle R0551_scroll_delayed_load R0556_spooky_pictures R0557_sprite_control_line R0563_register_write_latency R0565_games_corrections R0580_right_edge R0584_games_campaign_corrections R0585_copper_skip_halt"
P=reference/corrections/R0586_cpu_prefetch_queue.patch
X="$(mktemp -d /home/francesco/aminds-build/r0586_recut.XXXXXX)" || exit 2
trap 'python3 -I -B -c "import shutil,sys; shutil.rmtree(sys.argv[1], ignore_errors=True)" "$X"' EXIT
mkdir -p "$X/a" "$X/b" "$X/c"
git archive "$NAMED" src/machine include/aminds | tar -x -C "$X/a"
( cd "$X/a" && for p in $PREV; do env -u GIT_DIR git apply "$ROOT/reference/corrections/$p.patch" || { echo "FAIL: $p does not apply"; exit 1; }; done ) || exit 1
cp -r reference/src "$X/b/src"; cp -r reference/include "$X/b/include"
( cd "$X" && { diff -ruN a/include b/include; diff -ruN a/src b/src; } | sed -E 's/^(--- [^\t]*)\t.*$/\1/; s/^(\+\+\+ [^\t]*)\t.*$/\1/' > cut.patch )
git archive "$NAMED" src/machine include/aminds | tar -x -C "$X/c"
( cd "$X/c" && for p in $PREV; do env -u GIT_DIR git apply "$ROOT/reference/corrections/$p.patch" || exit 1; done
  env -u GIT_DIR git apply --check "$X/cut.patch" && env -u GIT_DIR git apply "$X/cut.patch" ) || { echo "FAIL: the twelfth patch is not strictly applicable"; exit 1; }
diff -r "$X/c/src" reference/src > /dev/null && diff -r "$X/c/include" reference/include > /dev/null || { echo "FAIL: base + twelve differs from the working copy"; exit 1; }
echo "base + twelve == reference/ (strict application)"
if [ "${1:-}" = "--check" ]; then
    cmp -s "$X/cut.patch" "$P" && echo "the patch on disk equals the cut" || { echo "FAIL: the patch on disk differs from the cut"; exit 1; }
else
    cp "$X/cut.patch" "$P"
    ( cd reference && find corrections src include -type f | LC_ALL=C sort | while read -r f; do sha256sum "$f"; done > MANIFEST.sha256 )
fi
echo "patch: $(sha256sum "$P" | cut -d' ' -f1)  files $(grep -c '^diff ' "$P")  hunks $(grep -c '^@@' "$P")"
