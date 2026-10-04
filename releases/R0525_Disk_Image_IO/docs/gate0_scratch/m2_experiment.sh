#!/usr/bin/env bash
# R0525 Gate 0, scratch experiment X1-X5 (R-0069-M2). NOT a test, NOT tree code:
# nothing under src/, include/, tests/ or tools/ is edited. Two scratch copies of
# tools/refexport/refexport.c (HEAD 833de0eb == 07a1f0c0 for src and tools; the
# one with rx_m2.patch applied) are built in each of the two builds (RX_NEW_MACHINE
# and the Reference build) against build-r0524/'s libraries; the ROM and ADFs are
# read in place by the exporter, never by the author. Synthetic media (patterns)
# stand for "a medium" where no guest is needed.
#   usage: m2_experiment.sh <scratch-dir>      (from the repository root)
set -eu
S="${1:?scratch dir}"; mkdir -p "$S"; B=build-r0524
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
cp tools/refexport/refexport.c "$S/rx_orig.c"; cp "$S/rx_orig.c" "$S/rx_fix.c"
patch -s "$S/rx_fix.c" < releases/R0525_Disk_Image_IO/docs/gate0_scratch/rx_m2.patch
INC="-I tools/refexport -I include -I $B/generated/build_identity"
for v in orig fix; do
  cc -O3 -DNDEBUG -std=c17 $INC -DRX_NEW_MACHINE=1 "$S/rx_$v.c" src/hal/am_input_record.c tools/refexport/refexport_main.c $B/libaminds_machine.a -o "$S/new_$v"
  cc -O3 -DNDEBUG -std=c17 -I tools/refexport -I reference/include -I $B/generated/build_identity "$S/rx_$v.c" tools/refexport/refexport_main.c $B/libaminds_reference.a -o "$S/ref_$v"
done
python3 - "$S" <<'PY'
import sys; d=sys.argv[1]; n=901120
open(d+'/synA.adf','wb').write(bytes(((i*131+7)&0xFF) for i in range(n)))
open(d+'/short.adf','wb').write(bytes(((i*5+1)&0xFF) for i in range(4096)))
open(d+'/big.adf','wb').write(bytes((i*3)&0xFF for i in range(n+1)))
PY
echo "10:0 disk insert $F/Wb13_1.adf" > "$S/one.txt"
printf '10:0 disk insert %s/Wb13_1.adf\n20:0 disk insert %s/synA.adf\n' "$F" "$S" > "$S/two.txt"
printf '10:0 disk insert %s/Wb13_1.adf\n20:0 disk insert %s/short.adf\n' "$F" "$S" > "$S/short.txt"
# X1: the pinned T7(b) run (R0522: AMBAR2 3797d441..., manifest ef63c0d6...)
for v in orig fix; do "$S/new_$v" --rom $ROM --adf "$F/State of the Art (Spaceballs).adf" --fields 60 --script releases/R0522_Board_Hash/tests/host/t7b_script.txt --barriers "$S/t7b_$v.bar" --barrier-groups --out "$S/t7b_$v.man" 2>/dev/null; sha256sum "$S/t7b_$v.bar" "$S/t7b_$v.man" | cut -c1-16; done
# X3/X4: the three scripts, 600 fields, both builds, orig vs fix
for sc in one two short; do for k in new ref; do for v in orig fix; do
  extra=""; [ $k = new ] && extra="--barriers $S/${k}_${sc}_$v.bar"
  "$S/${k}_$v" --rom $ROM --adf "$F/State of the Art (Spaceballs).adf" --fields 600 --title $sc --script "$S/$sc.txt" --out "$S/${k}_${sc}_$v.man" $extra >/dev/null 2>&1
done; done; done
echo "two:   new manifests $(cmp -s $S/new_two_orig.man $S/new_two_fix.man && echo same || echo DIFF), barriers $(cmp -s $S/new_two_orig.bar $S/new_two_fix.bar && echo same || echo DIFF), ref manifests $(cmp -s $S/ref_two_orig.man $S/ref_two_fix.man && echo same || echo DIFF)"
echo "short: new manifests $(cmp -s $S/new_short_orig.man $S/new_short_fix.man && echo same || echo DIFF), barriers $(cmp -s $S/new_short_orig.bar $S/new_short_fix.bar && echo same || echo DIFF), ref manifests $(cmp -s $S/ref_short_orig.man $S/ref_short_fix.man && echo same || echo DIFF)"
echo "short(fix) F lines == one-insert F lines: new $(diff -q <(grep '^F ' $S/new_one_orig.man) <(grep '^F ' $S/new_short_fix.man) >/dev/null && echo yes || echo no), ref $(diff -q <(grep '^F ' $S/ref_one_orig.man) <(grep '^F ' $S/ref_short_fix.man) >/dev/null && echo yes || echo no)"
echo "short(orig) F lines == one-insert F lines: new $(diff -q <(grep '^F ' $S/new_one_orig.man) <(grep '^F ' $S/new_short_orig.man) >/dev/null && echo yes || echo no)"
# X5: an oversize file is accepted (exporter) - the board refuses (am_storage_rpi4.c:817-820)
echo "2:0 disk insert $S/big.adf" > "$S/big.txt"; "$S/new_orig" --fields 4 --script "$S/big.txt" --out "$S/big.man" >/dev/null 2>&1; grep '^E ' "$S/big.man" | cut -c1-40
