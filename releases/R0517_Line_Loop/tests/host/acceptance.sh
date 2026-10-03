#!/usr/bin/env bash
# R0517 Gate 4 acceptance (ADR-0063 D5, ADR-0065 D5): for each title of the
# acceptance set, the new machine's exporter against the golden manifest
# (every F line identical: frames, audio, samples, lines - epsilon = 0), the
# Oracle's own verdicts against a Reference run of the same build, and two
# new-machine runs identical at every barrier. Long: full titles. Not part of
# verify; logs/r0517_acceptance.log is the record.
# usage: acceptance.sh <build-dir> <work-dir>
set -u
B="${1:?build dir}"; W="${2:?work dir}"; mkdir -p "$W"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
run_one() {  # kind title
  local kind="$1" t="$2" adf n; adf="$(adf_of "$t")"; n="$(n_of "$t")"
  case "$kind" in
    ref)   "$B/refexport"     --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.ref.manifest" --rows "$W/$t.ref.rows" ;;
    cand)  "$B/refexport_new" --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.cand.manifest" --rows "$W/$t.cand.rows" --barriers "$W/$t.cand.bar" --profile "$W/$t.cand.profile" ;;
    cand2) "$B/refexport_new" --rom "$ROM" --adf "$adf" --fields "$n" --stages "golden/$t/stages.txt" --title "$t" --out "$W/$t.cand2.manifest" --barriers "$W/$t.cand2.bar" ;;
  esac
  echo "done $kind $t rc=$? $(date +%T)"
}
# three at a time: one title's three runs per wave
for t in state_of_the_art capricorn_one workbench_13; do
  run_one ref "$t" & run_one cand "$t" & run_one cand2 "$t" & wait
done
echo "=== comparisons"
for t in state_of_the_art capricorn_one workbench_13; do
  echo "--- $t"
  grep "^F " "golden/$t/manifest.txt" > "$W/$t.golden.F"; grep "^F " "$W/$t.cand.manifest" > "$W/$t.cand.F"
  if cmp -s "$W/$t.golden.F" "$W/$t.cand.F"; then echo "F-LINES PASS: candidate manifest's $(wc -l < "$W/$t.cand.F") F lines identical to golden (frames, audio, samples, lines)"; else echo "F-LINES FAIL: first difference:"; diff "$W/$t.golden.F" "$W/$t.cand.F" | head -4; fi
  grep "^barriers " "$W/$t.cand.manifest"
  "$B/oracle" frames --ref "$W/$t.ref.rows" --new "$W/$t.cand.rows" | tail -2
  q=""; [ "$t" = workbench_13 ] && q="--quiescent 50"
  "$B/oracle" progress --manifest "golden/$t/manifest.txt" --ref "$W/$t.ref.rows" --new "$W/$t.cand.rows" --epsilon 0 $q | tail -3
  "$B/oracle" barriers --a "$W/$t.cand.bar" --b "$W/$t.cand2.bar"
  echo "profile (candidate, then golden):"; head -3 "$W/$t.cand.profile"; head -3 "golden/$t/profile_host.txt"
done
echo "=== end"
