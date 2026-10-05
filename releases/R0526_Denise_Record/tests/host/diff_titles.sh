#!/bin/bash
# R0526 T-DIFF (ADR-0066 A1, "What does not change"; specs/denise_record.md Sec 7): BUILD TO BUILD.
# The baseline exporter is built from `git archive b0e17550` (R0529's frozen tree, HEAD at Gate 1),
# the candidate from <repo-root>'s working tree (the committed tree at Gate 4), under the same flags
# (build_tree.sh: -O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror). On the three acceptance titles at
# full length - State of the Art (12,800 fields), Capricorn One (12,000), Workbench 1.3 (6,000) -
# the exporter's `--rows` (every row Denise delivered) and `--barriers` (the complete barrier hash,
# AMBAR2 when groups are asked) of the two must be `cmp`-equal. A run that raised the ring's flag
# would have stopped, so equality also shows ring_overflow never rose.
# The Kickstart ROM and the diskettes are read IN PLACE by the exporter; nothing is printed,
# copied or written from them.
# Usage: diff_titles.sh <repo-root> <work-dir> [fields-divisor]
#   (a divisor > 1 shortens every run, for a quick look; the acceptance run uses 1)
set -u
ROOT="$(cd "$1" && pwd)"; WORK="$2"; DIV="${3:-1}"
BASE_COMMIT="${R0526_BASE_COMMIT:-b0e17550}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROM="${R0526_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
FLO="${R0526_FLOPPY:-/home/francesco/Amiga_Floppy}"
mkdir -p "$WORK/base_tree" "$WORK/base" "$WORK/cand" "$WORK/out"
WORK="$(cd "$WORK" && pwd)"
if [ ! -f "$WORK/base_tree/.extracted" ]; then
    (cd "$ROOT" && git archive "$BASE_COMMIT" src include tools) | tar -x -C "$WORK/base_tree" && touch "$WORK/base_tree/.extracted"
fi
bash "$HERE/build_tree.sh" "$WORK/base_tree" "$WORK/base" exporter || { echo "FAIL: the baseline did not build"; exit 2; }
bash "$HERE/build_tree.sh" "$ROOT" "$WORK/cand" exporter || { echo "FAIL: the candidate did not build"; exit 2; }
echo "baseline: git archive $BASE_COMMIT; candidate: $ROOT (tree $(cd "$ROOT" && git rev-parse --short HEAD)$(cd "$ROOT" && git diff --quiet -- src include tools || echo '+uncommitted'))"
TL=( "state_of_the_art|State of the Art (Spaceballs).adf|12800" "capricorn_one|Capricorn One (Cydonia).adf|12000" "workbench_13|Wb13_1.adf|6000" )
run_one() {  # which n adf fields
    local w="$1" n="$2" adf="$3" f="$4"
    "$WORK/$w/refexport" --rom "$ROM" --adf "$FLO/$adf" --fields "$f" --stages "$ROOT/golden/$n/stages.txt" --title "$n" \
        --out "$WORK/out/${w}_$n.manifest" --rows "$WORK/out/${w}_$n.rows" --barriers "$WORK/out/${w}_$n.bar" ${R0526_GROUPS:+--barrier-groups} > "$WORK/out/${w}_$n.log" 2>&1
    echo "$? $w $n" >> "$WORK/out/done.txt"
}
rm -f "$WORK/out/done.txt"
for t in "${TL[@]}"; do
    IFS='|' read -r n adf f <<<"$t"
    f=$(( f / DIV ))
    run_one base "$n" "$adf" "$f" &
    run_one cand "$n" "$adf" "$f" &
done
wait
BAD=0
if grep -qv '^0 ' "$WORK/out/done.txt"; then echo "FAIL: an exporter run exited non-zero:"; grep -v '^0 ' "$WORK/out/done.txt"; BAD=1; fi
for t in "${TL[@]}"; do
    IFS='|' read -r n adf f <<<"$t"
    rs=$(stat -c %s "$WORK/out/cand_$n.rows"); bs=$(stat -c %s "$WORK/out/cand_$n.bar")
    if cmp -s "$WORK/out/base_$n.rows" "$WORK/out/cand_$n.rows"; then r=equal; else r=DIFFERENT; BAD=1; fi
    if cmp -s "$WORK/out/base_$n.bar" "$WORK/out/cand_$n.bar"; then b=equal; else b=DIFFERENT; BAD=1; fi
    if cmp -s "$WORK/out/base_$n.manifest" "$WORK/out/cand_$n.manifest"; then m=equal; else m="differs (the manifest carries the build's own identity: not a criterion)"; fi
    echo "$n: rows $r ($rs bytes), barriers $b ($bs bytes), manifest $m"
done
if [ "$BAD" -eq 0 ]; then echo "T-DIFF PASS: rows and the complete barrier hash byte-identical to the baseline's on the three titles"; exit 0; fi
echo "T-DIFF FAIL: a difference in rows or barrier hashes - STOP; the release returns to Gate 1 and Gate 2"; exit 1
