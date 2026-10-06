#!/usr/bin/env bash
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
P=/home/francesco/scratch_r0528
declare -A X=( [base]=$P/base/build/refexport_new [p1]=$P/proto/build/refexport_new [rew]=$P/proto/build_rew/refexport_new [steprew]=$P/proto/build_steprew/refexport_new [step]=$P/proto/build_step/refexport_new )
run() { # title adf n variant
  /usr/bin/time -f "%U" -o $P/t.tmp "${X[$4]}" --rom $ROM --adf "$F/$2" --fields $3 --title $1 --commit s --out /dev/null 2>/dev/null; echo "$1 $4 $(cat $P/t.tmp)"; }
for round in 1 2 3 4; do
  for v in base p1 rew steprew; do
    run capricorn_one "Capricorn One (Cydonia).adf" 2000 $v
    run state_of_the_art "State of the Art (Spaceballs).adf" 2000 $v
  done
done
