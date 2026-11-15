#!/bin/bash
# R0559 Gate 0: the mutants of prototype E. Each is a sed on a pristine copy of lazyE-src's source, built in one tree (b_mut), run on the same title and length as the
# unchanged machine, and read by (1) the end-state digest and rows+audio stream digest (-d) and (2) the per-line barrier stream with groups (oracle barriers).
# usage: mutants.sh <out>   (pinned to CPU 3)
export TMPDIR=/home/francesco/aminds-build/r0559-tmp
S=/home/francesco/aminds-build/r0559-scratch; cd $S; OUT=$1
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
rm -rf mut-src; cp -r lazyE-src mut-src; mkdir -p b_mut
cp lazyE-src/src/machine/am_chipset.c w/pristine_chipset.c; cp lazyE-src/src/machine/am_machine.c w/pristine_machine.c
cmake -S mut-src -B b_mut -DCMAKE_BUILD_TYPE=Release > ../r0559-logs/cfg_mut.log 2>&1
declare -A TITLE=( [capricorn_one]="$F/Capricorn One (Cydonia).adf" [state_of_the_art]="$F/State of the Art (Spaceballs).adf" )
NF=2500
# reference digests and barrier streams of the unchanged machine
for t in capricorn_one state_of_the_art; do
  taskset -c 3 ./b_base/bench_bus $ROM "${TITLE[$t]}" $NF 100000 -d | awk '/TOTAL/{print $13, $15}' > w/mut_base.$t.dig
  (cd /home/francesco/aminds-build/r0559-wt && taskset -c 3 $S/b_base/refexport_new --rom $ROM --adf "${TITLE[$t]}" --fields 1200 --stages golden/$t/stages.txt --title $t --commit scratch --out $S/w/mb.$t.man --barriers $S/w/mut_base.$t.bar --barrier-groups >/dev/null 2>&1)
done
run_mut() { [ -n "$ONLY" ] && [[ "$1" != "$ONLY"* ]] && return; run_mut_real "$@"; }
run_mut_real() { # name file sed-expression
  local n=$1 f=$2 e=$3
  cp w/pristine_chipset.c mut-src/src/machine/am_chipset.c; cp w/pristine_machine.c mut-src/src/machine/am_machine.c
  sed -i "$e" mut-src/src/machine/$f
  if cmp -s mut-src/src/machine/$f w/pristine_${f#am_}; then echo "$n: SED DID NOT CHANGE THE FILE" >> $OUT; return; fi
  make -C b_mut -j3 aminds_machine refexport_new > ../r0559-logs/mk_mut.log 2>&1 || { echo "$n: BUILD FAIL" >> $OUT; return; }
  gcc -O3 -DR0559_LAZY -Imut-src/include tools/bench_bus.c b_mut/libaminds_machine.a -lm -lrt -o b_mut/bench_bus
  local caught=""
  for t in capricorn_one state_of_the_art; do
    d=$(taskset -c 3 ./b_mut/bench_bus $ROM "${TITLE[$t]}" $NF 100000 -d | awk '/TOTAL/{print $13, $15}')
    [ "$d" == "$(cat w/mut_base.$t.dig)" ] && r1="same" || r1="DIFF"
    (cd /home/francesco/aminds-build/r0559-wt && taskset -c 3 $S/b_mut/refexport_new --rom $ROM --adf "${TITLE[$t]}" --fields 1200 --stages golden/$t/stages.txt --title $t --commit scratch --out $S/w/mm.$t.man --barriers $S/w/mut_m.$t.bar --barrier-groups >/dev/null 2>&1)
    o=$(b_base/oracle barriers --a w/mut_base.$t.bar --b w/mut_m.$t.bar 2>&1 | tail -1 | cut -c1-110)
    caught="$caught | $t: digests $r1; barriers: $o"
    rm -f w/mut_m.$t.bar
  done
  echo "$n:$caught" >> $OUT
}
run_mut "M0 control (sed that changes a comment-free no-op is not possible; the unchanged prototype E)" am_chipset.c 's/r0559 E \*\//r0559 E (control) *\//'
run_mut "M1 the slot window removed (a service missed)" am_chipset.c '/aud_lazy_left != 0u/{n;s/\&\& (unsigned)/\&\& ((unsigned)/;s/> 6u)/> 6u || 1u))/}'
run_mut "M2 left = min (the arc one colour clock late)" am_chipset.c 's/? m - 1u : 0u;/? m : 0u;/'
run_mut "M3 DMACON clause: no payment" am_chipset.c '/if (reg == (uint8_t)AM_CHIPSET_CUSTOM_DMACON) {/{n;s/am_chipset_aud_flush(chipset);.*/\/* mutant: no pay *\//}'
run_mut "M4 AUDx case: no payment" am_chipset.c '/channel order load-bearing; see aud_tick.s own comment./,/aud_quiet &=/{s/^        am_chipset_aud_flush(chipset);.*/        \/* mutant: no pay *\//}'
run_mut "M5 writes do not clear the horizon (R0545's first-version bug)" am_chipset.c 's/^        chipset->aud_lazy_left = 0u;$/        \/* mutant *\//'
run_mut "M6 the payment leaves the debt (a double payment)" am_chipset.c 's/^        chipset->aud_lazy_debt = 0u;$/        \/* mutant *\//'
run_mut "M7 the payment also decrements quiet channels" am_chipset.c 's/if ((chipset->aud_quiet & (uint8_t)(1u << c)) == 0u) { chipset->aud_percnt\[c\] = (uint16_t)(chipset->aud_percnt\[c\] - d); }/chipset->aud_percnt[c] = (uint16_t)(chipset->aud_percnt[c] - d);/'
run_mut "M8 the barrier hash without the payment" am_machine.c 's/^    am_chipset_aud_flush((am_chipset_t \*)cs);.*$/    \/* mutant *\//'
run_mut "M9 reset leaves the debt and the horizon" am_chipset.c 's/^    chipset->aud_lazy_debt = 0u; chipset->aud_lazy_left = 0u;.*$/    \/* mutant *\//'
run_mut "M10 counter 0 admitted to the horizon" am_chipset.c 's/ || chipset->aud_percnt\[c\] == 0u) { ok = 0; break; }/) { ok = 0; break; }/'
run_mut "M11 horizon from the largest counter, not the smallest" am_chipset.c 's/if (chipset->aud_percnt\[c\] < m) { m = chipset->aud_percnt\[c\]; }/if (m == UINT32_MAX || chipset->aud_percnt[c] > m) { m = chipset->aud_percnt[c]; }/'
echo done >> $OUT
