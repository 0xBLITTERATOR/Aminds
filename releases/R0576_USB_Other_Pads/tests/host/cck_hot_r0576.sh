#!/usr/bin/env bash
#
# cck_hot_r0576.sh - R0576 Gate 3 (AT-3, OP-10.5): rule L on core 0's own code on R0576's own image, by R0574's method (releases/R0574_USB_Mouse_Joystick/tests/host/cck_hot_r0574.sh, not edited;
# R0563's tools check_cck_structure.sh): builds, outside every work tree, from a `git archive` of <head>, R0576's candidate (F + AMINDS_USB_HOST + AMINDS_USB_KBD + AMINDS_USB_PTR + AMINDS_USB_PAD,
# Spooky Town: the sitting's recipe, name r0576-f) and R0574's candidate (the same without the pad option, name r0574-s3b-f: R0574's S3b boot-1 recipe), and from a `git archive` of <base> B's F
# with -DAMINDS_EXT_DRIVES=OFF (the drives-OFF control: the USB images are drive-less); then runs (1) --verify (report-only), (2) strict against the pinned base, (3) the isolating strict runs
# (control vs R0576's candidate; R0574's candidate vs R0576's: what the pad option adds to core 0's per-line code, expected SAME at SC1, SC2, SC3), (4) the hot-loop listing for that pair by
# R0574's hotloop_r0574.sh (generic over its two ELFs). Output: <out>/cck_structure_verify.txt, <out>/hotloop_r0576.txt, <out>/cck_image_sha256.txt.
# Usage: bash cck_hot_r0576.sh <head> <base> <out-dir>      (R0576_J = make jobs, default 3; nothing is written to the delivery directory)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
HC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: cck_hot_r0576.sh <head> <base> <out-dir>}^{commit}")" || exit 2
BC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200 TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
export PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
W="${R0576_CCK_W:-/home/francesco/aminds-build/r0576-scratch-cck}"; J="${R0576_J:-3}"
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
echo "R0576 Gate 3: check_cck_structure.sh (AT-3, OP-10.5). Code commit ${HC:0:8} (R), base B ${BC:0:8}. SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; builds outside every work tree."
b "${W}/head" pad r0576-f -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON
b "${W}/head" ptr r0574-s3b-f -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON
b "${W}/base" xdoff r0576-xdoff -DAMINDS_EXT_DRIVES=OFF
echo "  [info] R0574's S3b boot-1 recipe rebuilt at R (name r0574-s3b-f, the pad option OFF): kernel8.img $(sha256sum "${W}/ptr/kernel8.img" | cut -d' ' -f1); the image of R0574's sitting is f51bade977d56848cdeba7500b80b08d6463449dcbc0b59c357a3cfb64c4ac80 ($( [ "$(sha256sum "${W}/ptr/kernel8.img" | cut -d' ' -f1)" = f51bade977d56848cdeba7500b80b08d6463449dcbc0b59c357a3cfb64c4ac80 ] && echo EQUAL || echo DIFFERENT))"
echo; echo "=== 1. --verify (report-only), CCK_ROOT = the head (the option OFF: the candidate it builds is F on Spooky Town) ==="
CCK_ROOT="${W}/head" CCK_GIT="${REPO}" CCK_BASE_CACHE="${W}/cckcache" bash "${CCK}" --verify; echo "rc=$?"
echo; echo "=== 2. strict: the pinned base ELF (the one --verify built, in the cache) against R0576's candidate ==="
BASEELF="${W}/cckcache/aminds_rpi4_boot.elf"; ls "${W}/cckcache" 2>&1 | head -3
echo "##### strict: pinned base vs pad"; bash "${CCK}" --img "${W}/pad/kernel8.img" "${BASEELF}" "${W}/pad/aminds_rpi4_boot.elf"; echo "rc=$?"
echo; echo "=== 3. the isolating strict runs: the drives-OFF control (B's F, -DAMINDS_EXT_DRIVES=OFF) and the pair R0574 candidate / R0576 candidate ==="
echo "##### strict: control vs R0576's candidate (F+HOST+KBD+PTR+PAD)"; bash "${CCK}" --img "${W}/pad/kernel8.img" "${W}/xdoff/aminds_rpi4_boot.elf" "${W}/pad/aminds_rpi4_boot.elf"; echo "rc=$?"
echo "##### strict: R0574's candidate (F+HOST+KBD+PTR) vs R0576's candidate (what the pad option adds)"; bash "${CCK}" --img "${W}/pad/kernel8.img" "${W}/ptr/aminds_rpi4_boot.elf" "${W}/pad/aminds_rpi4_boot.elf"; echo "rc=$?"
echo; echo "=== 4. the hot loop (R0574's hotloop_r0574.sh, generic over its pair): OFF = F+HOST+KBD+PTR, ON = F+HOST+KBD+PTR+PAD ==="
bash "${W}/head/releases/R0574_USB_Mouse_Joystick/tests/host/hotloop_r0574.sh" "${W}/ptr/aminds_rpi4_boot.elf" "${W}/pad/aminds_rpi4_boot.elf" "${W}/hot" | tee "${OUT}/hotloop_r0576.txt"
for c in pad ptr xdoff; do sha256sum "${W}/${c}/kernel8.img" "${W}/${c}/aminds_rpi4_boot.elf" | sed "s|${W}/||"; done > "${OUT}/cck_image_sha256.txt"
cat "${OUT}/cck_image_sha256.txt"
