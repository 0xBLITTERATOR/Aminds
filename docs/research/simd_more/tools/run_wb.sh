#!/bin/bash
# Workbench 1.3 sampler run with the R0583 sampler binary (built from origin/main 6b689cdb machine, identical src/machine to origin/main 3603d940).
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
B=/home/francesco/aminds-build/r0583-prof-build; O=/home/francesco/aminds-build/research-simd-more-out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
wins() { local n=$1 s=""; for t in $(seq 5 5 $n); do s="$s$((50*(t-5)))-$((50*t)),"; done; echo ${s%,}; }
mkdir -p $O/wb
R0583_WINDOWS=$(wins 250) R0583_OUT=$O/wb/p nice -n 19 $B/refexport_new --rom $ROM --adf "/home/francesco/Amiga_Floppy/Wb13_1.adf" --fields 12600 --title wb --commit simdmore --out $O/wb/m.manifest > /dev/null 2> $O/wb/err.log
echo "wb done $?" >> $O/progress.log
