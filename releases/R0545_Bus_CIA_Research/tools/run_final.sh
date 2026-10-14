#!/bin/bash
cd /home/francesco/projects/r0545-scratch
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
for d in b_base b_lazy b_aud b_both b_all; do (cd $d && make bench_bus 2>&1 | grep -E "error"); done
# per-cycle bus trace: digest of every granted CPU bus cycle record (cck, address, waits, kind, class, e_wait, steal_wait), 3 titles
for t in "capricorn_one:2500:Capricorn One (Cydonia).adf" "state_of_the_art:2500:State of the Art (Spaceballs).adf" "workbench_13:1500:Wb13_1.adf"; do
  IFS=: read n f a <<< "$t"
  for d in b_base b_lazy b_aud b_both b_all; do
    echo "$n $d $(./$d/bench_bus $ROM "$F/$a" $f 100000 -t | tail -1 | cut -d" " -f 8-21)" >> w/trace_equiv.txt
  done
done
# the cores schedule with everything on (refexport_cores against the unchanged serial machine), Capricorn One 12000 fields
(cd b_all && make refexport_cores 2>&1 | grep -E "error|Built target refexport_cores")
W=w/or
taskset -c 0,1 b_all/refexport_cores --rom $ROM --adf "$F/Capricorn One (Cydonia).adf" --fields 12000 --stages golden/capricorn_one/stages.txt --title capricorn_one --commit scratch --out $W/cores_all.capricorn_one.manifest --rows $W/cores_all.capricorn_one.rows --audio $W/cores_all.capricorn_one.audio --barriers $W/cores_all.capricorn_one.bar --barrier-groups --cores-delay-seed 1 > /dev/null 2> $W/cores_all.capricorn_one.err
echo "cores rc $?" > w/cores_all_result.txt
for k in manifest rows audio bar; do if cmp -s $W/base.capricorn_one.$k $W/cores_all.capricorn_one.$k; then echo "  $k: SAME as the unchanged serial machine" >> w/cores_all_result.txt; else echo "  $k: DIFFERENT" >> w/cores_all_result.txt; fi; done
grep -E "^cores:|^rx_cores: stopped" $W/cores_all.capricorn_one.err >> w/cores_all_result.txt
# the composite on the three titles
instr/oracle_cmp.sh b_all all > w/oracle_all.txt 2>&1
# the exhaustive decode test, and a broken decode it must catch
mkdir -p w/mut
sed 's/hi >= 0xFCu/hi >= 0xFDu/' src/machine/am_memory.c > w/mut/am_memory_m.c
gcc -O2 -DR0545_RESOLVE -Iinclude -c w/mut/am_memory_m.c -o w/mut/am_memory_m.o 2>&1 | head -3
gcc w/mut/am_memory_m.o instr/test_resolve.c b_res/libaminds_machine.a -o w/mut/test_resolve_m 2>&1 | head -3
{ echo "unchanged decode:"; b_res/test_resolve; echo "mutant (ROM window starts one 64 KiB page late):"; ./w/mut/test_resolve_m; } > w/resolve_exhaustive.txt 2>&1
echo done > w/final_done.txt
