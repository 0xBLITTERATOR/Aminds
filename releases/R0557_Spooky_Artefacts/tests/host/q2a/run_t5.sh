#!/usr/bin/env bash
V=/home/francesco/aminds-build/r0557-research/varbuild; W=/home/francesco/aminds-build/r0557-research/t5; mkdir -p $W
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
cd /home/francesco/aminds-build/r0557-g3-wt
run() { n=$1; adf="$2"; f=$3; st=(); [ -f golden/$n/stages.txt ] && st=(--stages golden/$n/stages.txt)
  R0557_T5=1 $V/refexport --rom $ROM --adf "$F/$adf" --fields $f "${st[@]}" --title $n --commit scratch --out $W/$n.manifest > /dev/null 2> $W/$n.log; echo "$n done"; }
run workbench_13 Wb13_1.adf 6000 &
run capricorn_one "Capricorn One (Cydonia).adf" 12000 &
run state_of_the_art "State of the Art (Spaceballs).adf" 12800 &
run spooky spooky_town_fixed.adf 18500 &
wait; echo ALLDONE5
