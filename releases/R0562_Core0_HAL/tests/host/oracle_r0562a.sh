#!/usr/bin/env bash
#
# oracle_r0562a.sh - R0562 proposal A, THE PROOFS ON THE MACHINE (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"; his R0545 Q6 of
# 2026-11-07: the Oracle at epsilon = 0 and the whole-machine hash at every line are mandatory; his R0562 Q3 a). The form is R0559's oracle_r0559.sh (read, then adapted: the same four
# titles, the same stages, the comparison of the candidate against the UNCHANGED machine byte for byte, the cores schedule's prefix rule, one title at a time on disk).
# refexport_new, refexport and refexport_cores ATTACH A LINE (refexport.c: am_line_attach), so every arm below runs the attached path; THE NO-LINE PATH is proved by the reader set
# (R15 (f), the structure rules) and by test_digest_skip's differential, not by this script (the draft's "The limit of the Oracle's evidence"). For each title (State of the Art 12,800
# fields, Capricorn One 12,000, Workbench 1.3 6,000, Spooky Town 18,500; the ROM and the diskettes read in place, --commit scratch):
#   (1) the serial candidate (refexport_new) against the serial UNCHANGED machine: manifest, rows, raw audio and the barrier stream with groups (the whole-machine hash at every
#       line) byte-identical (cmp), and oracle barriers PASS identical;
#   (2) the candidate's F lines equal golden/<title>/manifest.txt's (the three acceptance titles; Spooky Town has no golden);
#   (3) oracle frames and oracle audio, the candidate against the Frozen Reference's run: VERDICT PASS (Spooky Town's Reference run is made without a stages file);
#   (4) the cores schedule (refexport_cores) at each delay seed named: the serial candidate's barrier file (with groups), rows and raw audio byte-equal prefixes of the cores run's;
#       the F and END lines equal; ww = 0 and mw = 0 (R0555 D10.3).
# Every artefact's sha256 is printed; the large files are deleted after each title.
# Usage: bash oracle_r0562a.sh <unchanged-build> <unchanged-src> <candidate-build> <work-dir> "<seeds>" [titles...]
#   e.g. bash oracle_r0562a.sh b0 s0 b1 w "1 2" state_of_the_art capricorn_one workbench_13 spooky
set -u
UB="$(cd "${1:?unchanged build}" && pwd)"; US="$(cd "${2:?unchanged source}" && pwd)"; B="$(cd "${3:?candidate build}" && pwd)"
W="${4:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"; SEEDS="${5:?delay seeds}"; shift 5
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
TITLES="${*:-state_of_the_art capricorn_one workbench_13 spooky}"
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
stages_of() { [ "$1" = spooky ] && return; echo "--stages golden/$1/stages.txt"; }
prefix() { local na nb; na=$(stat -c %s "$1"); nb=$(stat -c %s "$2"); [ "$nb" -ge "$na" ] && cmp -s -n "$na" "$1" "$2"; }
sh16() { sha256sum < "$1" | cut -c1-16; }
for x in refexport refexport_new refexport_cores oracle; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -x "$UB/refexport_new" ] || { echo "  [FAIL] $UB/refexport_new is missing"; exit 1; }
echo "=== R0562 A oracle (candidate $B: refexport_new $(sha256sum "$B/refexport_new" | cut -c1-16)..., refexport_cores $(sha256sum "$B/refexport_cores" | cut -c1-16)...;"
echo "    unchanged $UB: refexport_new $(sha256sum "$UB/refexport_new" | cut -c1-16)...; ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place; seeds: $SEEDS) ==="
job() {   # job <dir-to-run-in> <exe> <tag> <title> [extra...]
    local D="$1" X="$2" tag="$3" t="$4"; shift 4
    # shellcheck disable=SC2046
    ( cd "$D" && "$X" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" $(stages_of "$t") --title "$t" --commit scratch \
        --out "$W/$tag.$t.manifest" --rows "$W/$tag.$t.rows" --audio "$W/$tag.$t.audio" "$@" > /dev/null 2> "$W/$tag.$t.err" ); echo $? > "$W/$tag.$t.rc"
}
cores_job() {   # cores_job <cpus> <title> <seed>: R0541's repeat rule (exit 4 is the watchdog's INVALID: repeated up to three times, never a pass)
    local cpus="$1" t="$2" s="$3" a r
    for a in 1 2 3; do
        # shellcheck disable=SC2046
        ( cd "$ROOT" && taskset -c "$cpus" "$B/refexport_cores" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" $(stages_of "$t") --title "$t" --commit scratch \
            --out "$W/c$s.$t.manifest" --rows "$W/c$s.$t.rows" --audio "$W/c$s.$t.audio" --barriers "$W/c$s.$t.bar" --barrier-groups --cores-delay-seed "$s" \
            > /dev/null 2> "$W/c$s.$t.err" ); r=$?
        if [ "$r" -ne 4 ]; then echo "$r" > "$W/c$s.$t.rc"; return; fi
        echo "  seed $s attempt $a INVALID (the watchdog), load $(cut -d' ' -f1 /proc/loadavg)" >> "$W/c$s.$t.attempts"
    done
    echo 4 > "$W/c$s.$t.rc"
}
for t in $TITLES; do
    echo "--- $t ($(n_of "$t") fields)"
    if [ "$t" = spooky ]; then
        ( cd "$ROOT" && "$B/refexport" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(n_of "$t")" --title "$t" --commit scratch \
            --out "$W/ref.$t.manifest" --rows "$W/ref.$t.rows" --audio "$W/ref.$t.audio" > /dev/null 2> "$W/ref.$t.err" ); echo $? > "$W/ref.$t.rc" &
    else
        job "$ROOT" "$B/refexport" ref "$t" &
    fi
    job "$US" "$UB/refexport_new" base "$t" --barriers "$W/base.$t.bar" --barrier-groups &
    job "$ROOT" "$B/refexport_new" ser "$t" --barriers "$W/ser.$t.bar" --barrier-groups &
    wait
    for tag in ref base ser; do r=$(cat "$W/$tag.$t.rc" 2>/dev/null || echo 9); [ "$r" = 0 ] || bad "$tag exited $r: $(tail -2 "$W/$tag.$t.err" | tr '\n' ' ')"; done
    # (1)
    for k in manifest rows audio bar; do
        a="$W/base.$t.$k"; b="$W/ser.$t.$k"
        if cmp -s "$a" "$b"; then ok "(1) $k: the candidate's is byte-identical to the unchanged machine's ($(stat -c %s "$b") bytes, sha256 $(sh16 "$b")...)"
        else bad "(1) $k: the candidate's differs from the unchanged machine's: $(cmp "$a" "$b" 2>&1 | head -1)"; fi
    done
    v=$("$B/oracle" barriers --a "$W/base.$t.bar" --b "$W/ser.$t.bar" 2>&1 | tail -1)
    case "$v" in *PASS*) ok "(1) oracle barriers, the candidate against the unchanged machine: $v" ;; *) bad "(1) oracle barriers: $v" ;; esac
    rm -f "$W/base.$t.rows" "$W/base.$t.audio" "$W/base.$t.bar"
    # (2)
    grep '^F ' "$W/ser.$t.manifest" > "$W/ser.$t.F"; grep -E '^(S|END) ' "$W/ser.$t.manifest" > "$W/ser.$t.SE"
    if [ "$t" != spooky ]; then
        if cmp -s <(grep '^F ' "$ROOT/golden/$t/manifest.txt") "$W/ser.$t.F"; then ok "(2) the candidate's $(wc -l < "$W/ser.$t.F") F lines equal golden/$t/manifest.txt's"
        else bad "(2) the candidate's F lines differ from golden/$t/manifest.txt's"; fi
        if cmp -s <(grep -E '^(S|END) ' "$ROOT/golden/$t/manifest.txt") "$W/ser.$t.SE"; then ok "(2) the S lines and the END line equal the golden's ($(tail -1 "$W/ser.$t.SE"))"; else bad "(2) the S or END lines differ from the golden"; fi
    else
        echo "  (2) Spooky Town has no golden manifest; $(wc -l < "$W/ser.$t.F") F lines, $(tail -1 "$W/ser.$t.SE")"
    fi
    # (3)
    v=$("$B/oracle" frames --ref "$W/ref.$t.rows" --new "$W/ser.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(3) oracle frames, the candidate against the Frozen Reference: $v" ;; *) bad "(3) oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/ref.$t.audio" --new "$W/ser.$t.audio" --manifest "$W/ref.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(3) oracle audio, the candidate against the Frozen Reference: $v" ;; *) bad "(3) oracle audio: $v" ;; esac
    rm -f "$W/ref.$t.rows" "$W/ref.$t.audio"
    # (4)
    set -- $SEEDS
    while [ $# -gt 0 ]; do
        s1="$1"; s2="${2:-}"; shift; [ -n "$s2" ] && shift
        cores_job 0,1 "$t" "$s1" &
        [ -n "$s2" ] && cores_job 2,3 "$t" "$s2" &
        wait
        for s in $s1 $s2; do
            r=$(cat "$W/c$s.$t.rc" 2>/dev/null || echo 9)
            [ -f "$W/c$s.$t.attempts" ] && cat "$W/c$s.$t.attempts"
            if [ "$r" != 0 ]; then bad "(4) the cores run, seed $s, exited $r: $(tail -2 "$W/c$s.$t.err" | tr '\n' ' ')"; continue; fi
            for k in bar rows audio; do
                if prefix "$W/ser.$t.$k" "$W/c$s.$t.$k"; then ok "(4) seed $s, $k: the serial candidate's $(stat -c %s "$W/ser.$t.$k") bytes are a byte-equal prefix of the cores run's $(stat -c %s "$W/c$s.$t.$k")"
                else bad "(4) seed $s, $k: the serial candidate's is not a prefix of the cores run's"; fi
            done
            grep '^F ' "$W/c$s.$t.manifest" > "$W/c$s.$t.F"; grep -E '^(S|END) ' "$W/c$s.$t.manifest" > "$W/c$s.$t.SE"
            if cmp -s "$W/ser.$t.F" "$W/c$s.$t.F" && cmp -s "$W/ser.$t.SE" "$W/c$s.$t.SE"; then ok "(4) seed $s: the F, S and END lines equal the serial candidate's"; else bad "(4) seed $s: the F, S or END lines differ"; fi
            e="$W/c$s.$t.err"; ww=$(sed -n 's/^cores: .* ww \([0-9]*\) .*/\1/p' "$e"); mw=$(sed -n 's/^cores: .* mw \([0-9]*\) .*/\1/p' "$e")
            echo "  seed $s: $(grep '^cores: ' "$e")"
            [ "${ww:-x}" = 0 ] && [ "${mw:-x}" = 0 ] && ok "(4) seed $s: ww = 0, mw = 0" || bad "(4) seed $s: ww = ${ww:-?}, mw = ${mw:-?}"
            rm -f "$W/c$s.$t.bar" "$W/c$s.$t.rows" "$W/c$s.$t.audio"
        done
    done
    rm -f "$W/ser.$t.bar" "$W/ser.$t.rows" "$W/ser.$t.audio"
done
[ "$rc" = 0 ] && echo "R0562 A oracle: PASS (epsilon = 0, byte-identical to the unchanged machine: $TITLES; cores seeds $SEEDS)" || echo "R0562 A oracle: FAIL"
exit $rc
