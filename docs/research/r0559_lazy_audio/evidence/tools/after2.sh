#!/bin/bash
cd /home/francesco/aminds-build/r0559b
until [ -f ../r0559b-logs/after_mut.done ]; do sleep 15; done
tools/oracle_run2.sh b_e2 E2 /home/francesco/aminds-build/r0559b-logs/oracle_E2.txt workbench_13 capricorn_one state_of_the_art spooky_town
echo ok > ../r0559b-logs/after2.done
