#!/bin/sh
# refbuild.sh DIR OUT [extra cflags] : build the Reference exporter from a scratch copy (after the wolf agent's refbuild.sh)
D=$1; OUT=$2; shift 2
cd $D && nice -n 19 gcc -O2 -DNDEBUG "$@" -I include -I tools/refexport -I /home/francesco/aminds-build/research-eon-9af6-build/generated/build_identity -o $OUT tools/refexport/refexport_main.c tools/refexport/refexport.c src/machine/am_bus.c src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_cpu.c src/machine/am_drive.c src/machine/am_kbd_model.c src/machine/am_machine.c src/machine/am_memory.c src/machine/am_pointing_model.c src/machine/am_timing.c
