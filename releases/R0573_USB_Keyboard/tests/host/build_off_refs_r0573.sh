#!/usr/bin/env bash
#
# build_off_refs_r0573.sh - R0573 (KB-12.5, T-DRAIN): the OFF reference ELFs of check_kbd_drain.sh, by the recipe of R0568's build_s2b_r0568.sh (a `git archive` of the base outside
# every work tree, SOURCE_DATE_EPOCH fixed, the toolchain from ~/.local/opt, the ROM read in place) WITHOUT the USB options:
#   off-base         the BASE tree's (c9242d33's) default configuration: the shipped image F's configuration (ROM + Spooky Town, every other option at its default);
#   off-cand         the CANDIDATE tree's default configuration (AMINDS_USB_KBD at its default OFF): kbd_input_poll must be the base's, byte for byte (T-ID's text, KB-3.8);
#   off-cand-usbhost the candidate tree's USB-host-only image (-DAMINDS_USB_HOST=ON, no keyboard): the wire's cells exist and kbd_input_poll must not touch them.
# [AMENDED BY NAME at R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; spec usb_default_switch.md section 7 item 5): from P6 the
#  candidate tree's DEFAULT configuration is the pair (the four USB options ON), not an OFF image. The OFF reference off-cand is therefore the RP2040 build of the candidate tree (-DAMINDS_USB_HOST=OFF: the chain
#  turns the keyboard, the mouse and the pads OFF), and off-cand-usbhost types -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=OFF -DAMINDS_EXT_DRIVES=OFF (the USB-host-only image, drive-less, as at R0573). On a pre-P6
#  candidate tree both spellings build what they built before. off-base (the base tree's default) is unchanged. The candidate is the default build of a post-P6 tree (it carries usb-kbd=on).]
# Usage: bash build_off_refs_r0573.sh <out-dir> [<base-commit, default c9242d33>]        (R0573_J = make jobs, default 3)
# Then: bash check_kbd_drain.sh --off <out>/off-base/aminds_rpi4_boot.elf --off <out>/off-cand/... --off <out>/off-cand-usbhost/... <candidate ELF>
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
mkdir -p "${1:?usage: build_off_refs_r0573.sh <out-dir> [<base-commit>]}"; OUT="$(cd "$1" && pwd)"
BASEC="$(git -C "${REPO}" rev-parse --verify "${2:-c9242d33}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${2:-c9242d33} is not a commit of ${REPO}"; exit 2; }
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
export PATH="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
rm -rf "${OUT}/base-src"; mkdir -p "${OUT}/base-src"; git -C "${REPO}" archive "${BASEC}" | tar -x -C "${OUT}/base-src" || { echo "[FAIL] cannot archive ${BASEC}"; exit 2; }
FAIL=0
b() {   # b <name> <tree> [extra cmake args]
    local n="$1" t="$2"; shift 2
    [ -e "${OUT}/${n}" ] && rm -r "${OUT}/${n}"
    cmake -B "${OUT}/${n}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_KICKSTART_ROM=${ROM}" \
        -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf "$@" > "${OUT}/${n}.cfg.log" 2>&1 || { echo "  [FAIL] configure ${n}"; FAIL=1; return; }
    nice -n 19 cmake --build "${OUT}/${n}" -j"${R0573_J:-3}" > "${OUT}/${n}.build.log" 2>&1 || { echo "  [FAIL] build ${n}: $(grep -m1 error "${OUT}/${n}.build.log")"; FAIL=1; return; }
    echo "  [PASS] ${n}: $(grep -aoE 'layout=default[ -~]*' "${OUT}/${n}/kernel8.img" | head -1)"
}
echo "=== build_off_refs_r0573.sh from ${BASEC:0:12} and ${REPO} (SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}) ==="
b off-base "${OUT}/base-src"
b off-cand "${REPO}" -DAMINDS_USB_HOST=OFF                                              # [R0577, 2026-12-02: the RP2040 build]
b off-cand-usbhost "${REPO}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=OFF -DAMINDS_EXT_DRIVES=OFF   # [R0577, 2026-12-02: re-spelled, the host alone]
[ "${FAIL}" -eq 0 ] && echo "OFF references built in ${OUT}" || echo "FAIL"
exit ${FAIL}
