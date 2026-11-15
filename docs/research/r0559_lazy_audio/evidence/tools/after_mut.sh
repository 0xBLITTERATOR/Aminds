#!/bin/bash
# runs after the mutants finish: lto A/B, CIA A/B, line profiles (CPU 2 pinned)
cd /home/francesco/aminds-build/r0559b
until grep -q '^done' ../r0559b-logs/mutants2.txt 2>/dev/null; do sleep 15; done
mkdir -p lp
FP=6000 FC=3000 FS=3000 FW=1 tools/ab2.sh 2 ../r0559b-logs/ab_lto.txt b_base_lto b_e2_lto
FP=6000 FC=3000 FS=3000 FW=1 tools/ab2.sh 3 ../r0559b-logs/ab_cia.txt b_base b_cia b_e2
tools/lp_run2.sh b_lpbase spooky_town 18500 lp/sp_base.lp > ../r0559b-logs/lp_cia.txt
tools/lp_run2.sh b_lpcia spooky_town 18500 lp/sp_cia.lp >> ../r0559b-logs/lp_cia.txt
python3 -I tools/lp_summ.py lp/sp_base.lp lp/sp_cia.lp forest:30:40 calm:60:95 cathedral:115:125 d145:145:165 credits:300:345 quiet:265:280 > ../r0559b-logs/lp_cia_summary.txt
echo finished > ../r0559b-logs/after_mut.done
