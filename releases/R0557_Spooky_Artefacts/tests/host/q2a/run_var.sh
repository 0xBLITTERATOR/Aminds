#!/usr/bin/env bash
V=/home/francesco/aminds-build/r0557-research/varbuild; W=/home/francesco/aminds-build/r0557-research/varout; mkdir -p $W
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
cd /home/francesco/aminds-build/r0557-g3-wt
run() { var=$1; n=$2; adf="$3"; f=$4
  R0557_VAR=$var $V/refexport --rom $ROM --adf "$F/$adf" --fields $f --stages golden/$n/stages.txt --title $n --commit scratch --out $W/$n.v$var.manifest > /dev/null 2> $W/$n.v$var.err; echo "$n v$var rc=$?"; }
for v in 1 2; do run $v workbench_13 Wb13_1.adf 6000 & done
wait
for v in 1 2; do run $v state_of_the_art "State of the Art (Spaceballs).adf" 12800 & done
wait
echo ALLDONE
