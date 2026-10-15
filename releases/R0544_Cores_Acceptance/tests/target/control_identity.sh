#!/usr/bin/env bash
#
# control_identity.sh - R0544 (ADR-0083 D1.4a, RATIFIED by Francesco 2026-10-15, "R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."; specs/cores_acceptance.md 2.5)
# THE CONTROL-IDENTITY PROOF: that R0540's F arm (commit 90ec97ed, the shipped image of 2026-10-11) and R0543's S arm (commit 6c5b1c34, main before the flip, 2026-10-14) are
# the SAME MACHINE, so the day-to-day control of speedup_reading.py compares one machine on two days. For all three titles (State of the Art, Capricorn One, Workbench 1.3):
#   (a) both arms rebuilt under ONE common name (r0544-ctl-f) with the same diskette: kernel8.img and the ELF compared with cmp (IDENTICAL / DIFFER);
#   (b) each arm rebuilt under its ORIGINAL name (F r0540-bench-f, S r0543-bench-s): kernel8.img's sha256 compared with the sha256 RECORDED when the image was sat
#       (R0540 tests/target/bench_images.txt; R0543 tests/target/bench_images_r0543.txt): MATCHES / DIFFERS.
# A DIFFER or DIFFERS is not a failure of the reading: the control then compares two different machines and the READING line must say "control premise not proved".
# Both clones are clean `git clone`s outside every work tree; the build directories are under the out-dir (default: a fresh directory under TMPDIR, deleted at the end unless
# an out-dir is given); the ROM and the diskettes are read in place. Usage: bash control_identity.sh [out-dir]    exit 0 premise proved, 1 not proved, 2 a build error
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="${R0544_REPO:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
F_COMMIT=90ec97ed82a558c415b5475ac0f03d8dc5ae9f33
S_COMMIT=6c5b1c340c5b3fb5eceea16b057f793d0a5a4aab
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0544_ctl.XXXXXX")"
if [ -n "${1:-}" ]; then OUT="$(mkdir -p "$1" && cd "$1" && pwd)"; KEEP=1; else OUT="${X}/out"; mkdir -p "${OUT}"; KEEP=0; fi
trap 'rm -rf "${X}"' EXIT
declare -A DISK=( [sota]="State of the Art (Spaceballs).adf" [capricorn]="Capricorn One (Cydonia).adf" [wb13]="Wb13_1.adf" )
KEYS="sota capricorn wb13"
build() {   # tag clone name key
    local d="${OUT}/$1-$4"; rm -rf "${d}"
    cmake -B "${d}" -S "${X}/$2/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${X}/$2/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_KICKSTART_ROM=${ROM}" \
        "-DAMINDS_IMAGE_NAME=$3" "-DAMINDS_DISK_IMAGE=${DISK[$4]}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; exit 2; }
}
for pair in "f:${F_COMMIT}" "s:${S_COMMIT}"; do
    git clone -q --no-hardlinks --no-checkout "${REPO}" "${X}/${pair%%:*}" && git -C "${X}/${pair%%:*}" checkout -q --detach "${pair#*:}" \
        || { echo "[FAIL] cannot clone ${REPO} at ${pair#*:}"; exit 2; }
done
for k in ${KEYS}; do
    build forig f r0540-bench-f "${k}"; build sorig s r0543-bench-s "${k}"
    build fcom  f r0544-ctl-f   "${k}"; build scom  s r0544-ctl-f   "${k}"
done
BAD=0
echo "=== R0544 control identity: F ${F_COMMIT:0:8} (R0540) against S ${S_COMMIT:0:8} (R0543), three titles ==="
echo "--- (a) one common name r0544-ctl-f: the F rebuild against the S rebuild (cmp)"
for k in ${KEYS}; do for f in kernel8.img aminds_rpi4_boot.elf; do
    if cmp -s "${OUT}/fcom-${k}/${f}" "${OUT}/scom-${k}/${f}"; then echo "${k} ${f}: IDENTICAL ($(stat -c %s "${OUT}/fcom-${k}/${f}") bytes)"
    else echo "${k} ${f}: DIFFER"; BAD=1; fi
done; done
echo "--- (b) original names: the rebuild's sha256 against the sha256 RECORDED for the sat image"
for k in ${KEYS}; do
    rec40="$(grep -F "build-r0540-f-${k}/kernel8.img" "${REPO}/releases/R0540_Cores_Allocation/tests/target/bench_images.txt" | grep -o '[0-9a-f]\{64\}' | head -1)"
    rec43="$(grep -F "build-r0543-s-${k} " "${REPO}/releases/R0543_Cores_Default_Flip/tests/target/bench_images_r0543.txt" | grep -o '[0-9a-f]\{64\}' | head -1)"
    for arm in "F:forig:${rec40}:R0540" "S:sorig:${rec43}:R0543"; do
        IFS=: read -r a tag rec rel <<< "${arm}"
        got="$(sha256sum "${OUT}/${tag}-${k}/kernel8.img" | cut -d' ' -f1)"
        if [ -n "${rec}" ] && [ "${got}" = "${rec}" ]; then echo "${a} ${k} kernel8.img: MATCHES the recorded ${rel} sha256 (${got})"
        else echo "${a} ${k} kernel8.img: DIFFERS: rebuilt ${got}, recorded ${rec:-NOT FOUND}"; BAD=1; fi
    done
done
if [ "${BAD}" -eq 0 ]; then echo "CONTROL IDENTITY: PREMISE PROVED (the same code on both days, on all three titles, and the sat images reproduced)"
else echo "CONTROL IDENTITY: PREMISE NOT PROVED (the READING line must say so)"; fi
[ "${KEEP}" -eq 1 ] && echo "(build directories kept in ${OUT})"
exit "${BAD}"
