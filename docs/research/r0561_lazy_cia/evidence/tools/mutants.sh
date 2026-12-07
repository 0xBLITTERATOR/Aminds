#!/bin/bash
# usage: mutants.sh <outfile> <seed0> <nseeds> <ncck> <cpu> [mutants...]   one build of cia_diff per mutant (only the changed file recompiled), compared with the Reference's digests
S=/home/francesco/aminds-build/r0561-scratch; B=/home/francesco/aminds-build/r0561-b-c1; W=$S/mutw; OUT=$1; S0=$2; NS=$3; NC=$4; CPU=$5; shift 5
MUTS=${@:-"1 2 3 4 5 6 7 8 9 10 11 12 13 16 18 19 20"}
mkdir -p $W; export TMPDIR=/home/francesco/aminds-build/r0561-tmp
F="-O2 -std=c17 -DNDEBUG -I$S/mut/include"
for f in am_cia am_chipset am_memory am_machine; do [ -f $W/clean_$f.o ] || gcc $F -DR0561_MUT=0 -c $S/mut/src/machine/$f.c -o $W/clean_$f.o || exit 1; done
[ -f $W/ref.out ] || { taskset -c $CPU $S/cia_diff_ref $S0 $NS $NC > $W/ref.out 2>$W/ref.err; }
echo "# reference: $(wc -l < $W/ref.out) seeds; $(cat $W/ref.err)" >> $OUT
fileof() { case $1 in 1|9|12|16|18|20) echo am_chipset;; 2|3|4|10|11|19) echo am_cia;; 5|6|7|8) echo am_memory;; 13) echo am_machine;; esac; }
for n in $MUTS; do
  fl=$(fileof $n); objs=""
  for f in am_cia am_chipset am_memory am_machine; do
    if [ $f = $fl ]; then gcc $F -DR0561_MUT=$n -c $S/mut/src/machine/$f.c -o $W/m_$f.o || { echo "M$n COMPILE FAIL" >> $OUT; continue 2; }; objs="$objs $W/m_$f.o"; else objs="$objs $W/clean_$f.o"; fi
  done
  gcc -O2 -DR0561_LAZY -I$S/mut/include $S/tools/cia_diff.c $objs $B/libaminds_machine.a -lm -o $W/cia_diff_m$n || { echo "M$n LINK FAIL" >> $OUT; continue; }
  taskset -c $CPU $W/cia_diff_m$n $S0 $NS $NC > $W/m$n.out 2>$W/m$n.err
  d=$(diff $W/ref.out $W/m$n.out | grep -c '^<'); v=$(sed -n 's/.*viol \([0-9]*\).*/\1/p' $W/m$n.err)
  echo "M$n  seeds differing from the Reference: $d of $NS ; invariant violations: $v ; $(grep -o 'irq_clocks [0-9]*' $W/m$n.err)" >> $OUT
done
echo done >> $OUT
