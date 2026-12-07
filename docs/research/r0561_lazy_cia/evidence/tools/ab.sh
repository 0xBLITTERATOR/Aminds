#!/bin/bash
# usage: ab.sh <reps> <outfile> name1 name2 ...  interleaved A/B, pinned to CPU 2, ms per field + end-state/stream digest (timing runs, no -d)
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
N=$1; OUT=$2; shift 2
declare -A ADF=( [spooky_town]="$F/spooky_town_fixed.adf" [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
declare -A FLD=( [spooky_town]=${FP:-6000} [capricorn_one]=${FC:-3000} [state_of_the_art]=${FS:-3000} [workbench_13]=${FW:-2000} )
for t in ${TITLES:-spooky_town capricorn_one state_of_the_art workbench_13}; do
  for i in $(seq 1 $N); do
    for d in "$@"; do
      v=$(taskset -c ${CPU:-2} /home/francesco/aminds-build/r0561-b-$d/bench_bus $R "${ADF[$t]}" ${FLD[$t]} 100000 | awk '/TOTAL/{print $7, $13}')
      echo "$t $d $i $v" >> $OUT
    done
  done
done
echo done >> $OUT
