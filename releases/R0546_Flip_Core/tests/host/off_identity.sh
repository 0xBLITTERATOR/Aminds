#!/usr/bin/env bash
#
# off_identity.sh - R0546 Gate 3 (ADR-0084 D8.4, D16.3, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
# specs/flip_core.md 12.2): THE OFF IDENTITY. With AMINDS_FLIP_CORE, AMINDS_FLIP_CUT and AMINDS_FLIP_CAL all OFF (their default through Gate 3)
# every image must be BYTE-IDENTICAL to the base's, the shipped Kickstart image (R0543's image C) included. R0541's method (the shape of
# releases/R0543_Cores_Default_Flip/tests/host/default_identity.sh): both trees are extracted by `git archive` OUTSIDE any repository, the image
# name is the same on both sides, the Kickstart ROM is read in place and REQUIRED (missing = FAIL, never SKIP), and kernel8.img and the ELF are
# compared with cmp. The hash images (hash, H, W) embed the build identity (AM_BUILD_ID, tools/build_identity.cmake): an archive has no .git, so
# both sides embed "unknown-dirty"; the comparison still replaces any 40-hex id (with an optional -dirty) by a fixed string on both sides first,
# as SPEC 12.2 says, so a tree that did carry one would compare the same way.
#
#   rows (each built from the base tree and from the tree of <commit>):
#     plain        no option                         hash   -DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON + ROM   probe  -DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON
#     off-plain    -DAMINDS_SMP=OFF                  off-ks -DAMINDS_SMP=OFF + ROM                          k-bar  -DAMINDS_SMP_BARRIER=ON + ROM
#     k-fault      -DAMINDS_SMP_FAULT_TEST=ON + ROM  ks     the ROM alone (the shipped image, R0543's C)    ks-cores-off -DAMINDS_SMP_CORES=OFF + ROM
#     C-typed      -DAMINDS_SMP_CORES=ON + ROM       H      cores hash                                      W      cores hash + forced wait
#     K            cores + CORES_K                   nomusic, bringup, vsyncprobe  the three bench variants + ROM          pin   -DAMINDS_LAYOUT=pin + ROM
#
#   THE pin ROW, A PRE-EXISTING DEFECT (found by this script, Gate 3 part A): -DAMINDS_LAYOUT=pin does not build at the base 62c53946 itself -
#   tools/check_layout_pin.sh, the POST_BUILD assertion of ADR-0057's candidate C4, finds 0 symbols for am_machine_step and am_chipset_tick
#   ("candidate C4's link-time contract is BROKEN"), and make deletes the ELF. kernel8.img is written by the objcopy POST_BUILD step that runs
#   before it. So the row requires: both trees fail with that same assertion, and their kernel8.img are cmp-identical (no ELF to compare).
#   C4 is not a shipped configuration (refusal (12) refuses it with the cores); the defect is not this release's to repair (Manifest 6.5).
#
# [R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.3): AMINDS_FLIP_CORE defaults to ON for the shipped configuration, so the two rows that mean image C -
#  ks (the ROM alone) and C-typed (-DAMINDS_SMP_CORES=ON) - type -DAMINDS_FLIP_CORE=OFF, D16.3's rule; with it both are R0543's image C byte for
#  byte (the rollback property: -DAMINDS_FLIP_CORE=OFF reproduces the pre-flip shipped image). The base tree does not know the option (CMake
#  notes an unused variable; nothing else). Every other row computes the flip core OFF with nothing typed and is unchanged: so this table, run at
#  the freeze commit, is also D8.5's proof that the H, W, K and bench images are unchanged by the flip of the default.]
# Usage: bash off_identity.sh <commit> [base-commit]     (base defaults to 62c53946, the base of branch r0546-gate3; IDENT_ROWS restricts the rows;
#        IDENT_TMP the scratch parent, which must be outside every repository). Exit 0 iff every row is cmp-identical on both files.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
NEW="${1:?usage: off_identity.sh <commit> [base-commit]}"; BASE="${2:-62c53946}"
ROWS="${IDENT_ROWS:-plain hash probe off-plain off-ks k-bar k-fault ks ks-cores-off C-typed H W K nomusic bringup vsyncprobe pin}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
NC="$(git -C "${ROOT}" rev-parse --verify "${NEW}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${NEW} is not a commit"; exit 2; }
BC="$(git -C "${ROOT}" rev-parse --verify "${BASE}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BASE} is not a commit"; exit 2; }
X="$(mktemp -d "${IDENT_TMP:-${TMPDIR:-/tmp}}/r0546_ident.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a repository (${d})"; exit 2; }; d="$(dirname "${d}")"; done
DIRS="src include third_party tools firmware reference"
for t in base:"${BC}" new:"${NC}"; do mkdir -p "${X}/${t%%:*}"; git -C "${ROOT}" archive "${t#*:}" -- ${DIRS} | tar -x -C "${X}/${t%%:*}"; done
args_of() {
    case "$1" in
        plain) echo "";;                                   hash) echo "-DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        probe) echo "-DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON";;   off-plain) echo "-DAMINDS_SMP=OFF";;
        off-ks) echo "-DAMINDS_SMP=OFF -DAMINDS_KICKSTART_ROM=${ROM}";; k-bar) echo "-DAMINDS_SMP_BARRIER=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        k-fault) echo "-DAMINDS_SMP_FAULT_TEST=ON -DAMINDS_KICKSTART_ROM=${ROM}";; ks) echo "-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=OFF";;
        ks-cores-off) echo "-DAMINDS_SMP_CORES=OFF -DAMINDS_KICKSTART_ROM=${ROM}";; C-typed) echo "-DAMINDS_SMP_CORES=ON -DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=OFF";;
        H) echo "-DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        W) echo "-DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        K) echo "-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        nomusic) echo "-DAMINDS_NO_MUSIC=ON -DAMINDS_KICKSTART_ROM=${ROM}";; bringup) echo "-DAMINDS_BRINGUP_STAGES=ON -DAMINDS_KICKSTART_ROM=${ROM}";;
        vsyncprobe) echo "-DAMINDS_VSYNC_PROBE=ON -DAMINDS_KICKSTART_ROM=${ROM}";; pin) echo "-DAMINDS_LAYOUT=pin -DAMINDS_KICKSTART_ROM=${ROM}";;
        *) return 1;;
    esac
}
norm() { LC_ALL=C sed -E 's/[0-9a-f]{40}(-dirty)?/IDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDID/g' "$1"; }
FAIL=0; N=0
echo "=== R0546 off_identity.sh: the OFF images of ${NC:0:12} against the base ${BC:0:12} (flip options OFF: their default through Gate 3) ==="
for r in ${ROWS}; do
    A="$(args_of "${r}")" || { echo "  [FAIL] unknown row ${r}"; FAIL=1; continue; }
    N=$((N + 1)); ok=1
    for t in base new; do
        rm -rf "${X}/b-${t}"
        # shellcheck disable=SC2086
        if ! cmake -B "${X}/b-${t}" -S "${X}/${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${X}/${t}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0546-identity ${A} > "${X}/${t}.cfg" 2>&1 \
           || ! cmake --build "${X}/b-${t}" -j4 > "${X}/${t}.log" 2>&1; then
            if [ "${r}" = pin ] && grep -q "candidate C4's link-time contract is BROKEN" "${X}/${t}.log" && [ -f "${X}/b-${t}/kernel8.img" ]; then continue; fi   # the pre-existing defect (header)
            echo "  [FAIL] ${r}: the ${t} build failed: $(grep -m1 -E 'Error|error' "${X}/${t}.cfg" "${X}/${t}.log" | cut -c1-160)"; ok=0; FAIL=1; break
        fi
        [ "${r}" = pin ] && { echo "  [FAIL] pin: the ${t} build passed its C4 assertion - the pre-existing defect is gone: re-read this row"; ok=0; FAIL=1; break; }
    done
    [ "${ok}" -eq 1 ] || continue
    if grep -q 'R0546 flip: ON' "${X}/new.cfg"; then echo "  [FAIL] ${r}: the new tree configured the flip core ON (its default must be OFF)"; FAIL=1; continue; fi
    why=""; FILES="kernel8.img aminds_rpi4_boot.elf"; [ "${r}" = pin ] && FILES="kernel8.img"
    for f in ${FILES}; do
        if ! cmp -s <(norm "${X}/b-base/${f}") <(norm "${X}/b-new/${f}"); then why="${why} ${f} differs"; fi
    done
    sz="$(stat -c %s "${X}/b-new/kernel8.img")"; sh="$(sha256sum "${X}/b-new/kernel8.img" | cut -c1-16)"
    idn=""; LC_ALL=C grep -aq 'board-hash=on id=' "${X}/b-new/kernel8.img" && idn=" (build id normalised: $(LC_ALL=C grep -aoE 'board-hash=on id=[0-9a-z-]*' "${X}/b-new/kernel8.img" | tr -d '\000' | head -1))"
    pinn=""; [ "${r}" = pin ] && pinn=" (both trees stop at the pre-existing C4 assertion; the ELF is deleted by make, kernel8.img alone compared)"
    if [ -z "${why}" ]; then echo "  [PASS] ${r}: kernel8.img (${sz} bytes, sha256 ${sh}...)$([ "${r}" = pin ] || echo ' and the ELF') cmp-identical to the base's${idn}${pinn}"
    else echo "  [FAIL] ${r}:${why}"; FAIL=1; fi
done
echo "=== $([ "${FAIL}" -eq 0 ] && echo "OFF IDENTITY OK: ${N} rows" || echo 'OFF IDENTITY FAILED') ==="
exit "${FAIL}"
