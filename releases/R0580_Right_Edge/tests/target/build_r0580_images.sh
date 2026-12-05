#!/usr/bin/env bash
#
# build_r0580_images.sh - R0580 Gate 3 (ADR-0037 Amendment A3 and the ninth Frozen Reference correction, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)";
# specs/right_edge.txt sections 8-9, RE-ID, RE-L.3, RE-L.3b; docs/gate1/sitting_plan.txt revision 5; R0579's build_r0579_images.sh the pattern, which it does not edit).
# Model in force: Opus 5.5. THE IMAGES OF ONE COMMIT, the three boots of the sitting S1:
#   r0580-h  boot 1, the board Oracle: R0563's H recipe (-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; the hash image
#            computes the USB options OFF, so its input is the Pico's, src/hal/rpi4/CMakeLists.txt's predicate S), DF0 State of the Art     folder deliver/kernel8-r0580-h/
#   r0580-f  boot 2, the default configure (the shipped USB image), DF0 name Wb13_1.adf (the card's copy of Spooky Town)                    folder deliver/kernel8-r0580-f/
#   r0580-p  boot 3, -DAMINDS_USB_HOST=OFF (the RP2040 image), DF0 Wb13_1.adf                                                                folder deliver/kernel8-r0580-p/
# and the bases of the structure readings (RE-L.3, RE-L.3b (5)):
#   base-f   from <base-commit> (main after R0579's freeze), the default configure under the name r0579-f: must be kernel8-r0579-shipped.img's bytes (3ecee0f0...)
#   base-p   from <p-base-commit> (R0579's merged base 98c83637, whose RP2040 recipe is kernel8-r0575-shipped's code), name r0575-f, -DAMINDS_USB_HOST=OFF: must be
#            kernel8-r0575-shipped.img's bytes (854bb47b...)
#   arm-79   R0579's KEPT P build (R0579 tests/target/r0579_images.txt): /home/francesco/aminds-build/r0579-images-m/build/p-1, its kernel8.img must be 673abf22...
# From a CLONE at each commit outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM and the diskettes by name, read in place; every R0580 image built TWICE
# and cmp-identical; tools/check_rpi4_boot_image.sh on each; the configure witnesses and banner tokens; check_cck_structure.sh (R0563, strict mode with --img) F against
# base-f, P against base-p AND against arm-79 (RE-L.3b (5)); the verdicts are RECORDED (a DIFFERS is cited by the run sheet, not a failure of this script).
# NEVER writes to the delivery directory /home/francesco/aminds-target-images (the coordinator delivers). Usage:
#   bash build_r0580_images.sh <commit> <base-commit> <p-base-commit> <out-dir>      (R0580_J = make jobs, default 2)
# [Gate 3 round 2 (spec revision 5.3; sitting plan revision 5.3, the sitting S2): R0580_SITTING (default S1) names the sitting in config.txt's first line, and
#  R0580_SUFFIX (default empty) is appended to the delivery folder's and the kernel file's name - S2 builds with R0580_SITTING=S2 R0580_SUFFIX=2, giving
#  deliver/kernel8-r0580-{h,f,p}2/kernel8-r0580-{h,f,p}2.img. The images' banner names (r0580-h, r0580-f, r0580-p) are unchanged: the readers check them.]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0580_images.sh <commit> <base-commit> <p-base-commit> <out-dir>}"; BC="${2:?usage}"; PC="${3:?usage}"
mkdir -p "${4:?usage}"; OUT="$(cd "$4" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
F_SHIPPED_SHA="3ecee0f01d91aae74664f4fdfcdd604833664636990760bb45063b57212f0dd1"   # kernel8-r0579-shipped.img (the USB image in force)
P_SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (the RP2040 image in force)
ARM79="/home/francesco/aminds-build/r0579-images-m/build/p-1"; ARM79_SHA="673abf22d9e939bc32ae4155c16b9185e77cad833947ca12431be14ae105b547"
CCK="${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
HOPTS="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BB="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit"; exit 2; }
PB="$(git -C "${REPO}" rev-parse --verify "${PC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${PC} is not a commit"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0580.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for s in t b p; do
    case "${s}" in t) r="${CC}";; b) r="${BB}";; p) r="${PB}";; esac
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${s}" && git -C "${X}/${s}" checkout --quiet --detach "${r}" || { echo "[FAIL] cannot clone ${REPO} at ${r}"; exit 2; }
    [ -z "$(git -C "${X}/${s}" status --porcelain)" ] || { echo "[FAIL] the clone at ${r} is not clean"; exit 2; }
done
echo "=== build_r0580_images.sh from ${CC} (base ${BB}, P base ${PB}); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <tree> <dir> <name> <disk> <extra cmake args...>
    local tr="$1" dd="${OUT}/build/$2" nm="$3" dk="$4"; shift 4
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${dk}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0580_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
build "${X}/b" base-f r0579-f Wb13_1.adf || exit 1
build "${X}/p" base-p r0575-f Wb13_1.adf -DAMINDS_USB_HOST=OFF || exit 1
for k in f p; do
    want="${F_SHIPPED_SHA}"; [ "${k}" = p ] && want="${P_SHIPPED_SHA}"
    got="$(sha "${OUT}/build/base-${k}/kernel8.img")"
    [ "${got}" = "${want}" ] && echo "  [PASS] base-${k}: sha256 ${got} = the shipped $( [ "${k}" = f ] && echo 'USB image kernel8-r0579-shipped' || echo 'RP2040 image kernel8-r0575-shipped')'s" \
        || { echo "  [FAIL] base-${k}: sha256 ${got} is not the shipped image's ${want}"; FAIL=1; }
done
if [ -f "${ARM79}/kernel8.img" ] && [ "$(sha "${ARM79}/kernel8.img")" = "${ARM79_SHA}" ]; then echo "  [PASS] arm-79: R0579's kept P build ${ARM79}, kernel8.img sha256 ${ARM79_SHA}"
else echo "  [FAIL] arm-79: R0579's kept P build is absent or not ${ARM79_SHA} (RE-L.3b (5): a Gate 3 stop)"; FAIL=1; fi
for k in h f p; do
    case "${k}" in
        h) nm="r0580-h"; dk="State of the Art (Spaceballs).adf"; extra="${HOPTS}";;
        f) nm="r0580-f"; dk="Wb13_1.adf"; extra="";;
        p) nm="r0580-p"; dk="Wb13_1.adf"; extra="-DAMINDS_USB_HOST=OFF";;
    esac
    # shellcheck disable=SC2086
    for n in 1 2; do build "${X}/t" "${k}-${n}" "${nm}" "${dk}" ${extra}; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"; img="${a}/kernel8.img"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    rm -r "${b}"
    ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
    echo "  [INFO] ${nm} banner: ${ban}"
    if grep -qaF "[R0579] presented area: " "${img}" && ! grep -qaF "[R0550] presented area: " "${img}"; then echo "  [PASS] ${nm}: the area line's literal [R0579] is in the image, [R0550] is not"
    else echo "  [FAIL] ${nm}: the area line's literal"; FAIL=1; fi
    case "${k}" in
        f)  ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            printf '%s' "${ban}" | grep -qF " flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf" || ok=0
            grep -qaF "board-hash=on" "${img}" && ok=0
            grep -qaF "r0580-f" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0580-f: the shipped configure - USB, drives, flip core with the cut, cores, menu; no board-hash" || { echo "  [FAIL] r0580-f: a witness is missing or wrong"; FAIL=1; };;
        p)  ok=1; for w in "R0568 usb host" "R0573 usb kbd" "R0574 usb ptr" "R0576 usb pad" "R0578 usb pad2"; do grep -qF -- "${w}: ON" "${a}.cfg.log" && ok=0; done
            grep -qaF " usb-" "${img}" && ok=0
            for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            grep -qaF "r0580-p" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0580-p: no USB witness ON or banner token; flip core with the cut, cores, menu (the RP2040 image's configure)" || { echo "  [FAIL] r0580-p: a witness"; FAIL=1; };;
        h)  ok=1; for w in "R0546 flip: OFF" "R0542 cores: ON" "R0522 board hash image: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            grep -qF -- "R0568 usb host: ON" "${a}.cfg.log" && ok=0
            grep -qaF "board-hash=on id=${CC}" "${img}" || ok=0
            grep -qaF "disk=State of the Art (Spaceballs).adf" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0580-h: the board hash with the cores, NO flip core, NO USB host (the Pico's input), board-hash=on id=${CC:0:12}, DF0 State of the Art" || { echo "  [FAIL] r0580-h: a witness"; FAIL=1; };;
    esac
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${X}/t/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
done
cck() {   # cck <label> <candidate dir> <base elf>
    local out="${OUT}/cck_$1.txt" rc v
    bash "${CCK}" --img "$2/kernel8.img" "$3" "$2/aminds_rpi4_boot.elf" > "${out}" 2>&1; rc=$?
    v="$(tail -1 "${out}")"
    case "${rc}" in
        0) echo "  [INFO] check_cck_structure.sh strict, $1: SAME - ${v}";;
        1) echo "  [INFO] check_cck_structure.sh strict, $1: DIFFERS - $(grep -m1 -E '\[(FAIL|DIFFERS)\]' "${out}" | sed 's/^ *//' | cut -c1-160) (cited by the run sheet, RE-L.3)";;
        *) echo "  [FAIL] check_cck_structure.sh could not read $1 (rc ${rc}): $(tail -2 "${out}" | tr '\n' ' ')"; FAIL=1;;
    esac
}
cck f_vs_base-f "${OUT}/build/f-1" "${OUT}/build/base-f/aminds_rpi4_boot.elf"
cck p_vs_base-p "${OUT}/build/p-1" "${OUT}/build/base-p/aminds_rpi4_boot.elf"
cck p_vs_arm-79 "${OUT}/build/p-1" "${ARM79}/aminds_rpi4_boot.elf"
SIT="${R0580_SITTING:-S1}"; SFX="${R0580_SUFFIX:-}"
for k in h f p; do
    kn="kernel8-r0580-${k}${SFX}"
    f="${OUT}/deliver/${kn}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${OUT}/build/${k}-1/kernel8.img" "${f}/${kn}.img"
    { printf '# Immagine della seduta %s di R0580 (r0580-%s) - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${SIT}" "${k}" "${kn}"
      sed "s/^kernel=.*/kernel=${kn}.img/" "${X}/t/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "${kn}.img" config.txt > SHA256SUMS )
    echo "  r0580-${k} (${kn}): $(stat -c %s "${f}/${kn}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
