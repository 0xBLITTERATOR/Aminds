#!/bin/bash
# usage: mutants_titles.sh <out> <cpu> [mutants...]  each mutant (objects from mutw/) linked with the bench harness; end-state and rows+audio stream digests on three titles (-d, short) compared with the unchanged machine's
S=/home/francesco/aminds-build/r0561-scratch; B=/home/francesco/aminds-build/r0561-b-c1; W=$S/mutw; OUT=$1; CPU=$2; shift 2
MUTS=${@:-"1 2 3 4 5 6 7 8 9 10 11 12 13 16 18 19 20"}
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
declare -A ADF=( [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" [workbench_13]="$F/Wb13_1.adf" )
declare -A ND=( [capricorn_one]=1500 [state_of_the_art]=1500 [workbench_13]=1000 )
fileof() { case $1 in 1|9|12|16|18|20) echo am_chipset;; 2|3|4|10|11|19) echo am_cia;; 5|6|7|8) echo am_memory;; 13) echo am_machine;; esac; }
FL="-O2 -std=c17 -DNDEBUG -I$S/mut/include"
for t in capricorn_one state_of_the_art workbench_13; do echo "$t base $(taskset -c $CPU $S/../r0561-b-base/bench_bus $R "${ADF[$t]}" ${ND[$t]} 100000 -d | awk '/TOTAL/{print $13, $15}')" >> $W/titles_ref.txt; done
for n in $MUTS; do
  fl=$(fileof $n); objs=""
  for f in am_cia am_chipset am_memory am_machine; do
    if [ $f = $fl ]; then gcc $FL -DR0561_MUT=$n -c $S/mut/src/machine/$f.c -o $W/mt_$f.o || continue 2; objs="$objs $W/mt_$f.o"; else objs="$objs $W/clean_$f.o"; fi
  done
  gcc -O2 -DR0561_LAZY -I$S/mut/include $S/tools/bench_bus.c $objs $B/libaminds_machine.a -lm -lrt -o $W/bench_m$n 2>&1 | head -3
  line="M$n"
  for t in capricorn_one state_of_the_art workbench_13; do
    d=$(taskset -c $CPU $W/bench_m$n $R "${ADF[$t]}" ${ND[$t]} 100000 -d | awk '/TOTAL/{print $13, $15}')
    ref=$(grep "^$t base" $W/titles_ref.txt | cut -d' ' -f3-)
    [ "$d" = "$ref" ] && line="$line $t:same" || line="$line $t:DIFF"
  done
  echo "$line" >> $OUT
done
echo done >> $OUT
