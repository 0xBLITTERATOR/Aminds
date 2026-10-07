#!/bin/sh
# R0531 revision 2, condition C3: run the predicate-independent census (census.c) over the 22-phase sweep and the thirty
# makedirs, on four builds: {unfixed = HEAD's sources, fixed = HEAD + the candidate patches} x {new machine, Frozen Reference}.
# usage: run_census.sh <scratch-dir> <unf-tree> <fix-tree> <logdir>   (the trees each hold b/libaminds_machine.a and libaminds_reference.a)
# Reads ~/Amiga_Floppy/Wb13_1.adf and the Kickstart ROM in place; writes only under <scratch-dir> and <logdir>.
set -e
S=$1; U=$2; F=$3; L=$4
D=$(cd "$(dirname "$0")" && pwd); G=$D/../gate0_scratch
ROM=$HOME/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; ADF=$HOME/Amiga_Floppy/Wb13_1.adf
H0=$(sha256sum "$ADF" | cut -d' ' -f1)
cd "$S"
python3 -B "$G/mkss.py" "$ADF" min2.adf "$G/ss_min2.txt" >/dev/null
python3 -B "$G/mkss.py" "$ADF" min30.adf "$G/ss_min30.txt" >/dev/null
for t in unf fix; do
  tree=$U; [ $t = fix ] && tree=$F
  gcc -O2 -I "$tree/include" "$D/census.c" "$tree/b/libaminds_machine.a" -o "$t.cen_new"
  gcc -O2 -I "$tree/reference/include" "$D/census.c" "$tree/b/libaminds_reference.a" -o "$t.cen_ref"
done
jobs=""
for t in unf fix; do for m in new ref; do
  for w in 0 288 576 864 1152 1440 1728 2016 2304 2592 2880 3168 3456 3744 4032 4320 4608 4896 5184 5472 5760 6048; do
    echo "./$t.cen_$m $ROM min2.adf 3000 out_${t}_${m}_w$w.adf $w > $L/r0531_census_${t}_${m}_w$w.log"; done
  echo "./$t.cen_$m $ROM min30.adf 6500 out_${t}_${m}_min30.adf 0 > $L/r0531_census_${t}_${m}_min30.log"
done; done > jobs.txt
xargs -P 8 -I{} sh -c '{}' < jobs.txt
[ "$(sha256sum "$ADF" | cut -d' ' -f1)" = "$H0" ] || { echo "ORIGINAL ADF CHANGED"; exit 9; }
# The board sitting's scratch disk (specs/lost_sector.md section 7), host runs of revision 2 (logs/r0531_census_board_*):
#   python3 -B "$D/mk_board_disk.py" "$ADF" board.adf board_ss.txt   (sha256 in board_disk.sha256)
#   ./fix.cen_new "$ROM" board.adf 6500 out.adf 0     (then the same on out.adf: the reboot; phases 1440 2880 4320 likewise)
echo done
