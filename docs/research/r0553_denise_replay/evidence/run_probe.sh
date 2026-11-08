#!/bin/bash
# usage: run_probe.sh MODE   (time|count|sample)  - one probe build over both titles
M=$1
B=/home/francesco/aminds-build/r0553-g0-$M
O=/home/francesco/aminds-build/r0553-g0-out/$M
mkdir -p $O
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
SP=/home/francesco/Amiga_Floppy/spooky_town_fixed.adf
CA="/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf"
if [ "$M" = sample ]; then
  WS="3250-4750,15000-17250,17750-18250,13000-14750,250-1250"
  WC="9000-10000,6250-8750,1000-2000"
else
  WS=$(for t in $(seq 5 5 370); do printf "%d-%d," $((50*(t-5))) $((50*t)); done); WS=${WS%,}
  WC=$(for t in $(seq 5 5 220); do printf "%d-%d," $((50*(t-5))) $((50*t)); done); WC=${WC%,}
fi
R0553_WINDOWS="$WS" R0553_OUT=$O/spooky $B/refexport_new --rom $ROM --adf "$SP" --fields 18500 --title spooky --commit d6cc763e --out $O/spooky.manifest --rows $O/spooky.rows > /dev/null 2> $O/spooky.err
R0553_WINDOWS="$WC" R0553_OUT=$O/capri $B/refexport_new --rom $ROM --adf "$CA" --fields 11000 --title capricorn --commit d6cc763e --out $O/capri.manifest --rows $O/capri.rows > /dev/null 2> $O/capri.err
