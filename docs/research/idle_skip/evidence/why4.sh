#!/bin/bash
export TMPDIR=/home/francesco/aminds-build/idle-out
cd /home/francesco/aminds-build/idle-out
B=/home/francesco/aminds-build/idle-p3/bench_p; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
O=/home/francesco/aminds-build/research-idle-wt/docs/research/idle_skip/evidence/why_horizon_failures.txt
{ echo "Why the prototype's horizon was 0 (attempts at every clock, mode 3 = attempt and discard, Lmin 2, so each line is the full attempt population of the run). Host harness, prototype compiled with -DISK_WHY."
  echo "Return sites of am_chipset_idle_horizon (patch in evidence/): 1 line-closing clock next; 2 drive boundary due; 3 k=0 after the line/tap/drive limits; 4 Blitter busy or UART busy or disk DMA active; 5 a CIA /IRQ line about to copy into INTREQ;"
  echo "6 k=0 after the CIA counter limits; 7 an audio channel not in an output state or its counter <= 1; 8 audio slot window \$0D-\$13; 9 bpl_fetched set (inside a fetch window, or the clock after its last fetch); 10 inside the DDF window;"
  echo "11 Copper not WAITING (fetching, executing, waking); 12 Copper WAIT with a partial mask; 13 Copper WAIT condition already met; 14 Copper WAIT target on this line within one clock; 15 sprite slot window with an active channel."
  for t in "spooky spooky_town_fixed.adf 2300" "spooky_t310 spooky_town_fixed.adf 15500" "sota State_of_the_Art_(Spaceballs).adf 3000" "capri Capricorn_One_(Cydonia).adf 3000" "wb Wb13_1.adf 2000"; do
    set -- $t; n=$1; adf=${2//_/ }; [ $n = sota ] && adf="State of the Art (Spaceballs).adf"; [ $n = capri ] && adf="Capricorn One (Cydonia).adf"; [ $n = spooky_t310 ] && adf="spooky_town_fixed.adf"; [ $n = spooky ] && adf="spooky_town_fixed.adf"; [ $n = wb ] && adf="Wb13_1.adf"
    echo "== $n, first $3 fields"; IDLE_SKIP=3 IDLE_LMIN=2 $B $R "$F/$adf" $3 100000 | grep -E "^SKIP|^WHY" | cut -c1-300
  done
} > $O
echo done > why4.done
