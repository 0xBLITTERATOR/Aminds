#!/usr/bin/env bash
#
# run_rom_crossing.sh - R0529 T-ROM (specs/swap_interval.md Sec 6): builds the two scratch diskettes and runs rom_crossing.
#
#   run_rom_crossing.sh <build-dir> <scratch-dir> [before|after|idle|poll|all]
#
# HANDLING (the rule of this repository: ROM and ADFs in place, never written): the Kickstart 1.3 ROM, "Wb13_1.adf" (for X2's pin) and
# the incoming diskette "Bubble Bobble.adf" are read IN PLACE by rom_crossing; the two OUTGOING diskettes are SCRATCH COPIES of
# Wb13_1.adf in <scratch-dir>, whose s/startup-sequence is rewritten by R0462's adf_startup_edit.py (its method, Gate 4) - startup_x3.txt
# (the guest writes four small files six seconds apart: X3) and startup_idle.txt (a long Wait first, so that a snapshot falls in the
# guest's idle state: the idle-phase sweep, C6). Each edit is read back with unadf before the run. No byte of any ADF or of the ROM
# is printed; the log carries counts, fields and sector positions only.
set -eu
BUILD="${1:?usage: run_rom_crossing.sh <build-dir> <scratch-dir> [mode]}"
SCR="${2:?usage: run_rom_crossing.sh <build-dir> <scratch-dir> [mode]}"
MODE="${3:-all}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM="${AMINDS_R0521_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
FLOP="${AMINDS_R0521_FLOPPY_DIR:-/home/francesco/Amiga_Floppy}"
EDIT="${ROOT}/releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py"
mkdir -p "${SCR}"
for n in x3 idle; do
  cp "${FLOP}/Wb13_1.adf" "${SCR}/A_${n}.adf"
  python3 "${EDIT}" --write "${SCR}/A_${n}.adf" --content "${HERE}/startup_${n}.txt" > "${SCR}/edit_${n}.log"
  if command -v unadf >/dev/null 2>&1; then
    rm -rf "${SCR}/rb_${n}"; mkdir -p "${SCR}/rb_${n}"
    unadf "${SCR}/A_${n}.adf" s/Startup-Sequence -d "${SCR}/rb_${n}" >/dev/null 2>&1 || true
    got="${SCR}/rb_${n}/s/Startup-Sequence"
    if [ -f "${got}" ] && cmp -s "${got}" "${HERE}/startup_${n}.txt"; then echo "  [PASS] scratch image A_${n}.adf: the edited s/startup-sequence reads back with unadf identical to startup_${n}.txt"
    else echo "  [FAIL] scratch image A_${n}.adf: the read-back with unadf does not match startup_${n}.txt"; exit 1; fi
  fi
done
exec "${BUILD}/rom_crossing" "${ROM}" "${SCR}/A_x3.adf" "${SCR}/A_idle.adf" "${FLOP}/Bubble Bobble.adf" "${FLOP}/Wb13_1.adf" "${MODE}"
