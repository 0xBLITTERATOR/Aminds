#!/bin/bash
# SIMD-more job D (under the timing lock): the sprite phase's scalar IDLE fast path (tools/idle_denise.patch.txt) against a clean origin/main build:
# manifests must be identical (exactness on the real run), and host user time on Spooky Town (to field 8000 = t 160: heavy windows t 35-60 and 145-160), 3 alternating runs each.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
O=/home/francesco/aminds-build/research-simd-more-out; mkdir -p $O/idle
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; AD=/home/francesco/Amiga_Floppy
for v in base idle; do
  W=/home/francesco/aminds-build/simdmore-$v-wt; B=/home/francesco/aminds-build/simdmore-$v-build; mkdir -p $B
  cmake -S $W -B $B -DCMAKE_BUILD_TYPE=Release > $O/idle/cfg_$v.log 2>&1 || { echo CFGFAIL_$v >> $O/progress.log; exit 1; }
  nice -n 19 cmake --build $B -j2 --target refexport_new > $O/idle/build_$v.log 2>&1 || { echo BUILDFAIL_$v >> $O/progress.log; exit 1; }
done
echo "IDLE_BUILT" >> $O/progress.log
for r in 1 2 3; do for v in base idle; do
  B=/home/francesco/aminds-build/simdmore-$v-build
  /usr/bin/time -f "%U user %e wall" -o $O/idle/time_${v}_$r.txt nice -n 19 $B/refexport_new --rom $ROM --adf "$AD/spooky_town_fixed.adf" --fields 8000 --title spooky --commit idletest --out $O/idle/m_${v}_$r.manifest > /dev/null 2> $O/idle/err_${v}_$r.txt
done; done
for v in base idle; do B=/home/francesco/aminds-build/simdmore-$v-build
  nice -n 19 $B/refexport_new --rom $ROM --adf "$AD/spooky_town_fixed.adf" --fields 8000 --title spooky --commit idletest --out $O/idle/mb_${v}.manifest --barriers $O/idle/b_${v}.bar --barrier-groups > /dev/null 2> $O/idle/errb_${v}.txt
done
echo "JOBD_DONE" >> $O/progress.log
