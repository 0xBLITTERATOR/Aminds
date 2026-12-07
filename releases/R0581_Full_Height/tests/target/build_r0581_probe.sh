#!/usr/bin/env bash
#
# build_r0581_probe.sh - R0581 Gate 0 (his answer 2 a; releases/R0581_Full_Height/docs/gate0/probe_spec.txt 2, 5, 7): THE PROBE IMAGES OF ONE COMMIT,
# and the proof that the option OFF changes nothing. R0580's build_r0580_images.sh the pattern (not edited). Model in force: Opus 5.5.
#   r0581-probe-a   -DAMINDS_FB_PROBE=ON, no ROM; folder deliver/kernel8-r0581-probe-a/ (config.txt = src/hal/rpi4/config.txt, only kernel= changed)
#   r0581-probe-b   the same image under its own name; folder deliver/kernel8-r0581-probe-b/ (A's config.txt plus max_framebuffer_height=1500)
#   off-f, off-p    the shipped recipes at <commit> (r0580-f, Wb13_1.adf, the default configure; r0580-p, -DAMINDS_USB_HOST=OFF): their kernel8.img must
#                   be kernel8-r0580-shipped.img's and kernel8-r0580-p-shipped.img's bytes (the option OFF is byte-identical)
#   refusal         -DAMINDS_FB_PROBE=ON with the ROM must not configure
# From a CLONE at the commit outside every work tree, the probe put into the clone (probe_src/, probe_r0581.patch: src/ is never changed), SOURCE_DATE_EPOCH fixed, the Kickstart ROM read in place (never copied); each probe image built
# TWICE and cmp-identical; tools/check_rpi4_boot_image.sh on each; the configure witnesses and banner tokens. NEVER writes to the delivery directory
# /home/francesco/aminds-target-images (the coordinator delivers). Usage:
#   bash build_r0581_probe.sh <commit> <out-dir>      (R0581_J = make jobs, default 2)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0581_probe.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
F_SHIPPED_SHA="db3098f4f956ea11930241752aa261d312e83ba452f97017f9608913d6d9258b"   # kernel8-r0580-shipped.img (the USB image in force)
P_SHIPPED_SHA="29bd591a6154d89107d85a671ced2dfc608ce500591cd9c75483ed634e15692c"   # kernel8-r0580-p-shipped.img (the RP2040 image in force)
B_LINE="max_framebuffer_height=1500"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required for the OFF witnesses: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/probe_r0581.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain)" ] || { echo "[FAIL] the clone at ${CC} is not clean"; exit 2; }
T="${X}/t"
# probe_spec.txt 2: the probe is not in src/. The clone's OWN copy of the probe (this commit's probe_src/ and probe_r0581.patch) is put into the
# clone's src/hal/rpi4/; the repository's src/ is never changed. Every image below, the OFF witnesses included, is built from this patched clone.
PR="${T}/releases/R0581_Full_Height/tests/target"
cp "${PR}/probe_src/fb_probe_r0581.c" "${PR}/probe_src/fb_probe_r0581.h" "${T}/src/hal/rpi4/" \
    && git -C "${T}" apply --whitespace=nowarn "${PR}/probe_r0581.patch" || { echo "[FAIL] the probe patch does not apply at ${CC}"; exit 2; }
echo "  [PASS] the probe applied to the clone: probe_r0581.patch $(sha256sum "${PR}/probe_r0581.patch" | cut -c1-16)..., $(git -C "${T}" diff --stat | tail -1)"
echo "=== build_r0581_probe.sh from ${CC}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name> <cmake args...>
    local dd="${OUT}/build/$1" nm="$2"; shift 2
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0581_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
# (1) the option OFF: the shipped recipes rebuild the shipped bytes
build off-f r0580-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=Wb13_1.adf" || exit 1
build off-p r0580-p "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=Wb13_1.adf" -DAMINDS_USB_HOST=OFF || exit 1
for k in f p; do
    want="${F_SHIPPED_SHA}"; [ "${k}" = p ] && want="${P_SHIPPED_SHA}"
    got="$(sha "${OUT}/build/off-${k}/kernel8.img")"
    grep -qF -- "R0581 fb probe: OFF" "${OUT}/build/off-${k}.cfg.log" || { echo "  [FAIL] off-${k}: the configure does not say 'R0581 fb probe: OFF'"; FAIL=1; }
    [ "${got}" = "${want}" ] && echo "  [PASS] off-${k}: the probe option OFF, sha256 ${got} = $( [ "${k}" = f ] && echo kernel8-r0580-shipped || echo kernel8-r0580-p-shipped)'s (byte-identical)" \
        || { echo "  [FAIL] off-${k}: sha256 ${got} is not the shipped image's ${want}"; FAIL=1; }
    rm -r "${OUT}/build/off-${k}"
done
# (2) the refusal
dd="${OUT}/build/refusal"; [ -e "${dd}" ] && rm -r "${dd}"
if cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=refusal -DAMINDS_FB_PROBE=ON "-DAMINDS_KICKSTART_ROM=${ROM}" > "${dd}.cfg.log" 2>&1; then
    echo "  [FAIL] refusal: -DAMINDS_FB_PROBE=ON with the ROM configured"; FAIL=1
else
    grep -qF "R0581: AMINDS_FB_PROBE=ON is refused" "${dd}.cfg.log" && echo "  [PASS] refusal: -DAMINDS_FB_PROBE=ON with the ROM is refused (probe_spec.txt 2)" \
        || { echo "  [FAIL] refusal: the configure failed for another reason"; FAIL=1; }
fi
[ -e "${dd}" ] && rm -r "${dd}"
# (3) the probe images, each twice
for k in a b; do
    nm="r0581-probe-${k}"
    for n in 1 2; do build "${k}-${n}" "${nm}" -DAMINDS_FB_PROBE=ON; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"; img="${a}/kernel8.img"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${a}/aminds_rpi4_boot.elf"))" \
        || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    rm -r "${b}"
    ok=1
    for w in "R0581 fb probe: ON" "R0546 flip: OFF, cut: OFF, cal: OFF" "R0564 disk menu: OFF" "R0542 cores: OFF"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
    grep -qF -- "R0568 usb host: ON" "${a}.cfg.log" && ok=0
    grep -qaF "${nm}" "${img}" || ok=0
    grep -qaF "layout=default kickstart=no music=on stages=off fb-probe=on smp=on" "${img}" || ok=0
    for w in "[R0581P] begin fw=0x" "[R0581P] req " "[R0581P] echo " "[R0581P] end"; do grep -qaF -- "${w}" "${img}" || ok=0; done
    grep -qaF "board-hash=on" "${img}" && ok=0
    [ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the probe configure (probe ON; no flip core, menu, cores, USB host, ROM, hash); the banner and the [R0581P] lines in the image" \
        || { echo "  [FAIL] ${nm}: a witness is missing or wrong"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${img}" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
done
# (4) the delivery folders (never the delivery directory)
for k in a b; do
    kn="kernel8-r0581-probe-${k}"
    f="${OUT}/deliver/${kn}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${OUT}/build/${k}-1/kernel8.img" "${f}/${kn}.img"
    {
        if [ "${k}" = a ]; then
            printf '# Avvio di prova A di R0581 (r0581-probe-a): chiede alla scheda la memoria per il quadro di 572 righe e scrive quanta ne ha data; non avvia l'"'"'Amiga - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${kn}"
        else
            printf '# Avvio di prova B di R0581 (r0581-probe-b): come A, con una riga in piu'"'"' in fondo (max_framebuffer_height=1500) - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con kernel= cambiato e quella riga aggiunta). Da avviare solo se A legge 4 immagini o meno.\n' "${kn}"
        fi
        sed "s/^kernel=.*/kernel=${kn}.img/" "${T}/src/hal/rpi4/config.txt"
        if [ "${k}" = b ]; then
            printf '\n# R0581 Gate 0, probe B (releases/R0581_Full_Height/docs/gate0/probe_spec.txt 5): raise the firmware'"'"'s internal\n'
            printf '# framebuffer height limit. Raspberry Pi documents the option without a default ("Specifies the maximum dimensions of\n'
            printf '# the internal frame buffer"); a Raspberry Pi engineer (forum, 2017) stated the virtual framebuffer is limited to double\n'
            printf '# that size. 1500 makes that rule predict 3,000 rows, a number no other hypothesis predicts. Research only: never shipped.\n'
            printf '%s\n' "${B_LINE}"
        fi
    } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "${kn}.img" config.txt > SHA256SUMS )
    echo "  ${kn}: $(stat -c %s "${f}/${kn}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
da="${OUT}/deliver/kernel8-r0581-probe-a/config.txt"; db="${OUT}/deliver/kernel8-r0581-probe-b/config.txt"
if [ "$(diff <(tail -n +2 "${da}" | sed 's/^kernel=.*//') <(tail -n +2 "${db}" | sed 's/^kernel=.*//') | grep -c '^>')" = 6 ] \
   && [ "$(diff <(tail -n +2 "${da}" | sed 's/^kernel=.*//') <(tail -n +2 "${db}" | sed 's/^kernel=.*//') | grep -c '^<')" = 0 ] \
   && [ "$(grep -c '^max_framebuffer_height=1500$' "${db}")" = 1 ] && ! grep -q '^max_framebuffer' "${da}" \
   && [ "$(diff <(tail -n +2 "${da}" | sed 's/^kernel=.*//') <(sed 's/^kernel=.*//' "${T}/src/hal/rpi4/config.txt") | wc -l)" = 0 ]; then
    echo "  [PASS] config.txt: A = src/hal/rpi4/config.txt with only kernel= changed (and the Italian first line); B = A plus the comment and the one line ${B_LINE}"
else echo "  [FAIL] config.txt: A and B are not as declared"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
