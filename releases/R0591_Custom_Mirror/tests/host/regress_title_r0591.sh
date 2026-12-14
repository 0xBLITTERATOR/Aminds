#!/usr/bin/env bash
# R0591 Gate 3 - ONE TITLE OF THE 35-TITLE REGRESSION (spec section 7; Gate 0's docs/gate0/tools/title.sh.txt, on the Gate 3 build and without the scratch trace):
#   the corrected machine (refexport_new of <build-dir>) and the corrected Frozen Reference (refexport of <build-dir>) in parallel with rows and audio;
#   then the BASE machine (R0591_BASE/refexport_new: a `git archive` of e884ae3e, main before any R0591 code) beside `oracle frames`;
#   then `oracle audio`. Verdicts at epsilon = 0; the F lines of the pair, of the base against the corrected machine (differing count and first field), and, for the
#   three acceptance titles, against golden/<t>/manifest.txt. If R0591_COUNT=<dir with a counting refexport_new> is set, the counting machine (patch_count_r0591.py,
#   scratch, machine only) is run last and its MIRSTATS line recorded: how many accesses reached the bank OUTSIDE the register page $DFF000-$DFF1FF, by direction (the rule FIRING).
#   At most TWO emulator processes at once; rows and audio in /dev/shm, deleted per title; no frame kept unless EVERY is given. ROM and ADFs read in place.
# Usage: R0591_BASE=<dir> [R0591_COUNT=<dir>] regress_title_r0591.sh <build-dir> <runs-dir> NAME ADF FIELDS SCRIPT|- FMT(raw|spec|-) [EVERY]
# safe_rmtree: removes ONE absolute path, only if it lies under /home/francesco/aminds-build/r0591-g3/ or /dev/shm/r0591g3/ (R0583's helper, narrowed); python3 shutil.rmtree, no rm -rf
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); ok = ("/home/francesco/aminds-build/r0591-g3/", "/dev/shm/r0591g3/")
if not any(p.startswith(r) and p != r.rstrip("/") for r in ok):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + "\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True)' "$1"; }
set -u
B="$(cd "${1:?build dir}" && pwd)"; RUNS="${2:?runs dir}"; n="${3:?name}"; adf="${4:?adf}"; N="${5:?fields}"; sc="${6:?script or -}"; fmt="${7:--}"; EV="${8:-0}"
BASE="${R0591_BASE:?R0591_BASE}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
G="$ROOT/golden"; ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"; R="$RUNS/$n"; safe_rmtree "$R"; mkdir -p "$R"
T="/dev/shm/r0591g3/$n"; safe_rmtree "$T"; mkdir -p "$T"
sa=(); if [ "$sc" != "-" ]; then if [ "$fmt" = spec ]; then python3 -I -B "$HERE/inputs/mk.py.txt" "$sc" > "$R/script.txt"; sa=(--script "$R/script.txt"); else sa=(--script "$sc"); fi; fi
st=(); [ -f "$G/$n/stages.txt" ] && st=(--stages "$G/$n/stages.txt")
fr=(); [ "$EV" != 0 ] && { mkdir -p "$R/frames"; fr=(--frames "$R/frames" --every "$EV"); }
cd /home/francesco/aminds-build/games-survey || exit 2   # the survey's scripts name a second diskette relative to links/
P="taskset -c 0,1 nice -n 19"; t0=$(date +%s)
$P "$B/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/new.manifest" --rows "$T/new.rows" --audio "$T/new.audio" "${fr[@]}" > /dev/null 2> "$R/new.err" & p1=$!
$P "$B/refexport"     --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/ref.manifest" --rows "$T/ref.rows" --audio "$T/ref.audio" > /dev/null 2> "$R/ref.err" & p2=$!
wait $p1 $p2
$P "$BASE/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/base.manifest" > /dev/null 2> "$R/base.err" & p3=$!
fo=$($P "$B/oracle" frames --ref "$T/ref.rows" --new "$T/new.rows" 2>&1 | grep -o 'VERDICT.*' | tail -1)
wait $p3
ao=$($P "$B/oracle" audio --ref "$T/ref.audio" --new "$T/new.audio" --manifest "$R/ref.manifest" 2>&1 | grep -o 'SUMMARY.*' | tail -1 | cut -c1-120)
safe_rmtree "$T"
d=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<')
first=$(diff <(grep '^F ' "$R/base.manifest") <(grep '^F ' "$R/new.manifest") | grep -m1 '^<' | awk '{print $3}')
pr=$(diff <(grep '^F ' "$R/ref.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<')
g=""; [ -f "$G/$n/manifest.txt" ] && g=" golden_vs_ref=$(diff <(grep '^F ' "$R/ref.manifest") <(grep '^F ' "$G/$n/manifest.txt") | grep -c '^<') golden_vs_new=$(diff <(grep '^F ' "$R/new.manifest") <(grep '^F ' "$G/$n/manifest.txt") | grep -c '^<')"
cnt=""
if [ -n "${R0591_COUNT:-}" ] && [ -x "$R0591_COUNT/refexport_new" ]; then
    $P "$R0591_COUNT/refexport_new" --rom "$ROM" --adf "$adf" --fields "$N" --title "$n" --commit scratch "${sa[@]}" "${st[@]}" --out "$R/count.manifest" > /dev/null 2> "$R/count.err"
    cnt=" $(grep MIRSTATS "$R/count.err" | tail -1 | sed 's/MIRSTATS /count[/; s/$/]/')"; [ -z "$cnt" ] && cnt=" count[no access outside the register page]"
    cd=$(diff <(grep '^F ' "$R/count.manifest") <(grep '^F ' "$R/new.manifest") | grep -c '^<'); cnt="$cnt count_vs_new=$cd"
fi
rc="$(grep -hE 'ERROR|FATAL' "$R"/*.err | head -1)"; nf=$(grep -c '^F ' "$R/new.manifest")
for m in base new ref; do echo "$m $(grep '^F ' "$R/$m.manifest" | sha256sum | cut -c1-16)" >> "$R/fdigest.txt"; done
echo "$n fields=$N F_lines=$nf oracle_frames=[$fo] oracle_audio=[$ao] F_ref_vs_new=$pr F_base_vs_new=$d first_changed_field=${first:--}$g$cnt wall=$(( $(date +%s)-t0 ))s${rc:+ ERR:$rc}" | tee "$R/summary.txt"
rm -f "$R/new.manifest" "$R/ref.manifest" "$R/base.manifest" "$R/count.manifest"
