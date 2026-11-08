#!/bin/bash
# timing rounds of the prototype variants (TIME probe): Spooky t65-95 (fields 3250-4750), Capricorn One heavy (9000-10000)
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
SP=/home/francesco/Amiga_Floppy/spooky_town_fixed.adf
CA="/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf"
O=/home/francesco/aminds-build/r0553-g0-out/proto
mkdir -p $O
for r in 1 2; do
 for v in p0 pgro pcoll1 pcoll2 psprn psprq pneon pall; do
  B=/home/francesco/aminds-build/r0553-g0-$v/refexport_new
  R0553_WINDOWS="3250-4750" R0553_OUT=$O/$v.r$r.spooky $B --rom $ROM --adf "$SP" --fields 4750 --title spooky --commit proto --out $O/$v.r$r.spooky.manifest --rows $O/$v.r$r.spooky.rows > /dev/null 2>&1
  R0553_WINDOWS="9000-10000" R0553_OUT=$O/$v.r$r.capri $B --rom $ROM --adf "$CA" --fields 10000 --title capri --commit proto --out $O/$v.r$r.capri.manifest --rows $O/$v.r$r.capri.rows > /dev/null 2>&1
 done
done
echo DONE
