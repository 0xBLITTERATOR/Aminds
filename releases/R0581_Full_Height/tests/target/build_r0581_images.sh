#!/usr/bin/env bash
#
# build_r0581_images.sh - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
# specs/full_height.txt revision 3, sections 5-6, FH-I.3 .. FH-I.5, 7.6; docs/gate1/sitting_plan.txt revision 3; R0580's build_r0580_images.sh the pattern, which it does
# not edit). Model in force: Opus 5.5. THE IMAGES OF ONE COMMIT, the ONE boot of the sitting S1:
#   r0581-f   the default configure (the shipped USB image: USB host, keyboard, mouse, pads, external drives, the F12 menu, flip core with the cut, cores),
#             DF0 name Wb13_1.adf (the card's copy of Spooky Town); built TWICE, cmp-identical                     folder deliver/kernel8-r0581-f/
#   base-f    from <base-commit> (main = the ratified commit f6cf921e), the default configure under the name r0580-f: must be kernel8-r0580-shipped.img's bytes
#             (db3098f4...); information for the structure reading beside the pinned base
#   p-compile -DAMINDS_USB_HOST=OFF (the RP2040 recipe), COMPILE-ONLY (FH-I.5, REVISION 2 m-10, his "Q-2 compila"): configured and built with the tree's -Werror,
#             nothing kept, nothing delivered (its build directory is removed)
# NO H image here (FH-I.4: identity_objects_r0581.sh --h builds it for the identity row only); NO P image (his "c: non mi serve piu' il Pico").
# From a CLONE at each commit outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM and the diskette by name, read in place; tools/check_rpi4_boot_image.sh;
# the configure witnesses and banner tokens; the boot-line literals in the image; check_cck_structure.sh (R0563, strict with --img) F against ITS pinned base (R0580's
# F Spooky image, ELF d474156a..., the base moved at R0580's freeze; read from CCK_BASE_ELF, default the kept build /home/francesco/aminds-build/r0580-cck-base/a, its
# sha256 checked) and, as information, against base-f; the verdicts are RECORDED (a DIFFERS is cited by the run sheet, FH-I.3, not a failure of this script); the
# delivered config.txt checked by check_config_r0581.sh (T-CONFIG on the delivered file, 7.6).
# NEVER writes to the delivery directory /home/francesco/aminds-target-images (the coordinator delivers). Usage:
# [Gate 3 ROUND 2 (his "Q-1 (b) alleggerisci", 2026-12-06; docs/gate3/round2_design.txt section 6; R0580 round 2's R0580_SITTING / R0580_SUFFIX the precedent):
#  R0581_SITTING (default S1) names the sitting in config.txt's first line; R0581_SUFFIX (default empty) is appended to the image NAME, the delivery folder and
#  the kernel file - S2 builds with R0581_SITTING=S2 R0581_SUFFIX=2, giving the banner r0581-f2 (UNLIKE R0580, the banner changes: the S2 readers want r0581-f2,
#  so booting S1's image by mistake reads WRONG-IMAGE) and deliver/kernel8-r0581-f2/kernel8-r0581-f2.img; R0581_NAME overrides the name. With a suffix (round 2's
#  images) one more row reads fb_on_line's disassembly in the F ELF: the quads' post-index "stp xN, xM, [xK], #16" stores - two adjacent (the doubled body) and
#  one more (the woven body) - and no FP/SIMD register operand in fb_on_line (general registers only; R-FLIP-SCAN's property, read here on the image).]
#   bash build_r0581_images.sh <commit> <base-commit> <out-dir>      (R0581_J = make jobs, default 2)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0581_images.sh <commit> <base-commit> <out-dir>}"; BC="${2:?usage}"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
F_SHIPPED_SHA="db3098f4f956ea11930241752aa261d312e83ba452f97017f9608913d6d9258b"   # kernel8-r0580-shipped.img (the USB image in force; CLAUDE.md item 1)
CCK_BASE_DIR="${CCK_BASE_ELF_DIR:-/home/francesco/aminds-build/r0580-cck-base/a}"
CCK_BASE_ELF_SHA="d474156ace019422bd9edcca9c7da50dc59628737eeb712da3d37c5c474eab2c"   # check_cck_structure.sh's BASE_ELF (R0580's F Spooky image)
CCK="${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BB="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0581.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for s in t b; do
    case "${s}" in t) r="${CC}";; b) r="${BB}";; esac
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${s}" && git -C "${X}/${s}" checkout --quiet --detach "${r}" || { echo "[FAIL] cannot clone ${REPO} at ${r}"; exit 2; }
    [ -z "$(git -C "${X}/${s}" status --porcelain)" ] || { echo "[FAIL] the clone at ${r} is not clean"; exit 2; }
done
echo "=== build_r0581_images.sh from ${CC} (base ${BB}); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <tree> <dir> <name> <disk> <extra cmake args...>
    local tr="$1" dd="${OUT}/build/$2" nm="$3" dk="$4"; shift 4
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${dk}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0581_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
build "${X}/b" base-f r0580-f Wb13_1.adf || exit 1
got="$(sha "${OUT}/build/base-f/kernel8.img")"
[ "${got}" = "${F_SHIPPED_SHA}" ] && echo "  [PASS] base-f: sha256 ${got} = the shipped USB image kernel8-r0580-shipped's" \
    || { echo "  [FAIL] base-f: sha256 ${got} is not the shipped image's ${F_SHIPPED_SHA}"; FAIL=1; }
SIT="${R0581_SITTING:-S1}"; SFX="${R0581_SUFFIX:-}"
nm="${R0581_NAME:-r0581-f${SFX}}"
for n in 1 2; do build "${X}/t" "f-${n}" "${nm}" Wb13_1.adf; done
[ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
a="${OUT}/build/f-1"; b="${OUT}/build/f-2"; img="${a}/kernel8.img"
cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
    && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
rm -r "${b}"
ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
echo "  [INFO] ${nm} banner: ${ban}"
ok=1
# TA-15 (Gate 3's first image run, 2026-12-06): this list had " request was granted height=", one witness for a phrase gp_tall_cause prints from two literals
# (" request was " and "granted height="): absent by construction, the image correct. Each literal is now its own witness.
for w in "[R0581] presented area: " " request was " "granted height=" ", a frame shorter than " " has no tail: no row follows it in its field; vertical blanking above line " " black lines" ", height="; do
    grep -qaF -- "${w}" "${img}" || { ok=0; echo "  [INFO] literal absent: ${w}"; }
done
for w in "[R0579] presented area: " "[R0550] presented area: "; do grep -qaF -- "${w}" "${img}" && { ok=0; echo "  [INFO] old literal present: ${w}"; }; done
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the boot line's literals ([R0581], the tall forms' words, the granted height) are in the image; [R0579] and [R0550] are not" || { echo "  [FAIL] ${nm}: the boot line's literals"; FAIL=1; }
ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
printf '%s' "${ban}" | grep -qF " flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf" || ok=0
grep -qaF "board-hash=on" "${img}" && ok=0
grep -qaF "${nm}" "${img}" || ok=0
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the shipped configure - USB, drives, flip core with the cut, cores, menu; no board-hash" || { echo "  [FAIL] ${nm}: a witness is missing or wrong"; FAIL=1; }
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${X}/t/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
    echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
if [ -n "${SFX}" ]; then   # round 2's images: the quads in the image (round2_design.txt section 6, THE IMAGE CHECK)
    sym="$("${TCBIN}/aarch64-none-elf-nm" "${a}/aminds_rpi4_boot.elf" | awk '$3 ~ /^fb_on_line(\.|$)/ { print $3 }')"
    if [ "$(printf '%s\n' "${sym}" | grep -c .)" != 1 ]; then echo "  [FAIL] ${nm}: fb_on_line is not exactly one symbol in the ELF (${sym//$'\n'/ })"; FAIL=1
    else
        "${TCBIN}/aarch64-none-elf-objdump" -d --disassemble="${sym}" "${a}/aminds_rpi4_boot.elf" > "${OUT}/build/${nm}.fb_on_line.dis"
        ops="$(awk -F'\t' 'NF >= 3 { print $3 "\t" $4 }' "${OUT}/build/${nm}.fb_on_line.dis")"
        nq="$(printf '%s\n' "${ops}" | grep -cE '^stp[[:space:]]+x[0-9]+, x[0-9]+, \[x[0-9]+\], #16$')"
        pair="$(printf '%s\n' "${ops}" | awk '{ q = ($0 ~ /^stp[[:space:]]+x[0-9]+, x[0-9]+, \[x[0-9]+\], #16$/); if (q && p) n++; p = q } END { print n + 0 }')"   # adjacent pairs
        nfp="$(printf '%s\n' "${ops}" | grep -cE '(^|[[:space:],[{])[qvdsbh][0-9]+([[:space:],.}\]]|$)')"
        if [ "${nq}" -ge 3 ] && [ "${pair}" -ge 1 ] && [ "${nfp}" = 0 ]; then
            echo "  [PASS] ${nm}: ${sym} carries ${nq} post-index 16-byte stp stores (the doubled body's adjacent pair and the woven body's) and 0 FP/SIMD register operands"
        else echo "  [FAIL] ${nm}: ${sym}: ${nq} post-index 16-byte stp stores (want >= 3, an adjacent pair), ${nfp} FP/SIMD operands (want 0)"; FAIL=1; fi
    fi
fi
# the RP2040 recipe: compile-only
if build "${X}/t" p-compile r0581-p-compile Wb13_1.adf -DAMINDS_USB_HOST=OFF; then
    echo "  [PASS] p-compile: -DAMINDS_USB_HOST=OFF configures and builds with the tree's flags ($(grep -c 'warning:' "${OUT}/build/p-compile.build.log") warnings); nothing kept"
fi
[ -e "${OUT}/build/p-compile" ] && rm -r "${OUT}/build/p-compile"
cck() {   # cck <label> <candidate dir> <base elf>
    local out="${OUT}/cck_$1.txt" rc v
    bash "${CCK}" --img "$2/kernel8.img" "$3" "$2/aminds_rpi4_boot.elf" > "${out}" 2>&1; rc=$?
    v="$(tail -1 "${out}")"
    case "${rc}" in
        0) echo "  [INFO] check_cck_structure.sh strict, $1: SAME - ${v}";;
        1) echo "  [INFO] check_cck_structure.sh strict, $1: DIFFERS - $(grep -m1 -E '\[(FAIL|DIFFERS)\]' "${out}" | sed 's/^ *//' | cut -c1-160) (cited by the run sheet, FH-I.3)";;
        *) echo "  [FAIL] check_cck_structure.sh could not read $1 (rc ${rc}): $(tail -2 "${out}" | tr '\n' ' ')"; FAIL=1;;
    esac
}
if [ -f "${CCK_BASE_DIR}/aminds_rpi4_boot.elf" ] && [ "$(sha "${CCK_BASE_DIR}/aminds_rpi4_boot.elf")" = "${CCK_BASE_ELF_SHA}" ]; then
    cck f_vs_pinned_base "${a}" "${CCK_BASE_DIR}/aminds_rpi4_boot.elf"
else echo "  [FAIL] the pinned structure base ELF (${CCK_BASE_ELF_SHA:0:16}...) is not at ${CCK_BASE_DIR}"; FAIL=1; fi
cck f_vs_base-f "${a}" "${OUT}/build/base-f/aminds_rpi4_boot.elf"
kn="kernel8-${nm}"
f="${OUT}/deliver/${kn}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
cp "${a}/kernel8.img" "${f}/${kn}.img"
{ printf '# Immagine della seduta %s di R0581 (%s, il quadro alto 784 x 572) - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${SIT}" "${nm}" "${kn}"
  sed "s/^kernel=.*/kernel=${kn}.img/" "${X}/t/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
( cd "${f}" && sha256sum "${kn}.img" config.txt > SHA256SUMS )
if bash "${X}/t/releases/R0581_Full_Height/tests/host/check_config_r0581.sh" "${f}/config.txt" > "${OUT}/build/config_check.log" 2>&1; then
    echo "  [PASS] the delivered config.txt: check_config_r0581.sh ($(grep -c '\[PASS\]' "${OUT}/build/config_check.log") PASS; max_framebuffer_height=1500 present)"
else echo "  [FAIL] the delivered config.txt: $(grep '\[FAIL\]' "${OUT}/build/config_check.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
echo "  ${nm} (${kn}): $(stat -c %s "${f}/${kn}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
