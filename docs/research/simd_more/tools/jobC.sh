#!/bin/bash
# SIMD-more job C (under the timing lock): rebuild the counters with per-window snapshots (78,000 lines ~ 5 s), re-run Spooky Town.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
W=/home/francesco/aminds-build/simdmore-inst-wt; B=/home/francesco/aminds-build/simdmore-inst-build; O=/home/francesco/aminds-build/research-simd-more-out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; AD=/home/francesco/Amiga_Floppy
nice -n 19 cmake --build $B -j2 --target refexport_new > $O/inst/build2.log 2>&1 || { echo BUILDFAIL2 >> $O/progress.log; exit 1; }
SIMDMORE_WIN=$O/inst/spooky.win SIMDMORE_OUT=$O/inst/spooky2.ctr nice -n 19 $B/refexport_new --rom $ROM --adf "$AD/spooky_town_fixed.adf" --fields 18500 --title spooky --commit simdmoreinst2 --out $O/inst/spooky2.manifest > /dev/null 2> $O/inst/spooky2.err
echo "JOBC_DONE $?" >> $O/progress.log
