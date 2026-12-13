#!/usr/bin/env bash
# R0532 A2 Gate 3, spec r3 section 4: the mutants that the TIER CHECK must kill on a real image (the asserts kill them on the host:
# mutate_row_align.sh). Each mutant is the committed tree (git archive <commit>) with
#   - the R-ROW-ALIGN static asserts and the machine-size pin removed (otherwise the compiler stops before there is an image),
#   - the stated _Alignas edit,
# cross-built as the candidate K is, and then tier_check.sh (gate mode) must EXIT NON-ZERO on its ELF. The unmutated tree (with the
# same assert/pin removal) is built first as the control: tier_check.sh must PASS on it (so that a kill is the _Alignas edit's).
#   A-1  den_line/den_code/den_spr lose _Alignas        A-2  am_pres_row_t.colour loses _Alignas
#   A-1b am_den_row_t's three arrays lose _Alignas      A-3d _Alignas(8) in place of (16) on Denise's six members
#   A-3  _Alignas(8) on all seven
#   usage: mutate_tier_check.sh <commit> <workdir>   (build dirs go to <workdir>; the board CMake's placement rule is met by a workdir outside the repository)
set -u
C="${1:?commit}"; W="${2:?workdir}"; HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT=$(git rev-parse --show-toplevel)
TC=/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin
export PATH="$TC:$PATH"
BAD=0
mutate() {   # mutate <tree> <label>   (label selects the _Alignas edit; 'ctl' = none)
    local T="$1" L="$2"
    python3 -I -B - "$T" "$L" <<'PY'
import re, sys
T, L = sys.argv[1], sys.argv[2]
def rw(p, f):
    s = open(p).read(); n = f(s); open(p, 'w').write(n)
strip = lambda s: re.sub(r'_Static_assert\((?:(?!_Static_assert)[\s\S])*?"R0532 A2\.D1[^"]*"\);\n', '', s)
for h in ('include/aminds/am_denise.h', 'include/aminds/am_present.h', 'include/aminds/am_machine.h'):
    rw(T + '/' + h, strip)
rw(T + '/src/hal/rpi4/main.c', lambda s: s.replace('sizeof(am_machine_t) == 1486112u', 'sizeof(am_machine_t) >= 1u'))   # R0586 (ADR-0035 A1): the OFF figure moved, was 1486096u; R0563 (ADR-0023 A3): the OFF figure moved, was 1486096u; R0563 (ADR-0023 A2): was 1486048u; R0559 (ADR-0041 A1 D8 T6): was 1486032u
dn = T + '/include/aminds/am_denise.h'; pr = T + '/include/aminds/am_present.h'
if L == 'A-1':   rw(dn, lambda s: re.sub(r'_Alignas\(16\) (uint16_t den_line|uint8_t  den_code|uint8_t  den_spr)', r'\1', s))
if L == 'A-1b':  rw(dn, lambda s: re.sub(r'_Alignas\(16\) (uint16_t colour|uint8_t  code|uint8_t  spr)', r'\1', s))
if L == 'A-2':   rw(pr, lambda s: re.sub(r'_Alignas\(16\) (uint16_t colour)', r'\1', s))
if L == 'A-3d':  rw(dn, lambda s: s.replace('_Alignas(16)', '_Alignas(8)'))
if L == 'A-3':
    rw(dn, lambda s: s.replace('_Alignas(16)', '_Alignas(8)')); rw(pr, lambda s: s.replace('_Alignas(16)', '_Alignas(8)'))
PY
}
for L in ctl A-1 A-1b A-2 A-3d A-3; do
    T="$W/tree-$L"; B="$W/build-$L"; rm -rf "$T" "$B"; mkdir -p "$T"
    git -C "$ROOT" archive "$C" -- include src tools third_party | tar -x -C "$T"
    mutate "$T" "$L" || { echo "$L: MUTATION FAILED"; BAD=1; continue; }
    cmake -B "$B" -S "$T/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$ROOT/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=mut-$L \
      "-DAMINDS_DISK_IMAGE=State of the Art (Spaceballs).adf" -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_BOARD_HASH=OFF > "$W/cfg-$L.log" 2>&1 || { echo "$L: CONFIGURE FAILED (not a kill, a runner error)"; BAD=1; continue; }
    cmake --build "$B" > "$W/build-$L.log" 2>&1 || { echo "$L: BUILD FAILED (not a kill, a runner error): $(grep -m1 -E 'error' "$W/build-$L.log")"; BAD=1; continue; }
    bash "$HERE/tier_check.sh" "$B" "$T" > "$W/tier-$L.log" 2>&1; rc=$?
    sz=$(grep -m1 "sizes:" "$W/tier-$L.log")
    if [ "$L" = ctl ]; then
        [ $rc -eq 0 ] && echo "ctl (no _Alignas edit; asserts and pin stripped): tier check PASS (rc 0), as it must" || { echo "ctl: *** tier check rc=$rc on the unmutated tree"; BAD=1; }
    else
        [ $rc -ne 0 ] && echo "$L: KILLED by the tier check (rc $rc): $(grep -m2 'TIER CHECK FAIL' "$W/tier-$L.log" | sed 's/TIER CHECK FAIL: //' | tr '\n' ';' | cut -c1-200)" || { echo "$L: *** SURVIVED the tier check"; BAD=1; }
    fi
done
[ "$BAD" -eq 0 ] && echo "ALL AS EXPECTED" || echo "*** SOMETHING IS WRONG"
exit $BAD
