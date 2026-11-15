#!/bin/bash
# Form of R0545's oracle_cmp.sh (read, not copied), for the throwaway idle-skip prototype. Scratch trees only.
#   Reference  = idle-pbuild/refexport        (reference/ tree of main ea11ce18, unmodified)
#   base       = idle-pbuild/refexport_new    (the machine of main ea11ce18, unmodified)
#   candidate  = idle-pbuild2/refexport_new   (the prototype, IDLE_SKIP=1)
# per title: rows (the picture), audio, the whole-machine hash at every line (--barriers --barrier-groups); the manifest's F lines against golden/.
S=/home/francesco/aminds-build/idle-proto; PB=/home/francesco/aminds-build/idle-pbuild; PB2=/home/francesco/aminds-build/idle-pbuild2
W=/home/francesco/aminds-build/idle-out/or; mkdir -p $W; cd $S
export TMPDIR=/home/francesco/aminds-build/idle-out
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
adf() { case $1 in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
nf() { case $1 in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
job() { local X=$1 tg=$2 t=$3; shift 3
  [ -f $W/$tg.$t.done ] && return
  $X --rom $ROM --adf "$(adf $t)" --fields $(nf $t) --stages golden/$t/stages.txt --title $t --commit scratch --out $W/$tg.$t.manifest --rows $W/$tg.$t.rows --audio $W/$tg.$t.audio "$@" >/dev/null 2>$W/$tg.$t.err && touch $W/$tg.$t.done; }
for t in state_of_the_art workbench_13 capricorn_one; do
  ( job $PB/refexport ref $t ) &
  ( job $PB/refexport_new base $t --barriers $W/base.$t.bar --barrier-groups ) &
  ( IDLE_SKIP=1 IDLE_LMIN=2 job $PB2/refexport_new skip $t --barriers $W/skip.$t.bar --barrier-groups ) &
  wait
done
rc=0
for t in state_of_the_art capricorn_one workbench_13; do
  echo "--- $t ($(nf $t) fields)"
  for k in manifest rows audio bar; do
    if cmp -s $W/base.$t.$k $W/skip.$t.$k; then echo "  $k: SAME as the unchanged machine ($(sha256sum < $W/skip.$t.$k | cut -c1-16))"; else echo "  $k: DIFFERENT"; rc=1; fi
  done
  grep '^F ' golden/$t/manifest.txt > $W/g.$t.F; grep '^F ' $W/skip.$t.manifest > $W/skip.$t.F
  cmp -s $W/g.$t.F $W/skip.$t.F && echo "  F lines ($(wc -l < $W/g.$t.F)) equal golden/$t/manifest.txt" || { echo "  F lines DIFFER from golden"; rc=1; }
  echo "  oracle barriers (base vs skip): $($PB/oracle barriers --a $W/base.$t.bar --b $W/skip.$t.bar 2>&1 | tail -1)"
  echo "  oracle frames  (Reference vs skip): $($PB/oracle frames --ref $W/ref.$t.rows --new $W/skip.$t.rows 2>&1 | tail -2 | tr '\n' ' ')"
  echo "  oracle audio   (Reference vs skip): $($PB/oracle audio --ref $W/ref.$t.audio --new $W/skip.$t.audio --manifest $W/ref.$t.manifest 2>&1 | tail -2 | tr '\n' ' ')"
done
echo "exit $rc"
