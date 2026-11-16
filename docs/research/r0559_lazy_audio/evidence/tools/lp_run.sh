#!/bin/bash
# usage: lp_run.sh <build> <title> <fields> <out.lp>   (core-0 per-line profile via R0555's lineprof.patch; pinned to CPU 2)
cd /home/francesco/aminds-build/r0559-scratch
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
declare -A ADF=( [spooky_town]="$F/spooky_town_fixed.adf" [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
B=$1; T=$2; N=$3; O=$4
R0555_LP_FROM=1 R0555_LP_TO=$((N*320)) R0555_LP_OUT=$O taskset -c 2 ./$B/bench_bus $R "${ADF[$T]}" $N 100000 | awk '/TOTAL/{print "'$B' '$T' ms/field",$7,"state",$13}'
