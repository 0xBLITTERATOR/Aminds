#!/bin/bash
# usage: oracle_run.sh <cand-build-dir> <tag> <out> <title...>
# Form of R0545's oracle_cmp.sh / R0541's oracle_cores.sh: ROM and ADF read in place; per title the unchanged new machine (b_base) and the candidate
# run beside the Reference exporter; manifest, rows, audio and the barrier stream with groups are compared byte for byte; oracle frames/audio vs the Reference.
# The barrier files (27 KB a field) are deleted after the comparison (disk).
WT=/home/francesco/aminds-build/r0559b/base-src; S=/home/francesco/aminds-build/r0559b; W=$S/w/or; mkdir -p $W
export TMPDIR=/home/francesco/aminds-build/r0559b-tmp
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
C=$S/$1; TAG=$2; OUT=$3; shift 3
adf() { case $1 in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky_town) echo "$F/spooky_town_fixed.adf";; esac; }
nf() { case $1 in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky_town) echo ${SPOOKY_FIELDS:-18500};; esac; }
cd $WT
job() { local X=$1 tg=$2 t=$3 st=$4; shift 4
  $X --rom $ROM --adf "$(adf $t)" --fields $(nf $t) $st --title $t --commit scratch --out $W/$tg.$t.manifest --rows $W/$tg.$t.rows --audio $W/$tg.$t.audio "$@" >/dev/null 2>$W/$tg.$t.err; echo "$tg $t rc=$?" >> $W/jobs.log; }
rc=0
for t in "$@"; do
  ST="--stages golden/$t/stages.txt"; [ -d golden/$t ] || ST=""
  echo "--- $t ($(nf $t) fields)" >> $OUT
  ( [ -f $W/ref.$t.audio ] || { [ -n "$ST" ] && job $S/b_base/refexport ref $t "$ST"; } ) &
  ( job $S/b_base/refexport_new base $t "$ST" --barriers $W/base.$t.bar --barrier-groups ) &
  ( job $C/refexport_new $TAG $t "$ST" --barriers $W/$TAG.$t.bar --barrier-groups ) &
  wait
  for k in manifest rows audio bar; do
    if cmp -s $W/base.$t.$k $W/$TAG.$t.$k; then echo "  $k: SAME as the unchanged machine ($(sha256sum < $W/$TAG.$t.$k | cut -c1-16), $(stat -c %s $W/$TAG.$t.$k) bytes)" >> $OUT; else echo "  $k: DIFFERENT" >> $OUT; rc=1; fi
  done
  if [ -d golden/$t ]; then
    grep '^F ' golden/$t/manifest.txt > $W/g.$t.F; grep '^F ' $W/$TAG.$t.manifest > $W/$TAG.$t.F
    cmp -s $W/g.$t.F $W/$TAG.$t.F && echo "  F lines ($(wc -l < $W/g.$t.F)) equal golden/$t/manifest.txt" >> $OUT || { echo "  F lines DIFFER from golden" >> $OUT; rc=1; }
    echo "  oracle barriers (base vs $TAG): $($S/b_base/oracle barriers --a $W/base.$t.bar --b $W/$TAG.$t.bar 2>&1 | tail -1)" >> $OUT
    echo "  oracle frames  (Reference vs $TAG): $($S/b_base/oracle frames --ref $W/ref.$t.rows --new $W/$TAG.$t.rows 2>&1 | tail -2 | tr '\n' ' ')" >> $OUT
    echo "  oracle audio   (Reference vs $TAG): $($S/b_base/oracle audio --ref $W/ref.$t.audio --new $W/$TAG.$t.audio --manifest $W/ref.$t.manifest 2>&1 | tail -2 | tr '\n' ' ')" >> $OUT
  else
    echo "  oracle barriers (base vs $TAG): $($S/b_base/oracle barriers --a $W/base.$t.bar --b $W/$TAG.$t.bar 2>&1 | tail -1)" >> $OUT
  fi
  rm -f $W/base.$t.bar $W/$TAG.$t.bar $W/$TAG.$t.rows $W/base.$t.rows
done
echo "exit $rc" >> $OUT
