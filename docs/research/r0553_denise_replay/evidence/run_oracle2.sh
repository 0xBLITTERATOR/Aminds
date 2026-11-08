#!/bin/bash
# Oracle check of the prototypes (modelled on releases/R0541_Denise_Core1/tests/host/oracle_cores.sh): the Frozen Reference
# (refexport), the shipped serial machine (base refexport_new) and the prototypes pall, pneon, on the acceptance set and Spooky Town.
ROOT=/home/francesco/aminds-build/r0553-g0-wt
BASE=/home/francesco/aminds-build/r0553-g0-base
W=/home/francesco/aminds-build/r0553-g0-out/oracle
mkdir -p $W
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
exe_of() { case "$1" in ref) echo $BASE/refexport;; ser) echo $BASE/refexport_new;; pall|pneon|pscal|psprncoll1) echo /home/francesco/aminds-build/r0553-g0-$1/refexport_new;; esac; }
job() {
    local tag="$1" t="$2" st=() bar=()
    [ "$t" != spooky ] && st=(--stages "golden/$t/stages.txt")
    [ "$tag" != ref ] && bar=(--barriers "$W/$tag.$t.bar" --barrier-groups)
    cd $ROOT && "$(exe_of $tag)" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" "${bar[@]}" > /dev/null 2> "$W/$tag.$t.err"
    echo $? > "$W/$tag.$t.rc"
}
export -f job adf_of n_of exe_of; export ROOT BASE W ROM F
for t in state_of_the_art capricorn_one workbench_13 spooky; do for tag in pscal psprncoll1; do echo "$tag $t"; done; done | xargs -P3 -L1 bash -c 'job "$0" "$1"'
for t in state_of_the_art capricorn_one workbench_13 spooky; do
  echo "--- $t ($(n_of $t) fields)"
  for tag in pscal psprncoll1; do echo "  rc $tag $(cat $W/$tag.$t.rc)"; done
  for tag in pscal psprncoll1; do
    for k in manifest rows audio bar; do if cmp -s "$W/ser.$t.$k" "$W/$tag.$t.$k"; then r=SAME; else r=DIFFERENT; fi; printf '  %-6s %-9s %s (vs the shipped serial machine)\n' $tag $k $r; done
    if [ "$t" != spooky ]; then grep '^F ' "$ROOT/golden/$t/manifest.txt" > $W/golden.$t.F; grep '^F ' $W/$tag.$t.manifest > $W/$tag.$t.F; cmp -s $W/golden.$t.F $W/$tag.$t.F && echo "  $tag F lines equal golden/$t/manifest.txt ($(wc -l < $W/golden.$t.F))" || echo "  $tag F lines DIFFER from golden"; fi
    echo "  $tag oracle frames vs Reference: $($BASE/oracle frames --ref $W/ref.$t.rows --new $W/$tag.$t.rows 2>&1 | tail -2 | tr '\n' ' ')"
    echo "  $tag oracle audio  vs Reference: $($BASE/oracle audio --ref $W/ref.$t.audio --new $W/$tag.$t.audio --manifest $W/ref.$t.manifest 2>&1 | tail -2 | tr '\n' ' ')"
    echo "  $tag oracle barriers vs serial: $($BASE/oracle barriers --a $W/ser.$t.bar --b $W/$tag.$t.bar 2>&1 | tail -1)"
  done
done
