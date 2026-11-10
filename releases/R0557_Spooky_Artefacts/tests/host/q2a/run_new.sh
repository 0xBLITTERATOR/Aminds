#!/usr/bin/env bash
B=/home/francesco/aminds-build/r0557-g3-build; W=/home/francesco/aminds-build/r0557-research/new
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
cd /home/francesco/aminds-build/r0557-g3-wt
for t in workbench_13:Wb13_1.adf:6000 state_of_the_art:"State of the Art (Spaceballs).adf":12800 capricorn_one:"Capricorn One (Cydonia).adf":12000; do
  IFS=: read n adf f <<<"$t"
  $B/refexport --rom $ROM --adf "$F/$adf" --fields $f --stages golden/$n/stages.txt --title $n --commit scratch --out $W/$n.manifest > /dev/null 2> $W/$n.err
  echo "$n done rc=$?"
done
echo ALLDONE
