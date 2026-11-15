#!/bin/bash
# interleaved A/B; each timing run under flock at normal priority; load average recorded. CPU time (process) per run.
B=/home/francesco/aminds-build/idle-p2/bench_p; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
OUT=/home/francesco/aminds-build/research-idle-wt/docs/research/idle_skip/evidence/ab_timings.txt
echo "title fields cfg(mode:lmin:retry) rep cpu_ms_per_field loadavg_before" > $OUT
run(){ t=$1; adf=$2; f=$3; cfg=$4; rep=$5; IFS=: read m l r <<< "$cfg"
  ld=$(cut -d' ' -f1 /proc/loadavg)
  v=$(flock -x /home/francesco/aminds-build/.timing.lock env IDLE_SKIP=$m IDLE_LMIN=$l IDLE_RETRY=$r $B $R "$F/$adf" $f 100000 | awk '/^TOTAL/{print $7}')
  echo "$t $f $cfg $rep $v $ld" >> $OUT; }
for rep in 1 2 3 4 5; do
  for cfg in 0:2:0 1:2:0 1:2:1 3:2:0; do
    run capri "Capricorn One (Cydonia).adf" 2500 $cfg $rep
    run sota "State of the Art (Spaceballs).adf" 2500 $cfg $rep
    run wb "Wb13_1.adf" 1500 $cfg $rep
    run spooky "spooky_town_fixed.adf" 2300 $cfg $rep
  done
done
echo done > ab_run.done
