#!/usr/bin/env bash
#
# build_shipped_r0572_off.sh - R0572 (ADR-0091 Amendment A1.3; specs/external_drives_menu.txt 10.1; his D7 a, "si puo' ricostruire l'immagine precedente dai
# sorgenti"): THE IDENTITY OF OFF, LITERALLY. Derived from releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh (which is untouched and cannot be
# given a flag): the SAME recipe - a `git archive` of <commit> extracted outside every work tree, SOURCE_DATE_EPOCH fixed, name r0569-f, Wb13_1.adf, the Kickstart ROM by
# name - plus ONE flag, -DAMINDS_EXT_DRIVES=OFF. It builds the F image TWICE (cmp-identical), and compares the first with the DELIVERED shipped image (kernel8-r0569-shipped.img,
# sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a), READ ONLY in the delivery directory: cmp must find them IDENTICAL.
# Also builds the same recipe WITHOUT the flag (the computed default: the drives on) and reports that its image differs, with the banner token.
# Usage: bash build_shipped_r0572_off.sh <commit> <out-dir>        (R0572_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0572_off.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0572_off.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"; NAME="r0569-f"
DELIVERED="/home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img"
DELIVERED_SHA="daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_r0572.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_shipped_r0572_off.sh (R0572) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <flag...>
    local dd="${OUT}/$1"; shift
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${NAME}" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" "$@" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure ${dd##*/}"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0572_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build ${dd##*/}: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
sha() { sha256sum "$1" | cut -d' ' -f1; }
for b in off-1 off-2; do build "${b}" -DAMINDS_EXT_DRIVES=OFF; done
build default
[ "${FAIL}" -eq 0 ] || { echo "R0572 SHIPPED OFF: FAIL (a build failed)"; exit 1; }
S1="${OUT}/off-1/kernel8.img"; S2="${OUT}/off-2/kernel8.img"; D="${OUT}/default/kernel8.img"
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${OUT}/off-1.cfg.log" || { echo "  [FAIL] configure lacks '${w}'"; FAIL=1; }; done
grep -qF -- "R0572 ext drives: OFF" "${OUT}/off-1.cfg.log" && echo "  [PASS] the F configuration with the drives OFF (R0572 ext drives: OFF), name ${NAME}, disk=${WB13}" || { echo "  [FAIL] the configure log does not say 'R0572 ext drives: OFF'"; FAIL=1; }
grep -qaF " ext-drives=on" "${S1}" && { echo "  [FAIL] the OFF image carries the token ext-drives=on"; FAIL=1; }
cmp "${S1}" "${S2}" && echo "  [PASS] the OFF image built twice is cmp-identical (kernel8.img $(sha "${S1}"))" || { echo "  [FAIL] the two OFF builds differ"; FAIL=1; }
cmp "${OUT}/off-1/aminds_rpi4_boot.elf" "${OUT}/off-2/aminds_rpi4_boot.elf" && echo "  [PASS] the two ELFs are cmp-identical ($(sha "${OUT}/off-1/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] the two ELFs differ"; FAIL=1; }
if [ -f "${DELIVERED}" ]; then
    if cmp "${S1}" "${DELIVERED}"; then echo "  [PASS] THE FILE: the OFF image is cmp-IDENTICAL to the delivered ${DELIVERED##*/} ($(sha "${DELIVERED}"))"
    else echo "  [FAIL] THE FILE: the OFF image differs from the delivered ${DELIVERED##*/}"; FAIL=1; fi
    [ "$(sha "${DELIVERED}")" = "${DELIVERED_SHA}" ] || { echo "  [FAIL] the delivered file's sha256 is not ${DELIVERED_SHA}"; FAIL=1; }
else echo "  [FAIL] the delivered image ${DELIVERED} is not there (read only)"; FAIL=1; fi
if cmp -s "${S1}" "${D}"; then echo "  [FAIL] the default build (the drives on) equals the OFF image"; FAIL=1
else echo "  [PASS] the default build (the computed default, the drives ON) differs from the OFF image ($(stat -c %s "${D}") vs $(stat -c %s "${S1}") bytes, sha256 $(sha "${D}"))"; fi
grep -qF -- "R0572 ext drives: ON" "${OUT}/default.cfg.log" && grep -qaF " ext-drives=on " "${D}" && echo "  [PASS] the default build says ext-drives=on in its banner" || { echo "  [FAIL] the default build lacks the ON witnesses"; FAIL=1; }
printf 'OFF %s %s %s %s\nDEFAULT %s %s\n' "${NAME}" "$(stat -c %s "${S1}")" "$(sha "${S1}")" "$(sha "${OUT}/off-1/aminds_rpi4_boot.elf")" "$(sha "${D}")" "$(sha "${OUT}/default/aminds_rpi4_boot.elf")" > "${OUT}/shipped_r0572_off.txt"; cat "${OUT}/shipped_r0572_off.txt"
[ "${FAIL}" -eq 0 ] && echo "R0572 SHIPPED OFF: ALL CHECKS PASS" || echo "R0572 SHIPPED OFF: FAIL"
exit ${FAIL}
