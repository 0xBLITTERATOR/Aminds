#!/bin/bash
cd /home/francesco/aminds-build/r0560-scratch
TITLES="capricorn_one state_of_the_art workbench_13" tools/ab6.sh 6 logs/ab6_others.txt b_A b_T2 b_C b_R
TITLES="spooky_town" FP=6000 tools/ab6.sh 5 logs/ab6_spooky.txt b_A b_T2 b_C
echo finished > logs/ab6.done
