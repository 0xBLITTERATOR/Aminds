#!/usr/bin/env bash
#
# check_rp_identity.sh - R0577 T-RP (ADR-0090 Amendment A6.1 and A6.4, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; his D2 a "uso quella, senza avviarla"; specs/usb_default_switch.md revision 2b,
# DS-4.1..4.3, AT-2): THE RP2040 IMAGE IS kernel8-r0575-shipped.img, BYTE FOR BYTE.
#   (a) [--cfg, cheap: registered enabled] the tree's configure with -DAMINDS_USB_HOST=OFF (the chain turns the other three OFF): the four USB configure witnesses (`R0568 usb host`, `R0573 usb kbd`,
#       `R0574 usb ptr`, `R0576 usb pad`) ABSENT, `R0572 ext drives: ON`, `R0546 flip: ON, cut: ON, cal: OFF` and `R0542 cores: ON` present, no usb- banner token
#   (b) [full: run by name] the same configure built TWICE, name r0575-f (RP_NAME overrides it: the mutant MD6 builds r0577-f), DF0 name Wb13_1.adf, SOURCE_DATE_EPOCH fixed, the ROM by name - the recipe of
#       R0575's build_images_r0575.sh - kernel8.img and the ELF cmp-identical to each other
#   (c) kernel8.img's sha256 == 854bb47b... and `cmp` with /home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img (read only); on a difference the number of differing bytes is printed
#       ("1 byte" is DS-4.2's name finding) and the release STOPS: the question returns to him with the numbers (D2 a)
#   (d) no banner token with `usb-` in kernel8.img
#   (e) nm of the ELF holds no usbh_, usb0_ or smp_usb symbol and no g_usb_cells (the OFF images' rule since R0568)
# With <build-dir-1> <build-dir-2> (two finished builds of the recipe, e.g. build_images_r0577.sh's build/rp-1 and rp-2) the full mode reads them instead of building.
# Environment: RP_ROOT (the tree; default this repository), RP_NAME (default r0575-f), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN, R0577_J.
# [Amended by ADR-0097 (R0592), RATIFIED 2026-12-15: --cfg (a) takes -DAMINDS_KICKSTART_ROM=ON; the full mode (b)-(e) is RETIRED with ctest r0577_rp_identity (class I: the shipped r0575 image embeds the ROM; the identity held to dd7689d3).]
# Usage: bash check_rp_identity.sh --cfg | bash check_rp_identity.sh [<build-dir-1> <build-dir-2>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${RP_ROOT:-${HERE}/../../../..}" && pwd)"
# [Amended by ADR-0097 (R0592): the option is a boolean; the ROM is on the card.]
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
export SOURCE_DATE_EPOCH=1795003200
SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"
NAME="${RP_NAME:-r0575-f}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
FAIL=0
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0577_trp.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
CFGARGS=(-DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${NAME}" "-DAMINDS_KICKSTART_ROM=ON" -DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_USB_HOST=OFF)
echo "=== R0577 check_rp_identity.sh: the RP2040 image (-DAMINDS_USB_HOST=OFF, name ${NAME}) against kernel8-r0575-shipped.img (DS-4.1..4.3) ==="
witness() {   # witness <cfg log> <banner>
    local ok=1 w miss=""
    for w in "R0568 usb host" "R0573 usb kbd" "R0574 usb ptr" "R0576 usb pad"; do grep -qF -- "-- ${w}" "$1" && { ok=0; miss="${miss} [present: ${w}]"; }; done
    for w in "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"; do grep -qF -- "${w}" "$1" || { ok=0; miss="${miss} [absent: ${w}]"; }; done
    printf '%s' "$2" | grep -qF " usb-" && { ok=0; miss="${miss} [a usb- banner token]"; }
    [ "${ok}" = 1 ] && rule "(a)" ok "the configure with -DAMINDS_USB_HOST=OFF carries no USB witness and 'R0572 ext drives: ON', 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON'; banner [${2}]" \
        || rule "(a)" bad "${miss}"
}
if [ "${1:-}" = --cfg ]; then
    cmake -B "${X}/c" -S "${ROOT}/src/hal/rpi4" "${CFGARGS[@]}" > "${X}/c.log" 2>&1 || { rule "(a)" bad "the configure failed: $(grep -A2 -m1 'CMake Error' "${X}/c.log" | tail -1)"; exit 1; }
    witness "${X}/c.log" "$(grep -m1 'R0460 image name' "${X}/c.log" | sed 's/.*\[//; s/\].*//')"
    [ "${FAIL}" = 0 ] && echo "check_rp_identity --cfg: PASS" || echo "check_rp_identity --cfg: FAIL"
    exit "${FAIL}"
fi
if [ $# -ge 2 ]; then B1="$(cd "$1" && pwd)"; B2="$(cd "$2" && pwd)"; echo "  [INFO] reading the finished builds ${B1} and ${B2}"
    [ -f "${B1}.cfg.log" ] && witness "${B1}.cfg.log" "$(grep -m1 'R0460 image name' "${B1}.cfg.log" | sed 's/.*\[//; s/\].*//')" || echo "  [INFO] (a) no configure log beside ${B1}; run --cfg for (a)"
else
    for n in 1 2; do
        cmake -B "${X}/b${n}" -S "${ROOT}/src/hal/rpi4" "${CFGARGS[@]}" > "${X}/b${n}.cfg.log" 2>&1 && nice -n 19 cmake --build "${X}/b${n}" -j"${R0577_J:-3}" > "${X}/b${n}.build.log" 2>&1 \
            || { rule "(b)" bad "build ${n} failed: $(grep -m1 -E 'CMake Error|error' "${X}/b${n}.cfg.log" "${X}/b${n}.build.log" | head -1)"; exit 1; }
    done
    B1="${X}/b1"; B2="${X}/b2"
    witness "${X}/b1.cfg.log" "$(grep -m1 'R0460 image name' "${X}/b1.cfg.log" | sed 's/.*\[//; s/\].*//')"
fi
IMG="${B1}/kernel8.img"; ELF="${B1}/aminds_rpi4_boot.elf"
cmp -s "${IMG}" "${B2}/kernel8.img" && cmp -s "${ELF}" "${B2}/aminds_rpi4_boot.elf" && rule "(b)" ok "built twice, kernel8.img and the ELF cmp-identical ($(stat -c %s "${IMG}") B)" || rule "(b)" bad "the two builds differ"
S="$(sha256sum "${IMG}" | cut -d' ' -f1)"
if [ -f "${SHIPPED_FILE}" ]; then
    if [ "${S}" = "${SHIPPED_SHA}" ] && cmp -s "${IMG}" "${SHIPPED_FILE}"; then rule "(c)" ok "kernel8.img sha256 ${S} = kernel8-r0575-shipped.img's, cmp-identical to ${SHIPPED_FILE} (read only)"
    else nb="$(cmp -l "${IMG}" "${SHIPPED_FILE}" 2>/dev/null | wc -l)"; fo="$(cmp "${IMG}" "${SHIPPED_FILE}" 2>/dev/null | head -1)"
        rule "(c)" bad "NOT IDENTICAL: sha256 ${S} (want ${SHIPPED_SHA}); ${nb} byte(s) differ of $(stat -c %s "${SHIPPED_FILE}") (sizes ${IMG##*/} $(stat -c %s "${IMG}") / $(stat -c %s "${SHIPPED_FILE}")); first: ${fo#* }. STOP: the question returns to him with these numbers (D2 a)"; fi
else rule "(c)" bad "${SHIPPED_FILE} is not present (sha256 ${S})"; fi
grep -qaF " usb-" "${IMG}" && rule "(d)" bad "kernel8.img carries a usb- banner token: $(grep -aoE ' usb-[a-z]+=on' "${IMG}" | sort -u | tr '\n' ' ')" || rule "(d)" ok "no usb- banner token in kernel8.img (banner: $(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${IMG}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }'))"
syms="$("${TCB}/aarch64-none-elf-nm" "${ELF}" 2>/dev/null | awk '{print $NF}' | grep -E '^(usbh_|usb0_|smp_usb)|g_usb_cells' | sort -u | tr '\n' ' ')"
n="$("${TCB}/aarch64-none-elf-nm" "${ELF}" 2>/dev/null | wc -l)"
[ -z "${syms}" ] && [ "${n}" -gt 1000 ] && rule "(e)" ok "none of the ELF's ${n} symbols is usbh_*, usb0_*, smp_usb* or g_usb_cells" || rule "(e)" bad "USB symbols in the ELF: ${syms:-none} (${n} symbols)"
[ "${FAIL}" = 0 ] && echo "check_rp_identity: PASS (the RP2040 image is kernel8-r0575-shipped.img, byte for byte)" || echo "check_rp_identity: FAIL"
exit "${FAIL}"
