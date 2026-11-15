#!/bin/bash
# usage: ab6.sh <reps> <outfile> dir1 dir2 ...   interleaved A/B; EVERY run under flock -x /home/francesco/aminds-build/.timing.lock at normal priority, pinned CPU ${CPU:-1}; line: title build rep ms_per_field state_digest load1_before load1_after
cd /home/francesco/aminds-build/r0560-scratch
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
N=$1; OUT=$2; shift 2
declare -A ADF=( [spooky_town]="$F/spooky_town_fixed.adf" [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
declare -A FLD=( [spooky_town]=${FP:-3000} [capricorn_one]=${FC:-1500} [state_of_the_art]=${FS:-1500} [workbench_13]=${FW:-1500} )
for t in ${TITLES:-spooky_town capricorn_one state_of_the_art workbench_13}; do
  for i in $(seq 1 $N); do
    for d in "$@"; do
      L0=$(cut -d' ' -f1 /proc/loadavg)
      v=$(flock -x /home/francesco/aminds-build/.timing.lock taskset -c ${CPU:-1} ./$d/bench_bus $R "${ADF[$t]}" ${FLD[$t]} 100000 | awk '/TOTAL/{print $7, $13}')
      L1=$(cut -d' ' -f1 /proc/loadavg)
      echo "$t $d $i $v $L0 $L1" >> $OUT
    done
  done
done
