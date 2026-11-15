#!/bin/bash
# R0559 Gate 0: the same mutants of prototype E, read by the audio differential harness (tools/audio_diff.c) against the Reference's trace. usage: mutants_ad.sh <out> [cpu]
export TMPDIR=/home/francesco/aminds-build/r0559-tmp
S=/home/francesco/aminds-build/r0559-scratch; cd $S; OUT=$1; CPU=${2:-3}
SEEDS=${SEEDS:-400}; NCCK=${NCCK:-200000}
rm -rf mut2-src; cp -r lazyE-src mut2-src; mkdir -p b_mut2
cp lazyE-src/src/machine/am_chipset.c w/pristine2_chipset.c; cp lazyE-src/src/machine/am_machine.c w/pristine2_machine.c
cmake -S mut2-src -B b_mut2 -DCMAKE_BUILD_TYPE=Release > ../r0559-logs/cfg_mut2.log 2>&1
taskset -c $CPU ./b_base/audio_diff_ref 1 $SEEDS $NCCK w/ad/ref_mut.t > w/ad/ref_mut.out
echo "reference trace: $(cat w/ad/ref_mut.out | head -1) ($SEEDS seeds x $NCCK colour clocks)" >> $OUT
run_mut() {
  local n=$1 f=$2 e=$3
  cp w/pristine2_chipset.c mut2-src/src/machine/am_chipset.c; cp w/pristine2_machine.c mut2-src/src/machine/am_machine.c
  sed -i "$e" mut2-src/src/machine/$f
  if cmp -s mut2-src/src/machine/$f w/pristine2_${f#am_}; then echo "$n: SED DID NOT CHANGE THE FILE" >> $OUT; return; fi
  make -C b_mut2 -j3 aminds_machine > ../r0559-logs/mk_mut2.log 2>&1 || { echo "$n: BUILD FAIL" >> $OUT; return; }
  gcc -O2 -DR0559_LAZY -Imut2-src/include tools/audio_diff.c b_mut2/libaminds_machine.a -lm -o b_mut2/audio_diff
  taskset -c $CPU ./b_mut2/audio_diff 1 $SEEDS $NCCK w/ad/mut.t > w/ad/mut.out
  if cmp -s w/ad/ref_mut.t w/ad/mut.t; then r="NOT CAUGHT (traces identical)"; else
    L=$(LC_ALL=C cmp w/ad/ref_mut.t w/ad/mut.t 2>&1 | sed -E 's/.*line ([0-9]+).*/\1/'); r="CAUGHT: first difference at trace line $L (seed, cck: $(sed -n "${L}p" w/ad/ref_mut.t | cut -d' ' -f1-2))"; fi
  echo "$n: $r" >> $OUT
}
grep '^run_mut "M' tools/mutants.sh | sed 's#/aud_lazy_left != 0u/{n;s/> 6u)/> 255u)/}#/aud_lazy_left != 0u/{n;s/> 6u)/> 6u || 1u)/}#' > w/mutant_calls.sh
[ -n "$ONLY" ] && { grep "^run_mut \"$ONLY " w/mutant_calls.sh > w/mutant_calls_only.sh; mv w/mutant_calls_only.sh w/mutant_calls.sh; }
. w/mutant_calls.sh
echo done >> $OUT
