#!/bin/bash
# SIMD-more job A (run under the timing lock by the caller): host benches + board-compiler static counts. Output: evidence/ files.
set -u
export TMPDIR=/home/francesco/aminds-build/tmp
W=/home/francesco/aminds-build/research-simd-more-wt; T=$W/docs/research/simd_more/tools; E=$W/docs/research/simd_more/evidence
X=/home/francesco/aminds-build/research-simd-more-out; mkdir -p $X
TC=$(ls -d /home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-*/bin); GCCB=$TC/aarch64-none-elf-gcc; OBJ=$TC/aarch64-none-elf-objdump
{ echo "host: $(gcc --version | head -1) ; $(uname -srm) ; $(date -u +%FT%TZ)"; lscpu | grep -E "Model name|Vendor|CPU\(s\)" ; } > $E/host_info.txt
cd $T
# ---- Denise per-word kernels, host
gcc -O3 -I $W/include -I $W/src/machine $T/den_word_bench.c -o $X/den_word_bench 2> $X/dwb_build.err || { echo BUILDFAIL dwb; cat $X/dwb_build.err; }
nice -n 19 $X/den_word_bench 3000000 > $E/den_word_bench_host.txt 2>&1
# ---- Blitter kernels, host
gcc -O3 $T/blt_bench.c -o $X/blt_bench && nice -n 19 $X/blt_bench > $E/blt_bench_host.txt 2>&1
# ---- draw expansion, host differential
gcc -O3 -DHOSTTEST $T/draw_cmp.c -o $X/draw_cmp && $X/draw_cmp > $E/draw_cmp_host.txt 2>&1
# ---- board compiler static counts
CF="-O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -std=c17"
$GCCB $CF -mgeneral-regs-only -DAM_CORES -I $W/include -I $W/src/machine -c $W/src/machine/am_denise.c -o $X/am_denise_grs.o 2> $E/board_denise.err
$OBJ -d $X/am_denise_grs.o > $X/am_denise_grs.dis
python3 - <<PY > $E/board_static_counts.txt
import re,collections
def counts(path):
    cur=None; c=collections.Counter()
    for l in open(path):
        m=re.match(r'^[0-9a-f]+ <(.+)>:',l)
        if m: cur=m.group(1); continue
        if re.match(r'^\s+[0-9a-f]+:\s+[0-9a-f]{8}\s',l): c[cur]+=1
    return c
c=counts('$X/am_denise_grs.dis')
print('BOARD COMPILER (aarch64-none-elf-gcc 15.2, $CF, -mgeneral-regs-only, -DAM_CORES): instructions per symbol of am_denise.c (static; inlined helpers are inside their caller)')
for k,v in sorted(c.items(), key=lambda x:-x[1])[:25]: print('  %-40s %5d'%(k,v))
print('  TOTAL', sum(c.values()))
PY
echo "" >> $E/board_static_counts.txt
for v in scalar neon; do
  if [ $v = scalar ]; then F="-mgeneral-regs-only -DDK_NO_NEON"; else F=""; fi
  $GCCB $CF $F -S -I $T $T/kern_board.c -o $X/kern_$v.s 2>> $E/board_kern.err
  echo "== den_kernels.h, board compiler, $v build ($F)" >> $E/board_static_counts.txt
  python3 - <<PY >> $E/board_static_counts.txt
import re,collections
cur=None; c=collections.Counter(); simd=collections.Counter()
for l in open('$X/kern_$v.s'):
    m=re.match(r'^([A-Za-z_][A-Za-z0-9_.]*):',l)
    if m: cur=m.group(1); continue
    m=re.match(r'^\s+([a-z][a-z0-9.]*)\s*(.*)',l)
    if m and not m.group(1).startswith('.') and cur:
        c[cur]+=1
        if re.search(r'\b[vqdsbh]\d+\b|\bv\d+\.',m.group(2)): simd[cur]+=1
for k in sorted(c): print('  %-12s %4d instructions, %3d with a FP/SIMD operand'%(k,c[k],simd[k]))
PY
done
# ---- draw, board static counts
$GCCB $CF -S $T/draw_cmp.c -o $X/draw_cmp.s 2>> $E/board_kern.err
python3 - <<PY >> $E/board_static_counts.txt
import re,collections
cur=None; c=collections.Counter()
for l in open('$X/draw_cmp.s'):
    m=re.match(r'^([A-Za-z_][A-Za-z0-9_.]*):',l)
    if m: cur=m.group(1); continue
    m=re.match(r'^\s+([a-z][a-z0-9.]*)\s',l)
    if m and not m.group(1).startswith('.') and cur: c[cur]+=1
print('== draw_cmp.c, board compiler (whole functions incl. loop prologue/epilogue; scalar = 4 pixels x 1 pass, NEON = 8 pixels x 1 pass inside the loop)')
for k in ('quads2_scalar','quads2_neon'): print('  %-14s %4d instructions'%(k,c[k]))
PY
# ---- blt kernels: static counts
$GCCB $CF -S $T/blt_bench.c -o $X/blt.s 2>> $E/board_kern.err || true
echo JOBA_DONE >> $X/progress.log
