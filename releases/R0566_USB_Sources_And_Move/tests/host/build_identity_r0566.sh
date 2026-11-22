#!/usr/bin/env bash
#
# build_identity_r0566.sh - R0566's byte-identity proof, differential (spec
# releases/R0566_USB_Sources_And_Move/specs/usbhid_move.md section 4: P-1, P-2, P-3).
#
# B (the base) and R (B plus R0566's code commit) are each extracted by `git archive` into ONE
# fixed directory outside every repository, <T> = ${TMPDIR}/r0566-identity/t, and built into the
# SAME build directory paths: first B, its outputs copied out, <T> and the build directories
# removed; then R. Outside a repository the board-hash image's AM_BUILD_ID reads "unknown-dirty"
# for both (tools/build_identity.cmake), and the same path keeps debug information equal (Gate 2
# attempt 1, B-2). The repository is used only for `git archive` and for P-3's diffs.
#
#   P-1  the Pi images F (shipped), H (board-hash) and the bootstrap default: kernel8.img and
#        aminds_rpi4_boot.elf cmp-identical; F's configure witnesses; R's dependency files name
#        no moved path, and git diff B R meets them only in src/hal/rpi4/am_disk_menu.h
#   P-2  the RP2040 image: aminds_kbd.uf2 and .bin cmp-identical, equal to d9753901... (the file
#        on his RP2040, read, never written) while firmware/ and am_packet.h are unchanged since
#        R0564's freeze; the ELF's allocated sections equal; the diagnostic build builds at R
#   P-3  (a) the 24 renames, (b) the file set, (c) the six unit-test targets' output, (e) the
#        standing check (FAIL at B, PASS at R, its selftest at R). (d), the full verify, is run
#        separately on a clean clone (docs/gate3/verify_record.md).
#
# Environment: SOURCE_DATE_EPOCH=1795003200 (2026-11-18T12:00:00Z, Gate 0's value); nice -n 19;
# -j2. Nothing is written to /home/francesco/aminds-target-images/; no ROM or ADF byte enters a
# record.
# Usage: bash build_identity_r0566.sh <B> <R> <out-dir>        (R0566_J = make jobs, default 2)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0566.sh <B> <R> <out-dir>}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SDK="/home/francesco/pico/pico-sdk"
FW_WANT="d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89"
FW_HIS="/home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2"   # read only
R0564_FREEZE="df26962e"
WB13="Wb13_1.adf"
J="${R0566_J:-2}"
W="${TMPDIR:-/tmp}/r0566-identity"; T="${W}/t"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }

d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
command -v arm-none-eabi-gcc >/dev/null || { echo "[FAIL] arm-none-eabi-gcc not on PATH"; exit 2; }

# The F configuration's name is the current shipped recipe's at B (spec 4.1): R0563's, unless a
# later freeze has added its own shipped recipe to B.
# [2026-11-23, Gate 4: R0565 FROZE into main (3e8e0856) before R0566's freeze, so B carries
#  R0565's shipped recipe and this block refused, as written. Adapted the declared way (its refusal:
#  "the F name must be re-read from it"; spec 4.1: "R0565's recipe if R0565 has frozen into B"):
#  R0565's recipe is accepted as the current one and its name read from it; any recipe later than
#  R0565's still refuses. Recorded in docs/gate4_record.txt.]
F_RECIPE="releases/R0563_Eon_Interrupt_Sampling/tests/target/build_shipped_r0563.sh"; F_PAT="r0563a3-f"
later="$(git -C "${REPO}" ls-tree -r --name-only "${BC}" -- releases | grep -E '/build_shipped_r05(6[4-9]|[7-9][0-9])\.sh$' | grep -v R0564_Disk_Menu || true)"
if [ "${later}" = "releases/R0565_Games_Corrections/tests/target/build_shipped_r0565.sh" ]; then
    F_RECIPE="${later}"; F_PAT="r0565-f"
elif [ -n "${later}" ]; then echo "[FAIL] B carries a shipped recipe later than R0565's (${later}); the F name must be re-read from it"; exit 2; fi
F_NAME="$(git -C "${REPO}" show "${BC}:${F_RECIPE}" | sed -n "s/.*NAME=\"\(${F_PAT}\)\".*/\1/p" | head -1)"
[ "${F_NAME}" = "${F_PAT}" ] || { echo "[FAIL] cannot read the F name from ${F_RECIPE} at B"; exit 2; }
H_NAME="r0566-h"

clean() {   # removes <T> and the build directories, by explicit path
    local x
    for x in "${T}" "${W}/build-F" "${W}/build-H" "${W}/build-boot" "${W}/build-fw" "${W}/build-fwdiag" "${W}/build-host"; do
        [ -e "${x}" ] && rm -r "${x}"
    done
    return 0
}
trap clean EXIT

pi() {   # pi <side> <cfg> <cmake args...>
    local s="$1" c="$2"; shift 2
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
        cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"
        echo "  [INFO] ${s} ${c}: built"
    else fail "${s} ${c}: configure or build failed (${o}/cfg.log, build.log)"; fi
    # the dependency files of this build, paths made repository-relative
    { find "${b}" \( -name '*.d' -o -name 'compiler_depend.make' \) -type f -print0 2>/dev/null | xargs -0 cat 2>/dev/null; } \
        | tr ' \\:' '\n\n\n' | sed -E -e ':a' -e 's#/[^/.][^/]*/\.\./#/#' -e 'ta' | sed -n "s|^${T}/||p" | sort -u > "${o}/deps.txt"
}
fw() {   # fw <side>
    local s="$1" b="${W}/build-fw" o="${OUT}/${1}/fw"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/firmware/rp2040" "-DPICO_SDK_PATH=${SDK}" > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
        cp "${b}/aminds_kbd.uf2" "${b}/aminds_kbd.bin" "${b}/aminds_kbd.elf" "${o}/"
        arm-none-eabi-readelf -SW "${b}/aminds_kbd.elf" | sed -E 's/^[[:space:]]*\[[[:space:]]*[0-9]+\][[:space:]]*//' \
            | awk '$7 ~ /A/ && $7 !~ /^[0-9]+$/ {print $1, $3, $5}' > "${o}/alloc_sections.txt"
        echo "  [INFO] ${s} fw: built ($(grep -ci warning "${o}/build.log") warning lines)"
    else fail "${s} fw: configure or build failed (${o}/cfg.log, build.log)"; fi
}
fwdiag() {   # fwdiag <side>: configures and builds, not compared (spec 4.2 (d))
    local s="$1" b="${W}/build-fwdiag" o="${OUT}/${1}/fwdiag"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/firmware/rp2040" "-DPICO_SDK_PATH=${SDK}" -DAMINDS_TUSB_LOG=ON > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1 && [ -f "${b}/aminds_kbd.uf2" ]; then
        pass "P-2 (d) ${s}: the diagnostic configuration (-DAMINDS_TUSB_LOG=ON) configures and builds"
    else fail "P-2 (d) ${s}: the diagnostic configuration failed (${o}/cfg.log, build.log)"; fi
}
HOSTT="test_rp2040_firmware test_pad_quirk test_am_keymap test_am_hid_report test_am_hid_mount test_dm_firmware"
host() {   # host <side>
    local s="$1" b="${W}/build-host" o="${OUT}/${1}/host" t rc
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}" > "${o}/cfg.log" 2>&1 && nice -n 19 cmake --build "${b}" -j"${J}" --target ${HOSTT} > "${o}/build.log" 2>&1; then
        for t in ${HOSTT}; do
            ( cd "${T}" && "${b}/${t}" > "${o}/${t}.out" 2> "${o}/${t}.err" ); rc=$?
            echo "${rc}" > "${o}/${t}.rc"
        done
        echo "  [INFO] ${s} host: six targets built and run"
    else fail "${s} host: configure or build failed (${o}/cfg.log, build.log)"; fi
}

side() {   # side <B|R> <commit>
    local s="$1" c="$2"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    pi "${s}" F "-DAMINDS_IMAGE_NAME=${F_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}"
    pi "${s}" H "-DAMINDS_IMAGE_NAME=${H_NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" \
        -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
    pi "${s}" boot
    fw "${s}"
    [ "${s}" = R ] && fwdiag "${s}"
    host "${s}"
    # P-3 (e): the standing check over this tree (at B, R's script: the file does not exist at B)
    git -C "${REPO}" show "${RC}:releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh" > "${W}/check_usbhid_move.sh"
    sh "${W}/check_usbhid_move.sh" --root "${T}" > "${OUT}/${s}/check_usbhid_move.out" 2>&1; echo $? > "${OUT}/${s}/check_usbhid_move.rc"
    if [ "${s}" = R ]; then
        sh "${T}/releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh" --selftest > "${OUT}/R/check_usbhid_move_selftest.out" 2>&1
        echo $? > "${OUT}/R/check_usbhid_move_selftest.rc"
    fi
    rm "${W}/check_usbhid_move.sh"
}

echo "=== build_identity_r0566.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN})"
echo "  toolchain: $(arm-none-eabi-gcc --version | head -1)"
echo "  host cc:   $(cc --version | head -1)"
echo "  cmake:     $(cmake --version | head -1); Pico SDK at ${SDK} (identified by path only, Gate 0 F4)"
echo "  F name ${F_NAME} (from ${F_RECIPE} at B), H name ${H_NAME}; ROM and diskette by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the Pi images ==="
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
done
for s in B R; do
    grep -qaF "board-hash=on" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H carries board-hash=on" || fail "P-1 ${s} H lacks board-hash=on"
    grep -qaF "unknown-dirty" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H's build identity reads unknown-dirty (an extract, not a repository)" || fail "P-1 ${s} H's build identity is not unknown-dirty"
done
sort -u "${OUT}/R/F/deps.txt" "${OUT}/R/H/deps.txt" "${OUT}/R/boot/deps.txt" > "${OUT}/R/pi_deps_union.txt"
nd=$(wc -l < "${OUT}/R/pi_deps_union.txt")
moved="$(grep -E '^(firmware/|src/hal/usbhid/|tests/hal/)' "${OUT}/R/pi_deps_union.txt" || true)"
# the union must be a real one: it holds the files every Pi image compiles or includes (a guard against empty dependency files)
known=0; for k in src/hal/rpi4/main.c src/hal/am_input_bridge.c src/machine/am_cpu.c include/aminds/am_packet.h; do grep -qxF "${k}" "${OUT}/R/pi_deps_union.txt" && known=$((known+1)); done
if [ "${known}" -eq 4 ] && [ -z "${moved}" ]; then pass "P-1 (c) the union of R's Pi dependency files (${nd} paths, main.c, am_input_bridge.c, am_cpu.c and am_packet.h among them) names no path under firmware/, src/hal/usbhid/ or tests/hal/"
else fail "P-1 (c) the Pi dependency union (${nd} paths, ${known} of 4 known files) names a moved path or is not a real union: ${moved}"; fi
git -C "${REPO}" diff --name-only --no-renames "${BC}" "${RC}" | sort -u > "${OUT}/diff_names.txt"
meet="$(comm -12 "${OUT}/diff_names.txt" "${OUT}/R/pi_deps_union.txt" | tr '\n' ' ' | sed 's/ $//')"
[ "${meet}" = "src/hal/rpi4/am_disk_menu.h" ] && pass "P-1 (c) git diff B R meets the Pi dependency union in exactly {src/hal/rpi4/am_disk_menu.h}" \
    || fail "P-1 (c) git diff B R meets the Pi dependency union in {${meet}}"

echo "=== P-2: the RP2040 image ==="
for f in aminds_kbd.uf2 aminds_kbd.bin; do
    a="${OUT}/B/fw/${f}"; r="${OUT}/R/fw/${f}"
    if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "P-2 (a) ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
    else fail "P-2 (a) ${f} differs at B and R"; fi
done
if git -C "${REPO}" diff --quiet "${R0564_FREEZE}" "${BC}" -- firmware include/aminds/am_packet.h; then
    pass "P-2 (b) precondition: git diff ${R0564_FREEZE} B -- firmware include/aminds/am_packet.h is empty"
    for s in B R; do
        got="$(sha256sum "${OUT}/${s}/fw/aminds_kbd.uf2" | cut -d' ' -f1)"
        [ "${got}" = "${FW_WANT}" ] && pass "P-2 (b) ${s} aminds_kbd.uf2 sha256 is ${FW_WANT}, the firmware on his RP2040" || fail "P-2 (b) ${s} aminds_kbd.uf2 sha256 is ${got}, not ${FW_WANT}"
        if [ -f "${FW_HIS}" ]; then cmp -s "${OUT}/${s}/fw/aminds_kbd.uf2" "${FW_HIS}" && pass "P-2 (b) ${s} aminds_kbd.uf2 cmp-identical to ${FW_HIS} (read only)" || fail "P-2 (b) ${s} differs from ${FW_HIS}"
        else info "P-2 (b) ${FW_HIS} is not present; the hash stands alone"; fi
    done
else info "P-2 (b) not applicable: firmware/ or am_packet.h changed between ${R0564_FREEZE} and B; (a) stands alone"; fi
if [ -s "${OUT}/B/fw/alloc_sections.txt" ] && cmp -s "${OUT}/B/fw/alloc_sections.txt" "${OUT}/R/fw/alloc_sections.txt"; then
    pass "P-2 (c) aminds_kbd.elf's allocated sections (name, address, size) equal at B and R: $(tr '\n' ';' < "${OUT}/R/fw/alloc_sections.txt")"
else fail "P-2 (c) the allocated sections differ (or are empty)"; fi
if cmp -s "${OUT}/B/fw/aminds_kbd.elf" "${OUT}/R/fw/aminds_kbd.elf"; then info "P-2 (c) the ELF happens to be cmp-identical too"
else info "P-2 (c) the ELF differs outside its allocated sections, as expected (debug information and symbols name the units' paths)"; fi

echo "=== P-3: the host ==="
git -C "${REPO}" diff -M --name-status "${BC}" "${RC}" > "${OUT}/name_status.txt"
nren=$(grep -c '^R' "${OUT}/name_status.txt"); n100=$(grep -c '^R100' "${OUT}/name_status.txt")
other_ren="$(grep '^R' "${OUT}/name_status.txt" | grep -v '^R100' | awk '{print $1, $2, $3}')"
[ "${nren}" -eq 24 ] && [ "${n100}" -eq 23 ] && [ "$(echo "${other_ren}" | awk '{print $3}')" = "src/hal/usbhid/am_hid_report.h" ] \
    && pass "P-3 (a) 24 renames, 23 at R100, the 24th ${other_ren}" || fail "P-3 (a) ${nren} renames, ${n100} at R100 (${other_ren})"
want_ren="$( { for u in am_hid_descriptor am_hid_mount am_hid_report am_hostmap am_kbd_state am_keymap am_mouse_report am_packetizer am_pad_quirk am_pad_report; do
    echo "firmware/rp2040/src/${u}.c src/hal/usbhid/${u}.c"; echo "firmware/rp2040/include/${u}.h src/hal/usbhid/${u}.h"; done
    for t in test_rp2040_firmware test_am_keymap test_am_hid_report test_am_hid_mount; do echo "firmware/rp2040/tests/${t}.c tests/hal/usbhid/${t}.c"; done; } | sort)"
got_ren="$(grep '^R' "${OUT}/name_status.txt" | awk '{print $2, $3}' | sort)"
[ "${got_ren}" = "${want_ren}" ] && pass "P-3 (a) the renames are exactly the 24 moves of spec 1.1" || fail "P-3 (a) the renames are not spec 1.1's"
hd="$(git -C "${REPO}" diff -M "${BC}" "${RC}" -- firmware/rp2040/include/am_hid_report.h src/hal/usbhid/am_hid_report.h | grep -E '^[-+][^-+]')"
want_hd="- * am_hid_report.c needs no include beyond firmware/rp2040/include (the
+ * am_hid_report.c needs no include beyond src/hal/usbhid (the"
[ "${hd}" = "${want_hd}" ] && pass "P-3 (a) am_hid_report.h's diff is exactly spec 1.2's comment line" || fail "P-3 (a) am_hid_report.h's diff is not spec 1.2's line: ${hd}"
others="$(grep -v '^R' "${OUT}/name_status.txt" | awk '{print $2}' | grep -v '^releases/R0566_USB_Sources_And_Move/' | sort | tr '\n' ' ' | sed 's/ $//')"
want_o="CMakeLists.txt firmware/rp2040/CMakeLists.txt src/hal/rpi4/am_disk_menu.h tests/check_audio_lazy_structure.sh tools/check_rpi4_driver_syntax.sh"
[ "${others}" = "${want_o}" ] && pass "P-3 (b) the other files git diff B R lists are spec 2.8's: ${others}, and files under releases/R0566_USB_Sources_And_Move/" \
    || fail "P-3 (b) the file set is {${others}}, not spec 2.8's"
dmh="$(git -C "${REPO}" diff "${BC}" "${RC}" -- src/hal/rpi4/am_disk_menu.h | grep -E '^[-+][^-+]' | tr '\n' '|')"
[ "${dmh}" = "- * firmware/rp2040/src/am_keymap.c, am_keymap.h AM_KEY_CAPSLOCK). */|+ * src/hal/usbhid/am_keymap.c, am_keymap.h AM_KEY_CAPSLOCK). */|" ] \
    && pass "P-3 (b) src/hal/rpi4/am_disk_menu.h's diff is exactly spec 1.3's comment line" || fail "P-3 (b) am_disk_menu.h's diff is not spec 1.3's line: ${dmh}"
for t in ${HOSTT}; do
    a="${OUT}/B/host/${t}"; r="${OUT}/R/host/${t}"
    if [ "$(cat "${a}.rc" 2>/dev/null)" = 0 ] && [ "$(cat "${r}.rc" 2>/dev/null)" = 0 ] && cmp -s "${a}.out" "${r}.out"; then
        pass "P-3 (c) ${t}: exit 0 at B and R, standard output identical ($(wc -l < "${r}.out") lines, $(grep -c '\[PASS\]' "${r}.out") [PASS], $(grep -c '\[FAIL\]' "${r}.out") [FAIL])"
    else fail "P-3 (c) ${t}: exit B $(cat "${a}.rc" 2>/dev/null) R $(cat "${r}.rc" 2>/dev/null), or the output differs"; fi
done
brc="$(cat "${OUT}/B/check_usbhid_move.rc")"; bf="$(sed -n 's/^  \[FAIL\] \(M[0-9]\) .*/\1/p' "${OUT}/B/check_usbhid_move.out" | tr '\n' ' ' | sed 's/ $//')"
case " ${bf} " in *" M1 "*) b1=1;; *) b1=0;; esac; case " ${bf} " in *" M2 "*) b2=1;; *) b2=0;; esac
[ "${brc}" -ne 0 ] && [ "${b1}" -eq 1 ] && [ "${b2}" -eq 1 ] && pass "P-3 (e) check_usbhid_move.sh FAILS at B (exit ${brc}; failing rows: ${bf}; M1 and M2 among them)" \
    || fail "P-3 (e) at B exit ${brc}, failing rows {${bf}}: not M1 and M2 at least"
[ "$(cat "${OUT}/R/check_usbhid_move.rc")" = 0 ] && [ "$(grep -c '^  \[PASS\] M[1-7] ' "${OUT}/R/check_usbhid_move.out")" -eq 7 ] \
    && pass "P-3 (e) check_usbhid_move.sh PASSES at R: M1-M7 (and P0)" || fail "P-3 (e) check_usbhid_move.sh at R: exit $(cat "${OUT}/R/check_usbhid_move.rc")"
[ "$(cat "${OUT}/R/check_usbhid_move_selftest.rc")" = 0 ] && [ "$(grep -c '^  \[PASS\] MU' "${OUT}/R/check_usbhid_move_selftest.out")" -eq 13 ] \
    && pass "P-3 (e) --selftest at R: 13 mutants killed, each by its own row" || fail "P-3 (e) --selftest at R: exit $(cat "${OUT}/R/check_usbhid_move_selftest.rc")"

[ "${FAIL}" -eq 0 ] && echo "R0566 IDENTITY: PASS" || echo "R0566 IDENTITY: FAIL"
exit "${FAIL}"
