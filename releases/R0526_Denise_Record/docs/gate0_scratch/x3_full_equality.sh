#!/bin/bash
cd /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0526
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy; G=/home/francesco/projects/Aminds/golden
for t in "state_of_the_art|State of the Art (Spaceballs).adf|12800" "capricorn_one|Capricorn One (Cydonia).adf|12000" "workbench_13|Wb13_1.adf|6000"; do IFS='|' read n adf f <<<"$t"
  ( s=$(date +%s); ./base --rom $ROM --adf "$F/$adf" --fields $f --stages $G/$n/stages.txt --title $n --out full_base_$n.manifest --rows full_base_$n.rows --barriers full_base_$n.bar >/dev/null 2>&1; echo "base $n $(( $(date +%s)-s ))s" >> full_done.txt ) &
  ( s=$(date +%s); ./p1/p1_refexport --rom $ROM --adf "$F/$adf" --fields $f --stages $G/$n/stages.txt --title $n --out full_p1_$n.manifest --rows full_p1_$n.rows --barriers full_p1_$n.bar >/dev/null 2>&1; echo "p1 $n $(( $(date +%s)-s ))s" >> full_done.txt ) &
done
wait; echo ALLDONE >> full_done.txt
