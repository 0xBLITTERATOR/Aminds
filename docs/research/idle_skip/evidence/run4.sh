#!/bin/bash
export TMPDIR=/home/francesco/aminds-build/idle-out
cd /home/francesco/aminds-build/idle-out
B=/home/francesco/aminds-build/idle-instr2; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
run(){ n=$1; adf=$2; f=$3; IDLE_ON=1 IDLE_SAMPLE=4 IDLE_OUT=$PWD/$n.idle $B/bench_idle $R "$F/$adf" $f 1000 > $n.log 2>&1; }
run spooky "spooky_town_fixed.adf" 17500 &
run sota "State of the Art (Spaceballs).adf" 12000 &
run capri "Capricorn One (Cydonia).adf" 12000 &
run wb "Wb13_1.adf" 6000 &
wait
echo done > run4.done
