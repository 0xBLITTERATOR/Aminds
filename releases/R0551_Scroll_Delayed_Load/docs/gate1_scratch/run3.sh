#!/bin/bash
# usage: run3.sh <base|model|modelN> test   (scratch, Gate 1 revision)  ; base = today's code (Gate 0 build-base), model = this scratch's build with DL_PHI (default 6)
H=/home/francesco/aminds-build/r0551-gate1rev
export TMPDIR=$H/tmp
tag=$1; t=$2
D=$(awk -v t=$t '$1==t{print $2}' $H/tests.txt)
R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
if [ "$tag" = base ]; then X=/home/francesco/aminds-build/r0551-gate0/build-base/refexport_new; else X=$H/build/refexport_new; export DL_PHI=${DL_PHI:-6}; export DL_PHIH=${DL_PHIH:-$DL_PHI}; fi
O=$H/out/${tag}_$t
mkdir -p $O; rm -f $O/*.ppm
$X --rom $R --adf $H/vats/$D/$t.adf --fields 1252 --frames $O --every 1250 --out $O.txt >/dev/null 2>&1
echo "$tag $t exit $?"
