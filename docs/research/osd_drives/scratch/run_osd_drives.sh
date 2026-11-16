#!/usr/bin/env bash
# OSD drives research (Roadmap §6; scratch, not a test, not tree code) - how the
# evidence in ../experiment_results.txt was produced, so a reviewer can re-run it.
#
# Nothing under src/ or reference/ is touched. A copy of src/machine, include/,
# tools/refexport and src/hal/am_input_record.c is made OUTSIDE the repository,
# twice: `base` (unchanged) and `patched` (osd_drives_scratch.patch applied).
# The ROM and the ADFs are read in place; nothing is copied or written to them;
# the logs carry counts, field numbers, free-byte totals and frame/audio hashes
# only (the golden manifests' own format) - no ROM or ADF byte, no pixel.
#
# usage: run_osd_drives.sh <worktree> <scratch-dir>
set -eu
W="${1:?worktree}"; S="${2:?scratch dir}"
export TMPDIR=/home/francesco/aminds-build/tmp
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
HERE="$W/docs/research/osd_drives/scratch"
mkdir -p "$S/runs"
for d in base patched; do
  mkdir -p "$S/$d/src/hal" "$S/$d/tools" "$S/$d/gen"
  cp -r "$W/src/machine" "$S/$d/src/"; cp -r "$W/include" "$S/$d/"
  cp -r "$W/tools/refexport" "$S/$d/tools/"; cp "$W/src/hal/am_input_record.c" "$S/$d/src/hal/"
  echo '#define AM_BUILD_ID "osd-drives-scratch"' > "$S/$d/gen/am_build_identity.h"
done
( cd "$S/patched" && patch -p1 --fuzz=0 < "$HERE/osd_drives_scratch.patch" )   # strips base/ and patched/
bash "$HERE/build_scratch.sh" "$S/base"; bash "$HERE/build_scratch.sh" "$S/patched"
( cd "$W" && nice -n 19 gcc -std=c17 -O2 -Itools/oracle -Iinclude tools/oracle/oracle.c tools/oracle/oracle_audio.c \
    tools/oracle/oracle_progress.c tools/oracle/oracle_main.c src/hal/am_input_record.c -o "$S/oracle" -lm )
( cd "$S/patched" && nice -n 19 gcc -std=c17 -O2 -Wall -Wextra -Iinclude "$HERE/x_df_probe.c" obj/libm.a -o "$S/x_df_probe" -lm -lpthread )

# 1. the probe: ID sequence, selects, steps, motor, exec free memory (6,000 fields of Workbench 1.3)
pr() { tag=$1; shift; env "$@" nice -n 19 "$S/x_df_probe" "$ROM" "$F/Wb13_1.adf" 6000 > "$S/runs/probe_$tag.txt" 2>&1; }
pr ext0 AM_OSD_EXT=0 & pr ext1 AM_OSD_EXT=1 & pr ext3 AM_OSD_EXT=3 & pr ext1_noid AM_OSD_EXT=1 AM_OSD_NOID=1 &
pr ext1_disk AM_OSD_EXT=1 "AM_OSD_DF1_ADF=$F/Eon (The Black Lotus) B.adf" & wait

# 2. the exporter over the patched machine, against the golden manifests and through the Oracle
cd "$W"
ex() { g=$1; e=$2; adf=$3; n=$4; env AM_OSD_EXT=$e nice -n 19 "$S/patched/refexport_new" --rom "$ROM" --adf "$adf" --fields "$n" \
       --stages "golden/$g/stages.txt" --title "$g" --out "$S/runs/${g}_ext$e.manifest" --rows "$S/runs/${g}_ext$e.rows" > /dev/null 2>&1; }
ex workbench_13 0 "$F/Wb13_1.adf" 6000 & ex workbench_13 1 "$F/Wb13_1.adf" 6000 & ex workbench_13 3 "$F/Wb13_1.adf" 6000 & wait
ex state_of_the_art 0 "$F/State of the Art (Spaceballs).adf" 12800 & ex state_of_the_art 1 "$F/State of the Art (Spaceballs).adf" 12800 &
ex capricorn_one 0 "$F/Capricorn One (Cydonia).adf" 12000 & ex capricorn_one 1 "$F/Capricorn One (Cydonia).adf" 12000 & wait
for g in workbench_13 state_of_the_art capricorn_one; do
  grep '^F ' "golden/$g/manifest.txt" > "$S/runs/${g}_golden.F"
  for e in 0 1 3; do [ -f "$S/runs/${g}_ext$e.manifest" ] || continue
    grep '^F ' "$S/runs/${g}_ext$e.manifest" > "$S/runs/${g}_ext$e.F"
    cmp -s "$S/runs/${g}_golden.F" "$S/runs/${g}_ext$e.F" && echo "$g ext$e: F lines identical to golden" || echo "$g ext$e: F lines differ"
    q=""; [ "$g" = workbench_13 ] && q="--quiescent 50"
    "$S/oracle" frames --ref "$S/runs/${g}_ext0.rows" --new "$S/runs/${g}_ext$e.rows" | tail -1
    "$S/oracle" progress --manifest "golden/$g/manifest.txt" --ref "$S/runs/${g}_ext0.rows" --new "$S/runs/${g}_ext$e.rows" --epsilon 0 $q | tail -1
  done
done

# 3. variant 2: one merged "earliest boundary" compare per colour clock (osd_drives_scratch_v2_on_v1.patch,
#    applied on top of the first patch in a third copy); its F lines and the timing of logs/timing*.txt
cp -r "$S/patched" "$S/patched2"; rm -r "$S/patched2/obj"
( cd "$S/patched2" && patch -p1 --fuzz=0 < "$HERE/osd_drives_scratch_v2_on_v1.patch" )
bash "$HERE/build_scratch.sh" "$S/patched2"
for rep in 1 2 3; do for cfg in base v1_0 v2_0 v2_3; do
  case $cfg in base) X=$S/base/refexport_new; E=0;; v1_0) X=$S/patched/refexport_new; E=0;; v2_0) X=$S/patched2/refexport_new; E=0;; v2_3) X=$S/patched2/refexport_new; E=3;; esac
  s=$(date +%s%N); env AM_OSD_EXT=$E nice -n 19 "$X" --rom "$ROM" --adf "$F/State of the Art (Spaceballs).adf" --fields 3000 > /dev/null 2>&1
  e=$(date +%s%N); echo "$cfg rep$rep ms=$(( (e - s)/1000000 ))"; done; done
