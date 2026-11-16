#!/bin/bash
# R0559 Gate 0: the cores schedule with prototype E (refexport_cores, --cores-delay-seed 1, pinned to two CPUs) against the unchanged serial machine (refexport_new of b_base), per title:
# manifest F/S/END lines, rows, raw audio and the barrier stream with groups (R0541/R0555's rule: the serial files are prefixes of the cores run's, byte-equal on their length).
# usage: cores_check.sh <out> <cpus> <title...>
S=/home/francesco/aminds-build/r0559-scratch; W=$S/w/cc; mkdir -p $W; WT=/home/francesco/aminds-build/r0559-wt
export TMPDIR=/home/francesco/aminds-build/r0559-tmp
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
OUT=$1; CPUS=$2; shift 2
adf() { case $1 in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky_town) echo "$F/spooky_town_fixed.adf";; esac; }
nf() { case $1 in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky_town) echo 18500;; esac; }
prefix() { local na nb; na=$(stat -c %s "$1"); nb=$(stat -c %s "$2"); [ "$nb" -ge "$na" ] && cmp -s -n "$na" "$1" "$2"; }
cd $WT
for t in "$@"; do
  ST="--stages golden/$t/stages.txt"; [ -d golden/$t ] || ST=""
  echo "--- $t ($(nf $t) fields)" >> $OUT
  taskset -c $CPUS $S/b_base/refexport_new --rom $ROM --adf "$(adf $t)" --fields $(nf $t) $ST --title $t --commit scratch --out $W/ser.$t.man --rows $W/ser.$t.rows --audio $W/ser.$t.audio --barriers $W/ser.$t.bar --barrier-groups > /dev/null 2> $W/ser.$t.err
  taskset -c $CPUS $S/b_lazyE/refexport_cores --rom $ROM --adf "$(adf $t)" --fields $(nf $t) $ST --title $t --commit scratch --out $W/cor.$t.man --rows $W/cor.$t.rows --audio $W/cor.$t.audio --barriers $W/cor.$t.bar --barrier-groups --cores-delay-seed 1 > /dev/null 2> $W/cor.$t.err
  echo "  cores run rc=$? ; $(grep -E '^cores:' $W/cor.$t.err | tail -1 | cut -c1-200)" >> $OUT
  for k in bar rows audio; do prefix $W/ser.$t.$k $W/cor.$t.$k && echo "  $k: the serial run's file is a byte-equal prefix of the cores run's ($(stat -c %s $W/ser.$t.$k) of $(stat -c %s $W/cor.$t.$k) bytes)" >> $OUT || echo "  $k: DIFFERENT" >> $OUT; done
  for k in F S; do grep "^$k " $W/ser.$t.man > $W/a.$k; grep "^$k " $W/cor.$t.man > $W/b.$k; cmp -s $W/a.$k $W/b.$k && echo "  $k lines equal ($(wc -l < $W/a.$k))" >> $OUT || echo "  $k lines DIFFER" >> $OUT; done
  rm -f $W/ser.$t.* $W/cor.$t.*
done
echo "done" >> $OUT
