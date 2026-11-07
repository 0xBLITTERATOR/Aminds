#!/bin/bash
# usage: run2.sh builddir n tag [env...]
export TMPDIR=/home/francesco/aminds-build/r0551-gate1/work
B=$1; n=$2; tag=$3; X=${4:-refexport_new}
V=/home/francesco/aminds-build/r0551-gate0/vats/Denise/Registers/BPLCON1
R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
O=/home/francesco/aminds-build/r0551-gate1/out/${tag}_t$n
mkdir -p $O; rm -f $O/*.ppm
$B/$X --rom $R --adf $V/timing$n/timing$n.adf --fields 1252 --frames $O --every 1250 --out $O.txt >/dev/null 2>&1
