#!/bin/bash
# usage: abn.sh <reps> dir1 dir2 ...  ; interleaved, pinned to CPU 2, ms/field + state digest; three titles
cd /home/francesco/projects/r0545-scratch
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
N=$1; shift
declare -A ADF=( [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
declare -A FLD=( [capricorn_one]=${FC:-3000} [state_of_the_art]=${FS:-3000} [workbench_13]=${FW:-2000} )
for t in capricorn_one state_of_the_art workbench_13; do
  for i in $(seq 1 $N); do
    for d in "$@"; do
      v=$(taskset -c 2 ./$d/bench_bus $R "${ADF[$t]}" ${FLD[$t]} 100000 | awk '/TOTAL/{print $7, $13}')
      echo "$t $d $i $v"
    done
  done
done
