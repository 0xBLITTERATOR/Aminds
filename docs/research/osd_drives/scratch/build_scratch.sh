#!/usr/bin/env bash
# build one scratch tree: machine library sources + refexport_new (RX_NEW_MACHINE=1)
set -eu
D="$1"; cd "$D"; mkdir -p obj
CF="-std=c17 -O2 -Wall -Wextra -Iinclude -Itools/refexport -Igen"
SRCS="src/machine/am_cpu.c src/machine/am_memory.c src/machine/am_timing.c src/machine/am_chipset.c src/machine/am_denise.c src/machine/am_paula.c src/machine/am_cia.c src/machine/am_kbd_model.c src/machine/am_pointing_model.c src/machine/am_drive.c src/machine/am_bus.c src/machine/am_machine.c"
OBJS=""
for s in $SRCS; do o="obj/$(basename "$s" .c).o"; nice -n 19 gcc $CF -c "$s" -o "$o"; OBJS="$OBJS $o"; done
rm -f obj/libm.a; ar rcs obj/libm.a $OBJS
nice -n 19 gcc $CF -DRX_NEW_MACHINE=1 -c tools/refexport/refexport.c -o obj/refexport.o
nice -n 19 gcc $CF -c src/hal/am_input_record.c -o obj/am_input_record.o
nice -n 19 gcc $CF -DRX_NEW_MACHINE=1 tools/refexport/refexport_main.c obj/refexport.o obj/am_input_record.o obj/libm.a -o refexport_new -lm -lpthread
echo built "$D"
