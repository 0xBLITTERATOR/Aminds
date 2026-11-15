#!/bin/bash
cd /home/francesco/aminds-build/r0560-scratch
export TMPDIR=/home/francesco/aminds-build/r0560-tmp
for v in A T2; do
  SUF=_lto nice -n 19 taskset -c 0 tools/bv.sh $v "-flto"
  SUF=_a16 nice -n 19 taskset -c 0 tools/bv.sh $v "-falign-functions=16"
  SUF=_a64 nice -n 19 taskset -c 0 tools/bv.sh $v "-falign-functions=64"
done
echo finished
