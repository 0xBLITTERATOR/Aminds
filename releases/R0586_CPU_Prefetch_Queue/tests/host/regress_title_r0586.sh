#!/usr/bin/env bash
# R0586 Gate 3 - ONE TITLE OF THE 37-TITLE REGRESSION (spec section 10; R0585's one-title script, read, not edited):
#   the corrected machine (refexport_new of <build-dir>) and the corrected Frozen Reference (refexport of <build-dir>) in parallel with rows and audio;
#   then the BASE machine (R0586_BASE/refexport_new: a `git archive` of 0a8c220d, the merge of main into r0586-gate0, before any R0586 code) beside `oracle frames`;
#   then `oracle audio`. Verdicts at epsilon = 0; the F lines of the pair, of the base against the corrected machine (differing count and first field), and, for the
#   three acceptance titles, against golden/<t>/manifest.txt. If R0586_COUNT=<dir with a counting refexport_new> is set, the counting machine (patch_count_r0586.py
#   count, scratch, machine only) is run last and its PQSTATS line recorded: op_diff (a held opcode that differs from memory executed: the rule FIRING on an opcode),
#   ext_diff (on extension word 1), dma_held (a DMA storage write landing on a held word), vec3/vec4/vec11 (address error, illegal, line F entries).
#   At most TWO emulator processes at once; rows and audio in /dev/shm, deleted per title; no frame kept unless EVERY is given (then from the corrected machine
#   and from the base, for the error-gone evidence). ROM and ADFs read in place.
# Usage: R0586_BASE=<dir> [R0586_COUNT=<dir>] regress_title_r0586.sh <build-dir> <runs-dir> NAME ADF FIELDS SCRIPT|- FMT(raw|spec|-) [EVERY]
# safe_rmtree: removes ONE absolute path, only if it lies under /home/francesco/aminds-build/r0586-g3/ or /dev/shm/r0586g3/ (R0585's helper); python3 shutil.rmtree, no rm -rf
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); ok = ("/home/francesco/aminds-build/r0586-g3/", "/dev/shm/r0586g3/")
if not any(p.startswith(r) and p != r.rstrip("/") for r in ok):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + "\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True)' "$1"; }
set -u
B="$(cd "${1:?build dir}" && pwd)"; RUNS="${2:?runs dir}"; n="${3:?name}"; adf="${4:?adf}"; N="${5:?fields}"; sc="${6:?script or -}"; fmt="${7:--}"; EV="${8:-0}"
BASE="${R0586_BASE:?R0586_BASE}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
G="$ROOT/golden"; ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"; R="$RUNS/$n"; safe_rmtree "$R"; mkdir -p "$R"
T="/dev/shm/r0586g3/$n"; safe_rmtree "$T"; mkdir -p "$T"
sa=(); if [ "$sc" != "-" ]; then if [ "$fmt" = spec ]; then python3 -I -B "$HERE/inputs/mk.py.txt" "$sc" > "$R/script.txt"; sa=(--script "$R/script.txt"); else sa=(--script "$sc"); fi; fi
st=(); [ -f "$G/$n/stages.txt" ] && st=(--stages "$G/$n/stages.txt")
fr=(); bfr=(); [ "$EV" != 0 ] && { mkdir -p "$R/frames" "$R/base_frames"; fr=(--frames "$R/frames" --every "$EV"); bfr=(--frames "$R/base_frames" --every "$EV"); }
cd /home/francesco/aminds-build/games-survey || exit 2   # the survey's scripts name a second diskette relative to links/
P="taskset -c 0,1 nice -n 19"; t0=$(date +%s)
$P "$B/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/new.manifest" --rows "$T/new.rows" --audio "$T/new.audio" "${fr[@]}" > /dev/null 2> "$R/new.err" & p1=$!
$P "$B/refexport"     --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/ref.manifest" --rows "$T/ref.rows" --audio "$T/ref.audio" > /dev/null 2> "$R/ref.err" & p2=$!
wait $p1 $p2
$P "$BASE/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/base.manifest" "${bfr[@]}" > /dev/null 2> "$R/base.err" & p3=$!
fo=$($P "$B/oracle" frames --ref "$T/ref.rows" --new "$T/new.rows" 2>&1 | grep -o 'VERDICT.*' | tail -1)
wait $p3
ao=$($P "$B/oracle" audio --ref "$T/ref.audio" --new "$T/new.audio" --manifest "$R/ref.manifest" 2>&1 | grep -o 'SUMMARY.*' | tail -1 | cut -c1-120)
safe_rmtree "$T"
d=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<')
first=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -m1 '^<' | awk '{print $3}')
pr=$(diff <(grep '^F ' "$R/ref.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<')
g=""; [ -f "$G/$n/manifest.txt" ] && g=" golden_vs_ref=$(diff <(grep '^F ' "$R/ref.manifest") <(grep '^F ' "$G/$n/manifest.txt") | grep -c '^<') golden_vs_new=$(diff <(grep '^F ' "$R/new.manifest") <(grep '^F ' "$G/$n/manifest.txt") | grep -c '^<')"
cnt=""
if [ -n "${R0586_COUNT:-}" ] && [ -x "$R0586_COUNT/refexport_new" ]; then
    $P "$R0586_COUNT/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/count.manifest" > /dev/null 2> "$R/count.err"
    cnt=" $(grep PQSTATS "$R/count.err" | tail -1 | sed 's/PQSTATS /count[/; s/$/]/')"; [ -z "$cnt" ] && cnt=" count[NO PQSTATS LINE]"
    cd=$(diff <(grep '^F ' "$R/count.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<'); cnt="$cnt count_vs_new=$cd"
fi
rc="$(grep -hE 'ERROR|FATAL' "$R"/*.err | head -1)"; nf=$(grep -c '^F ' "$R/new.manifest")
for m in base new ref; do echo "$m $(grep '^F ' "$R/$m.manifest" | sha256sum | cut -c1-16)" >> "$R/fdigest.txt"; done
echo "$n fields=$N F_lines=$nf oracle_frames=[$fo] oracle_audio=[$ao] F_ref_vs_new=$pr F_base_vs_new=$d first_changed_field=${first:--}$g$cnt wall=$(( $(date +%s)-t0 ))s${rc:+ ERR:$rc}" | tee "$R/summary.txt"
# the four manifests are removed by a path-confined unlink (no rm by variable): only files under /home/francesco/aminds-build/r0586-g3/
python3 -I -B -c 'import os, sys
for a in sys.argv[1:]:
    p = os.path.realpath(a)
    if p.startswith("/home/francesco/aminds-build/r0586-g3/") and os.path.isfile(p):
        os.unlink(p)' "$R/new.manifest" "$R/ref.manifest" "$R/base.manifest" "$R/count.manifest"
