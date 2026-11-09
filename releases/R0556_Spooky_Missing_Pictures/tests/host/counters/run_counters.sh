#!/usr/bin/env bash
# R0556 Gate 3 instrument run (specs/spooky_pictures.md section 5): the counters of instrument.py, per title, in BOTH trees. A scratch copy of
# the commit given (git archive; never the work tree, never the repository), instrument.py applied to src/machine/am_chipset.c and to
# reference/src/machine/am_chipset.c, refexport (the Frozen Reference) and refexport_new (the machine) built there, and the four titles run
# with each: State of the Art (12,800 fields), Capricorn One (12,000), Workbench 1.3 (6,000) and Spooky Town (18,500); the ROM and the
# diskettes read IN PLACE. The F lines of each run are also compared with the uninstrumented ones when a reference manifest directory is given
# (the instrument must change nothing). Prints one R0556-COUNTERS line per run. The scratch directory is removed at the end.
#   bash run_counters.sh <commit> <scratch-dir>
set -u
C="${1:?commit}"; S="${2:?scratch dir}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
mkdir -p "$S"; S="$(cd "$S" && pwd)"
rm -rf "$S/tree" "$S/build" "$S/out"; mkdir -p "$S/tree" "$S/out"
trap 'rm -rf "$S/tree" "$S/build"' EXIT   # the scratch tree and build go whatever the outcome; out/ is kept for reading
git -C "$REPO" archive "$C" | tar -x -C "$S/tree" || { echo "cannot extract $C"; exit 2; }
python3 -I "$HERE/instrument.py" "$S/tree/src/machine/am_chipset.c" machine || exit 2
python3 -I "$HERE/instrument.py" "$S/tree/reference/src/machine/am_chipset.c" reference || exit 2
cmake -S "$S/tree" -B "$S/build" -DCMAKE_BUILD_TYPE=Release > "$S/out/configure.log" 2>&1 || { echo "configure failed"; tail -5 "$S/out/configure.log"; exit 2; }
cmake --build "$S/build" -j3 --target refexport refexport_new > "$S/out/build.log" 2>&1 || { echo "build failed"; tail -5 "$S/out/build.log"; exit 2; }
echo "=== R0556 counters at $C (instrumented scratch copy; ROM and diskettes read in place) ==="
for t in state_of_the_art capricorn_one workbench_13 spooky; do
    for x in refexport refexport_new; do
        ( "$S/build/$x" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --title "$t" --commit scratch \
            --out "$S/out/$x.$t.manifest" > /dev/null 2> "$S/out/$x.$t.err"; echo $? > "$S/out/$x.$t.rc" ) &
    done
    wait
    for x in refexport refexport_new; do
        echo "  $t $x rc=$(cat "$S/out/$x.$t.rc") F=$(grep -c '^F ' "$S/out/$x.$t.manifest") $(grep '^R0556-COUNTERS' "$S/out/$x.$t.err")"
    done
    if cmp -s <(grep '^F ' "$S/out/refexport.$t.manifest") <(grep '^F ' "$S/out/refexport_new.$t.manifest"); then echo "  $t: F lines Reference == machine"; else echo "  $t: F lines Reference != machine"; fi
    if [ -f "$REPO/golden/$t/manifest.txt" ]; then
        if cmp -s <(grep '^F ' "$S/out/refexport.$t.manifest") <(grep '^F ' "$REPO/golden/$t/manifest.txt"); then echo "  $t: F lines == golden/$t (the instrument changes nothing)"; else echo "  $t: F lines != golden/$t"; fi
    fi
done
