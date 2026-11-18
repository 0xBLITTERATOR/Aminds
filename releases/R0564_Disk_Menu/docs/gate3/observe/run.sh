#!/bin/sh
# run.sh BUILD_DIR SCRIPT FIELDS TAG : runs the observation exporter (built by build_observe.sh) in BUILD_DIR on the real
# Kickstart 1.3 ROM and the Workbench 1.3 disk (read in place); writes BUILD_DIR/TAG.log (W/C lines), TAG.manifest.
# Decode the pointer with: python3 -I decode_sprite0.py BUILD_DIR/TAG.log FIRST_FIELD LAST_FIELD
B=$1; S=$2; N=$3; T=$4
OBS_LOG=$B/$T.log nice -n 19 $B/refexport_obs --rom /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
  --adf /home/francesco/Amiga_Floppy/Wb13_1.adf --fields $N --script $S --title obs --out $B/$T.manifest 2>$B/$T.err
