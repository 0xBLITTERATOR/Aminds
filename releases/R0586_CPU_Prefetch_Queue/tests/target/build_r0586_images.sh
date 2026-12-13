#!/usr/bin/env bash
#
# build_r0586_images.sh - R0586 Gate 3 (ADR-0035 A1, CC-51; spec section 9, his Gate 1 criterion "a: confermo con l'aggiunta (Recommended)" and Gate 0's "a: Spooky + King's
# Quest I (Recommended)"; R0585's build_r0585_images.sh, read, not edited): the board images for Francesco's sitting, from a COMMIT, in a clean clone outside every work tree:
#   F  the shipped configuration (the USB image: host, keyboard, mouse, pads, external drives; the cores, the flip core with the cut, the disk menu ON) on Spooky Town: the rule-L
#      row (mandatory: the CPU's hot path changes, check_cck_structure.sh reads its verdict), name r0586-f, folder kernel8-r0586-f-spooky;
#   H  the cores hash image WITH THE USB INPUT (R0577's H+U recipe, as R0585's H; the flip core off) on King's Quest I (Kq.adf): the board Oracle with NO input (the rule fires
#      in the boot, no click is needed; the USB options are kept so the image is R0585's sat H recipe, its input computed as the shipped one), name r0586-h, folder
#      kernel8-r0586-h-kq1;
#   S  the shipped image: the F configuration with Workbench 1.3 as the power-on diskette, name r0586-f, folder kernel8-r0586-shipped (the freeze's candidate, NOT a sitting row);
# then refexport_new and oracle (build-r0586-cmp, kept at the images' identity for the H row's board_compare after the sitting), and check_cck_structure.sh on S against R0585's
# F image ELF (the pinned base since R0585's freeze, sha256 checked) and, as information, against R0585's shipped ELF, the verdicts RECORDED (SC1, SC2), never re-based.
# The layout of 2026-11-21: one folder per kernel, kernel8-r0586-<kind>-<title>/, the kernel under that name, a config.txt (the source config.txt with only kernel=
# changed, plus a first comment line naming the boot) and a SHA256SUMS; a top-level SHA256SUMS. SOURCE_DATE_EPOCH fixed.
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat. Bare-Metal Target Validation is Francesco's alone.
# Usage: bash build_r0586_images.sh <commit> <out-dir>  (build directories in <out-dir>.build/)
set -u
# safe_rmtree: removes ONE absolute path, only if it lies under /home/francesco/aminds-build/r0586-g3/ or is this run's mktemp directory (r0586_img.*); python3
# shutil.rmtree, no rm by variable (the project's rule for this Gate)
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); ok = p.startswith("/home/francesco/aminds-build/r0586-g3/") or os.path.basename(p).startswith("r0586_img.")
if not ok or p.rstrip("/") in ("/home/francesco/aminds-build/r0586-g3",):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + "\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True) if os.path.isdir(p) else (os.path.exists(p) and os.unlink(p))' "$1"; }
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0586_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; KQ1="Kq.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0586_img.XXXXXX")"; trap 'safe_rmtree "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0586 build_r0586_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    safe_rmtree "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0586_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
deliver() {   # deliver <folder> <boot line>: the folder layout of 2026-11-21
    local f="$1" line="$2" img="${B}/$3/kernel8.img"
    safe_rmtree "${OUT:?}/${f}"; mkdir -p "${OUT}/${f}"
    cp "${img}" "${OUT}/${f}/${f}.img"
    { echo "# ${line}"; sed -e "s/^kernel=kernel8\.img$/kernel=${f}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${OUT}/${f}/config.txt"
    [ "$(grep -c '^kernel=' "${OUT}/${f}/config.txt")" = 1 ] && grep -qx "kernel=${f}.img" "${OUT}/${f}/config.txt" \
        && [ "$(diff <(sed 1d "${OUT}/${f}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
        && echo "  [PASS] ${f}/config.txt: src/hal/rpi4/config.txt with only kernel= changed (kernel=${f}.img), plus the first comment line" \
        || { echo "  [FAIL] ${f}/config.txt is not the source config.txt with only kernel= changed"; FAIL=1; }
    (cd "${OUT}/${f}" && sha256sum "${f}.img" config.txt > SHA256SUMS)
}
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${B}/$2/kernel8.img" elf="${B}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${B}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    grep -qaF " disk-menu=on" "${img}" || { ok=0; why="${why} [no disk-menu=on]"; }
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    if [ "${k}" != H ]; then grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }; grep -qa "core0-probe=on" "${img}" && { ok=0; why="${why} [core0-probe=on in an F image]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}; disk-menu=on$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${B}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${B}/${dd}.bi.log"))"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "${k}" != H ] && [ -n "${TID_BASE_ELF:-}" ] && [ -n "${TID_BASE_IMG:-}" ]; then
        if bash "${T}/releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh" --identity "${TID_BASE_ELF}" "${TID_BASE_IMG}" "${elf}" "${T}/src/hal/rpi4/am_fb_rpi4.c" > "${B}/${dd}.tid.log" 2>&1; then
            echo "  [PASS] ${k} ${dd}: T-ID identity form against the shipped base ($(grep -c '\[PASS\]' "${B}/${dd}.tid.log") PASS lines)"
        else echo "  [FAIL] ${k} ${dd}: T-ID identity form: $(grep -m2 '\[FAIL\]' "${B}/${dd}.tid.log" | tr '\n' ' ') - ADR-0086 A1 returns this case to Gate 1"; FAIL=1; fi
    fi
    ROWS="${ROWS}${k} ${dd} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) elf $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
F_ARGS=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON")
fimg() {   # fimg <folder> <dir> <disk> <boot line>
    build "$2" r0586-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" \
      && check F "$2" r0586-f "$3" "${F_ARGS[@]}" \
      && deliver "$1" "$4" "$2"
}
himg() {   # himg <folder> <dir> <disk> <boot line>
    build "$2" r0586-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON \
        -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON \
      && check H "$2" r0586-h "$3" "R0546 flip: OFF" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0522 board hash image: ON" \
      && deliver "$1" "$4" "$2"
}
fimg kernel8-r0586-f-spooky build-r0586-f-spooky "${SPOOKY}" "R0586 riga 1: kernel8-r0586-f-spooky.img, immagine F (configurazione consegnata, menu attivo), Spooky Town fino alla fine, menu chiuso; log r0586_f_spooky.log"
himg kernel8-r0586-h-kq1 build-r0586-h-kq1 "${KQ1}" "R0586 riga 2: kernel8-r0586-h-kq1.img, immagine H (hash della scheda, Oracolo), King's Quest I, nessun input; log r0586_h_kq1.log"
fimg kernel8-r0586-shipped build-r0586-shipped "${WB13}" "R0586: kernel8-r0586-shipped.img, l'immagine consegnata (configurazione F), Workbench 1.3; non e' un avvio della seduta"
# the comparison tools (the H rows' board_compare reads refexport_new at the same id); kept after the sitting
D="${B}/build-r0586-cmp"; safe_rmtree "${D}"
# [R0586 Gate 3's return, 2026-12-13: refexport_xd added. Gate 4's reading found board_compare.sh REFUSING the sat H capture with this build ("no exporter at
#  .../refexport_xd"): a capture carrying an [XD] line (a board with an external drive configured) is replayed by refexport_xd (tools/board_compare.sh, R0571
#  spec 8.2), which this script did not build - a test-authoring defect of Gate 3, recorded in docs/gate3_record.txt section 37. Its id is checked like refexport_new's.]
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0586_J:-3}" --target refexport_new refexport_xd oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
for x in refexport_new refexport_xd; do
    XID="$("${D}/${x}" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
    [ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0586-cmp: ${x} --version is ${XID:0:12}..., the H images' identity" || { echo "  [FAIL] build-r0586-cmp: ${x} --version is '${XID}', not ${CC}"; FAIL=1; }
done
CCK_BASE_DIR="${CCK_BASE_ELF_DIR:-/home/francesco/aminds-build/r0585-g3/images/out.build/build-r0585-f-spooky}"
CCK_BASE_ELF_SHA="a95acd53179822ecf99b47dee600e3a8806c1d69f60dbd571cdeb51f15af2294"   # check_cck_structure.sh's BASE_ELF since R0585's freeze (R0585's sat F Spooky image r0585-f; the base MOVED from R0584's d27969dc...)
if [ -f "${CCK_BASE_DIR}/aminds_rpi4_boot.elf" ] && [ "$(sha256sum "${CCK_BASE_DIR}/aminds_rpi4_boot.elf" | cut -d' ' -f1)" = "${CCK_BASE_ELF_SHA}" ]; then
    S="${B}/build-r0586-shipped"
    bash "${T}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh" --img "${S}/kernel8.img" "${CCK_BASE_DIR}/aminds_rpi4_boot.elf" "${S}/aminds_rpi4_boot.elf" > "${OUT}/cck_shipped_vs_r0585base.txt" 2>&1
    echo "  [INFO] check_cck_structure.sh strict, the shipped image against R0585's F ELF: rc $?$(tail -1 "${OUT}/cck_shipped_vs_r0585base.txt")"
R85ELF="${CCK_R0585_ELF:-/home/francesco/aminds-build/r0585-g3/images/out.build/build-r0585-shipped/aminds_rpi4_boot.elf}"   # R0586 Gate 3: was build-r0586-shipped (a test-authoring slip, found on reading before the run)
if [ -f "${R85ELF}" ] && [ -f "${B}/build-r0586-shipped/kernel8.img" ]; then
    bash "${T}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh" --img "${B}/build-r0586-shipped/kernel8.img" "${R85ELF}" "${B}/build-r0586-shipped/aminds_rpi4_boot.elf" > "${OUT}/cck_shipped_vs_r0585.txt" 2>&1
    echo "  [INFO] check_cck_structure.sh strict, the shipped image against R0585's shipped ELF ($(sha256sum "${R85ELF}" | cut -c1-12)...), information only: rc $?$(tail -1 "${OUT}/cck_shipped_vs_r0585.txt")"
fi
else echo "  [FAIL] the pinned structure base ELF (${CCK_BASE_ELF_SHA:0:16}...) is not at ${CCK_BASE_DIR}"; FAIL=1; fi
(cd "${OUT}" && sha256sum kernel8-r0586-*/kernel8-r0586-*.img kernel8-r0586-*/config.txt > SHA256SUMS)
(cd "${OUT}" && sha256sum -c --quiet SHA256SUMS) && echo "  [PASS] SHA256SUMS (relative paths): sha256sum -c OK" || { echo "  [FAIL] sha256sum -c"; FAIL=1; }
for f in "${OUT}"/kernel8-r0586-*/; do (cd "${f}" && sha256sum -c --quiet SHA256SUMS) || { echo "  [FAIL] ${f}SHA256SUMS"; FAIL=1; }; done
printf '# R0586 board images from %s (build_r0586_images.sh): arm dir name "disk" bytes sha256 elf elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0586_images.txt"
cat "${OUT}/r0586_images.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0586 IMAGES: ALL CHECKS PASS" || echo "R0586 IMAGES: FAIL"
exit "${FAIL}"
