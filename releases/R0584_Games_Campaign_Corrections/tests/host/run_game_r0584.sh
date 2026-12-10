#!/usr/bin/env bash
# R0584 (Gate 3) - ONE GAME ON THE HOST, with the Oracle: the machine (refexport_new, the serial schedule, frames every EVERY
# fields) and the corrected Frozen Reference (refexport), then `oracle frames` and `oracle audio` at epsilon = 0 and the F lines compared.
# The games survey's runner (docs/research/games_survey/tools/run_title2.sh.txt) and Gate 0's (docs/gate0/tools/orun.sh.txt), on the
# Gate 3 build instead of a probe build. Rows and audio are deleted once read; the frames stay in the scratch run directory (ADF-derived
# pixels are never committed) and are converted to PNG there by the survey's frames2png.py.
# The ROM and the ADFs are read in place, never copied. Gate 3 run; not in ctest.
# Usage: run_game_r0565.sh <build-dir> <runs-dir> NAME ADF FIELDS SCRIPT|- EVERY
set -u
B="$(cd "${1:?build dir}" && pwd)"; RUNS="${2:?runs dir}"; n="${3:?name}"; A="${4:?adf}"; N="${5:?fields}"; SC="${6:?script or -}"; EV="${7:?every}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
PNG=/home/francesco/aminds-build/games-survey/scripts/frames2png.py
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"; R="$RUNS/$n"; mkdir -p "$R/frames"
# the survey's scripts name a second diskette relative to its scratch directory (links/<name>.adf): run from there
cd /home/francesco/aminds-build/games-survey || exit 2
sa=(); [ "$SC" != - ] && sa=(--script "$SC")
XN=refexport_new; XR=refexport; [ "${R0584_PAD2:-0}" = 1 ] && { XN=refexport_new_pad2; XR=refexport_pad2; }
nice -n 19 "$B/$XN" --rom "$ROM" --adf "$A" --fields "$N" "${sa[@]}" --title "$n" --commit scratch --out "$R/new.manifest" \
    --rows "$R/new.rows" --audio "$R/new.audio" --frames "$R/frames" --every "$EV" > /dev/null 2> "$R/new.err"; echo $? > "$R/new.rc"
nice -n 19 "$B/$XR" --rom "$ROM" --adf "$A" --fields "$N" "${sa[@]}" --title "$n" --commit scratch --out "$R/ref.manifest" \
    --rows "$R/ref.rows" --audio "$R/ref.audio" > /dev/null 2> "$R/ref.err"; echo $? > "$R/ref.rc"
{
echo "title $n adf $A fields $N script $SC"
echo "rc new $(cat "$R/new.rc") ref $(cat "$R/ref.rc")"
echo "oracle frames: $(nice -n 19 "$B/oracle" frames --ref "$R/ref.rows" --new "$R/new.rows" 2>&1 | tail -1)"
echo "oracle audio: $(nice -n 19 "$B/oracle" audio --ref "$R/ref.audio" --new "$R/new.audio" --manifest "$R/ref.manifest" 2>&1 | tail -1)"
if cmp -s <(grep '^F ' "$R/ref.manifest") <(grep '^F ' "$R/new.manifest"); then echo "F lines: EQUAL ($(grep -c '^F ' "$R/new.manifest"))"; else echo "F lines: DIFFER"; fi
grep -h '^ERROR' "$R/new.manifest" "$R/ref.manifest" | head -3
if [ -n "${R0584_BASE:-}" ]; then
    nice -n 19 "$R0584_BASE/refexport_new" --rom "$ROM" --adf "$A" --fields "$N" "${sa[@]}" --title "$n" --commit scratch --out "$R/base.manifest" > /dev/null 2> "$R/base.err"
    d=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<'); f=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -m1 '^<' | awk '{print $3}')
    echo "F base vs corrected: $d differing F lines${f:+, first at field $f}"
fi
} > "$R/summary.txt" 2>&1
rm -f "$R/ref.rows" "$R/new.rows" "$R/ref.audio" "$R/new.audio"
python3 -I "$PNG" "$R/frames" > /dev/null 2>&1
echo "$n: $(grep -c PASS "$R/summary.txt") PASS lines, $(grep 'F lines' "$R/summary.txt")"
