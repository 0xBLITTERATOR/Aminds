#!/usr/bin/env bash
# p1_frozen_checks.sh <tree> <out-prefix> - run the frozen checks the flip touches, on a scratch tree (prototype).
T=$1; O=$2; export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
cd $T
for c in tests/check_smp_flip.sh tests/check_smp_release.sh tests/check_smp_barrier.sh tests/check_board_hash.sh tests/check_component_observation.sh tests/check_substrate_probe.sh tests/check_cores_structure.sh releases/R0542_Denise_Core1_Board/tests/host/check_cores_options.sh; do
  [ -f $c ] || { echo "== $c MISSING"; continue; }
  bash $c > $O.$(basename $c).out 2>&1; rc=$?
  echo "== $c rc=$rc PASS=$(grep -c '\[PASS\]' $O.$(basename $c).out) FAIL=$(grep -c '\[FAIL\]' $O.$(basename $c).out) SKIP=$(grep -c '\[SKIP\]' $O.$(basename $c).out)"
  grep '\[FAIL\]' $O.$(basename $c).out | cut -c1-260
done
