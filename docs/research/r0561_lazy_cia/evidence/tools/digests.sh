#!/bin/bash
# usage: digests.sh <out> <cpu> <build...> : end-state digest, rows+audio stream digest (-d) and bus-trace digest (-t) per title
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; O=$1; CPU=$2; shift 2
declare -A ADF=( [spooky_town]="$F/spooky_town_fixed.adf" [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
declare -A ND=( [spooky_town]=3000 [capricorn_one]=2000 [state_of_the_art]=2000 [workbench_13]=1500 )
declare -A NT=( [spooky_town]=2500 [capricorn_one]=1500 [state_of_the_art]=1500 [workbench_13]=1500 )
for t in spooky_town capricorn_one state_of_the_art workbench_13; do
  for b in "$@"; do
    taskset -c $CPU /home/francesco/aminds-build/r0561-b-$b/bench_bus $R "${ADF[$t]}" ${ND[$t]} 100000 -d | awk -v b=$b -v t=$t '/TOTAL/{print t, b, "-d", "fields",$3, "samples",$11, "state",$13, "stream",$15}' >> $O
    taskset -c $CPU /home/francesco/aminds-build/r0561-b-$b/bench_bus $R "${ADF[$t]}" ${NT[$t]} 100000 -t | awk -v b=$b -v t=$t '/TOTAL/{print t, b, "-t", "fields",$3, "trace",$17, "records",$19, "dropped",$21}' >> $O
  done
done
echo done >> $O
