#!/usr/bin/env bash
#
# build_identity_r0568.sh - R0568's byte-identity proof, differential (spec revision 5, section 9; T-ID2; AT-2, AT-4). Model in force: Opus 5.5.
# R0567's build_identity_r0567.sh taken over (releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh, on main at R0568's Gate 3
# base), every step it takes over as R0567 states it there (R0566's method, its P-1 part), with R0568's rows:
#   - B and R are each extracted by `git archive` into ONE fixed directory outside every repository, <T> = ${TMPDIR}/r0568-identity/t, and
#     built into the SAME build-directory paths, B first, its outputs copied out and <T> and the build directories removed, then R;
#   - SOURCE_DATE_EPOCH=1795003200, nice -n 19, -j2, the toolchain from ~/.local/opt, the ROM read in place, nothing written to
#     /home/francesco/aminds-target-images/;
#   - FOUR images, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (P-1 (a)): F = the current shipped recipe (its name read
#     from the newest build_shipped_r*.sh at B: releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, r0569-f), H = the
#     board-hash image (r0568-h), the bootstrap default (no ROM), P = R0567's probe image (F's recipe plus -DAMINDS_USB_PROBE=ON, name
#     r0567-s1b-usbprobe): R0568's widened directives must leave it byte for byte;
#   - I1 F's kernel8.img equals the delivered kernel8-r0569-shipped.img (sha256 daf1645b...; cmp-identical to the file in the delivery
#     directory, read only);
#   - I2 at R, nm of each of F, H, boot and P holds no symbol matching usbh_|usb0_|smp_usb|g_usb_|uw_;
#   - I3 at R, the USB-host image U (F's recipe plus -DAMINDS_USB_HOST=ON, name r0568-u, disk Wb13_1.adf) builds; its banner holds
#     " usb-host=on" in R0567's place; nm: usbh_dma 64 KiB-aligned with size 806,912 (revision 6, A2.3; 741,376 before), g_usb_cells 128-aligned with size 8,960, usbh_state
#     128-aligned with its size a multiple of 128 (Gate 2 C-6); every .rodata* section of the four worker objects of size 0 (U4, AT-4);
#     tools/check_rpi4_boot_image.sh passes on it; tests/check_usb_worker.sh passes on its ELF; tests/check_den_worker.sh adds no rejection
#     (its rows equal the F ELF's, F-1's W9-4 carried) and tests/check_flip_worker.sh passes; tests/check_cores_board_structure.sh (amended,
#     10.5) passes on its ELF; T-STRUCT-U with --elf (its (g), spec 10.8 (c)); and spec 10.8 (b), check_cck_structure.sh in strict mode on
#     B's F ELF against U's ELF: SC1 and SC2 SAME, or DIFFERS recorded (a DIFFERS makes S2's rule-L row a criterion; it does not stop the
#     release).
# Output: <out-dir>/identity_record.txt (every row, with the sha256 of every file compared).
# Usage: bash build_identity_r0568.sh <B> <R> <out-dir>        (R0568_J = make jobs, default 2)
# [A DATED NOTE of R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 6): SUPERSEDED FOR THE DEFAULT BY R0577's T-ID
#  (releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh). From P6 the default configure builds the pair (the four USB options and the drives ON), not the UART image F this script builds "as the
#  default" and compares with its shipped sha; run as written on a post-P6 tree it reads a different image. It is frozen history, registered DISABLED and run by name, and archives its own pinned commits; it is
#  NOT edited and NOT run again on a post-P6 tree. The RP2040 image's bytes are R0577's T-RP's.]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0568.sh <B> <R> <out-dir>}^{commit}")" || exit 2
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
J="${R0568_J:-2}"
W="${TMPDIR:-/tmp}/r0568-identity"; T="${W}/t"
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
H_NAME="r0568-h"; U_NAME="r0568-u"

clean() {   # removes <T> and the build directories, by explicit path (R0566 :71-77)
    local x
    for x in "${T}" "${W}/build-F" "${W}/build-H" "${W}/build-boot" "${W}/build-probe" "${W}/build-usb"; do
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
    pi "${s}" probe "-DAMINDS_IMAGE_NAME=${PROBE_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" -DAMINDS_USB_PROBE=ON
    if [ "${s}" = R ]; then
        pi "${s}" usb "-DAMINDS_IMAGE_NAME=${U_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" -DAMINDS_USB_HOST=ON
        U="${OUT}/R/usb"; mkdir -p "${U}/objs"
        for u in usb_worker usb_xhci usb_enum usb_hub; do cp "${W}/build-usb/CMakeFiles/aminds_rpi4_boot.dir/${u}.c.obj" "${U}/objs/" 2>/dev/null; done
        # the scans need the tree's own scripts: run them while <T> exists
        for k in den flip; do
            RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_${k}_worker.sh" "${U}/aminds_rpi4_boot.elf" > "${U}/check_${k}_worker.out" 2>&1; echo $? > "${U}/check_${k}_worker.rc"
            RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_${k}_worker.sh" "${OUT}/R/F/aminds_rpi4_boot.elf" > "${OUT}/R/F/check_${k}_worker.out" 2>&1; echo $? > "${OUT}/R/F/check_${k}_worker.rc"
        done
        RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" \
            bash "${T}/tools/check_rpi4_boot_image.sh" "${U}/aminds_rpi4_boot.elf" "${U}/kernel8.img" > "${U}/boot_image.out" 2>&1; echo $? > "${U}/boot_image.rc"
        RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_usb_worker.sh" --objs "${W}/build-usb/CMakeFiles/aminds_rpi4_boot.dir" "${U}/aminds_rpi4_boot.elf" > "${U}/usb_worker.out" 2>&1; echo $? > "${U}/usb_worker.rc"
        RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_cores_board_structure.sh" "${U}/aminds_rpi4_boot.elf" > "${U}/cores_board.out" 2>&1; echo $? > "${U}/cores_board.rc"
        RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh" --root "${REPO}" --elf "${U}/aminds_rpi4_boot.elf" > "${U}/structure.out" 2>&1; echo $? > "${U}/structure.rc"
    fi
}

echo "=== build_identity_r0568.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN})"
echo "  cmake:     $(cmake --version | head -1)"
echo "  F name ${F_NAME} (from ${F_RECIPE} at B), H name ${H_NAME}, probe name ${PROBE_NAME}; ROM and diskette by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the default images (R0566's P-1) ==="
for c in F H boot probe; do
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

echo "=== R0568's rows ==="
got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
[ "${got}" = "${SHIPPED_SHA}" ] && pass "I1 F's kernel8.img at R has the shipped image's sha256 ${SHIPPED_SHA} (kernel8-r0569-shipped.img)" \
    || fail "I1 F's kernel8.img at R is ${got}, not the shipped ${SHIPPED_SHA}"
if [ -f "${SHIPPED_FILE}" ]; then
    cmp -s "${OUT}/R/F/kernel8.img" "${SHIPPED_FILE}" && pass "I1 F's kernel8.img is cmp-identical to ${SHIPPED_FILE} (read only)" || fail "I1 F differs from ${SHIPPED_FILE}"
else info "I1 ${SHIPPED_FILE} is not present; the sha256 stands alone"; fi
for c in F H boot probe; do
    syms="$("${TCBIN}/aarch64-none-elf-nm" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | grep -E ' (usbh_|usb0_|smp_usb|g_usb_|uw_)' | head -3 | tr '\n' ' ')"
    n="$("${TCBIN}/aarch64-none-elf-nm" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | wc -l)"
    [ -z "${syms}" ] && [ "${n}" -gt 1000 ] && pass "I2 R ${c}: none of the ELF's ${n} symbols matches usbh_|usb0_|smp_usb|g_usb_|uw_" \
        || fail "I2 R ${c}: a USB-host symbol in a default or probe ELF (${syms}) or no symbol table (${n})"
done
U="${OUT}/R/usb"
if [ -f "${U}/kernel8.img" ]; then
    pass "I3 U builds at R: kernel8.img $(stat -c %s "${U}/kernel8.img") B, sha256 $(sha256sum "${U}/kernel8.img" | cut -d' ' -f1); ELF sha256 $(sha256sum "${U}/aminds_rpi4_boot.elf" | cut -d' ' -f1)"
    bn="$(grep -aoE 'layout=default[ -~]*' "${U}/kernel8.img" | grep -m1 ' usb-host=on')"
    case "${bn}" in *" disk-menu=on usb-host=on disk=${WB13}") pass "I3 its banner configuration: ${bn}";; *) fail "I3 its banner lacks usb-host=on in its place: ${bn}";; esac
    grep -qF "R0568 usb host: ON" "${U}/cfg.log" && pass "I3 the configure witness 'R0568 usb host: ON'" || fail "I3 no configure witness"
    sym() { "${TCBIN}/aarch64-none-elf-nm" -S "${U}/aminds_rpi4_boot.elf" | awk -v n="$1" '$4 == n {print $1, $2}'; }
    # [amended 2026-11-25, R0568's Gate 3 on ADR-0090 Amendment A2 (A2.3; spec revision 6, A16): eight pages per slot, 197 pages; before it
    #  the row read "usbh_dma 65536 741376 =" (181 pages)]
    for row in "usbh_dma 65536 806912 =" "g_usb_cells 128 8960 =" "usbh_state 128 128 %"; do
        set -- ${row}; s="$(sym "$1")"; a="${s% *}"; z="${s#* }"
        if [ -n "${s}" ] && [ $(( 16#${a} % $2 )) -eq 0 ] && { { [ "$4" = "=" ] && [ $(( 16#${z} )) -eq $3 ]; } || { [ "$4" = "%" ] && [ $(( 16#${z} % $3 )) -eq 0 ]; }; }; then
            pass "I3 $1 at 0x${a}, $2-aligned, size $(( 16#${z} )) bytes"
        else fail "I3 $1 is not $2-aligned with its size (${s})"; fi
    done
    ro=""; for o in "${U}"/objs/*.obj; do r="$("${TCBIN}/aarch64-none-elf-objdump" -h "${o}" | awk '$2 ~ /^\.rodata/ && $3 != "00000000" {print $2"="$3}')"; [ -n "${r}" ] && ro="${ro} $(basename "${o}"):${r}"; done
    if [ -z "${ro}" ] && [ "$(ls "${U}"/objs/*.obj 2>/dev/null | wc -l)" = 4 ]; then pass "I3 U4 on the real objects: every .rodata* section of usb_worker, usb_xhci, usb_enum, usb_hub .c.obj has size 0"
    else fail "I3 U4: .rodata in${ro} (or the four objects missing)"; fi
    if [ "$(cat "${U}/boot_image.rc")" = 0 ] && ! grep -q '\[FAIL\]' "${U}/boot_image.out"; then pass "I3 tools/check_rpi4_boot_image.sh passes on U ($(grep -c '\[PASS\]' "${U}/boot_image.out") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes' "${U}/boot_image.out"))"
    else fail "I3 tools/check_rpi4_boot_image.sh on U: $(grep '\[FAIL\]' "${U}/boot_image.out" | head -2 | tr '\n' ' ')"; fi
    [ "$(cat "${U}/usb_worker.rc")" = 0 ] && pass "I3 tests/check_usb_worker.sh U1-U12 on U's ELF: $(grep -c '\[PASS\]' "${U}/usb_worker.out") PASS" || fail "I3 check_usb_worker.sh on U: $(grep '\[FAIL\]' "${U}/usb_worker.out" | head -2 | tr '\n' ' ')"
    for k in den flip; do
        info "I3 tests/check_${k}_worker.sh on U: exit $(cat "${U}/check_${k}_worker.rc"), $(grep -c '\[PASS\]' "${U}/check_${k}_worker.out") PASS, $(grep -c '\[FAIL\]' "${U}/check_${k}_worker.out") FAIL; on F: exit $(cat "${OUT}/R/F/check_${k}_worker.rc")"
        if diff -q <(grep -E '\[(PASS|FAIL)\]' "${OUT}/R/F/check_${k}_worker.out" | sed 's/0x[0-9a-f]*//g') <(grep -E '\[(PASS|FAIL)\]' "${U}/check_${k}_worker.out" | sed 's/0x[0-9a-f]*//g') > /dev/null \
           && [ "$(grep -cE '\[(PASS|FAIL)\]' "${U}/check_${k}_worker.out")" -gt 0 ]; then
            pass "I3 tests/check_${k}_worker.sh: U's rows equal the shipped F ELF's: R0568 adds no rejection (spec 10.7; F-1 carried)"
        else fail "I3 tests/check_${k}_worker.sh: U's rows differ from F's"; fi
    done
    [ "$(cat "${U}/check_flip_worker.rc")" = 0 ] && pass "I3 tests/check_flip_worker.sh passes on U" || fail "I3 tests/check_flip_worker.sh fails on U"
    [ "$(cat "${U}/cores_board.rc")" = 0 ] && pass "I3 tests/check_cores_board_structure.sh passes on U's ELF (S1 with uw_loop/uw_idle)" || fail "I3 check_cores_board_structure.sh on U: $(grep '\[FAIL\]' "${U}/cores_board.out" | head -2 | tr '\n' ' ')"
    [ "$(cat "${U}/structure.rc")" = 0 ] && pass "I3 T-STRUCT-U with --elf on U: $(grep -E '\(g\)' "${U}/structure.out" | sed 's/^ *//' | cut -c1-200)" || fail "I3 T-STRUCT-U on U: $(grep '\[FAIL\]' "${U}/structure.out" | head -2 | tr '\n' ' ')"
    # spec 10.8 (b): the strict structure comparison of B's F ELF and U's ELF (a DIFFERS is recorded, not a failure of this script)
    bash "${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh" "${OUT}/B/F/aminds_rpi4_boot.elf" "${U}/aminds_rpi4_boot.elf" > "${U}/cck_strict.out" 2>&1; echo $? > "${U}/cck_strict.rc"
    if [ "$(cat "${U}/cck_strict.rc")" = 0 ]; then pass "10.8 (b) check_cck_structure.sh strict, B's F ELF against U's ELF: SAME STRUCTURE at SC1 and SC2 ($(grep -c '\[PASS\]' "${U}/cck_strict.out") functions)"
    else info "10.8 (b) check_cck_structure.sh strict: DIFFERS ($(grep -E '\[FAIL\]' "${U}/cck_strict.out" | head -3 | sed 's/^ *//' | tr '\n' ';')): S2's rule-L row becomes a criterion (read_s2.py --cck DIFFERS)"; fi
else fail "I3 U did not build at R (${U}/cfg.log, build.log)"; fi

[ "${FAIL}" -eq 0 ] && echo "R0568 IDENTITY: PASS" || echo "R0568 IDENTITY: FAIL"
exit "${FAIL}"
