#!/usr/bin/env bash
# usage: runtitles.sh <X> <exe: refexport|refexport_new>
X=$1; E=$2
S=/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
cd $S/tree$X
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; hang) echo "$S/w/hang.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; hang) echo 4000;; esac; }
st_of()  { [ "$1" = hang ] && echo workbench_13 || echo "$1"; }
for t in "${@:3}"; do
  extra=""; [ "$E" = refexport_new ] && extra="--barriers $S/w/$t.$X.$E.bar"
  $S/tree$X/build/$E --rom $ROM --adf "$(adf_of $t)" --fields $(n_of $t) --stages golden/$(st_of $t)/stages.txt --title $t --out $S/w/$t.$X.$E.manifest --rows $S/w/$t.$X.$E.rows $extra > $S/w/$t.$X.$E.log 2>&1
  echo "done $X $E $t rc=$?"
done
