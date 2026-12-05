#!/usr/bin/env bash
#
# R0580 (specs/right_edge.txt RE-11.7, RE-11.8, T-ORACLE; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)") - THE ORACLE AT
# EPSILON = 0, from ONE build directory (R0563's oracle_r0563.sh, re-titled; run AFTER goldens_r0580.sh --write, so that (G) compares with the
# regenerated goldens):
#   (G) the three acceptance titles exported with the corrected Reference (refexport), every F line and END compared with golden/<title>/manifest.txt;
#   (O) the Oracle, the machine (refexport_new, the serial schedule) against the corrected Reference: `oracle frames` and `oracle audio` must print
#       VERDICT PASS (epsilon = 0) on State of the Art, Capricorn One, Workbench 1.3 and Spooky Town (18,500 fields), and the F lines equal;
#   (B) the barrier stream (AMBAR2, --barriers) of the machine on each title cmp-equal to the BASE machine's (the base build's refexport_new, the
#       second argument): Denise is outside the barrier hash (RE-11.7);
#   (S) THE SELFTEST, RE-11.8 (RM-ORACLE): a mutant machine whose window rule closes HSTOP 455 one period late (the match at c = 455 taken in
#       hpos 0's q = 3 instead of q = 2) is built here from a scratch copy of src/machine/am_denise.c and the build's own libraries; on State of the
#       Art (whose DIWSTOP is $C7, HSTOP 455, on 925,541 line ends) `oracle frames` against the corrected Reference must print VERDICT FAIL with
#       the first differing field.
# The cores Oracle (oracle_cores.sh at its committed count) runs in ctest as cores_oracle. One title at a time; rows and audio deleted once read.
# The ROM and the diskettes are read IN PLACE.
# Usage: bash oracle_r0580.sh <build-dir> <base-build-dir> <work-dir>     exit 0 iff every comparison holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; BB="$(cd "${2:?base build dir}" && pwd)"; W="${3:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
for x in refexport refexport_new oracle librefexport_core_new.a libaminds_machine.a; do [ -e "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -x "$BB/refexport_new" ] || { echo "  [FAIL] $BB/refexport_new (the base machine) is missing"; exit 1; }
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
echo "=== R0580 the Oracle (build $B; base $BB; refexport $("$B/refexport" --version 2>&1 | head -1); ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place) ==="
echo "  host load $(cut -d' ' -f1-3 /proc/loadavg)"
# (S)'s mutant machine, built first so that a build failure is seen before the long runs
MD="$W/rm_oracle"; rm -rf "$MD"; mkdir -p "$MD"
python3 -I - "$ROOT/src/machine/am_denise.c" "$MD/am_denise.c" <<'EOF' || { echo "  [FAIL] RM-ORACLE: the mutant text does not apply exactly once"; exit 1; }
import sys
s = open(sys.argv[1]).read()
# [R0580 Gate 3 round 2 (spec revision 5.3, RE-L.5): step 4 now runs once per period PAIR (q = 0 and q = 2), so round 1's one-statement mutant (the
#  match at c = 455 skipped at q = 2, taken at q = 3) would never be taken at q = 3: the window would not close at all. The same mutant, one period
#  late, in the pair form: at hpos 0's q = 2 with c == HSTOP == 455 the clear is held (q = 2 stays in window), q = 3 is forced out, and the
#  flip-flop is cleared after the pair loop, before the next span is computed. Was: the one replacement of "if (c == hstop) {" at 8 spaces.]
E = [('    unsigned koff;\n', '    unsigned koff;\n    unsigned rm_late = 0u;   /* RM-ORACLE */\n'),
     ('            if (c == hstop) {\n                den->den_hdiw = 0u;\n            }\n',
      '            if (c == hstop && hstop == 455u && q == 2u) { rm_late = 1u; } else if (c == hstop) {   /* RM-ORACLE */\n                den->den_hdiw = 0u;\n            }\n'),
     ('            win_pair |= (in_window ? 1u : 0u) << (q >> 1);\n        }\n',
      '            win_pair |= (in_window ? 1u : 0u) << (q >> 1);\n        }\n        if (rm_late) den->den_hdiw = 0u;   /* RM-ORACLE */\n'),
     ('        in_window = (int)((win_pair >> (q >> 1)) & 1u);\n',
      '        in_window = (int)((win_pair >> (q >> 1)) & 1u) && !(rm_late && q == 3u);   /* RM-ORACLE */\n')]
for a, b in E:
    assert s.count(a) == 1, a
    s = s.replace(a, b)
open(sys.argv[2], 'w').write(s)
EOF
gcc -std=c17 -O2 -I "$ROOT/include" -I "$ROOT/tools/refexport" -I "$B/generated/build_identity" -o "$MD/refexport_new_rm" "$ROOT/tools/refexport/refexport_main.c" "$MD/am_denise.c" \
    "$B/librefexport_core_new.a" "$B/libaminds_machine.a" -lm 2> "$MD/cc.log" || { echo "  [FAIL] RM-ORACLE: the mutant machine does not build: $(head -3 "$MD/cc.log")"; exit 1; }
cd "$ROOT" || exit 2
for t in ${ORACLE_TITLES:-state_of_the_art capricorn_one workbench_13 spooky}; do
    A="$(adf_of "$t")"; [ -f "$A" ] || { bad "the diskette is missing: $A"; continue; }
    st=(); [ -f "golden/$t/stages.txt" ] && st=(--stages "golden/$t/stages.txt")
    ( "$B/refexport" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/refexport.$t.manifest" --rows "$W/refexport.$t.rows" --audio "$W/refexport.$t.audio" > /dev/null 2> "$W/refexport.$t.err"; echo $? > "$W/refexport.$t.rc" ) &
    ( "$B/refexport_new" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/refexport_new.$t.manifest" --rows "$W/refexport_new.$t.rows" --audio "$W/refexport_new.$t.audio" --barriers "$W/new.$t.bar" > /dev/null 2> "$W/refexport_new.$t.err"; echo $? > "$W/refexport_new.$t.rc" ) &
    wait
    ( "$BB/refexport_new" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
        --out "$W/base_new.$t.manifest" --barriers "$W/base.$t.bar" > /dev/null 2> "$W/base_new.$t.err"; echo $? > "$W/base_new.$t.rc" ) &
    if [ "$t" = state_of_the_art ]; then
        ( "$MD/refexport_new_rm" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
            --out "$W/rm.$t.manifest" --rows "$W/rm.$t.rows" > /dev/null 2> "$W/rm.$t.err"; echo $? > "$W/rm.$t.rc" ) &
    fi
    wait
    for x in refexport refexport_new base_new; do [ "$(cat "$W/$x.$t.rc")" = 0 ] || bad "$t: $x exited $(cat "$W/$x.$t.rc"): $(tail -2 "$W/$x.$t.err" | tr '\n' ' ')"; done
    nf=$(grep -c '^F ' "$W/refexport.$t.manifest")
    echo "  $t: $nf F lines; END (Reference) $(grep '^END' "$W/refexport.$t.manifest" | head -1 | cut -c1-80)"
    if [ -f "golden/$t/manifest.txt" ]; then
        nd=$(diff <(grep '^F ' "$W/refexport.$t.manifest") <(grep '^F ' "golden/$t/manifest.txt") | grep -c '^[<>]')
        if [ "$nd" = 0 ]; then ok "(G) $t: the corrected Reference's $nf F lines equal golden/$t/manifest.txt line by line"
        else bad "(G) $t: the corrected Reference's F lines DIFFER from golden/$t/manifest.txt ($nd differing line(s))"; fi
        if cmp -s <(grep '^END' "$W/refexport.$t.manifest") <(grep '^END' "golden/$t/manifest.txt"); then ok "(G) $t: END equal"; else bad "(G) $t: END differs"; fi
    fi
    v=$("$B/oracle" frames --ref "$W/refexport.$t.rows" --new "$W/refexport_new.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle frames, machine against the corrected Reference: $v" ;; *) bad "(O) $t: oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/refexport.$t.audio" --new "$W/refexport_new.$t.audio" --manifest "$W/refexport.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle audio, machine against the corrected Reference: $v" ;; *) bad "(O) $t: oracle audio: $v" ;; esac
    if cmp -s <(grep '^F ' "$W/refexport.$t.manifest") <(grep '^F ' "$W/refexport_new.$t.manifest"); then ok "(O) $t: the machine's F lines equal the corrected Reference's"; else bad "(O) $t: the machine's F lines differ from the corrected Reference's"; fi
    if [ -s "$W/new.$t.bar" ] && cmp -s "$W/new.$t.bar" "$W/base.$t.bar"; then ok "(B) $t: the barrier stream (AMBAR2, $(stat -c %s "$W/new.$t.bar") bytes) cmp-equal to the base machine's"
    else bad "(B) $t: the barrier stream differs from the base machine's (or is empty)"; fi
    if [ "$t" = state_of_the_art ]; then
        [ "$(cat "$W/rm.$t.rc")" = 0 ] || bad "(S) the mutant machine exited $(cat "$W/rm.$t.rc")"
        v=$("$B/oracle" frames --ref "$W/refexport.$t.rows" --new "$W/rm.$t.rows" 2>&1 | tail -4 | tr '\n' ' ')
        case "$v" in *"VERDICT FAIL"*) ok "(S) RM-ORACLE (HSTOP 455 closing one period late): oracle frames prints VERDICT FAIL - epsilon = 0 is not vacuous: $(echo "$v" | cut -c1-220)" ;;
                     *) bad "(S) RM-ORACLE survived: oracle frames printed $v" ;; esac
        rm -f "$W/rm.$t.rows"
    fi
    rm -f "$W/refexport.$t.rows" "$W/refexport_new.$t.rows" "$W/refexport.$t.audio" "$W/refexport_new.$t.audio" "$W/new.$t.bar" "$W/base.$t.bar"
done
[ "$rc" = 0 ] && echo "R0580 ORACLE: PASS" || echo "R0580 ORACLE: FAIL"
exit $rc
