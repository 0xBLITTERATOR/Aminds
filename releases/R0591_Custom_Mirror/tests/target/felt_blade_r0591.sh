#!/usr/bin/env bash
# felt_blade_r0591.sh - R0591's "press felt" check (docs/gate2/review.txt C7; read_h_blade_r0591.py's PRESS-FELT rule). It takes the sitting's H capture, extracts the input script the way
# tools/board_compare.sh step 3 does (the [BI] lines before [BH] n-1, tag kept), and replays it TWICE over n + 2 fields on Blade Warrior: with the machine WITHOUT the custom-register
# mirror (the base exporter, built from e884ae3e, main before R0591) and with the machine WITH it (refexport_new at the images' identity). It prints
#   FELT first=<K|-> differing=<D> n=<N>
# K the first field among the first N where the two machines' F lines (frame hash, audio hash, samples, lines) differ, D how many of the N fields differ, N the compared span.
# The reader (read_h_blade_r0591.py) requires the press field <= K <= press + 10 and D >= 100. The F lines are what the Oracle compares; a field in which the base machine shows a
# different picture or sound than the corrected one is a field where the joystick's value reached the game through the mirror.
# Usage: felt_blade_r0591.sh <capture.log> <n> <base refexport_new> <cand refexport_new> <rom> <adf> <out-file> [scratch-dir]
# Heavy: two emulator runs of n + 2 fields; the caller runs it under the timing lock and nice, two processes at once at most.
set -u
CAP="${1:?capture}"; N="${2:?n}"; BASE="${3:?base exporter}"; CAND="${4:?candidate exporter}"; ROM="${5:?rom}"; ADF="${6:?adf}"; OUT="${7:?out}"
S="${8:-$(mktemp -d "${TMPDIR:-/tmp}/felt_blade.XXXXXX")}"; mkdir -p "$S"
for x in "$BASE" "$CAND"; do [ -x "$x" ] || { echo "no exporter at $x"; exit 2; }; done
tr -d '\r\000' < "$CAP" > "$S/cap"
awk -v last="$((N - 1))" '/^\[BH\] / { if (j == last) exit; j++; next } /^\[BI\] / { sub(/^\[BI\] /, ""); print }' "$S/cap" > "$S/script"
F=$((N + 2))
nice -n 19 "$BASE" --rom "$ROM" --adf "$ADF" --fields "$F" --title blade_warrior --commit scratch --script "$S/script" --out "$S/base.manifest" > /dev/null 2> "$S/base.err" & p1=$!
nice -n 19 "$CAND" --rom "$ROM" --adf "$ADF" --fields "$F" --title blade_warrior --commit scratch --script "$S/script" --out "$S/cand.manifest" > /dev/null 2> "$S/cand.err" & p2=$!
wait $p1; r1=$?; wait $p2; r2=$?
if [ $r1 -ne 0 ] || [ $r2 -ne 0 ]; then echo "an exporter failed (base rc $r1, candidate rc $r2)"; exit 2; fi
paste -d '|' <(grep '^F ' "$S/base.manifest" | head -n "$N") <(grep '^F ' "$S/cand.manifest" | head -n "$N") \
  | awk -F'|' -v n="$N" '{ split($1, a, " "); if ($1 != $2) { d++; if (first == "") first = a[2] } } END { printf "FELT first=%s differing=%d n=%d\n", (first == "" ? "-" : first), d + 0, n }' > "$OUT"
cat "$OUT"
