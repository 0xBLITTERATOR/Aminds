#!/usr/bin/env bash
#
# cck_hot_r0574.sh - R0574 Gate 3 (AT-3, MJ-11.2): rule L on core 0's own code, by R0573's method (docs/gate3/cck_structure_verify.txt of R0573; tools check_cck_structure.sh of R0563): builds, outside every work
# tree, from a `git archive` of <head>, the candidate (F + AMINDS_USB_HOST + AMINDS_USB_KBD + AMINDS_USB_PTR, Spooky Town: the S3b boot-1 recipe), R0573's keyboard image (F + HOST + KBD) and the USB-host-only image,
# and from a `git archive` of <base> B's F with -DAMINDS_EXT_DRIVES=OFF (the control: the USB images are drive-less); then runs (1) --verify (report-only), (2) strict against the pinned base, (3) the isolating
# strict runs (control vs candidate, control vs keyboard, keyboard vs candidate), (4) the hot-loop listing for the pair keyboard / candidate. Output: <out>/cck_structure_verify.txt and <out>/hotloop_r0574.txt.
# Usage: bash cck_hot_r0574.sh <head> <base> <out-dir>      (R0574_J = make jobs, default 3; nothing is written to the delivery directory)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
HC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: cck_hot_r0574.sh <head> <base> <out-dir>}^{commit}")" || exit 2
BC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200 TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
export PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
W="${R0574_CCK_W:-/home/francesco/aminds-build/r0574-scratch-c2b-cck}"; J="${R0574_J:-3}"
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"; mkdir -p "${W}/head" "${W}/base"
git -C "${REPO}" archive "${HC}" | tar -x -C "${W}/head" || exit 2
git -C "${REPO}" archive "${BC}" | tar -x -C "${W}/base" || exit 2
CCK="${W}/head/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
b() {   # b <tree> <dir> <name> <extra cmake args...>
    local t="$1" dd="${W}/$2" nm="$3"; shift 3
    cmake -B "${dd}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf "$@" > "${dd}.cfg.log" 2>&1 \
      && nice -n 19 cmake --build "${dd}" -j"${J}" > "${dd}.build.log" 2>&1 || { echo "[FAIL] build ${nm}: $(grep -m1 error "${dd}.build.log")"; exit 2; }
    echo "  built ${nm}: kernel8.img $(sha256sum "${dd}/kernel8.img" | cut -c1-16)... ELF $(sha256sum "${dd}/aminds_rpi4_boot.elf" | cut -c1-16)..."
}
exec > >(tee "${OUT}/cck_structure_verify.txt") 2>&1
echo "R0574 Gate 3: check_cck_structure.sh (AT-3, MJ-11.2). Code commit ${HC:0:8} (R), base B ${BC:0:8}. SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; builds outside every work tree."
b "${W}/head" cand r0574-s3b-f -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON
b "${W}/head" kbd r0574-kbd -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
b "${W}/head" host r0574-host -DAMINDS_USB_HOST=ON
b "${W}/base" xdoff r0574-xdoff -DAMINDS_EXT_DRIVES=OFF
echo; echo "=== 1. --verify (report-only), CCK_ROOT = the head (the option OFF: the candidate it builds is F on Spooky Town) ==="
CCK_ROOT="${W}/head" CCK_GIT="${REPO}" CCK_BASE_CACHE="${W}/cckcache" bash "${CCK}" --verify; echo "rc=$?"
echo; echo "=== 2. strict: the pinned base ELF (the one --verify built, in the cache) against the candidates ==="
BASEELF="${W}/cckcache/aminds_rpi4_boot.elf"; ls "${W}/cckcache" 2>&1 | head -3
for c in cand kbd host; do echo "##### strict: pinned base vs ${c}"; bash "${CCK}" --img "${W}/${c}/kernel8.img" "${BASEELF}" "${W}/${c}/aminds_rpi4_boot.elf"; echo "rc=$?"; done
echo; echo "=== 3. the isolating strict runs: the drives-OFF control (B's F, -DAMINDS_EXT_DRIVES=OFF) and the pairs ==="
echo "##### strict: control vs candidate (F+HOST+KBD+PTR)"; bash "${CCK}" --img "${W}/cand/kernel8.img" "${W}/xdoff/aminds_rpi4_boot.elf" "${W}/cand/aminds_rpi4_boot.elf"; echo "rc=$?"
echo "##### strict: control vs R0573's keyboard image"; bash "${CCK}" --img "${W}/kbd/kernel8.img" "${W}/xdoff/aminds_rpi4_boot.elf" "${W}/kbd/aminds_rpi4_boot.elf"; echo "rc=$?"
echo "##### strict: control vs the host-only image"; bash "${CCK}" --img "${W}/host/kernel8.img" "${W}/xdoff/aminds_rpi4_boot.elf" "${W}/host/aminds_rpi4_boot.elf"; echo "rc=$?"
echo "##### strict: R0573's keyboard image vs the candidate (what the pointing glue adds)"; bash "${CCK}" --img "${W}/cand/kernel8.img" "${W}/kbd/aminds_rpi4_boot.elf" "${W}/cand/aminds_rpi4_boot.elf"; echo "rc=$?"
echo; echo "=== 4. the hot loop (hotloop_r0574.sh): OFF = F+HOST+KBD, ON = F+HOST+KBD+PTR ==="
bash "${W}/head/releases/R0574_USB_Mouse_Joystick/tests/host/hotloop_r0574.sh" "${W}/kbd/aminds_rpi4_boot.elf" "${W}/cand/aminds_rpi4_boot.elf" "${W}/hot" | tee "${OUT}/hotloop_r0574.txt"
mkdir -p "${OUT}/elf"; for c in cand kbd host xdoff; do sha256sum "${W}/${c}/kernel8.img" "${W}/${c}/aminds_rpi4_boot.elf" | sed "s|${W}/||"; done > "${OUT}/cck_image_sha256.txt"
cat "${OUT}/cck_image_sha256.txt"
