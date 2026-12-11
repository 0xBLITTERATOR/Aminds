#!/usr/bin/env bash
# R0584 Gate 3 - THE REGRESSION LIST, one title: the corrected machine (refexport_new of <build-dir>) against the BASE machine (R0584_BASE/refexport_new, main 9d7aecb5), F lines
# only (no rows, no audio: the Oracle's epsilon = 0 runs are run_game_r0584.sh's, on the titles A, B or C touch). Prints "NAME: base vs corrected: N differing F lines[, first at field F]".
# The expectation (Gate 0 t3): no title but Crazy Cars II, Overlander and Live and Let Die changes. The ROM and the ADFs are read in place.
# Usage: R0584_BASE=<dir> regress_game_r0584.sh <build-dir> <runs-dir> NAME ADF FIELDS SCRIPT|-
set -u
B="$(cd "${1:?build dir}" && pwd)"; RUNS="${2:?runs dir}"; n="${3:?name}"; A="${4:?adf}"; N="${5:?fields}"; SC="${6:?script or -}"
BASE="${R0584_BASE:?R0584_BASE}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"; R="$RUNS/$n"; mkdir -p "$R"
cd /home/francesco/aminds-build/games-survey || exit 2
sa=(); [ "$SC" != - ] && sa=(--script "$SC")
XN=refexport_new; [ "${R0584_PAD2:-0}" = 1 ] && XN=refexport_new_pad2
nice -n 19 "$B/$XN" --rom "$ROM" --adf "$A" --fields "$N" "${sa[@]}" --title "$n" --commit scratch --out "$R/new.manifest" > /dev/null 2> "$R/new.err"; rn=$?
nice -n 19 "$BASE/refexport_new" --rom "$ROM" --adf "$A" --fields "$N" "${sa[@]}" --title "$n" --commit scratch --out "$R/base.manifest" > /dev/null 2> "$R/base.err"; rb=$?
d=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<'); f=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -m1 '^<' | awk '{print $3}')
echo "$n fields=$N rc new/base=$rn/$rb base vs corrected: $d differing F lines${f:+, first at field $f}; F lines new $(grep -c '^F ' "$R/new.manifest") base $(grep -c '^F ' "$R/base.manifest")" | tee "$R/regress.txt"
