#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 8) - EON'S HOST CHECK: the wolf part on time. Builds eon_script_check.c against both trees
# of a build directory (libaminds_machine.a with include/, libaminds_reference.a with reference/include/), runs 5,700 fields of Eon's disk A on
# each, and compares the scene switches (script op 3 at $C05FD4: field, due d2, the music counter $C08764) with the spec's expected rows, and
# the main loop's cadence ($C033A2 reached on every field of 4400-4409). The two trees' outputs must be byte-identical. The ROM and the ADF are
# read in place; nothing derived from them but these counters is printed.
#   usage: eon_script_check.sh <build dir> [rom] [adf A]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
B="${1:?usage: eon_script_check.sh <build dir> [rom] [adf A]}"
ROM="${2:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
ADF="${3:-/home/francesco/Amiga_Floppy/Eon (The Black Lotus) A.adf}"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0563_eon.XXXXXX"); trap 'rm -rf "$W"' EXIT
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
CF="-O2 -std=c17 -Wall -Wextra -Werror"
gcc $CF -I"$REPO/include" "$HERE/eon_script_check.c" "$B/libaminds_machine.a" -lm -o "$W/eon_new" || { echo "build (machine) failed"; exit 2; }
gcc $CF -I"$REPO/reference/include" "$HERE/eon_script_check.c" "$B/libaminds_reference.a" -lm -o "$W/eon_ref" || { echo "build (reference) failed"; exit 2; }
nice -n 19 "$W/eon_new" "$ROM" "$ADF" 5700 --cadence 4400 4410 > "$W/new.out" 2>&1 & p1=$!
nice -n 19 "$W/eon_ref" "$ROM" "$ADF" 5700 --cadence 4400 4410 > "$W/ref.out" 2>&1 & p2=$!
wait $p1; r1=$?; wait $p2; r2=$?
[ $r1 = 0 ] && [ $r2 = 0 ] || bad "a run failed (machine $r1, reference $r2)"
echo "--- the corrected Reference:"; sed 's/^/    /' "$W/ref.out"
cmp -s "$W/new.out" "$W/ref.out" && ok "the machine and the corrected Reference print the same, byte for byte (sha256 $(sha256sum < "$W/new.out" | cut -c1-16))" \
    || { bad "the two trees differ:"; diff "$W/new.out" "$W/ref.out" | head -6 | sed 's/^/      /'; }
# the spec's expected rows (spec_rev2 section 8; Gate 1's prototype printed them)
EXPECT="SWITCH field 447 due 0 now -6 late -6
SWITCH field 1197 due 743 now 743 late 0
SWITCH field 1664 due 1200 now 1209 late 9
SWITCH field 2312 due 1857 now 1857 late 0
SWITCH field 3055 due 2600 now 2600 late 0
SWITCH field 3798 due 3343 now 3343 late 0
SWITCH field 4170 due 3715 now 3715 late 0
SWITCH field 4913 due 4458 now 4458 late 0
SWITCH field 5656 due 5201 now 5201 late 0"
if [ "$(grep '^SWITCH' "$W/ref.out")" = "$EXPECT" ]; then
    ok "the scene switches are the spec's nine rows: the wolf part switches at field 4913 with late 0 (unchanged machine: 5052, late 139)"
else
    bad "the scene switches differ from the spec's rows:"; diff <(echo "$EXPECT") <(grep '^SWITCH' "$W/ref.out") | sed 's/^/      /'
fi
every=$(grep -c '^CADENCE field 44[0-9][0-9] main-loop-heads [1-9]' "$W/ref.out")
[ "$every" = 10 ] && ok "the main loop's head \$C033A2 is reached in every one of fields 4400-4409 (EW section 4: every field, not every second)" \
    || bad "the main loop's head is reached in $every of the 10 fields 4400-4409"
if [ $fail = 0 ]; then echo "R0563 EON: PASS"; else echo "R0563 EON: FAIL"; fi
exit $fail
