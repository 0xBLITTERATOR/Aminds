#!/usr/bin/env bash
cd /home/francesco/scratch_r0528
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
for t in "state_of_the_art:State of the Art (Spaceballs).adf:12800" "capricorn_one:Capricorn One (Cydonia).adf:12000" "workbench_13:Wb13_1.adf:6000"; do
 IFS=: read n a k <<< "$t"
 ( ./pict_H $ROM "$F/$a" $k > out_pict/$n.full.H.out 2>&1; ./pict_N $ROM "$F/$a" $k > out_pict/$n.full.N.out 2>&1; echo "$n full: H [$(cat out_pict/$n.full.H.out)] N [$(cat out_pict/$n.full.N.out)]" ) &
done; wait
