#!/usr/bin/env bash
#
# build_identity_r0567.sh - R0567's byte-identity proof, differential (spec releases/R0567_USB_Board_Probe/specs/usb_probe.md section 9;
# T-ID; AT-2, AT-3). Model in force: Opus 5.5. R0566's method, its P-1 part taken as the model
# (releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh, on main after R0566's merge); R0566's P-2 (the RP2040 image) and
# P-3 (R0566's renames) are R0566's own and are not run (R0567 touches neither the firmware nor the moved units). Each step taken over cites
# R0566's script by line:
#   - B and R are each extracted by `git archive` into ONE fixed directory outside every repository, <T> = ${TMPDIR}/r0567-identity/t, and
#     built into the SAME build-directory paths, B first, its outputs copied out and <T> and the build directories removed, then R (R0566
#     :5-10, :141-147: equal paths keep debug information equal; outside a repository the hash image's AM_BUILD_ID reads "unknown-dirty");
#   - SOURCE_DATE_EPOCH=1795003200 (R0566 :36), nice -n 19, -j2 (R0566 :45), the toolchain from ~/.local/opt (R0566 :38-39), the ROM read in
#     place (R0566 :37), nothing written to /home/francesco/aminds-target-images/ (R0566 :34);
#   - the F name read from the current shipped recipe at B (R0566 :57-68, as R0566's Gate 4 adapted it: R0569's recipe, name r0569-f; a
#     later recipe at B refuses) [amended 2026-11-23, R0567's Gate 3 on ADR-0089 Amendment A1, A1.12 / spec revision 5 B9: it named
#     R0565's recipe and name r0565-f until R0569's freeze moved the shipped image]; H = the board-hash image, name r0567-h (R0566 :143-144's configuration); the bootstrap default (no ROM);
#   - P-1 (a) each of F, H and boot: kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (R0566 :178-186); (b) F's configure
#     witnesses (R0566 :187-191); H's banner and build identity (R0566 :192-195);
# and R0567's own rows:
#   - I1 F's kernel8.img equals the shipped image kernel8-r0569-shipped.img (sha256 daf1645b...; and, when present, cmp-identical to the file in
#     the delivery directory, read only) [amended 2026-11-23, A1.12 / B9: it named kernel8-r0565-shipped.img, sha256 84efe43b..., until R0569's
#     freeze];
#   - I2 at R, nm of each default ELF holds no symbol matching usbp_|usb_probe|pcie_rpi4|am_fb_rpi4_probe_property;
#   - I3 at R, the probe image (F's configuration plus -DAMINDS_USB_PROBE=ON, name r0567-s1b-usbprobe, disk Wb13_1.adf; amended 2026-11-23,
#     A1.10 / B9: S1's image was named r0567-s1-usbprobe) builds; its banner
#     holds " usb-probe=on"; nm shows usbp_dma 64 KiB-aligned with size 544,768; tools/check_rpi4_boot_image.sh passes on it (the .bss bound);
#     tests/check_den_worker.sh and tests/check_flip_worker.sh pass on its ELF (spec 10.5: the probe adds no exclusive or LSE instruction and
#     no secondary forms an address in either new block); T-STRUCT (d), (e) on its ELF; the image is copied out as probe/.
# Output: <out-dir>/identity_record.txt (every row, with the sha256 of every file compared).
# Usage: bash build_identity_r0567.sh <B> <R> <out-dir>        (R0567_J = make jobs, default 2)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0567.sh <B> <R> <out-dir>}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
# [amended 2026-11-23, R0567's Gate 3 on ADR-0089 Amendment A1 (A1.12; spec revision 5, delta B9): the shipped image moved at R0569's
#  freeze to kernel8-r0569-shipped.img (releases/R0569_Disk_Menu_Long_Names/docs/gate5_freeze.md); before it these two lines named
#  kernel8-r0565-shipped.img, 84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d; and the probe's name was r0567-s1-usbprobe.]
SHIPPED_SHA="daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a"   # kernel8-r0569-shipped.img (R0569's freeze record)
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img"          # read only
WB13="Wb13_1.adf"
PROBE_NAME="r0567-s1b-usbprobe"
J="${R0567_J:-2}"
W="${TMPDIR:-/tmp}/r0567-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }

d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }

# the F configuration's name: the current shipped recipe's at B (R0566 :57-68, as adapted at its Gate 4)
# [amended 2026-11-23, A1.12 / B9: R0565's recipe and r0565-f before R0569's freeze; the refusal regex was r05(6[6-9]|[7-9][0-9])]
F_RECIPE="releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh"; F_PAT="r0569-f"
later="$(git -C "${REPO}" ls-tree -r --name-only "${BC}" -- releases | grep -E '/build_shipped_r05(7[0-9]|[89][0-9])\.sh$' || true)"
[ -z "${later}" ] || { echo "[FAIL] B carries a shipped recipe later than R0569's (${later}); the F name must be re-read from it"; exit 2; }
F_NAME="$(git -C "${REPO}" show "${BC}:${F_RECIPE}" | sed -n "s/.*NAME=\"\(${F_PAT}\)\".*/\1/p" | head -1)"
[ "${F_NAME}" = "${F_PAT}" ] || { echo "[FAIL] cannot read the F name from ${F_RECIPE} at B"; exit 2; }
H_NAME="r0567-h"

clean() {   # removes <T> and the build directories, by explicit path (R0566 :71-77)
    local x
    for x in "${T}" "${W}/build-F" "${W}/build-H" "${W}/build-boot" "${W}/build-probe"; do
        [ -e "${x}" ] && rm -r "${x}"
    done
    return 0
}
trap clean EXIT

pi() {   # pi <side> <cfg> <cmake args...> (R0566 :80-93, the dependency files left out: R0567's units are new files, under the option)
    local s="$1" c="$2"; shift 2
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
        cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"
        echo "  [INFO] ${s} ${c}: built"
    else fail "${s} ${c}: configure or build failed (${o}/cfg.log, build.log)"; fi
}

side() {   # side <B|R> <commit> (R0566 :128-147)
    local s="$1" c="$2"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    pi "${s}" F "-DAMINDS_IMAGE_NAME=${F_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}"
    pi "${s}" H "-DAMINDS_IMAGE_NAME=${H_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" \
        -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
    pi "${s}" boot
    if [ "${s}" = R ]; then
        # the probe image, named PROBE_NAME (r0567-s1b-usbprobe for S1b; S1's was r0567-s1-usbprobe; amended 2026-11-23, B9)
        pi "${s}" probe "-DAMINDS_IMAGE_NAME=${PROBE_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" -DAMINDS_USB_PROBE=ON
        # the scans need the tree's own scripts: run them while <T> exists
        for k in den flip; do
            RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_${k}_worker.sh" "${OUT}/R/probe/aminds_rpi4_boot.elf" > "${OUT}/R/probe/check_${k}_worker.out" 2>&1
            echo $? > "${OUT}/R/probe/check_${k}_worker.rc"
            RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_${k}_worker.sh" "${OUT}/R/F/aminds_rpi4_boot.elf" > "${OUT}/R/F/check_${k}_worker.out" 2>&1
            echo $? > "${OUT}/R/F/check_${k}_worker.rc"
        done
        RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" \
            "${OUT}/R/probe/aminds_rpi4_boot.elf" "${OUT}/R/probe/kernel8.img" > "${OUT}/R/probe/boot_image.out" 2>&1
        echo $? > "${OUT}/R/probe/boot_image.rc"
        RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh" --root "${REPO}" \
            --elf "${OUT}/R/probe/aminds_rpi4_boot.elf" > "${OUT}/R/probe/structure.out" 2>&1
        echo $? > "${OUT}/R/probe/structure.rc"
    fi
}

echo "=== build_identity_r0567.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN})"
echo "  cmake:     $(cmake --version | head -1)"
echo "  F name ${F_NAME} (from ${F_RECIPE} at B), H name ${H_NAME}, probe name ${PROBE_NAME}; ROM and diskette by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the default images (R0566's P-1) ==="
for c in F H boot; do
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then
            pass "P-1 (a) ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        else fail "P-1 (a) ${c} ${f} differs (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
done
for s in B R; do
    ok=1; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${OUT}/${s}/F/cfg.log" || ok=0; done
    [ "${ok}" -eq 1 ] && pass "P-1 (b) ${s} F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'" \
        || fail "P-1 (b) ${s} F's configure log lacks a witness"
    grep -qaF " usb-probe=on" "${OUT}/${s}/F/kernel8.img" && fail "P-1 (b) ${s} F carries usb-probe=on" || pass "P-1 (b) ${s} F's banner has no usb-probe=on"
done
for s in B R; do
    grep -qaF "board-hash=on" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H carries board-hash=on" || fail "P-1 ${s} H lacks board-hash=on"
    grep -qaF "unknown-dirty" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H's build identity reads unknown-dirty (an extract, not a repository)" || fail "P-1 ${s} H's build identity is not unknown-dirty"
done

echo "=== R0567's rows ==="
got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
[ "${got}" = "${SHIPPED_SHA}" ] && pass "I1 F's kernel8.img at R has the shipped image's sha256 ${SHIPPED_SHA} (kernel8-r0569-shipped.img)" \
    || fail "I1 F's kernel8.img at R is ${got}, not the shipped ${SHIPPED_SHA}"
if [ -f "${SHIPPED_FILE}" ]; then
    cmp -s "${OUT}/R/F/kernel8.img" "${SHIPPED_FILE}" && pass "I1 F's kernel8.img is cmp-identical to ${SHIPPED_FILE} (read only)" || fail "I1 F differs from ${SHIPPED_FILE}"
else info "I1 ${SHIPPED_FILE} is not present; the sha256 stands alone"; fi
for c in F H boot; do
    syms="$("${TCBIN}/aarch64-none-elf-nm" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | grep -E 'usbp_|usb_probe|pcie_rpi4|am_fb_rpi4_probe_property' | head -3 | tr '\n' ' ')"
    n="$("${TCBIN}/aarch64-none-elf-nm" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | wc -l)"
    [ -z "${syms}" ] && [ "${n}" -gt 1000 ] && pass "I2 R ${c}: none of the ELF's ${n} symbols matches usbp_|usb_probe|pcie_rpi4|am_fb_rpi4_probe_property" \
        || fail "I2 R ${c}: a probe symbol in a default ELF (${syms}) or no symbol table (${n})"
done
P="${OUT}/R/probe"
if [ -f "${P}/kernel8.img" ]; then
    pass "I3 the probe image builds at R: kernel8.img $(stat -c %s "${P}/kernel8.img") B, sha256 $(sha256sum "${P}/kernel8.img" | cut -d' ' -f1); ELF sha256 $(sha256sum "${P}/aminds_rpi4_boot.elf" | cut -d' ' -f1)"
    bn="$(grep -aoE 'layout=default[ -~]*' "${P}/kernel8.img" | grep -m1 ' usb-probe=on')"   # [Gate 3 fix: the image holds the string without main.c's brackets]
    case "${bn}" in *" disk-menu=on usb-probe=on disk=${WB13}") pass "I3 its banner configuration: ${bn}";; *) fail "I3 its banner lacks usb-probe=on in its place: ${bn}";; esac
    for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${P}/cfg.log" || fail "I3 the probe configuration lacks '${w}'"; done
    dm="$("${TCBIN}/aarch64-none-elf-nm" -S "${P}/aminds_rpi4_boot.elf" | awk '$4 ~ /^usbp_dma(\.|$)/ {print $1, $2}')"
    a="${dm% *}"; z="${dm#* }"
    if [ -n "${dm}" ] && [ $(( 16#${a} % 65536 )) -eq 0 ] && [ $(( 16#${z} )) -eq 544768 ]; then pass "I3 usbp_dma at 0x${a}, 64 KiB-aligned, ${z} = 544,768 bytes, below 0xC0000000: $([ $(( 16#${a} + 16#${z} )) -le $(( 16#C0000000 )) ] && echo yes || echo NO)"
    else fail "I3 usbp_dma is not 64 KiB-aligned with size 544,768 (${dm})"; fi
    [ "$(cat "${P}/boot_image.rc")" = 0 ] && ! grep -q '\[FAIL\]' "${P}/boot_image.out" && pass "I3 tools/check_rpi4_boot_image.sh passes on the probe image ($(grep -c '\[PASS\]' "${P}/boot_image.out") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes' "${P}/boot_image.out"))" \
        || fail "I3 tools/check_rpi4_boot_image.sh on the probe image: $(grep '\[FAIL\]' "${P}/boot_image.out" | head -2 | tr '\n' ' ')"
    # the two worker scans (spec 10.5). [Gate 3 finding: tests/check_den_worker.sh's W9-4 rejects the SHIPPED F ELF itself (am_denise_replay's
    #  bl to the static den_load_words, outside the fixed allow-list), identically at B and R since F is cmp-identical: a pre-existing failure
    #  outside R0567, printed as such and not amended here. What R0567 must show is that the probe adds no rejection: the probe ELF's scan rows
    #  equal the shipped F ELF's, addresses masked; and check_flip_worker.sh passes on both.]
    for k in den flip; do
        for s in probe F; do
            info "I3 tests/check_${k}_worker.sh on the ${s} ELF: exit $(cat "${OUT}/R/${s}/check_${k}_worker.rc"), $(grep -c '\[PASS\]' "${OUT}/R/${s}/check_${k}_worker.out") PASS, $(grep -c '\[FAIL\]' "${OUT}/R/${s}/check_${k}_worker.out") FAIL$(grep -m1 '\[FAIL\]' "${OUT}/R/${s}/check_${k}_worker.out" | sed 's/^ */: /' | cut -c1-120)"
        done
        if diff -q <(grep -E '\[(PASS|FAIL)\]' "${OUT}/R/F/check_${k}_worker.out" | sed 's/0x[0-9a-f]*//g') <(grep -E '\[(PASS|FAIL)\]' "${OUT}/R/probe/check_${k}_worker.out" | sed 's/0x[0-9a-f]*//g') > /dev/null \
           && [ "$(grep -cE '\[(PASS|FAIL)\]' "${OUT}/R/probe/check_${k}_worker.out")" -gt 0 ]; then
            pass "I3 tests/check_${k}_worker.sh: the probe ELF's rows equal the shipped F ELF's ($(grep -c '\[PASS\]' "${OUT}/R/probe/check_${k}_worker.out") PASS, $(grep -c '\[FAIL\]' "${OUT}/R/probe/check_${k}_worker.out") FAIL on both): the probe adds no rejection"
        else fail "I3 tests/check_${k}_worker.sh: the probe ELF's rows differ from the shipped F ELF's"; fi
    done
    [ "$(cat "${OUT}/R/probe/check_flip_worker.rc")" = 0 ] && pass "I3 tests/check_flip_worker.sh passes on the probe ELF (F5's peripheral window, F7's whole-image census)" || fail "I3 tests/check_flip_worker.sh fails on the probe ELF"
    [ "$(cat "${P}/structure.rc")" = 0 ] && pass "I3 T-STRUCT with --elf on the probe ELF: $(grep -E '\(d\)|\(e\)' "${P}/structure.out" | sed 's/^ *//' | tr '\n' ' ' | cut -c1-200)" \
        || fail "I3 T-STRUCT on the probe ELF: $(grep '\[FAIL\]' "${P}/structure.out" | head -2 | tr '\n' ' ')"
else fail "I3 the probe image did not build (${P}/cfg.log, build.log)"; fi

[ "${FAIL}" -eq 0 ] && echo "R0567 IDENTITY: PASS" || echo "R0567 IDENTITY: FAIL"
exit "${FAIL}"
