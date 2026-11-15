#!/bin/bash
export TMPDIR=/home/francesco/aminds-build/idle-out
cd /home/francesco/aminds-build/idle-out
B=/home/francesco/aminds-build/idle-p2/bench_p; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
O=/home/francesco/aminds-build/research-idle-wt/docs/research/idle_skip/evidence/digests_final_prototype.txt
echo "final prototype (v2: with retry), per-cycle bus trace digest (-t) and state digest, host harness, modes 0 (unchanged), 1 (skip), 2 (verify: run the clocks, compare with the predicted state)" > $O
one(){ n=$1; adf=$2; f=$3; for m in 0 1 2; do echo -n "$n fields $f mode $m: " >> $O; IDLE_SKIP=$m IDLE_LMIN=2 IDLE_RETRY=1 $B $R "$F/$adf" $f 100000 -t 2>&1 | grep -E "TOTAL|VERIFY" | sed 's/host_ms [0-9.]* ms_per_field [0-9.]* //' >> $O; done; }
one capri "Capricorn One (Cydonia).adf" 2500
one sota "State of the Art (Spaceballs).adf" 2500
one wb "Wb13_1.adf" 1500
one spooky "spooky_town_fixed.adf" 2300
echo done > trace3.done
