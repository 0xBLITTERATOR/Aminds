#!/usr/bin/env bash
# R0525 Gate 1 SCRATCH. Usage: build_and_run.sh <repo-root> <work-dir> [SEEDS_HI]
# HEAD's disk code (verbatim, extract_head.sh) against the A2 revision-2 design (disk_io_proto.inc: the retry cadence keyed on
# pub_frame, the machine's timing.frame published by the machine half), seeds 1..HI, 3,000 operations per seed (+ a
# 160-boundary epilogue). The REAL phase throughout: HEAD reads g_machine.timing.frame, which /KBRST rewinds; nothing is fed to
# either side. Per-seed trace digests compared with diff(1).
set -eu
R=$1; W=$2; HI=${3:-400}; D=$R/releases/R0525_Disk_Image_IO/docs/gate1_scratch
mkdir -p "$W"; cd "$W"
"$D/extract_head.sh" "$R" "$W/head_disk.inc"
CF="-O2 -std=gnu11 -w -DPHASE_REAL -I$R/include -I$R/src/hal/rpi4 -I$W -I$D"
ndiff() { diff "$1" "$2" | grep -c '^<' || true; }
echo "### 1. HEAD vs the published-frame design, real phase (/KBRST rewinds the machine's frame count; no phase is fed)"
cc $CF -DSIDE_HEAD "$D/diff_disk.c" -o run_head;  cc $CF -DSIDE_NEW "$D/diff_disk.c" -o run_new
./run_head -r 1 "$HI" > head.txt 2> head.cov;     ./run_new -r 1 "$HI" > new.txt 2> new.cov
echo "seeds: $(wc -l < head.txt)   divergent seeds: $(ndiff head.txt new.txt)"
cmp -s head.cov new.cov && echo "coverage counters identical on both sides" || echo "coverage counters DIFFER"
echo "seeds with card != medium after the epilogue (diskette inserted): HEAD $(awk '{split($NF,a,"="); if (a[2]>0) n++} END{print n+0}' head.txt) / new $(awk '{split($NF,a,"="); if (a[2]>0) n++} END{print n+0}' new.txt)"
echo "coverage (HEAD side):"; cat head.cov
echo "ops per seed 3000 (+160 epilogue boundaries); boundaries compared: $(sed -n 's/.*boundaries=\([0-9]*\).*/\1/p' head.cov)"
echo; echo "### 2. seeded variants of the new side against HEAD (real phase); each should diverge"
for v in VAR_FIELDCOUNT VAR_FRAME_ONLY_WHEN_HELD VAR_REV1_PREDICATE VAR_SEQ_NETCHANGE VAR_REINSERT_RESEEDS VAR_CARDGEN_ON_FAIL VAR_LOAD_NO_CARDIMG VAR_NO_CARDIMG_COPY VAR_NO_CADENCE; do
  cc $CF -DSIDE_NEW -D$v "$D/diff_disk.c" -o run_var
  ./run_var -r 1 "$HI" > var.txt 2>/dev/null
  echo "$v: divergent seeds $(ndiff head.txt var.txt) of $HI"
done
