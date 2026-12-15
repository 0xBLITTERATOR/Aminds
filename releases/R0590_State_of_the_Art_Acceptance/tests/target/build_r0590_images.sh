#!/usr/bin/env bash
#
# build_r0590_images.sh - R0590 Gate 3 (State of the Art, the final acceptance sitting): the F and H images of the FIVE-row sitting, from a COMMIT, in a clean clone outside every work tree.
# COPY-ADAPTED from R0588's build_r0588_images.sh (read, not edited; names r0588 -> r0590, the U step added at the end); R0588's header follows. R0586's
# build_r0586_images.sh, read, not edited: the same recipes (F = the shipped configuration; H = the cores hash image with the USB input, R0577's H+U recipe), the
# disk State of the Art, no machine change (the Gate adds no src/ line), the shipped config.txt (arm_boost=1) with only kernel= changed:
#   F  the shipped configuration (the USB image: host, keyboard, mouse, pads, external drives; the cores, the flip core with the cut, the disk menu ON) on
#      State of the Art (Spaceballs): the F row (clause F: ratio, late and dropped fields over the whole demo), name r0590-f, folder kernel8-r0590-f-sota;
#   H  the cores hash image WITH THE USB INPUT (the flip core off) on State of the Art: the board Oracle row (clause C), name r0590-h, folder kernel8-r0590-h-sota;
# then refexport_new, refexport_xd and oracle (build-r0590-cmp, kept at the images' identity for the H row's board_compare after the sitting).
# One folder per kernel, kernel8-r0590-<kind>-sota/, the kernel under that name, a config.txt (the source config.txt with only kernel= changed, plus a first
# comment line naming the row and the log) and a SHA256SUMS; a top-level SHA256SUMS. SOURCE_DATE_EPOCH fixed.
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat. Bare-Metal Target Validation is Francesco's alone.
# Usage: bash build_r0590_images.sh <commit> <out-dir>  (build directories in <out-dir>.build/)
set -u
# safe_rmtree: removes ONE absolute path, only if it lies under /home/francesco/aminds-build/r0590-g3/ or is this run's mktemp directory (r0590_img.*); python3
# shutil.rmtree, no rm by variable
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); ok = p.startswith("/home/francesco/aminds-build/r0590-g3/") or os.path.basename(p).startswith("r0590_img.")
if not ok or p.rstrip("/") in ("/home/francesco/aminds-build/r0590-g3",):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + "\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True) if os.path.isdir(p) else (os.path.exists(p) and os.unlink(p))' "$1"; }
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0590_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
SOTA="State of the Art (Spaceballs).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0590_img.XXXXXX")"; trap 'safe_rmtree "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0590 build_r0590_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    safe_rmtree "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0590_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
deliver() {   # deliver <folder> <boot line> <build dir>
    local f="$1" line="$2" img="${4:-${B}/$3/kernel8.img}"
    safe_rmtree "${OUT:?}/${f}"; mkdir -p "${OUT}/${f}"
    cp "${img}" "${OUT}/${f}/${f}.img"
    { echo "# ${line}"; sed -e "s/^kernel=kernel8\.img$/kernel=${f}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${OUT}/${f}/config.txt"
    [ "$(grep -c '^kernel=' "${OUT}/${f}/config.txt")" = 1 ] && grep -qx "kernel=${f}.img" "${OUT}/${f}/config.txt" \
        && grep -qx "arm_boost=1" "${OUT}/${f}/config.txt" \
        && [ "$(diff <(sed 1d "${OUT}/${f}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
        && echo "  [PASS] ${f}/config.txt: src/hal/rpi4/config.txt with only kernel= changed (kernel=${f}.img), arm_boost=1 kept, plus the first comment line" \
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
    ROWS="${ROWS}${k} ${dd} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) elf $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
F_ARGS=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON")
fimg() {   # fimg <folder> <dir> <disk> <boot line>
    build "$2" r0590-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" \
      && check F "$2" r0590-f "$3" "${F_ARGS[@]}" \
      && deliver "$1" "$4" "$2"
}
himg() {   # himg <folder> <dir> <disk> <boot line>
    build "$2" r0590-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON \
        -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON \
      && check H "$2" r0590-h "$3" "R0546 flip: OFF" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0522 board hash image: ON" \
      && deliver "$1" "$4" "$2"
}
fimg kernel8-r0590-f-sota build-r0590-f-sota "${SOTA}" "R0590 riga 1: kernel8-r0590-f-sota.img, immagine F (configurazione consegnata, arm_boost=1, menu attivo), State of the Art dall'accensione, nessun input, fino a quando l'ultima riga di stato porta t=270 o piu' (circa 5 minuti); log r0590_f_sota.log"
himg kernel8-r0590-h-sota build-r0590-h-sota "${SOTA}" "R0590 riga 2: kernel8-r0590-h-sota.img, immagine H (hash della scheda, Oracolo), State of the Art, nessun input, circa 5 minuti dall'accensione; log r0590_h_sota.log"
# the comparison tools (the H row's board_compare reads refexport_new / refexport_xd at the same id); kept after the sitting
D="${B}/build-r0590-cmp"; safe_rmtree "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-Wno-error=maybe-uninitialized > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0590_J:-3}" --target refexport_new refexport_xd oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
for x in refexport_new refexport_xd; do
    XID="$("${D}/${x}" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
    [ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0590-cmp: ${x} --version is ${XID:0:12}..., the H image's identity" || { echo "  [FAIL] build-r0590-cmp: ${x} --version is '${XID}', not ${CC}"; FAIL=1; }
done
# the three U images (AU-9: the U images at the SAME commit as the F and H images): build_u_images_r0589.sh --prefix r0590, called from the clean clone at the commit; it reproduces the shipped
# sha256 first (the state file's "What ships" line at the commit) and refuses to go on if it does not; its own logs and the ELFs stay in ${B}/u
UOUT="${B}/u"; mkdir -p "${UOUT}"
SHIPLINE="$(git -C "${T}" show "${CC}:STATE_OF_THE_ART_MILESTONE_STATE.md" | grep -m1 '^- \*\*What ships\.\*\*')"
SHIPSHA="$(echo "${SHIPLINE}" | grep -oE 'sha256 `[0-9a-f]{64}' | head -1 | grep -oE '[0-9a-f]{64}')"
SHIPNAME="$(echo "${SHIPLINE}" | grep -oE 'kernel8-r[0-9]{4}-shipped\.img' | head -1 | sed 's/^kernel8-\(r[0-9]*\)-shipped\.img$/\1-f/')"
echo "  [INFO] the shipped image at ${CC:0:12}: build name ${SHIPNAME}, sha256 ${SHIPSHA}"
if [ -n "${SHIPSHA}" ] && [ -n "${SHIPNAME}" ] && bash "${T}/releases/R0589_Unpaced_Capacity/tests/target/build_u_images_r0589.sh" "${CC}" "${UOUT}" "${SHIPNAME}" "${SHIPSHA}" --prefix r0590 > "${B}/u_build.out" 2>&1; then
    echo "  [PASS] build_u_images_r0589.sh --prefix r0590: $(tail -1 "${B}/u_build.out")"
else echo "  [FAIL] build_u_images_r0589.sh --prefix r0590: $(grep -m2 -E 'FAIL' "${B}/u_build.out" | tr '\n' ' ')"; FAIL=1; fi
cp "${UOUT}/u_images_record.txt" "${OUT}/u_images_record.txt" 2>/dev/null
for t in sota:"State of the Art (Spaceballs).adf":3:270:"State of the Art" capricorn:"Capricorn One (Cydonia).adf":4:205:"Capricorn One" wb13:"Wb13_1.adf":5:200:"Workbench 1.3"; do
    IFS=: read -r tn disk row stop label <<< "${t}"
    n="r0590-u-${tn}"
    if [ -f "${UOUT}/${n}/kernel8-${n}.img" ]; then
        deliver "kernel8-${n}" "R0590 riga ${row}: kernel8-${n}.img, immagine U (non ritmata: uno strumento, mai l'immagine consegnata), ${label}, nessun input, fino a quando l'ultima riga di stato porta t=${stop} o piu'; log r0590_u_${tn}.log" "-" "${UOUT}/${n}/kernel8-${n}.img"
        ROWS="${ROWS}U ${n} ${n} \"${disk}\" $(stat -c %s "${UOUT}/${n}/kernel8-${n}.img") $(sha256sum "${UOUT}/${n}/kernel8-${n}.img" | cut -d' ' -f1) elf $(sha256sum "${UOUT}/${n}/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"
    else echo "  [FAIL] no ${n} image"; FAIL=1; fi
done
(cd "${OUT}" && sha256sum kernel8-r0590-*/kernel8-r0590-*.img kernel8-r0590-*/config.txt > SHA256SUMS)
(cd "${OUT}" && sha256sum -c --quiet SHA256SUMS) && echo "  [PASS] SHA256SUMS (relative paths): sha256sum -c OK" || { echo "  [FAIL] sha256sum -c"; FAIL=1; }
for f in "${OUT}"/kernel8-r0590-*/; do (cd "${f}" && sha256sum -c --quiet SHA256SUMS) || { echo "  [FAIL] ${f}SHA256SUMS"; FAIL=1; }; done
printf '# R0590 board images from %s (build_r0590_images.sh): arm dir name "disk" bytes sha256 elf elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0590_images.txt"
cat "${OUT}/r0590_images.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0590 IMAGES: ALL CHECKS PASS" || echo "R0590 IMAGES: FAIL"
exit "${FAIL}"
