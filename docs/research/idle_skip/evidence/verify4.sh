#!/bin/bash
export TMPDIR=/home/francesco/aminds-build/idle-out
cd /home/francesco/aminds-build/idle-out
B=/home/francesco/aminds-build/idle-p1/bench_p; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
one(){ n=$1; adf=$2; f=$3; for m in 0 1 2; do IDLE_SKIP=$m IDLE_LMIN=2 $B $R "$F/$adf" $f 100000 -d 2>&1 | grep -E "TOTAL|SKIP|VERIFY|chipset byte" | sed "s/^/$n mode$m: /" > v_$n.$m.txt; done; }
one spooky "spooky_town_fixed.adf" 17500 &
one sota "State of the Art (Spaceballs).adf" 12000 &
one capri "Capricorn One (Cydonia).adf" 12000 &
one wb "Wb13_1.adf" 6000 &
wait
echo done > verify4.done
