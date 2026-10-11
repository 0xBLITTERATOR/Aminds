#!/usr/bin/env bash
#
# R0541 (specs/denise_core1_host.md section 5; ADR-0080 D14 (1), (2), (4), D10.6, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a
# tutti i gruppi.") - THE ORACLE ON THE CORES SCHEDULE. The form of R0528's diff_titles.sh (read, not copied): from ONE build directory,
# refexport (the Frozen Reference), refexport_new (the serial schedule) and refexport_cores (the cores schedule: aminds_machine_cores, no
# AM_CORES_SWITCH, no AM_CORES_CHECK - the shipped configuration's code; the replay wraps of rx_cores.c), for State of the Art (12,800
# fields), Capricorn One (12,000) and Workbench 1.3 (6,000), the ROM and the diskettes read IN PLACE, --rows --audio --barriers
# --barrier-groups --commit scratch:
#   (1) cmp of manifest, rows, raw audio and barrier file with groups between the serial run and the cores run (seed 1): SAME on all twelve;
#   (2) the F lines of both equal golden/<title>/manifest.txt line by line (State of the Art's 3,916 lines whose frame_lines is not 312 or
#       313 among them: counted and printed);
#   (3) oracle barriers --a serial.bar --b cores.bar prints BARRIERS PASS identical;
#   (4) oracle frames and oracle audio of the cores run against the Frozen Reference's run pass at epsilon = 0 (VERDICT PASS);
#   (5) two cores runs, --cores-delay-seed 1 and --cores-delay-seed 2 (the distribution of D10.6 (c): 1/1024 a replay, uniform in
#       (0, 10 ms]), identical at every barrier;
#   (6) the counters, read from the cores runs' logs: fqw = 0 (D11 (5)); ww = the number of wrapping steps, i.e. of F lines (N-9: the
#       premise - every end-of-field close in a step yields an F line - is asserted, not assumed: ww equals the F lines); rcm (the worker's
#       largest per-replay CPU time) at most 100 us, else a FINDING (D10.6's reading rule) - the script then fails;
#   (c) the exporter-level /KBRST case of T-RESET (a): Workbench 1.3, 120 fields, R0522's t7b_script.txt (all eleven event kinds, a key
#       reset at field 30) - the serial and the cores runs' four outputs cmp-identical.
# The cores runs use the host deadline rule of D10.6 (the worker's CPU-time clock, Delta_h 1 s, Delta_lock_h 100 ms) and the 60 s progress
# watchdog; its verdicts are D10.6 (d)'s: exit 3 FAIL or harness FAIL (the script fails); exit 4 INVALID - the run is repeated with the
# load recorded, at most three attempts, a second INVALID on a quiet host is a harness FAIL, and three INVALID end the script INVALID
# (exit 4), never a pass. A missing ROM, diskette or exporter FAILS the script. The two cores runs of a title run on separate CPU pairs.
# Usage: bash oracle_cores.sh <build-dir> <work-dir>      exit 0 iff everything holds (5: everything holds but an rcm finding)
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
SCRIPT="$ROOT/releases/R0522_Board_Hash/tests/host/t7b_script.txt"
rc=0; finding=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
for x in refexport refexport_new refexport_cores oracle; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
for t in state_of_the_art capricorn_one workbench_13; do [ -f "$(adf_of "$t")" ] || { echo "  [FAIL] the diskette is missing: $(adf_of "$t")"; exit 1; }; done
[ -f "$SCRIPT" ] || { echo "  [FAIL] $SCRIPT is missing"; exit 1; }
echo "=== R0541 the Oracle on the cores schedule (build $B; ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place) ==="
echo "  refexport_cores sha256 $(sha256sum "$B/refexport_cores" | cut -c1-16)...; refexport_new $(sha256sum "$B/refexport_new" | cut -c1-16)...; host load $(cut -d' ' -f1-3 /proc/loadavg)"
cd "$ROOT" || exit 2
# job <exe> <tag> <title> [extra...]
job() {
    local X="$1" tag="$2" t="$3"; shift 3
    "$B/$X" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --stages "golden/$t/stages.txt" --title "$t" --commit scratch \
        --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" "$@" > /dev/null 2> "$W/$tag.$t.err"
    echo $? > "$W/$tag.$t.rc"
}
# cores_job <cpus> <tag> <title> <seed>: the D10.6 (d) (7) repeat rule around one cores run
cores_job() {
    local cpus="$1" tag="$2" t="$3" seed="$4" a r inv=0
    for a in 1 2 3; do
        taskset -c "$cpus" "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --stages "golden/$t/stages.txt" --title "$t" --commit scratch \
            --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" --barriers "$W/$tag.$t.bar" --barrier-groups --cores-delay-seed "$seed" \
            > /dev/null 2> "$W/$tag.$t.err"
        r=$?
        if [ "$r" -ne 4 ]; then echo "$r" > "$W/$tag.$t.rc"; return; fi
        inv=$((inv + 1)); echo "attempt $a INVALID, load $(cut -d' ' -f1 /proc/loadavg)" >> "$W/$tag.$t.attempts"
        if awk -v l="$(cut -d' ' -f1 /proc/loadavg)" -v n="$(nproc)" 'BEGIN { exit !(l < n / 2) }' && [ "$inv" -ge 2 ]; then echo 3 > "$W/$tag.$t.rc"; echo "a second INVALID on a quiet host: harness FAIL" >> "$W/$tag.$t.attempts"; return; fi
    done
    echo 4 > "$W/$tag.$t.rc"
}
export -f job adf_of n_of; export B ROM F W
TITLES="state_of_the_art capricorn_one workbench_13"
# the Reference and the serial runs, three at a time; then the cores runs, two at a time on separate CPU pairs
for t in $TITLES; do echo "refexport ref $t"; echo "refexport_new ser $t --barriers $W/ser.$t.bar --barrier-groups"; done | xargs -P3 -L1 bash -c 'job "$0" "$1" "$2" ${3:+"$3"} ${4:+"$4"} ${5:+"$5"}'
for t in $TITLES; do
    cores_job 0,1 c1 "$t" 1 &
    cores_job 2,3 c2 "$t" 2 &
    wait
done
for t in $TITLES; do
    echo "--- $t ($(n_of "$t") fields)"
    for tag in ref ser c1 c2; do
        r=$(cat "$W/$tag.$t.rc" 2>/dev/null || echo 9)
        if [ "$r" != 0 ]; then
            if [ "$r" = 4 ]; then echo "  [INVALID] $tag: three INVALID attempts (D10.6 (d) (7)) - the result is INVALID, never a pass"; [ "$rc" = 0 ] && rc=4; else bad "$tag exited $r: $(tail -2 "$W/$tag.$t.err" | tr '\n' ' ')"; fi
        fi
    done
    for k in manifest rows audio bar; do
        if cmp -s "$W/ser.$t.$k" "$W/c1.$t.$k"; then r=SAME; else r=DIFFERENT; rc=1; fi
        printf '  %-9s %s  serial %s  cores %s\n' "$k" "$r" "$(sha256sum < "$W/ser.$t.$k" | cut -c1-16)" "$(sha256sum < "$W/c1.$t.$k" | cut -c1-16)"
    done
    grep '^F ' "golden/$t/manifest.txt" > "$W/golden.$t.F"; grep '^F ' "$W/ser.$t.manifest" > "$W/ser.$t.F"; grep '^F ' "$W/c1.$t.manifest" > "$W/c1.$t.F"
    nf=$(wc -l < "$W/golden.$t.F"); odd=$(awk '$6 != 312 && $6 != 313' "$W/golden.$t.F" | wc -l)
    if cmp -s "$W/golden.$t.F" "$W/ser.$t.F" && cmp -s "$W/golden.$t.F" "$W/c1.$t.F"; then ok "(2) the serial and the cores runs' $nf F lines equal golden/$t/manifest.txt's line by line ($odd of them with frame_lines not 312 or 313)"
    else bad "(2) F lines differ from the golden (serial: $(cmp -s "$W/golden.$t.F" "$W/ser.$t.F" && echo same || echo differs), cores: $(cmp -s "$W/golden.$t.F" "$W/c1.$t.F" && echo same || echo differs))"; fi
    v=$("$B/oracle" barriers --a "$W/ser.$t.bar" --b "$W/c1.$t.bar" 2>&1 | tail -1)
    case "$v" in *"PASS identical"*) ok "(3) oracle barriers serial against cores: $v" ;; *) bad "(3) oracle barriers: $v" ;; esac
    v=$("$B/oracle" frames --ref "$W/ref.$t.rows" --new "$W/c1.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle frames, the cores run against the Frozen Reference: $v" ;; *) bad "(4) oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/ref.$t.audio" --new "$W/c1.$t.audio" --manifest "$W/ref.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle audio, the cores run against the Frozen Reference: $v" ;; *) bad "(4) oracle audio: $v" ;; esac
    v=$("$B/oracle" barriers --a "$W/c1.$t.bar" --b "$W/c2.$t.bar" 2>&1 | tail -1)
    case "$v" in *"PASS identical"*) ok "(5) two cores runs (--cores-delay-seed 1 and 2) identical at every barrier: $v" ;; *) bad "(5) the two cores runs: $v" ;; esac
    for tag in c1 c2; do
        fqw=$(sed -n 's/^cores: .* fqw \([0-9]*\) .*/\1/p' "$W/$tag.$t.err"); ww=$(sed -n 's/^cores: .* ww \([0-9]*\) .*/\1/p' "$W/$tag.$t.err")
        rcm=$(sed -n 's/^rx_cores: stopped; .* rcm \([0-9]*\) ns.*/\1/p' "$W/$tag.$t.err"); dl=$(sed -n 's/^rx_cores: stopped; .* delays \([0-9]*\) (max \([0-9]*\) ns).*/\1 (max \2 ns)/p' "$W/$tag.$t.err")
        echo "  $tag: $(grep '^cores: ' "$W/$tag.$t.err")"
        echo "  $tag: $(grep '^rx_cores: stopped' "$W/$tag.$t.err")"
        [ "${fqw:-x}" = 0 ] && ok "(6) $tag: fqw = 0 (D11 (5))" || bad "(6) $tag: fqw = ${fqw:-?}"
        [ "${ww:-x}" = "$nf" ] && ok "(6) $tag: ww = $ww = the number of F lines (N-9's premise holds: every end-of-field close yields an F line)" || bad "(6) $tag: ww = ${ww:-?} against $nf F lines"
        if [ -n "${rcm:-}" ] && [ "$rcm" -le 100000 ]; then ok "(6) $tag: rcm = $rcm ns, at most 100 us (D10.6); delays $dl"
        else echo "  [FINDING] (6) $tag: rcm = ${rcm:-?} ns, above 100 us (D10.6's reading rule); delays $dl"; finding=1; fi
        [ -f "$W/$tag.$t.attempts" ] && sed 's/^/    /' "$W/$tag.$t.attempts"
    done
done
# (c) the /KBRST script case
echo "--- (c) Workbench 1.3, 120 fields, $SCRIPT"
"$B/refexport_new" --rom "$ROM" --adf "$(adf_of workbench_13)" --fields 120 --script "$SCRIPT" --title kbrst --commit scratch --out "$W/kser.manifest" \
    --rows "$W/kser.rows" --audio "$W/kser.audio" --barriers "$W/kser.bar" --barrier-groups > /dev/null 2> "$W/kser.err"; r1=$?
taskset -c 0,1 "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of workbench_13)" --fields 120 --script "$SCRIPT" --title kbrst --commit scratch --out "$W/kcor.manifest" \
    --rows "$W/kcor.rows" --audio "$W/kcor.audio" --barriers "$W/kcor.bar" --barrier-groups --cores-delay-seed 3 > /dev/null 2> "$W/kcor.err"; r2=$?
[ "$r1" = 0 ] && [ "$r2" = 0 ] || bad "(c) the exporters exited $r1 / $r2"
grep -q "applied" "$W/kser.manifest" && grep -q "^E " "$W/kser.manifest" || bad "(c) the script's events were not applied"
for k in manifest rows audio bar; do
    if cmp -s "$W/kser.$k" "$W/kcor.$k"; then ok "(c) $k SAME ($(sha256sum < "$W/kcor.$k" | cut -c1-16)...)"; else bad "(c) $k DIFFERENT"; fi
done
echo "  (c) cores: $(grep '^cores: ' "$W/kcor.err")"
# exit: 0 everything holds; 1 a failure; 4 INVALID (the watchdog's repeats exhausted); 5 everything else holds but an rcm FINDING was read
# (D10.6: a finding is reported, not a pass - kept apart from an epsilon failure so the record says which it is)
if [ "$rc" = 0 ] && [ "$finding" = 1 ]; then rc=5; fi
case $rc in 0) echo "ORACLE ON THE CORES SCHEDULE: PASS (epsilon = 0 on the three titles)";; 4) echo "ORACLE ON THE CORES SCHEDULE: INVALID";;
            5) echo "ORACLE ON THE CORES SCHEDULE: epsilon = 0 on the three titles, every check holds, and an rcm FINDING (D10.6) - reported";; *) echo "ORACLE ON THE CORES SCHEDULE: FAIL";; esac
exit $rc
