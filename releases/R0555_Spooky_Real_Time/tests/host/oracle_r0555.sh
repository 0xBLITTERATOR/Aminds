#!/usr/bin/env bash
#
# R0555 (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D10, D11, RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a,
# Q4 a, Q5 a, Q6 a") - THE ORACLE ON THE CORES SCHEDULE UNDER DENISE BEHIND BY THE QUEUE. R0541's oracle_cores.sh and R0553's
# oracle_spooky_r0553.sh (read, not copied), adapted only where ADR-0085 D10 says the checks change. From ONE build directory: refexport
# (the Frozen Reference), refexport_new (the serial schedule) and refexport_cores (the cores schedule, the shipped configuration's code),
# for State of the Art (12,800 fields), Capricorn One (12,000), Workbench 1.3 (6,000) and Spooky Town (18,500), the ROM and the
# diskettes read IN PLACE, --rows --audio --barriers --barrier-groups --commit scratch:
#   (1) D10.1: the cores run's barrier file at least as long as the serial run's and byte-equal on the serial run's length; the two cores
#       runs (--cores-delay-seed 1 and 2) byte-equal on their common length;
#   (2) D10.2: every F line of the serial and the cores runs equal to golden/<title>/manifest.txt's (the three titles); the cores F lines
#       equal the serial run's (Spooky Town); the S lines and the END line equal; the serial run's E lines a prefix of the cores run's; the
#       serial run's rows file and raw audio a prefix of the cores run's. An F-line or END difference is a FAIL, never excused;
#   (4) frames and audio of the cores run against the Frozen Reference's run at epsilon = 0 (VERDICT PASS);
#   (6) D10.3: ww = 0; mw = 0 (no title of the set reads CLXDAT); inline_drains = 0; row_peak <= 857 and smp_peak <= 3,428 (D4.7); fqw
#       printed, informational on the host; rcm at most 100 us, else a FINDING (a host measure);
#   (c) the /KBRST case: Workbench 1.3, 120 fields, R0522's t7b_script.txt - F, S and END lines equal, the serial E lines a prefix of the
#       cores ones, rows, audio and barriers the serial run's as a prefix;
#   (E) T-EXP-EV (D6.1): the three titles, 400 fields, t7b_script.txt - refexport_new's E lines (field and line columns) equal the Frozen
#       Reference exporter's (ev_field = s->field at every event), and the cores run's E lines have the serial run's as a prefix.
# Exit 0 iff everything holds; 4 INVALID (the watchdog's repeats exhausted); 5 every check holds and an rcm FINDING was read.
# Usage: bash oracle_r0555.sh <build-dir> <work-dir> [titles...]   (default: state_of_the_art capricorn_one workbench_13 spooky)
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"; shift 2
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
SCRIPT="$ROOT/releases/R0522_Board_Hash/tests/host/t7b_script.txt"
TITLES="${*:-state_of_the_art capricorn_one workbench_13 spooky}"
rc=0; finding=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
stages_of() { [ "$1" = spooky ] && return; echo "--stages golden/$1/stages.txt"; }
prefix() {   # prefix <a> <b>: a is a prefix of b (byte-equal on a's length, b at least as long)
    local na nb; na=$(stat -c %s "$1"); nb=$(stat -c %s "$2"); [ "$nb" -ge "$na" ] && cmp -s -n "$na" "$1" "$2"
}
for x in refexport refexport_new refexport_cores oracle; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
for t in $TITLES; do [ -f "$(adf_of "$t")" ] || { echo "  [FAIL] the diskette is missing: $(adf_of "$t")"; exit 1; }; done
[ -f "$SCRIPT" ] || { echo "  [FAIL] $SCRIPT is missing"; exit 1; }
echo "=== R0555 the Oracle under ADR-0085 (build $B; ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place) ==="
echo "  refexport_cores sha256 $(sha256sum "$B/refexport_cores" | cut -c1-16)...; refexport_new $(sha256sum "$B/refexport_new" | cut -c1-16)...; refexport $(sha256sum "$B/refexport" | cut -c1-16)...; host load $(cut -d' ' -f1-3 /proc/loadavg)"
cd "$ROOT" || exit 2
job() {   # job <exe> <tag> <title> [extra...]
    local X="$1" tag="$2" t="$3"; shift 3
    # shellcheck disable=SC2046
    "$B/$X" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" $(stages_of "$t") --title "$t" --commit scratch \
        --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" "$@" > /dev/null 2> "$W/$tag.$t.err"
    echo $? > "$W/$tag.$t.rc"
}
cores_job() {   # cores_job <cpus> <tag> <title> <seed>: R0541's repeat rule (D10.6 (d) (7)) around one cores run
    local cpus="$1" tag="$2" t="$3" seed="$4" a r inv=0
    for a in 1 2 3; do
        # shellcheck disable=SC2046
        taskset -c "$cpus" "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" $(stages_of "$t") --title "$t" --commit scratch \
            --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" --barriers "$W/$tag.$t.bar" --barrier-groups --cores-delay-seed "$seed" \
            > /dev/null 2> "$W/$tag.$t.err"
        r=$?
        if [ "$r" -ne 4 ]; then echo "$r" > "$W/$tag.$t.rc"; return; fi
        inv=$((inv + 1)); echo "attempt $a INVALID, load $(cut -d' ' -f1 /proc/loadavg)" >> "$W/$tag.$t.attempts"
        if awk -v l="$(cut -d' ' -f1 /proc/loadavg)" -v n="$(nproc)" 'BEGIN { exit !(l < n / 2) }' && [ "$inv" -ge 2 ]; then echo 3 > "$W/$tag.$t.rc"; echo "a second INVALID on a quiet host: harness FAIL" >> "$W/$tag.$t.attempts"; return; fi
    done
    echo 4 > "$W/$tag.$t.rc"
}
for t in $TITLES; do
    job refexport ref "$t" &
    job refexport_new ser "$t" --barriers "$W/ser.$t.bar" --barrier-groups &
    wait
    cores_job 0,1 c1 "$t" 1 &
    cores_job 2,3 c2 "$t" 2 &
    wait
    echo "--- $t ($(n_of "$t") fields)"
    for tag in ref ser c1 c2; do
        r=$(cat "$W/$tag.$t.rc" 2>/dev/null || echo 9)
        if [ "$r" != 0 ]; then
            if [ "$r" = 4 ]; then echo "  [INVALID] $tag: three INVALID attempts - the result is INVALID, never a pass"; [ "$rc" = 0 ] && rc=4; else bad "$tag exited $r: $(tail -2 "$W/$tag.$t.err" | tr '\n' ' ')"; fi
        fi
    done
    for k in manifest rows audio bar; do printf '  %-9s serial %s  cores %s %s\n' "$k" "$(sha256sum < "$W/ser.$t.$k" | cut -c1-16)" "$(sha256sum < "$W/c1.$t.$k" | cut -c1-16)" "$(stat -c %s "$W/ser.$t.$k")/$(stat -c %s "$W/c1.$t.$k") bytes"; done
    # (1)
    if prefix "$W/ser.$t.bar" "$W/c1.$t.bar"; then ok "(1) barriers: the cores run's $(( ($(stat -c %s "$W/c1.$t.bar") - 32) / 88 )) records hold the serial run's $(( ($(stat -c %s "$W/ser.$t.bar") - 32) / 88 )) as a byte-equal prefix (D10.1)"
    else bad "(1) barriers: the serial run's stream is not a prefix of the cores run's"; fi
    s1=$(stat -c %s "$W/c1.$t.bar"); s2=$(stat -c %s "$W/c2.$t.bar"); m=$(( s1 < s2 ? s1 : s2 ))
    if cmp -s -n "$m" "$W/c1.$t.bar" "$W/c2.$t.bar"; then ok "(1) two cores runs (seeds 1 and 2) byte-equal on their common $(( (m - 32) / 88 )) records"; else bad "(1) the two cores runs differ on their common length"; fi
    # (2)
    for tag in ser c1 c2; do grep '^F ' "$W/$tag.$t.manifest" > "$W/$tag.$t.F"; grep '^E ' "$W/$tag.$t.manifest" > "$W/$tag.$t.E" || true; grep -E '^(S|END) ' "$W/$tag.$t.manifest" > "$W/$tag.$t.SE"; done
    nf=$(wc -l < "$W/ser.$t.F")
    if [ "$t" != spooky ]; then
        grep '^F ' "golden/$t/manifest.txt" > "$W/golden.$t.F"; grep -E '^(S|END) ' "golden/$t/manifest.txt" > "$W/golden.$t.SE"
        odd=$(awk '$6 != 312 && $6 != 313' "$W/golden.$t.F" | wc -l)
        if cmp -s "$W/golden.$t.F" "$W/ser.$t.F" && cmp -s "$W/golden.$t.F" "$W/c1.$t.F" && cmp -s "$W/golden.$t.F" "$W/c2.$t.F"; then ok "(2) the serial and both cores runs' $nf F lines equal golden/$t/manifest.txt's line by line ($odd of them with frame_lines not 312 or 313)"
        else bad "(2) F lines differ from the golden (serial: $(cmp -s "$W/golden.$t.F" "$W/ser.$t.F" && echo same || echo differs), c1: $(cmp -s "$W/golden.$t.F" "$W/c1.$t.F" && echo same || echo differs), c2: $(cmp -s "$W/golden.$t.F" "$W/c2.$t.F" && echo same || echo differs))"; fi
        if cmp -s "$W/golden.$t.SE" "$W/ser.$t.SE" && cmp -s "$W/golden.$t.SE" "$W/c1.$t.SE"; then ok "(2) the S lines and the END line equal the golden's ($(tail -1 "$W/c1.$t.SE"))"; else bad "(2) the S or END lines differ from the golden"; fi
    else
        if cmp -s "$W/ser.$t.F" "$W/c1.$t.F" && cmp -s "$W/ser.$t.F" "$W/c2.$t.F"; then ok "(2) both cores runs' $nf F lines equal the serial run's line by line"; else bad "(2) the cores F lines differ from the serial run's"; fi
        if cmp -s "$W/ser.$t.SE" "$W/c1.$t.SE"; then ok "(2) the END line equal ($(tail -1 "$W/c1.$t.SE"))"; else bad "(2) the END line differs"; fi
    fi
    if prefix "$W/ser.$t.E" "$W/c1.$t.E"; then ok "(2) the serial run's $(wc -l < "$W/ser.$t.E") E lines a prefix of the cores run's $(wc -l < "$W/c1.$t.E")"; else bad "(2) the E lines: the serial run's are not a prefix of the cores run's"; fi
    for k in rows audio; do if prefix "$W/ser.$t.$k" "$W/c1.$t.$k"; then ok "(2) $k: the serial run's a prefix of the cores run's ($(stat -c %s "$W/ser.$t.$k") of $(stat -c %s "$W/c1.$t.$k") bytes)"; else bad "(2) $k: the serial run's are not a prefix of the cores run's"; fi; done
    # (4)
    v=$("$B/oracle" frames --ref "$W/ref.$t.rows" --new "$W/c1.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle frames, the cores run against the Frozen Reference: $v" ;; *) bad "(4) oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/ref.$t.audio" --new "$W/c1.$t.audio" --manifest "$W/ref.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(4) oracle audio, the cores run against the Frozen Reference: $v" ;; *) bad "(4) oracle audio: $v" ;; esac
    # (6)
    for tag in c1 c2; do
        e="$W/$tag.$t.err"
        fqw=$(sed -n 's/^cores: .* fqw \([0-9]*\) .*/\1/p' "$e"); ww=$(sed -n 's/^cores: .* ww \([0-9]*\) .*/\1/p' "$e"); mw=$(sed -n 's/^cores: .* mw \([0-9]*\) .*/\1/p' "$e")
        inl=$(sed -n 's/^r0555: inline_drains \([0-9]*\) .*/\1/p' "$e"); rp=$(sed -n 's/^r0555: .* row_peak \([0-9]*\) .*/\1/p' "$e"); sp=$(sed -n 's/^r0555: .* smp_peak \([0-9]*\) .*/\1/p' "$e")
        rcm=$(sed -n 's/^rx_cores: stopped; .* rcm \([0-9]*\) ns.*/\1/p' "$e")
        echo "  $tag: $(grep '^cores: ' "$e")"; echo "  $tag: $(grep '^r0555: ' "$e")"; echo "  $tag: $(grep '^rx_cores: stopped' "$e")"
        echo "  $tag: fqw = ${fqw:-?} (informational on the host, D10.3)"
        [ "${ww:-x}" = 0 ] && ok "(6) $tag: ww = 0 (D3.3)" || bad "(6) $tag: ww = ${ww:-?}"
        [ "${mw:-x}" = 0 ] && ok "(6) $tag: mw = 0 (no CLXDAT read on this title)" || bad "(6) $tag: mw = ${mw:-?}"
        [ "${inl:-x}" = 0 ] && ok "(6) $tag: inline_drains = 0 (R-EXP-INLINE unreachable, D4.7)" || bad "(6) $tag: inline_drains = ${inl:-?} - a cores run with an inline drain is invalid and returned to Francesco (D4.7)"
        if [ -n "${rp:-}" ] && [ "$rp" -le 857 ] && [ -n "${sp:-}" ] && [ "$sp" -le 3428 ]; then ok "(6) $tag: row_peak $rp <= 857, smp_peak $sp <= 3,428 (D4.7)"; else bad "(6) $tag: row_peak ${rp:-?}, smp_peak ${sp:-?} against 857 and 3,428 - a bound of D4.7 exceeded: STOP"; fi
        if [ -n "${rcm:-}" ] && [ "$rcm" -le 100000 ]; then ok "(6) $tag: rcm = $rcm ns"; else echo "  [FINDING] (6) $tag: rcm = ${rcm:-?} ns, above 100 us (a host measure)"; finding=1; fi
        [ -f "$W/$tag.$t.attempts" ] && sed 's/^/    /' "$W/$tag.$t.attempts"
    done
done
# (c) the /KBRST script case
case " $TITLES " in *" workbench_13 "*)
echo "--- (c) Workbench 1.3, 120 fields, $SCRIPT"
"$B/refexport_new" --rom "$ROM" --adf "$(adf_of workbench_13)" --fields 120 --script "$SCRIPT" --title kbrst --commit scratch --out "$W/kser.manifest" \
    --rows "$W/kser.rows" --audio "$W/kser.audio" --barriers "$W/kser.bar" --barrier-groups > /dev/null 2> "$W/kser.err"; r1=$?
taskset -c 0,1 "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of workbench_13)" --fields 120 --script "$SCRIPT" --title kbrst --commit scratch --out "$W/kcor.manifest" \
    --rows "$W/kcor.rows" --audio "$W/kcor.audio" --barriers "$W/kcor.bar" --barrier-groups --cores-delay-seed 3 > /dev/null 2> "$W/kcor.err"; r2=$?
[ "$r1" = 0 ] && [ "$r2" = 0 ] || bad "(c) the exporters exited $r1 / $r2"
grep -q "applied" "$W/kser.manifest" && grep -q "^E " "$W/kser.manifest" || bad "(c) the script's events were not applied"
for x in kser kcor; do grep -E '^(F|S|END) ' "$W/$x.manifest" > "$W/$x.FSE"; grep '^E ' "$W/$x.manifest" > "$W/$x.E"; done
cmp -s "$W/kser.FSE" "$W/kcor.FSE" && ok "(c) the F, S and END lines equal ($(grep -c '^F ' "$W/kcor.FSE") F lines)" || bad "(c) the F, S or END lines differ"
prefix "$W/kser.E" "$W/kcor.E" && ok "(c) the serial run's $(wc -l < "$W/kser.E") E lines a prefix of the cores run's $(wc -l < "$W/kcor.E")" || bad "(c) the E lines are not a prefix"
for k in rows audio bar; do prefix "$W/kser.$k" "$W/kcor.$k" && ok "(c) $k: the serial run's a prefix of the cores run's" || bad "(c) $k: not a prefix"; done
echo "  (c) cores: $(grep '^cores: ' "$W/kcor.err")"; echo "  (c) $(grep '^r0555: ' "$W/kcor.err")"
;; esac
# (E) T-EXP-EV
echo "--- (E) T-EXP-EV: the three titles, 400 fields, $SCRIPT"
for t in state_of_the_art capricorn_one workbench_13; do
    "$B/refexport" --rom "$ROM" --adf "$(adf_of "$t")" --fields 400 --script "$SCRIPT" --title ev --commit scratch --out "$W/evref.$t.manifest" > /dev/null 2>&1
    "$B/refexport_new" --rom "$ROM" --adf "$(adf_of "$t")" --fields 400 --script "$SCRIPT" --title ev --commit scratch --out "$W/evser.$t.manifest" > /dev/null 2>&1
    taskset -c 0,1 "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of "$t")" --fields 400 --script "$SCRIPT" --title ev --commit scratch --cores-delay-seed 5 --out "$W/evcor.$t.manifest" > /dev/null 2> "$W/evcor.$t.err"
    for x in evref evser evcor; do grep '^E ' "$W/$x.$t.manifest" | awk '{print $1, $2, $3, $5, $6}' > "$W/$x.$t.Ef"; grep '^E ' "$W/$x.$t.manifest" > "$W/$x.$t.E"; done
    ne=$(wc -l < "$W/evser.$t.Ef")
    if [ "$ne" -gt 0 ] && cmp -s "$W/evref.$t.Ef" "$W/evser.$t.Ef"; then ok "(E) $t: refexport_new's $ne E lines carry the Frozen Reference exporter's field and line at every event (ev_field = s->field)"; else bad "(E) $t: the serial E lines' field/line columns differ from the Reference exporter's ($ne lines)"; fi
    if prefix "$W/evser.$t.E" "$W/evcor.$t.E"; then ok "(E) $t: the cores run's E lines have the serial run's as a prefix"; else bad "(E) $t: the cores E lines are not the serial run's continued"; fi
    if cmp -s <(grep -E '^(F|S|END) ' "$W/evser.$t.manifest") <(grep -E '^(F|S|END) ' "$W/evcor.$t.manifest"); then ok "(E) $t: and its F lines equal the serial run's"; else bad "(E) $t: the F lines differ under the script"; fi
done
if [ "$rc" = 0 ] && [ "$finding" = 1 ]; then rc=5; fi
case $rc in 0) echo "ORACLE R0555: PASS (epsilon = 0: $TITLES)";; 4) echo "ORACLE R0555: INVALID";;
            5) echo "ORACLE R0555: epsilon = 0 ($TITLES), every check holds, and an rcm FINDING - reported";; *) echo "ORACLE R0555: FAIL";; esac
exit $rc
