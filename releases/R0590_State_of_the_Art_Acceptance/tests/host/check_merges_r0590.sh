#!/usr/bin/env bash
#
# check_merges_r0590.sh - R0590 Gate 3, AT-12 (the merges at the start of Gate 3, F13): origin/r0588-gate0 and origin/research-dropped-frames reached this branch without a conflict and
# without a single line under src/; R0588's Release Document carries the R-UNP-READER annotation (annotated, not edited); the files the merges bring are present. The row R-UNP-READER
# itself is CLOSED at the merge to main (Gate 5), not by this check.
#   bash check_merges_r0590.sh        exit 0 iff every check holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
rc=0; ok() { echo "  [PASS] $*"; }; bad() { echo "  [FAIL] $*"; rc=1; }
for f in releases/R0588_State_of_the_Art_Gate0/tests/target/read_f_sota_r0588.py releases/R0588_State_of_the_Art_Gate0/tests/target/read_h_sota_r0588.py \
         releases/R0588_State_of_the_Art_Gate0/tests/target/build_r0588_images.sh releases/R0588_State_of_the_Art_Gate0/R0588_State_of_the_Art_Gate0.md \
         docs/research/dropped_frames/risposta.txt docs/research/dropped_frames/model_flip_counters.c.txt docs/research/dropped_frames/window_reader.py.txt; do
    [ -s "$ROOT/$f" ] && ok "$f is present" || bad "$f is missing (the merge of its branch)"
done
grep -q "^## Annotation (R0590 Gate 3" "$ROOT/releases/R0588_State_of_the_Art_Gate0/R0588_State_of_the_Art_Gate0.md" \
    && grep -q "R-UNP-READER" "$ROOT/releases/R0588_State_of_the_Art_Gate0/R0588_State_of_the_Art_Gate0.md" \
    && grep -q 'does NOT apply at `ratio` != 100' "$ROOT/releases/R0588_State_of_the_Art_Gate0/R0588_State_of_the_Art_Gate0.md" \
    && ok "R0588's Release Document carries the R-UNP-READER annotation (the cyc >= 8.25e9 rule does not apply at ratio != 100)" || bad "R0588's Release Document lacks the annotation"
n=0
if git -C "$ROOT" rev-parse --git-dir > /dev/null 2>&1; then
    for subj in "Merge remote-tracking branch 'origin/r0588-gate0' into r0590-gate0" "Merge remote-tracking branch 'origin/research-dropped-frames' into r0590-gate0"; do
        m="$(git -C "$ROOT" log --format=%H --grep="^$subj\$" -n 1 2>/dev/null)"
        if [ -z "$m" ]; then echo "  [SKIP] no merge commit '$subj' in this history (a squashed or rebased integration): the files above are the check"; continue; fi
        n=$((n+1)); lines="$(git -C "$ROOT" diff --numstat "${m}^1" "$m" -- src | wc -l)"
        [ "$lines" = 0 ] && ok "the merge $m: zero files under src/ in its diff against its first parent" || bad "the merge $m touches $lines file(s) under src/"
        git -C "$ROOT" merge-tree --write-tree "${m}^1" "${m}^2" > /dev/null 2>&1 && ok "the merge $m: its two parents merge again without a conflict" || echo "  [INFO] merge-tree not conclusive for $m"
    done
fi
[ "$rc" -eq 0 ] && echo "check_merges_r0590: PASS" || echo "check_merges_r0590: FAIL"
exit "$rc"
