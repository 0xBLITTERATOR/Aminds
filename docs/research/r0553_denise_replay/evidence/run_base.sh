#!/bin/bash
# baseline host runs: the shipped serial machine at d6cc763e (no probe), Release -O3
B=/home/francesco/aminds-build/r0553-g0-base
O=/home/francesco/aminds-build/r0553-g0-out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
SP=/home/francesco/Amiga_Floppy/spooky_town_fixed.adf
CA="/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf"
( time $B/refexport_new --rom $ROM --adf "$SP" --fields 18500 --title spooky --commit d6cc763e --out $O/base_spooky.manifest --rows $O/base_spooky.rows --profile $O/base_spooky.prof > /dev/null 2> $O/base_spooky.err ) 2> $O/base_spooky.time
( time $B/refexport_new --rom $ROM --adf "$CA" --fields 11000 --title capricorn --commit d6cc763e --out $O/base_capri.manifest --rows $O/base_capri.rows --profile $O/base_capri.prof > /dev/null 2> $O/base_capri.err ) 2> $O/base_capri.time
