#!/bin/bash
# usage: oracle_cmp.sh <cand-build-dir> <tag>   (reference + base outputs from b_base are made once and reused)
# Form of R0541's oracle_cores.sh (read, not copied): three titles, ROM and ADF read in place, --rows --audio --barriers --barrier-groups.
cd /home/francesco/projects/r0545-scratch; C=$1; TAG=$2; W=w/or; mkdir -p $W
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
adf() { case $1 in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
nf() { case $1 in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
job() { # exe tag title extra...
  local X=$1 tg=$2 t=$3; shift 3
  [ -f $W/$tg.$t.done ] && return
  $X --rom $ROM --adf "$(adf $t)" --fields $(nf $t) --stages golden/$t/stages.txt --title $t --commit scratch --out $W/$tg.$t.manifest --rows $W/$tg.$t.rows --audio $W/$tg.$t.audio "$@" >/dev/null 2>$W/$tg.$t.err && touch $W/$tg.$t.done
}
for t in state_of_the_art capricorn_one workbench_13; do
  ( job b_base/refexport ref $t ) &
  ( job b_base/refexport_new base $t --barriers $W/base.$t.bar --barrier-groups ) &
  ( job $C/refexport_new $TAG $t --barriers $W/$TAG.$t.bar --barrier-groups ) &
  wait
done
rc=0
for t in state_of_the_art capricorn_one workbench_13; do
  echo "--- $t ($(nf $t) fields)"
  for k in manifest rows audio bar; do
    if cmp -s $W/base.$t.$k $W/$TAG.$t.$k; then echo "  $k: SAME as the unchanged serial machine ($(sha256sum < $W/$TAG.$t.$k | cut -c1-16))"; else echo "  $k: DIFFERENT"; rc=1; fi
  done
  grep '^F ' golden/$t/manifest.txt > $W/g.$t.F; grep '^F ' $W/$TAG.$t.manifest > $W/$TAG.$t.F
  cmp -s $W/g.$t.F $W/$TAG.$t.F && echo "  F lines ($(wc -l < $W/g.$t.F)) equal golden/$t/manifest.txt" || { echo "  F lines DIFFER from golden"; rc=1; }
  echo "  oracle barriers (base vs $TAG): $(b_base/oracle barriers --a $W/base.$t.bar --b $W/$TAG.$t.bar 2>&1 | tail -1)"
  echo "  oracle frames  (Reference vs $TAG): $(b_base/oracle frames --ref $W/ref.$t.rows --new $W/$TAG.$t.rows 2>&1 | tail -2 | tr '\n' ' ')"
  echo "  oracle audio   (Reference vs $TAG): $(b_base/oracle audio --ref $W/ref.$t.audio --new $W/$TAG.$t.audio --manifest $W/ref.$t.manifest 2>&1 | tail -2 | tr '\n' ' ')"
done
echo "exit $rc"
