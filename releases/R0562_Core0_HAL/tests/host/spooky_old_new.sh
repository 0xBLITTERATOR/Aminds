#!/usr/bin/env bash
#
# spooky_old_new.sh - R0562 proposal A, the Spooky Town differential (adr_0066_a2_digest_draft.md revision 3, "Proofs owed - The differential"): the OLD build against the NEW build, BOTH with no
# line attached, on R0558's harness docs/research/r0558_core0/evidence/r0558_prof.c (a research scratch file, used in place and not copied; it attaches the two sinks and the presentation log,
# never a line or a barrier hash; its `-d` digests every row and sample, and it prints the 68000, the timing and the chipset's interrupt, DMA and CIA words, the audio counters and the step and
# sample counts). It proves the SKIP PATH on Spooky Town: the shipped image's shape. The attached path is proved by T-DIFF on the three other titles and by the Oracle.
# The ROM and the diskette are read in place. Each build is the harness compiled against that build's libaminds_machine.a.
# Usage: bash spooky_old_new.sh <old-build> <old-src> <new-build> <new-src> <fields> <work-dir>      exit 0 iff the two TOTAL lines agree but for the host time
set -u
OB="$(cd "${1:?old build}" && pwd)"; OS="$(cd "${2:?old src}" && pwd)"; NB="$(cd "${3:?new build}" && pwd)"; NS="$(cd "${4:?new src}" && pwd)"
FIELDS="${5:?fields}"; W="${6:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
PROF="$ROOT/docs/research/r0558_core0/evidence/r0558_prof.c"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; ADF=/home/francesco/Amiga_Floppy/spooky_town_fixed.adf
for f in "$PROF" "$ROM" "$ADF" "$OB/libaminds_machine.a" "$NB/libaminds_machine.a"; do [ -f "$f" ] || { echo "  [FAIL] missing $f"; exit 2; }; done
for k in old new; do
    if [ "$k" = old ]; then b="$OB"; s="$OS"; else b="$NB"; s="$NS"; fi
    cc -std=gnu17 -O2 -I"$s/include" -o "$W/prof_$k" "$PROF" "$b/libaminds_machine.a" -lrt -lm || { echo "  [FAIL] building the harness against $k"; exit 2; }
done
nice -n 19 "$W/prof_old" "$ROM" "$ADF" "$FIELDS" 1000 -d > "$W/old.out" 2>&1 &
nice -n 19 "$W/prof_new" "$ROM" "$ADF" "$FIELDS" 1000 -d > "$W/new.out" 2>&1 &
wait
strip() { grep '^TOTAL' "$1" | sed -e 's/host_ms *[0-9.]*//' -e 's/ms_per_field *[0-9.]*//'; }
a="$(strip "$W/old.out")"; b="$(strip "$W/new.out")"
echo "old: $a"; echo "new: $b"
if [ -n "$a" ] && [ "$a" = "$b" ] && grep -q "dropped 0" "$W/new.out"; then
    echo "  [PASS] Spooky Town, $FIELDS fields, both with NO line: the old and the new build agree on steps, samples, the end state, the rows-and-audio stream digest"; exit 0
else echo "  [FAIL] the TOTAL lines differ or are missing"; exit 1; fi
