#!/usr/bin/env bash
#
# R0553 (ADR-0042 Amendment A1, A1.5 item 5) - THE ORACLE ON SPOOKY TOWN, the title R0553 exists for, which R0541's oracle_cores.sh
# (the three acceptance titles) does not carry. Its checks are oracle_cores.sh's, read and restated for one title with no golden:
#   (1) cmp of manifest, rows, raw audio and barrier file with groups between the serial run and the cores run (seed 1): SAME;
#   (3) oracle barriers serial against cores: BARRIERS PASS identical;
#   (4) oracle frames and oracle audio of the serial run AND of the cores run against the Frozen Reference: VERDICT PASS (epsilon = 0);
#   (5) two cores runs, --cores-delay-seed 1 and 2, identical at every barrier;
#   (6) fqw = 0 and ww = the number of F lines in each cores run (rcm is printed, as a finding if above 100 us, never a failure here:
#       R0546-R0551 read it as a host measure);
#   (B) with a third argument, the pre-R0553 machine's serial run (a build of the commit before R0553's code): manifest, rows and audio
#       SAME as R0553's serial run - the amendment changes no output on the title it is for.
# The ROM and the diskette are read IN PLACE; Spooky Town is 18,500 fields (R0553's Gate 0 runs: docs/research/r0553_denise_replay/
# evidence/run_oracle2.sh), no --stages (no golden). A cores run that exits 4 (INVALID) is repeated as oracle_cores.sh does.
# Usage: bash oracle_spooky_r0553.sh <build-dir> <work-dir> [<pre-R0553 build-dir>]    exit 0 iff everything holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
BASE="${3:-}"; [ -n "$BASE" ] && BASE="$(cd "$BASE" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
ADF="/home/francesco/Amiga_Floppy/spooky_town_fixed.adf"
N=18500; T=spooky
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
for x in refexport refexport_new refexport_cores oracle; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -z "$BASE" ] || [ -x "$BASE/refexport_new" ] || { echo "  [FAIL] $BASE/refexport_new is missing"; exit 1; }
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
[ -f "$ADF" ] || { echo "  [FAIL] the diskette is missing: $ADF"; exit 1; }
echo "=== R0553 the Oracle on Spooky Town (build $B; ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., diskette sha256 $(sha256sum "$ADF" | cut -c1-16)..., read in place) ==="
echo "  refexport_cores $(sha256sum "$B/refexport_cores" | cut -c1-16)...; refexport_new $(sha256sum "$B/refexport_new" | cut -c1-16)...; host load $(cut -d' ' -f1-3 /proc/loadavg)"
cd "$ROOT" || exit 2
job() {   # <exe path> <tag> [extra...]
    local X="$1" tag="$2"; shift 2
    "$X" --rom "$ROM" --adf "$ADF" --fields "$N" --title "$T" --commit scratch \
        --out "$W/$tag.manifest" --rows "$W/$tag.rows" --audio "$W/$tag.audio" "$@" > /dev/null 2> "$W/$tag.err"
    echo $? > "$W/$tag.rc"
}
cores_job() {   # <cpus> <tag> <seed>
    local cpus="$1" tag="$2" seed="$3" a r
    for a in 1 2 3; do
        taskset -c "$cpus" "$B/refexport_cores" --rom "$ROM" --adf "$ADF" --fields "$N" --title "$T" --commit scratch \
            --out "$W/$tag.manifest" --rows "$W/$tag.rows" --audio "$W/$tag.audio" --barriers "$W/$tag.bar" --barrier-groups --cores-delay-seed "$seed" \
            > /dev/null 2> "$W/$tag.err"
        r=$?
        if [ "$r" -ne 4 ]; then echo "$r" > "$W/$tag.rc"; return; fi
        echo "attempt $a INVALID, load $(cut -d' ' -f1 /proc/loadavg)" >> "$W/$tag.attempts"
    done
    echo 4 > "$W/$tag.rc"
}
job "$B/refexport" ref &
job "$B/refexport_new" ser --barriers "$W/ser.bar" --barrier-groups &
if [ -n "$BASE" ]; then job "$BASE/refexport_new" base & fi
wait
cores_job 0,1 c1 1 &
cores_job 2,3 c2 2 &
wait
for tag in ref ser c1 c2 ${BASE:+base}; do
    r=$(cat "$W/$tag.rc" 2>/dev/null || echo 9)
    [ "$r" = 0 ] || bad "$tag exited $r: $(tail -2 "$W/$tag.err" | tr '\n' ' ')"
done
for k in manifest rows audio bar; do
    if cmp -s "$W/ser.$k" "$W/c1.$k"; then ok "(1) $k SAME serial/cores ($(sha256sum < "$W/c1.$k" | cut -c1-16)...)"; else bad "(1) $k DIFFERENT serial/cores"; fi
done
v=$("$B/oracle" barriers --a "$W/ser.bar" --b "$W/c1.bar" 2>&1 | tail -1)
case "$v" in *"PASS identical"*) ok "(3) oracle barriers serial against cores: $v" ;; *) bad "(3) oracle barriers: $v" ;; esac
for tag in ser c1; do
    v=$("$B/oracle" frames --ref "$W/ref.rows" --new "$W/$tag.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle frames, $tag against the Frozen Reference: $v" ;; *) bad "(4) oracle frames $tag: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/ref.audio" --new "$W/$tag.audio" --manifest "$W/ref.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle audio, $tag against the Frozen Reference: $v" ;; *) bad "(4) oracle audio $tag: $v" ;; esac
done
v=$("$B/oracle" barriers --a "$W/c1.bar" --b "$W/c2.bar" 2>&1 | tail -1)
case "$v" in *"PASS identical"*) ok "(5) two cores runs (--cores-delay-seed 1 and 2) identical at every barrier: $v" ;; *) bad "(5) the two cores runs: $v" ;; esac
nf=$(grep -c '^F ' "$W/ser.manifest")
for tag in c1 c2; do
    fqw=$(sed -n 's/^cores: .* fqw \([0-9]*\) .*/\1/p' "$W/$tag.err"); ww=$(sed -n 's/^cores: .* ww \([0-9]*\) .*/\1/p' "$W/$tag.err")
    rcm=$(sed -n 's/^rx_cores: stopped; .* rcm \([0-9]*\) ns.*/\1/p' "$W/$tag.err")
    echo "  $tag: $(grep '^cores: ' "$W/$tag.err")"
    echo "  $tag: $(grep '^rx_cores: stopped' "$W/$tag.err")"
    [ "${fqw:-x}" = 0 ] && ok "(6) $tag: fqw = 0" || bad "(6) $tag: fqw = ${fqw:-?}"
    [ "${ww:-x}" = "$nf" ] && ok "(6) $tag: ww = $ww = the number of F lines" || bad "(6) $tag: ww = ${ww:-?} against $nf F lines"
    if [ -n "${rcm:-}" ] && [ "$rcm" -le 100000 ]; then ok "(6) $tag: rcm = $rcm ns"; else echo "  [FINDING] (6) $tag: rcm = ${rcm:-?} ns, above 100 us (a host measure, as at R0546-R0551)"; fi
    [ -f "$W/$tag.attempts" ] && sed 's/^/    /' "$W/$tag.attempts"
done
if [ -n "$BASE" ]; then
    for k in manifest rows audio; do
        if cmp -s "$W/base.$k" "$W/ser.$k"; then ok "(B) $k SAME as the pre-R0553 machine's ($BASE)"; else bad "(B) $k DIFFERS from the pre-R0553 machine's"; fi
    done
fi
[ "$rc" = 0 ] && echo "ORACLE ON SPOOKY TOWN: PASS (epsilon = 0, serial and cores)" || echo "ORACLE ON SPOOKY TOWN: FAIL"
exit $rc
