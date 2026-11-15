#!/bin/sh
out=$1; shift
mkdir -p $out
S="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
cd /home/francesco/aminds-build/idle-proto
for f in $S; do gcc -O3 -g -std=gnu11 -Iinclude "$@" -c src/machine/$f.c -o $out/$f.o & done; wait
ar rcs $out/libaminds_machine.a $out/*.o
