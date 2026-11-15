#!/bin/bash
cd /home/francesco/aminds-build/r0560-scratch
TITLES="capricorn_one spooky_town" FP=2500 FC=1500 tools/ab6.sh 6 logs/ab7_lto.txt b_A_lto b_T2_lto
TITLES="capricorn_one spooky_town" FP=2500 FC=1500 tools/ab6.sh 6 logs/ab7_a16.txt b_A_a16 b_T2_a16
[ -x b_T2_a64/bench_bus ] && TITLES="capricorn_one spooky_town" FP=2500 FC=1500 tools/ab6.sh 6 logs/ab7_a64.txt b_A_a64 b_T2_a64
echo finished > logs/ab7.done
