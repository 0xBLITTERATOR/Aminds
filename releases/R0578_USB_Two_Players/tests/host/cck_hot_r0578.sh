#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# cck_hot_r0578.sh - R0578 Gate 3 T-HOT (specs/usb_two_players.txt revision 4, TP-8.3, AT-8; ADR-0090 A7, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"): RULE L ON CORE 0'S
# OWN CODE ON R0578'S OWN IMAGE, by R0576's method (releases/R0576_USB_Other_Pads/tests/host/cck_hot_r0576.sh, not edited; R0563's check_cck_structure.sh). Builds, outside every work tree,
# from a `git archive` of <head>: R0578's candidate (the default F: the four USB options and AMINDS_USB_PAD2 by their computed defaults, Spooky Town, name r0578-f) and R0577's recipe rebuilt
# at the head (-DAMINDS_USB_PAD2=OFF, name r0577-f: TP-3.5 (b)'s spelling, Spooky Town: must equal the pinned base image of check_cck_structure.sh, R0577's F Spooky image 48235182...);
# then runs (1) --verify (report-only), (2) strict: the pinned base ELF against R0578's candidate, (3) the isolating strict run (R0577's recipe at the head against R0578's candidate: what
# AMINDS_USB_PAD2 adds to core 0's per-line code, expected SAME at SC1 and SC2; SC3 read and named), (4) the hot-loop listing for that pair by R0574's hotloop_r0574.sh (generic over its two
# ELFs). Output: <out>/cck_structure_verify.txt, <out>/hotloop_r0578.txt, <out>/cck_image_sha256.txt.
# Usage: bash cck_hot_r0578.sh <head> <out-dir>      (R0578_J = make jobs, default 3; nothing is written to the delivery directory)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
HC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: cck_hot_r0578.sh <head> <out-dir>}^{commit}")" || exit 2
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200 TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
export PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
W="${R0578_CCK_W:-/home/francesco/aminds-build/r0578-scratch-cck}"; J="${R0578_J:-3}"
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"; mkdir -p "${W}/head"
git -C "${REPO}" archive "${HC}" | tar -x -C "${W}/head" || exit 2
CCK="${W}/head/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
PINNED_IMG="$(sed -n 's/^BASE_IMG=\([0-9a-f]*\).*/\1/p' "${CCK}")"
FAIL=0
b() {   # b <tree> <dir> <name> <extra cmake args...>
    local t="$1" dd="${W}/$2" nm="$3"; shift 3
    cmake -B "${dd}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=ON" -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf "$@" > "${dd}.cfg.log" 2>&1 \
      && nice -n 19 cmake --build "${dd}" -j"${J}" > "${dd}.build.log" 2>&1 || { echo "[FAIL] build ${nm}: $(grep -m1 error "${dd}.build.log")"; exit 2; }
    echo "  built ${nm}: kernel8.img $(sha256sum "${dd}/kernel8.img" | cut -c1-16)... ELF $(sha256sum "${dd}/aminds_rpi4_boot.elf" | cut -c1-16)..."
}
exec > >(tee "${OUT}/cck_structure_verify.txt") 2>&1
echo "R0578 Gate 3 T-HOT: check_cck_structure.sh (TP-8.3, AT-8). Code commit ${HC:0:8}. SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; builds outside every work tree."
b "${W}/head" pad2 r0578-f
b "${W}/head" pad1 r0577-f -DAMINDS_USB_PAD2=OFF
grep -qF -- "-- R0578 usb pad2: ON" "${W}/pad2.cfg.log" && ! grep -qF -- "-- R0578 usb pad2: ON" "${W}/pad1.cfg.log" && echo "  [PASS] the witness: r0578-f carries 'R0578 usb pad2: ON', r0577-f does not" || { echo "  [FAIL] the pad2 witness"; FAIL=1; }
got="$(sha256sum "${W}/pad1/kernel8.img" | cut -d' ' -f1)"
[ "${got}" = "${PINNED_IMG}" ] && echo "  [PASS] R0577's recipe rebuilt at the head (-DAMINDS_USB_PAD2=OFF, name r0577-f, Spooky Town) == check_cck_structure.sh's pinned base image ${PINNED_IMG:0:16}... (TP-3.5 (b) on the Spooky disk)" \
    || { echo "  [FAIL] R0577's recipe rebuilt at the head is ${got}, not the pinned ${PINNED_IMG}"; FAIL=1; }
echo; echo "=== 1. --verify (report-only), CCK_ROOT = the head (the candidate it builds is the default F on Spooky Town: AMINDS_USB_PAD2 ON) ==="
CCK_ROOT="${W}/head" CCK_GIT="${REPO}" CCK_BASE_CACHE="${W}/cckcache" bash "${CCK}" --verify; echo "rc=$?"
echo; echo "=== 2. strict: the pinned base ELF (the one --verify built, in the cache) against R0578's candidate ==="
BASEELF="${W}/cckcache/aminds_rpi4_boot.elf"; ls "${W}/cckcache" 2>&1 | head -3
echo "##### strict: pinned base vs r0578-f"; bash "${CCK}" --img "${W}/pad2/kernel8.img" "${BASEELF}" "${W}/pad2/aminds_rpi4_boot.elf"; rc=$?; echo "rc=${rc}"; [ "${rc}" = 0 ] || FAIL=1
echo; echo "=== 3. the isolating strict run: R0577's recipe at the head (PAD2 OFF) vs R0578's candidate (what AMINDS_USB_PAD2 adds) ==="
echo "##### strict: r0577-f (head, PAD2 OFF) vs r0578-f"; bash "${CCK}" --img "${W}/pad2/kernel8.img" "${W}/pad1/aminds_rpi4_boot.elf" "${W}/pad2/aminds_rpi4_boot.elf"; rc=$?; echo "rc=${rc}"; [ "${rc}" = 0 ] || FAIL=1
echo; echo "=== 4. the hot loop (R0574's hotloop_r0574.sh, generic over its pair): OFF = r0577-f (PAD2 OFF), ON = r0578-f ==="
bash "${W}/head/releases/R0574_USB_Mouse_Joystick/tests/host/hotloop_r0574.sh" "${W}/pad1/aminds_rpi4_boot.elf" "${W}/pad2/aminds_rpi4_boot.elf" "${W}/hot" | tee "${OUT}/hotloop_r0578.txt"
for c in pad2 pad1; do sha256sum "${W}/${c}/kernel8.img" "${W}/${c}/aminds_rpi4_boot.elf" | sed "s|${W}/||"; done > "${OUT}/cck_image_sha256.txt"
cat "${OUT}/cck_image_sha256.txt"
echo "T-HOT: $([ "${FAIL}" = 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
