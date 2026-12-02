#!/usr/bin/env bash
#
# build_identity_r0570.sh - R0570's byte-identity proof, differential (specs/external_drives_machine.txt 12.1; ADR-0091 D3.2; acceptance 1).
# R0566's and R0567's method BY CITATION (releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh's header and
# releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh, read, not modified), each step taken over:
#   - B (the main commit R0570 is built on at Gate 3) and R (R0570's code commit) are each extracted by `git archive` into ONE fixed
#     directory outside every repository, <T> = ${TMPDIR}/r0570-identity/t, and built into the SAME build-directory paths, B first, its
#     outputs copied out and <T> and the build directories removed, then R (R0566 :5-10; R0567 :8-10): equal paths keep debug information
#     equal; outside a repository AM_BUILD_ID reads "unknown-dirty" for both, in the board-hash banner and in refexport / refexport_new;
#   - SOURCE_DATE_EPOCH=1795003200 (R0566 :36), nice -n 19, -j2, the toolchain from ~/.local/opt, the ROM read in place, nothing written to
#     /home/francesco/aminds-target-images/;
#   - the F name read from R0569's shipped recipe at B (R0567 :13-16: a later shipped recipe at B refuses); H = the board-hash image, name
#     r0570-h (R0566 :143-144's configuration); the bootstrap default (no ROM).
# Rows:
#   P-1 (a) F, H and boot: kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R; (b) F's configure witnesses; H's banner and identity;
#   P-2 the host (default build, no AM_EXT_DRIVES): the 12 machine objects of aminds_machine and the binaries refexport and refexport_new
#       identical at B and R after `objcopy --strip-debug -R .note.gnu.build-id` (spec 12.1); whether they are ALSO identical raw is
#       recorded (ADR-0091 D3.2's [INF] on the build-id: "one pair at Gate 3 settles it");
#   I1  F's kernel8.img at R has the shipped image's sha256 (kernel8-r0569-shipped.img, daf1645b..., R0569's freeze record) and, when the
#       delivery file is present, is cmp-identical to it (read only);
#   I2  the re-grep of D3.2: src/machine, include/aminds and tools/refexport use no __LINE__, __FILE__ or assert( at R (comments stripped).
# Output: <out-dir>/identity_record.txt.  Usage: bash build_identity_r0570.sh <B> <R> <out-dir>        (R0570_J = make jobs, default 2)
# [A DATED NOTE of R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 6): SUPERSEDED FOR THE DEFAULT BY R0577's T-ID
#  (releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh). From P6 the default configure builds the pair (the four USB options and the drives ON), not the UART image F this script builds "as the
#  default" and compares with its shipped sha; run as written on a post-P6 tree it reads a different image. It is frozen history, registered DISABLED and run by name, and archives its own pinned commits; it is
#  NOT edited and NOT run again on a post-P6 tree. The RP2040 image's bytes are R0577's T-RP's.]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0570.sh <B> <R> <out-dir>}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SHIPPED_SHA="daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a"   # kernel8-r0569-shipped.img (R0569's freeze record)
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img"          # read only
WB13="Wb13_1.adf"
J="${R0570_J:-2}"
W="${TMPDIR:-/tmp}/r0570-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
F_RECIPE="releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh"; F_PAT="r0569-f"
later="$(git -C "${REPO}" ls-tree -r --name-only "${BC}" -- releases | grep -E '/build_shipped_r05(7[0-9]|[89][0-9])\.sh$' || true)"
[ -z "${later}" ] || { echo "[FAIL] B carries a shipped recipe later than R0569's (${later}); the F name must be re-read from it"; exit 2; }
F_NAME="$(git -C "${REPO}" show "${BC}:${F_RECIPE}" | sed -n "s/.*NAME=\"\(${F_PAT}\)\".*/\1/p" | head -1)"
[ "${F_NAME}" = "${F_PAT}" ] || { echo "[FAIL] cannot read the F name from ${F_RECIPE} at B"; exit 2; }
H_NAME="r0570-h"
HOSTT="aminds_machine refexport refexport_new"
MOBJ="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
clean() { local x; for x in "${T}" "${W}/build-F" "${W}/build-H" "${W}/build-boot" "${W}/build-host"; do [ -e "${x}" ] && rm -r "${x}"; done; return 0; }
trap clean EXIT
pi() {   # pi <side> <cfg> <cmake args...> (R0567 :76-88)
    local s="$1" c="$2"; shift 2
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
        cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"
        echo "  [INFO] ${s} ${c}: built"
    else fail "${s} ${c}: configure or build failed (${o}/cfg.log, build.log)"; fi
}
host() {   # host <side>: the default host build, the machine objects and the two exporters (R0566 :114-124's shape)
    local s="$1" b="${W}/build-host" o="${OUT}/${1}/host" u
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}" > "${o}/cfg.log" 2>&1 && nice -n 19 cmake --build "${b}" -j"${J}" --target ${HOSTT} > "${o}/build.log" 2>&1; then
        for u in ${MOBJ}; do cp "${b}/CMakeFiles/aminds_machine.dir/src/machine/${u}.c.o" "${o}/${u}.c.o"; done
        cp "${b}/refexport" "${b}/refexport_new" "${o}/"
        echo "  [INFO] ${s} host: built"
    else fail "${s} host: configure or build failed (${o}/cfg.log, build.log)"; fi
}
side() {
    local s="$1" c="$2"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    pi "${s}" F "-DAMINDS_IMAGE_NAME=${F_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}"
    pi "${s}" H "-DAMINDS_IMAGE_NAME=${H_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" \
        -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
    pi "${s}" boot
    host "${s}"
    if [ "${s}" = R ]; then
        # I2: the re-grep of D3.2 on R's text, comments stripped
        local hits="" f
        for f in $(cd "${T}" && find src/machine include/aminds tools/refexport -name '*.[ch]' | sort); do
            cc -x c -fpreprocessed -dD -E "${T}/${f}" 2>/dev/null | grep -qE '__LINE__|__FILE__|(^|[^A-Za-z_])assert[[:space:]]*\(' && hits="${hits} ${f}"
        done
        echo "${hits}" > "${OUT}/R/i2_hits.txt"
    fi
}
echo "=== build_identity_r0570.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); host cc: $(cc --version | head -1)"
echo "  cmake:     $(cmake --version | head -1); objcopy: $(objcopy --version | head -1)"
echo "  F name ${F_NAME} (from ${F_RECIPE} at B), H name ${H_NAME}; ROM and diskette by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the default images ==="
for c in F H boot; do
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "P-1 (a) ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        else fail "P-1 (a) ${c} ${f} differs (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
done
for s in B R; do
    ok=1; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${OUT}/${s}/F/cfg.log" || ok=0; done
    [ "${ok}" -eq 1 ] && pass "P-1 (b) ${s} F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'" || fail "P-1 (b) ${s} F's configure log lacks a witness"
    grep -qaF "board-hash=on" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H carries board-hash=on" || fail "P-1 ${s} H lacks board-hash=on"
    grep -qaF "unknown-dirty" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H's build identity reads unknown-dirty (an extract, not a repository)" || fail "P-1 ${s} H's build identity is not unknown-dirty"
done

echo "=== P-2: the host, default build ==="
for f in $(for u in ${MOBJ}; do echo "${u}.c.o"; done) refexport refexport_new; do
    a="${OUT}/B/host/${f}"; r="${OUT}/R/host/${f}"
    [ -f "${a}" ] && [ -f "${r}" ] || { fail "P-2 ${f}: missing at B or R"; continue; }
    objcopy --strip-debug -R .note.gnu.build-id "${a}" "${a}.s" && objcopy --strip-debug -R .note.gnu.build-id "${r}" "${r}.s"
    raw="raw $(cmp -s "${a}" "${r}" && echo identical || echo differs)"
    if cmp -s "${a}.s" "${r}.s"; then pass "P-2 ${f}: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 $(sha256sum "${r}.s" | cut -c1-16)...; ${raw})"
    else fail "P-2 ${f}: differs after the strip (${raw})"; fi
done
"${OUT}/R/host/refexport" --version > /dev/null 2>&1 && info "P-2 refexport --version at R: $("${OUT}/R/host/refexport" --version) (B: $("${OUT}/B/host/refexport" --version))"

echo "=== R0570's rows ==="
got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
[ "${got}" = "${SHIPPED_SHA}" ] && pass "I1 F's kernel8.img at R has the shipped image's sha256 ${SHIPPED_SHA} (kernel8-r0569-shipped.img)" || fail "I1 F's kernel8.img at R is ${got}, not the shipped ${SHIPPED_SHA}"
if [ -f "${SHIPPED_FILE}" ]; then
    cmp -s "${OUT}/R/F/kernel8.img" "${SHIPPED_FILE}" && pass "I1 F's kernel8.img is cmp-identical to ${SHIPPED_FILE} (read only)" || fail "I1 F differs from ${SHIPPED_FILE}"
else info "I1 ${SHIPPED_FILE} is not present; the sha256 stands alone"; fi
h="$(cat "${OUT}/R/i2_hits.txt" 2>/dev/null)"
[ -z "$(echo "${h}" | tr -d ' ')" ] && pass "I2 no __LINE__, __FILE__ or assert( in src/machine, include/aminds, tools/refexport at R (comments stripped; ADR-0091 D3.2's re-grep)" || fail "I2 hits:${h}"
[ "${FAIL}" -eq 0 ] && echo "R0570 IDENTITY: PASS" || echo "R0570 IDENTITY: FAIL"
exit "${FAIL}"
