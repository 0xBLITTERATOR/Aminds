#!/usr/bin/env bash
#
# build_r0563_v2a_image.sh - R0563, the RESEARCH image V2a (Roadmap section 6: no Gates, may be discarded; it changes no ratified text):
# ONE F image on Spooky Town from a commit of branch research-r0563-v2a (ADR-0023 A3 with derive_ipl's text as in main), for one board boot
# that tests the board investigation's hypothesis (docs/gate3_a3/board_investigation.md, section 7 A; the run sheet docs/gate3_a3/
# run_sheet_v2a.md; this cited run_sheet_v2a.txt, renamed .md, fixed 2026-11-21 after D-A3.8's Gate 2, C-7).
# build_r0563_a3_images.sh's recipe (its boot 1: the F configuration, cores, the flip core, the cut, the disk menu ON),
# with a distinct image name (banner tag) r0563v2a-f, from a clean clone outside every work tree; and beside it, from a clean clone of the
# shipped commit, the shipped code's F control on the same diskette (R0564's control recipe: name r0564-f, disk spooky_town_fixed.adf),
# which must be byte-identical to the image R0564 sat (357b3311...), the base of the structural check.
# Checks: the configure lines and banner tokens; tools/check_rpi4_boot_image.sh; with TID_BASE_ELF/TID_BASE_IMG, R0564's T-ID identity form;
# the -g identity (the same configuration with -g on compile and link must give the same kernel8.img byte for byte, so that a DWARF-attributed
# listing of the -g ELF describes the delivered bytes); check_cck_structure.sh --img on the DELIVERED image against the control's ELF
# (SC0-SC2 must PASS).
# Layout (his of 2026-11-21): <out-dir>/kernel8-r0563-x1-f-spooky-v2a/ with the kernel under that name, a config.txt (src/hal/rpi4/config.txt
# with only kernel= changed, plus a first Italian comment line naming the boot) and a SHA256SUMS; a top-level SHA256SUMS (relative paths).
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat.
# Usage: bash build_r0563_v2a_image.sh <research commit> <shipped commit> <out-dir>     (build directories in <out-dir>.build/)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0563_v2a_image.sh <research commit> <shipped commit> <out-dir>}"; M="${2:?usage}"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SPOOKY="spooky_town_fixed.adf"; NAME="kernel8-r0563-x1-f-spooky-v2a"; TAG="r0563v2a-f"
CONTROL_SAT=357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9   # R0564's sat F Spooky image = the shipped code (gate5_freeze.md)
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
MC="$(git -C "${REPO}" rev-parse --verify "${M}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${M} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0563v2a_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for p in "t:${CC}" "m:${MC}"; do
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${p%%:*}" && git -C "${X}/${p%%:*}" checkout --quiet --detach "${p#*:}" \
        || { echo "[FAIL] cannot clone ${REPO} at ${p#*:}"; exit 2; }
    [ -z "$(git -C "${X}/${p%%:*}" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone ${p%%:*} is not clean"; exit 2; }
done
T="${X}/t"
echo "=== R0563 research V2a: build_r0563_v2a_image.sh from ${CC:0:12} (control from ${MC:0:12}; clean clones outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <tree> <dir> <name> [options...]
    local s="$1" dd="${B}/$2" n="$3"; shift 3
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${s}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${s}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0563_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
DA=("-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}")
build "${T}" build-v2a "${TAG}" "${DA[@]}" || exit 1
build "${T}" build-v2a-g "${TAG}" "${DA[@]}" -DCMAKE_C_FLAGS=-g -DCMAKE_EXE_LINKER_FLAGS=-g || exit 1
build "${X}/m" build-control r0564-f "${DA[@]}" || exit 1
IMG="${B}/build-v2a/kernel8.img"; ELF="${B}/build-v2a/aminds_rpi4_boot.elf"
# the configure lines and the banner tokens (build_r0563_a3_images.sh's check for an F image)
ok=1; why=""
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${B}/build-v2a.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
grep -qaF -- "${TAG}" "${IMG}" || { ok=0; why="${why} [no name ${TAG}]"; }
grep -qaF -- "r0563a3-f" "${IMG}" && { ok=0; why="${why} [the A3 images' name r0563a3-f is in it]"; }
grep -qaF "disk=${SPOOKY}" "${IMG}" || { ok=0; why="${why} [no disk=${SPOOKY}]"; }
grep -qaF " disk-menu=on" "${IMG}" || { ok=0; why="${why} [no disk-menu=on]"; }
grep -qa "board-hash=on" "${IMG}" && { ok=0; why="${why} [board-hash=on in an F image]"; }
grep -qa "core0-probe=on" "${IMG}" && { ok=0; why="${why} [core0-probe=on in an F image]"; }
[ "${ok}" = 1 ] && echo "  [PASS] F build-v2a: configure 'R0546 flip: ON, cut: ON, cal: OFF' 'R0542 cores: ON' 'R0564 disk menu: ON'; name ${TAG}; disk=${SPOOKY}; disk-menu=on; no board-hash, no core0-probe" \
    || { echo "  [FAIL] F build-v2a:${why}"; FAIL=1; }
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${ELF}" "${IMG}" > "${B}/build-v2a.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/build-v2a.bi.log"; then
    echo "  [PASS] F build-v2a: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/build-v2a.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${B}/build-v2a.bi.log"))"
else echo "  [FAIL] F build-v2a: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/build-v2a.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
if [ -n "${TID_BASE_ELF:-}" ] && [ -n "${TID_BASE_IMG:-}" ]; then
    if bash "${T}/releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh" --identity "${TID_BASE_ELF}" "${TID_BASE_IMG}" "${ELF}" "${T}/src/hal/rpi4/am_fb_rpi4.c" > "${B}/build-v2a.tid.log" 2>&1; then
        echo "  [PASS] F build-v2a: T-ID identity form against the shipped base ($(grep -c '\[PASS\]' "${B}/build-v2a.tid.log") PASS lines)"
    else echo "  [FAIL] F build-v2a: T-ID identity form: $(grep -m2 '\[FAIL\]' "${B}/build-v2a.tid.log" | tr '\n' ' ')"; FAIL=1; fi
fi
cmp -s "${IMG}" "${B}/build-v2a-g/kernel8.img" && echo "  [PASS] the -g identity: the same configuration with -g on compile and link gives the same kernel8.img byte for byte ($(sha256sum "${IMG}" | cut -c1-16)...)" \
    || { echo "  [FAIL] the -g identity: the -g build's kernel8.img differs"; FAIL=1; }
CS="$(sha256sum "${B}/build-control/kernel8.img" | cut -d' ' -f1)"
[ "${CS}" = "${CONTROL_SAT}" ] && echo "  [PASS] the control (shipped code ${MC:0:12}, name r0564-f, disk ${SPOOKY}) is byte-identical to R0564's sat F Spooky image ${CONTROL_SAT:0:16}..." \
    || { echo "  [FAIL] the control's kernel8.img is ${CS:0:16}..., not R0564's sat ${CONTROL_SAT:0:16}..."; FAIL=1; }
# deliver
f="${NAME}"; rm -rf "${OUT:?}/${f}"; mkdir -p "${OUT}/${f}"
cp "${IMG}" "${OUT}/${f}/${f}.img"
{ echo "# R0563 immagine di RICERCA V2a (non e' una release; ADR-0023 A3 con derive_ipl come in main) avvio x1: ${f}.img, immagine F (configurazione consegnata, menu attivo), Spooky Town, log r0563_x1_f_spooky_v2a.log"
  sed -e "s/^kernel=kernel8\.img$/kernel=${f}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${OUT}/${f}/config.txt"
[ "$(grep -c '^kernel=' "${OUT}/${f}/config.txt")" = 1 ] && grep -qx "kernel=${f}.img" "${OUT}/${f}/config.txt" \
    && [ "$(diff <(sed 1d "${OUT}/${f}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
    && echo "  [PASS] ${f}/config.txt: src/hal/rpi4/config.txt with only kernel= changed (kernel=${f}.img), plus the first comment line" \
    || { echo "  [FAIL] ${f}/config.txt is not the source config.txt with only kernel= changed"; FAIL=1; }
(cd "${OUT}/${f}" && sha256sum "${f}.img" config.txt > SHA256SUMS)
(cd "${OUT}" && sha256sum "${f}/${f}.img" "${f}/config.txt" > SHA256SUMS)
(cd "${OUT}" && sha256sum -c --quiet SHA256SUMS) && (cd "${OUT}/${f}" && sha256sum -c --quiet SHA256SUMS) && echo "  [PASS] SHA256SUMS (top level, relative paths, and the folder's): sha256sum -c OK" || { echo "  [FAIL] sha256sum -c"; FAIL=1; }
# the structural check on the delivered bytes
bash "${T}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh" --img "${OUT}/${f}/${f}.img" "${B}/build-control/aminds_rpi4_boot.elf" "${ELF}" > "${B}/cck_structure.log" 2>&1
grep -E '^\s*\[(PASS|FAIL|info)\]|check_cck_structure:' "${B}/cck_structure.log" | sed 's/^/    /'
grep -q '^check_cck_structure: PASS' "${B}/cck_structure.log" && echo "  [PASS] check_cck_structure.sh on the delivered image against the shipped code's control" \
    || { echo "  [FAIL] check_cck_structure.sh on the delivered image"; FAIL=1; }
printf '# R0563 research V2a image from %s (build_r0563_v2a_image.sh; control from %s)\nF %s %s "%s" %s %s elf %s\ncontrol %s %s\n' "${CC}" "${MC}" "${NAME}" "${TAG}" "${SPOOKY}" \
    "$(stat -c %s "${IMG}")" "$(sha256sum "${IMG}" | cut -d' ' -f1)" "$(sha256sum "${ELF}" | cut -d' ' -f1)" "${CS}" "$(sha256sum "${B}/build-control/aminds_rpi4_boot.elf" | cut -d' ' -f1)" > "${OUT}/r0563_v2a_image.txt"
cat "${OUT}/r0563_v2a_image.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0563 V2a RESEARCH IMAGE: ALL CHECKS PASS" || echo "R0563 V2a RESEARCH IMAGE: FAIL"
exit "${FAIL}"
