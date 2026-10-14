#!/bin/bash
# usage: run_bb.sh <exe> <tag>   sampled lean-harness runs, three titles, sequential
F=/home/francesco/Amiga_Floppy; R=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; cd /home/francesco/projects/r0545-scratch
run() { SAMPLE_HZ=${HZ:-4000} SAMPLE_OUT=w/$2.$3.samples LD_PRELOAD=$PWD/instr/sampler.so $1 $R "$5" $4 1000 > w/$2.$3.out 2>&1; }
run $1 $2 capricorn_one 12000 "$F/Capricorn One (Cydonia).adf"
run $1 $2 state_of_the_art 12800 "$F/State of the Art (Spaceballs).adf"
run $1 $2 workbench_13 6000 "$F/Wb13_1.adf"
