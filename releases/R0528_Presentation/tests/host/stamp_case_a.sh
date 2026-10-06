#!/usr/bin/env bash
# R0528 T-STAMP / T-CASEA: the 14-byte RESET-loop ROMs (mkrom.py; no title, no Kickstart), nops = 1 and 12, 1,200 fields.
#   usage: stamp_case_a.sh <reference-exporter> <base-exporter> <changed-exporter> <pict_formh> <outdir>
# The Reference's exporter, the tree-before-the-change exporter (HEAD's refexport_new) and the changed refexport_new run each ROM.
#   T-STAMP: all 1,200 F lines and the END total of the changed exporter EQUAL the Reference's (b04800c6d3c5923e / 12fd7d7beb549135):
#            the stamp (a flag on Denise's row, set by her replay at a RESET instruction; the exporter stamps vpos 0) reproduces the
#            Reference at epsilon = 0 on a title-free ROM. The HEAD exporter must DIFFER on all 1,200 (the control: R-0069-STAMP at
#            epsilon); the audio hash, sample count and line count of HEAD's F lines equal the Reference's (only the frame hash moves).
#   T-CASEA: the case (a) counts, 25 and 40 of 1,200 fields - fields whose last clock a RESET ends (ADR-0066 D3: no row, no
#            on_frame) - read from the machine itself (timing.frame - bus.fields_closed, printed by pict_formh; there is no counter in
#            src/); and Form H's dependency assertions on the real code (pict_formh exits 5 on a broken one): at every FIELD hook at
#            least one marker drained since the previous hook, markers == fields_closed, on_frame non-NULL.
# Exit 0 iff every expectation holds. A failure of T-STAMP reopens R-0069-STAMP.
set -u
RX="$1"; BX="$2"; NX="$3"; PF="$4"; O="$5"
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$O"; rc=0
declare -A TOTAL=( [1]=b04800c6d3c5923e [12]=12fd7d7beb549135 ) CASEA=( [1]=25 [12]=40 )
for n in 1 12; do
  rom="$O/rl$n.rom"; python3 "$HERE/mkrom.py" "$n" "$rom"
  for who in ref base new; do
    case $who in ref) X="$RX";; base) X="$BX";; new) X="$NX";; esac
    "$X" --rom "$rom" --fields 1200 --title "rl$n" --commit scratch --out "$O/$who.rl$n.manifest" >/dev/null 2>&1 || { echo "nops=$n $who: exporter failed"; rc=1; }
    grep '^F ' "$O/$who.rl$n.manifest" > "$O/$who.rl$n.F"
  done
  nf=$(wc -l < "$O/ref.rl$n.F")
  if [ "$nf" = 1200 ] && cmp -s "$O/ref.rl$n.F" "$O/new.rl$n.F"; then echo "nops=$n T-STAMP: all $nf F lines of the changed exporter equal the Reference's"; else echo "nops=$n T-STAMP: *** F lines differ from the Reference (or not 1200)"; rc=1; fi
  tr=$(grep '^END' "$O/ref.rl$n.manifest" | sed 's/.*total //'); tn=$(grep '^END' "$O/new.rl$n.manifest" | sed 's/.*total //'); tb=$(grep '^END' "$O/base.rl$n.manifest" | sed 's/.*total //')
  [ "$tr" = "${TOTAL[$n]}" ] && [ "$tn" = "$tr" ] && echo "nops=$n END total: reference $tr, changed $tn (expected ${TOTAL[$n]}); HEAD's $tb" || { echo "nops=$n END total: *** reference $tr, changed $tn, expected ${TOTAL[$n]}"; rc=1; }
  # the control: HEAD differs in the frame hash on every field, and in nothing else
  dh=$(paste -d'|' "$O/ref.rl$n.F" "$O/base.rl$n.F" | awk -F'|' '{split($1,a," "); split($2,b," "); if (a[3]!=b[3]) f++; if (a[4]!=b[4]||a[5]!=b[5]||a[6]!=b[6]) o++} END {print f+0, o+0}')
  set -- $dh; if [ "$1" = 1200 ] && [ "$2" = 0 ]; then echo "nops=$n control: HEAD's exporter differs from the Reference's on $1 of 1200 frame hashes and on $2 other columns (R-0069-STAMP at epsilon)"; else echo "nops=$n control: *** HEAD frame-hash differences $1 (want 1200), other columns $2 (want 0)"; rc=1; fi
  out=$("$PF" "$rom" - 1200 2>&1); r=$?
  echo "nops=$n T-CASEA (Form H on the real code): $out"
  ca=$(echo "$out" | sed -n 's/.*case_a=\([0-9]*\).*/\1/p')
  [ "$r" = 0 ] && [ "$ca" = "${CASEA[$n]}" ] && echo "nops=$n case (a) fields: $ca (expected ${CASEA[$n]}); the dependency assertions hold on this ROM" || { echo "nops=$n T-CASEA: *** exit $r, case (a) fields '$ca' (expected ${CASEA[$n]})"; rc=1; }
done
[ "$rc" = 0 ] && echo "T-STAMP / T-CASEA: PASS" || echo "T-STAMP / T-CASEA: FAIL"
exit $rc
