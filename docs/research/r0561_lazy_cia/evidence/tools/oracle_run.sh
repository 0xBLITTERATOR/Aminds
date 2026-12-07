#!/bin/bash
# usage: oracle_run.sh <out> <title...>   per title: the Reference exporter, the unchanged new machine (b-base), the CIA prototype alone (b-c1) and stacked on R0559's prototype E2 (b-e2c), each at the same field count;
# manifest, rows, audio and the barrier stream with groups (the whole-machine hash at every line, both CIAs) compared byte for byte with the unchanged machine's; oracle frames / audio vs the Reference.
S=/home/francesco/aminds-build/r0561; WT=/home/francesco/aminds-build/r0561-wt; W=/home/francesco/aminds-build/r0561-scratch/w/or; mkdir -p $W
export TMPDIR=/home/francesco/aminds-build/r0561-tmp
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
OUT=$1; shift
adf() { case $1 in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky_town) echo "$F/spooky_town_fixed.adf";; esac; }
nf() { case $1 in state_of_the_art) echo ${NS:-3000};; capricorn_one) echo ${NC:-3000};; workbench_13) echo ${NW:-2000};; spooky_town) echo ${NP:-6000};; esac; }
cd $WT
job() { local X=$1 tg=$2 t=$3 st=$4; shift 4
  $X --rom $ROM --adf "$(adf $t)" --fields $(nf $t) $st --title $t --commit scratch --out $W/$tg.$t.manifest --rows $W/$tg.$t.rows --audio $W/$tg.$t.audio "$@" >/dev/null 2>$W/$tg.$t.err; echo "$tg $t rc=$?" >> $W/jobs.log; }
rc=0
for t in "$@"; do
  ST="--stages golden/$t/stages.txt"; [ -d golden/$t ] || ST=""
  echo "--- $t ($(nf $t) fields; stages: ${ST:-none})" >> $OUT
  ( job ${S}-b-c1/refexport ref $t "$ST" ) &
  ( job ${S}-b-base/refexport_new base $t "$ST" --barriers $W/base.$t.bar --barrier-groups ) &
  wait
  ( job ${S}-b-c1/refexport_new c1 $t "$ST" --barriers $W/c1.$t.bar --barrier-groups ) &
  ( job ${S}-b-e2c/refexport_new e2c $t "$ST" --barriers $W/e2c.$t.bar --barrier-groups ) &
  wait
  for tag in c1 e2c; do
    for k in manifest rows audio bar; do
      if cmp -s $W/base.$t.$k $W/$tag.$t.$k; then echo "  $tag $k: SAME as the unchanged machine ($(sha256sum < $W/$tag.$t.$k | cut -c1-16), $(stat -c %s $W/$tag.$t.$k) bytes)" >> $OUT; else echo "  $tag $k: DIFFERENT" >> $OUT; rc=1; fi
    done
    echo "  oracle barriers (base vs $tag): $(${S}-b-base/oracle barriers --a $W/base.$t.bar --b $W/$tag.$t.bar 2>&1 | tail -1)" >> $OUT
    echo "  oracle frames  (Reference vs $tag): $(${S}-b-base/oracle frames --ref $W/ref.$t.rows --new $W/$tag.$t.rows 2>&1 | tail -2 | tr '\n' ' ')" >> $OUT
    echo "  oracle audio   (Reference vs $tag): $(${S}-b-base/oracle audio --ref $W/ref.$t.audio --new $W/$tag.$t.audio --manifest $W/ref.$t.manifest 2>&1 | tail -2 | tr '\n' ' ')" >> $OUT
  done
  rm -f $W/base.$t.bar $W/c1.$t.bar $W/e2c.$t.bar $W/*.$t.rows
done
echo "exit $rc" >> $OUT
echo done >> $OUT
