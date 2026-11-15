#!/bin/bash
cd /home/francesco/aminds-build/r0559c
R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; A=/home/francesco/Amiga_Floppy/spooky_town_fixed.adf
for i in 1 2 3 4 5; do for b in b_base b_e2 b_cia; do echo "spooky_town $b $i $(taskset -c 2 ./$b/bench_bus $R $A 6000 100000 | awk '/TOTAL/{print $7, $13}')" >> ../r0559c-logs/rep.txt; done; done
echo done >> ../r0559c-logs/rep.txt
