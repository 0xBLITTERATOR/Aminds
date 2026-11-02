#!/bin/bash
# usage: titles.sh tag builddir exe  (env DL_* inherited)
export TMPDIR=/home/francesco/aminds-build/r0551-gate1/work
tag=$1; B=$2; X=$3
R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; A=/home/francesco/Amiga_Floppy
cd /home/francesco/aminds-build/r0551-gate1
for t in "sota:State of the Art (Spaceballs).adf:12800" "capri:Capricorn One (Cydonia).adf:12000" "wb:Wb13_1.adf:6000"; do
  IFS=: read n f N <<<"$t"
  $B/$X --rom $R --adf "$A/$f" --fields $N --out out/${tag}_${n}_$X.txt > out/${tag}_${n}_$X.log 2>&1 &
done
wait
echo done > out/${tag}_$X.DONE
