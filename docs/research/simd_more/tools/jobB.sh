#!/bin/bash
# SIMD-more job B (under the timing lock): build the host serial machine with the coverage counters (tools/instr_denise.patch.txt, scratch tree only), run four titles.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
W=/home/francesco/aminds-build/simdmore-inst-wt; B=/home/francesco/aminds-build/simdmore-inst-build; O=/home/francesco/aminds-build/research-simd-more-out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; AD=/home/francesco/Amiga_Floppy
mkdir -p $B $O/inst
cmake -S $W -B $B -DCMAKE_BUILD_TYPE=Release > $O/inst/cfg.log 2>&1 || { echo CFGFAIL; exit 1; }
nice -n 19 cmake --build $B -j2 --target refexport_new > $O/inst/build.log 2>&1 || { echo BUILDFAIL; exit 1; }
echo BUILT >> $O/progress.log
run() { # name adf fields
  SIMDMORE_OUT=$O/inst/$1.ctr nice -n 19 $B/refexport_new --rom $ROM --adf "$2" --fields $3 --title $1 --commit simdmoreinst --out $O/inst/$1.manifest > /dev/null 2> $O/inst/$1.err
  echo "inst $1 done $?" >> $O/progress.log
}
run spooky "$AD/spooky_town_fixed.adf" 18500
run capri "$AD/Capricorn One (Cydonia).adf" 11000
run sota "$AD/State of the Art (Spaceballs).adf" 12800
run wb "$AD/Wb13_1.adf" 12600
echo JOBB_DONE >> $O/progress.log
