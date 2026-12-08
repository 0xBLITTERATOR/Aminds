#!/bin/bash
# SIMD-more job E (under the timing lock, after D): the idle path vs base over the WHOLE heavy stretch (to field 17,500 = t 350), one alternating pair x2, manifests compared; + board static counts of the Blitter kernels.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
O=/home/francesco/aminds-build/research-simd-more-out; ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; AD=/home/francesco/Amiga_Floppy
for r in 1 2; do for v in base idle; do
  B=/home/francesco/aminds-build/simdmore-$v-build
  /usr/bin/time -f "%U user %e wall" -o $O/idle/timeL_${v}_$r.txt nice -n 19 $B/refexport_new --rom $ROM --adf "$AD/spooky_town_fixed.adf" --fields 17500 --title spooky --commit idletestL --out $O/idle/mL_${v}_$r.manifest > /dev/null 2> $O/idle/errL_${v}_$r.txt
done; done
TC=$(ls -d /home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-*/bin)
T=/home/francesco/aminds-build/research-simd-more-wt/docs/research/simd_more/tools
sed -n '/^__attribute__((noinline)) static uint16_t mt0/,/^static double now/p' $T/blt_bench.c | sed '$d' > $O/blt_kern.c
sed -i '1i #include <stdint.h>' $O/blt_kern.c
$TC/aarch64-none-elf-gcc -O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -std=c17 -mgeneral-regs-only -S $O/blt_kern.c -o $O/blt_kern.s 2> $O/blt_kern.err
echo "JOBE_DONE" >> $O/progress.log
