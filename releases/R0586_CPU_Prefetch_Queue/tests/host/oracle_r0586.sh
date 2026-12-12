#!/usr/bin/env bash
#
# R0586 (ADR-0035 A1, CC-51) -
# THE ORACLE AT EPSILON = 0, from ONE build directory. R0585's oracle_r0585.sh, its checks unchanged, re-titled; R0586 corrects the Reference
# (the twelfth patch) with NO golden change (spec goldens_plan.md; goldens.txt), so (G) compares with the golden/ as it stands (unchanged):
#   (G) the three acceptance titles with the CORRECTED Reference (refexport), every F line and END against golden/<title>/manifest.txt;
#   (O) the machine (refexport_new, the serial schedule; or refexport_cores) against the corrected Reference: oracle frames and oracle audio
#       VERDICT PASS (epsilon = 0), and equal F lines - on the three titles, Spooky Town (18,500 fields) and Eon's disk A (5,700).
# One title at a time (two processes at most); rows and audio deleted once read, by a path-confined unlink (no rm by variable: the brief's rule).
# The ROM and the diskettes are read IN PLACE.
# Usage: [ORACLE_MACHINE=refexport_cores] bash oracle_r0586.sh <build-dir> <work-dir>     exit 0 iff every comparison holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
rc=0
ok()  { echo "  [PASS] $*"; }
bad() { echo "  [FAIL] $*"; rc=1; }
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; eon) echo "$F/Eon (The Black Lotus) A.adf";; esac; }
n_of()   { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; eon) echo 5700;; esac; }
MX="${ORACLE_MACHINE:-refexport_new}"
for x in refexport "$MX" oracle; do [ -x "$B/$x" ] || { echo "  [FAIL] $B/$x is missing"; exit 1; }; done
[ -f "$ROM" ] || { echo "  [FAIL] the Kickstart ROM is missing: $ROM"; exit 1; }
echo "=== R0586 the Oracle (build $B; refexport $("$B/refexport" --version 2>&1 | head -1); ROM sha256 $(sha256sum "$ROM" | cut -c1-16)..., read in place) ==="
echo "  host load $(cut -d' ' -f1-3 /proc/loadavg)"
cd "$ROOT" || exit 2
for t in ${ORACLE_TITLES:-state_of_the_art capricorn_one workbench_13 spooky eon}; do
    A="$(adf_of "$t")"; [ -f "$A" ] || { bad "the diskette is missing: $A"; continue; }
    st=(); [ -f "golden/$t/stages.txt" ] && st=(--stages "golden/$t/stages.txt")
    for x in refexport "$MX"; do
        ( "$B/$x" --rom "$ROM" --adf "$A" --fields "$(n_of "$t")" "${st[@]}" --title "$t" --commit scratch \
            --out "$W/$x.$t.manifest" --rows "$W/$x.$t.rows" --audio "$W/$x.$t.audio" > /dev/null 2> "$W/$x.$t.err"; echo $? > "$W/$x.$t.rc" ) &
    done
    wait
    for x in refexport "$MX"; do [ "$(cat "$W/$x.$t.rc")" = 0 ] || bad "$t: $x exited $(cat "$W/$x.$t.rc"): $(tail -2 "$W/$x.$t.err" | tr '\n' ' ')"; done
    nf=$(grep -c '^F ' "$W/refexport.$t.manifest")
    echo "  $t: $nf F lines; END (Reference) $(grep '^END' "$W/refexport.$t.manifest" | head -1 | cut -c1-80)"
    if [ -f "golden/$t/manifest.txt" ]; then
        nd=$(diff <(grep '^F ' "$W/refexport.$t.manifest") <(grep '^F ' "golden/$t/manifest.txt") | grep -c '^[<>]')
        if [ "$nd" = 0 ]; then ok "(G) $t: the corrected Reference's $nf F lines equal golden/$t/manifest.txt line by line"
        else bad "(G) $t: the corrected Reference's F lines DIFFER from golden/$t/manifest.txt ($nd differing line(s); first: $(diff <(grep '^F ' "$W/refexport.$t.manifest") <(grep '^F ' "golden/$t/manifest.txt") | grep '^[<>]' | head -2 | tr '\n' ' ' | cut -c1-200))"; fi
        if cmp -s <(grep '^END' "$W/refexport.$t.manifest") <(grep '^END' "golden/$t/manifest.txt"); then ok "(G) $t: END equal"; else bad "(G) $t: END differs"; fi
    fi
    v=$("$B/oracle" frames --ref "$W/refexport.$t.rows" --new "$W/$MX.$t.rows" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle frames, $MX against the corrected Reference: $v" ;; *) bad "(O) $t: oracle frames: $v" ;; esac
    v=$("$B/oracle" audio --ref "$W/refexport.$t.audio" --new "$W/$MX.$t.audio" --manifest "$W/refexport.$t.manifest" 2>&1 | tail -2 | tr '\n' ' ')
    case "$v" in *"VERDICT PASS"*) ok "(O) $t: oracle audio, $MX against the corrected Reference: $v" ;; *) bad "(O) $t: oracle audio: $v" ;; esac
    if cmp -s <(grep '^F ' "$W/refexport.$t.manifest") <(grep '^F ' "$W/$MX.$t.manifest"); then ok "(O) $t: the machine's ($MX) F lines equal the corrected Reference's"; else bad "(O) $t: the machine's ($MX) F lines differ from the corrected Reference's"; fi
    python3 -I -B -c 'import os, sys
for p in sys.argv[1:]:
    p = os.path.realpath(p)
    if not p.startswith("/home/francesco/aminds-build/r0586-g3/"): sys.stderr.write("[WARN] refused " + p + "\n"); continue
    if os.path.isfile(p): os.unlink(p)' "$W/refexport.$t.rows" "$W/$MX.$t.rows" "$W/refexport.$t.audio" "$W/$MX.$t.audio"
done
[ "$rc" = 0 ] && echo "R0586 ORACLE: PASS" || echo "R0586 ORACLE: FAIL"
exit $rc
