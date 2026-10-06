#!/usr/bin/env bash
# usage: run_set.sh <tree> <exporter> <outdir>   (research scratch, R0528 Gate 0)
T="$1"; X="$2"; O="$3"; mkdir -p "$O"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
for t in state_of_the_art capricorn_one workbench_13; do
  ( cd "$T" && "$X" --rom "$ROM" --adf "$(adf_of $t)" --fields "$(n_of $t)" --stages "golden/$t/stages.txt" --title "$t" --commit scratch \
      --out "$O/$t.manifest" --rows "$O/$t.rows" --audio "$O/$t.audio" --barriers "$O/$t.bar" --barrier-groups --profile "$O/$t.profile"; echo "done $t rc=$? $(date +%T)" ) &
done
wait
