#!/usr/bin/env bash
#
# build_r0579_images.sh - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt revision 4,
# section 6, VA-10.3 .. VA-10.5; R0577's build_images_r0577.sh the pattern, which it does not edit). Model in force: Opus 5.5. THE IMAGES OF ONE COMMIT:
#   r0579-f  the default configure (the shipped USB image: USB host input, the external drives, the F12 menu, the flip core and the cut, the cores),
#            DF0 name Wb13_1.adf (the card's Wb13_1.adf is the Spooky Town copy for the sitting)      the sitting's ONE boot   folder deliver/kernel8-r0579-f/
#   r0579-p  -DAMINDS_USB_HOST=OFF (the RP2040 image rebuilt from the same tree), DF0 Wb13_1.adf     BUILT AND KEPT, NOT delivered, NOT booted (his P a,
#            "a: non adesso (Recommended)"; VA-10.5): its bytes stay in <out-dir>/build/p-1, its size and sha256 go to r0579_images.txt, and check_cck_structure.sh
#            (R0563, strict mode) is run on it against the RP2040 image of the BASE commit (which must be kernel8-r0575-shipped.img's bytes) - the R0579-only arm (m-6a)
#   r0579-h  H+U (R0577's DS-5.1 options and the four USB options), DF0 Capricorn One - built for the identity row only (VA-10.4), never delivered
#   and, from <base-commit>: base-f (the default configure; must be kernel8-r0577-shipped.img's bytes when the base is R0577's code) and base-p (the RP2040
#   recipe; must be kernel8-r0575-shipped.img's bytes), the two bases of the strict structure readings.
# From a CLONE at each commit outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM and the diskettes by name, read in place; every R0579
# image built TWICE and cmp-identical; tools/check_rpi4_boot_image.sh on each; the configure witnesses, the banner tokens, the boot line's literal
# "[R0579] presented area: " present and "[R0550] presented area: " absent (grep -a); check_cck_structure.sh strict F-vs-base-f and P-vs-base-p (the verdict
# is RECORDED, a DIFFERS is not a failure of this script: VA-10.3 asks that it be cited, ADR-0023 D-A3.8 item 4 (f)).
# NEVER writes to the delivery directory /home/francesco/aminds-target-images (the delivery of F follows R0578's integration and the rebuild on the new base,
# docs/gate3/gate3_record.txt). Usage: bash build_r0579_images.sh <commit> <base-commit> <out-dir>      (R0579_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0579_images.sh <commit> <base-commit> <out-dir>}"; BC="${2:?usage}"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
P_SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (the RP2040 image in force)
# [R0579's merge of main, 2026-12-04 (R0578 frozen and merged, 992bc2e0; gate3_record.txt section 11 item 4): base-f is now R0578's shipped image, built under its name r0578-f; the F witnesses
#  and banner add R0578's usb pad2 (ON by default), the P witnesses its absence. Was 9fb6c822... (kernel8-r0577-shipped.img, base-f named r0577-f, at Gate 3's base d8301e3e).]
F_SHIPPED_SHA="3c5fccc2fe3b0abbf6954eedb1bd5791147b86b949d3f5afe8bc1df1a258e898"   # kernel8-r0578-shipped.img (the USB image in force at R0579's merged base)
CCK="${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BB="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit of ${REPO}"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0579.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for s in t b; do
    r="${CC}"; [ "${s}" = b ] && r="${BB}"
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${s}" && git -C "${X}/${s}" checkout --quiet --detach "${r}" || { echo "[FAIL] cannot clone ${REPO} at ${r}"; exit 2; }
    [ -z "$(git -C "${X}/${s}" status --porcelain)" ] || { echo "[FAIL] the clone at ${r} is not clean"; exit 2; }
done
echo "=== build_r0579_images.sh from ${CC} (base ${BB}); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
build() {   # build <tree> <dir> <name> <disk> <extra cmake args...>
    local tr="$1" dd="${OUT}/build/$2" nm="$3" dk="$4"; shift 4
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${dk}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0579_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
# the two bases, from the base commit, under the names their shipped images carry
build "${X}/b" base-f r0578-f Wb13_1.adf || exit 1
build "${X}/b" base-p r0575-f Wb13_1.adf -DAMINDS_USB_HOST=OFF || exit 1
for k in f p; do
    want="${F_SHIPPED_SHA}"; [ "${k}" = p ] && want="${P_SHIPPED_SHA}"
    got="$(sha "${OUT}/build/base-${k}/kernel8.img")"
    [ "${got}" = "${want}" ] && echo "  [PASS] base-${k} (the base commit's $( [ "${k}" = f ] && echo 'shipped USB' || echo 'RP2040') recipe): sha256 ${got} = the shipped image's" \
        || { echo "  [FAIL] base-${k}: sha256 ${got} is not the shipped image's ${want} (the base is not what the board runs: the structure readings below have no base)"; FAIL=1; }
done
for k in f p h; do
    case "${k}" in
        f) nm="r0579-f"; dk="Wb13_1.adf"; extra="";;
        p) nm="r0579-p"; dk="Wb13_1.adf"; extra="-DAMINDS_USB_HOST=OFF";;
        h) nm="r0579-h"; dk="Capricorn One (Cydonia).adf"; extra="${H}";;
    esac
    # shellcheck disable=SC2086
    for n in 1 2; do build "${X}/t" "${k}-${n}" "${nm}" "${dk}" ${extra}; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"; img="${a}/kernel8.img"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    rm -r "${b}"   # the second build proved reproducibility; only build 1 is kept
    ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
    echo "  [INFO] ${nm} banner: ${ban}"
    if grep -qaF "[R0579] presented area: " "${img}" && ! grep -qaF "[R0550] presented area: " "${img}"; then echo "  [PASS] ${nm}: the boot line's literal [R0579] is in the image, [R0550] is not"
    else echo "  [FAIL] ${nm}: the boot line's literal"; FAIL=1; fi
    case "${k}" in
        f)  ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            printf '%s' "${ban}" | grep -qF " flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf" || ok=0
            grep -qaF "board-hash=on" "${img}" && ok=0
            grep -qaF "r0579-f" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0579-f: the shipped configure - USB, drives, flip core with the cut, cores, menu; no board-hash" || { echo "  [FAIL] r0579-f: a witness is missing or wrong"; FAIL=1; };;
        p)  ok=1; for w in "R0568 usb host" "R0573 usb kbd" "R0574 usb ptr" "R0576 usb pad" "R0578 usb pad2"; do grep -qF -- "${w}" "${a}.cfg.log" && ok=0; done
            grep -qaF " usb-" "${img}" && ok=0
            for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            [ "${ok}" = 1 ] && echo "  [PASS] r0579-p: no USB witness or banner token; flip core with the cut, cores, menu (the RP2040 image's configure)" || { echo "  [FAIL] r0579-p: a witness"; FAIL=1; };;
        h)  ok=1; for w in "R0568 usb host: ON" "R0546 flip: OFF" "R0542 cores: ON" "R0522 board hash image: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            grep -qaF "board-hash=on" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0579-h: H+U - USB, cores, the board hash, NO flip core" || { echo "  [FAIL] r0579-h: a witness"; FAIL=1; };;
    esac
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${X}/t/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
done
# the strict structure readings (R0563's comparator, strict mode with --img): recorded, a DIFFERS is cited (VA-10.3), not a failure here
for k in f p; do
    out="${OUT}/cck_${k}.txt"
    bash "${CCK}" --img "${OUT}/build/${k}-1/kernel8.img" "${OUT}/build/base-${k}/aminds_rpi4_boot.elf" "${OUT}/build/${k}-1/aminds_rpi4_boot.elf" > "${out}" 2>&1; rc=$?
    v="$(tail -1 "${out}")"
    case "${rc}" in
        0) echo "  [INFO] check_cck_structure.sh strict, r0579-${k} against base-${k}: ${v} (SC1 $(grep -m1 'SC1' "${out}" | sed 's/^ *//' | cut -c1-120))";;
        1) echo "  [INFO] check_cck_structure.sh strict, r0579-${k} against base-${k}: DIFFERS - $(grep -m1 -E '\[(FAIL|DIFFERS)\]' "${out}" | sed 's/^ *//' | cut -c1-160) (VA-10.3: cited by the run sheet)";;
        *) echo "  [FAIL] check_cck_structure.sh could not read r0579-${k} (rc ${rc}): $(tail -2 "${out}" | tr '\n' ' ')"; FAIL=1;;
    esac
done
# F into a folder of the out-dir (NOT the delivery directory)
f="${OUT}/deliver/kernel8-r0579-f"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
cp "${OUT}/build/f-1/kernel8.img" "${f}/kernel8-r0579-f.img"
{ printf '# Immagine della seduta S1 di R0579 (r0579-f: il quadro piu'"'"' largo, 784 x 512; l'"'"'immagine USB di serie con drive, menu, core dei fotogrammi) - il kernel di questa cartella e'"'"' kernel8-r0579-f.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n'
  sed "s/^kernel=.*/kernel=kernel8-r0579-f.img/" "${X}/t/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
( cd "${f}" && sha256sum kernel8-r0579-f.img config.txt > SHA256SUMS )
echo "  r0579-f: $(stat -c %s "${f}/kernel8-r0579-f.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
echo "  r0579-p KEPT (not delivered): ${OUT}/build/p-1/kernel8.img $(stat -c %s "${OUT}/build/p-1/kernel8.img") bytes, sha256 $(sha "${OUT}/build/p-1/kernel8.img"); ELF $(sha "${OUT}/build/p-1/aminds_rpi4_boot.elf")"
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
