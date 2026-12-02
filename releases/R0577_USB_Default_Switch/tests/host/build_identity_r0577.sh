#!/usr/bin/env bash
#
# build_identity_r0577.sh - R0577 T-ID (ADR-0090 Amendment A6.1 (D2.3 from P6), ADR-0091 Amendment A2.3, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b,
# DS-8.2, AT-3, section 7 item 6): THE IMAGES THE DEFAULT SWITCH MUST NOT CHANGE, AND THE ONES IT DOES. A release-local adaptation of releases/R0576_USB_Other_Pads/tests/host/build_identity_r0576.sh (which it
# does not edit; it supersedes the identity scripts of R0568-R0576 for the default, their dated notes). R0566's differential method: B = the base (main 68bfb0a5, R0576's freeze-merge), R = the P6 tree; each
# image built at B and at R from a `git archive` into the SAME build-directory paths, SOURCE_DATE_EPOCH=1795003200, nice -n 19, the toolchain from ~/.local/opt, the ROM read in place; nothing written to
# /home/francesco/aminds-target-images.
#   U   THE UNCHANGED SET, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (the hash images with any 40-hex build identity normalised, ADR-0084 D16.3; from an archive there is none):
#       rp        the RP2040 image: B's default configure (F) == R's -DAMINDS_USB_HOST=OFF, name r0575-f, Wb13_1.adf; and == /home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img
#                 (854bb47b..., read only) (T-RP, DS-4.1)
#       H, W      the cores hash image and the forced-wait image (R0575's H recipe; W = H + AMINDS_CORES_FORCE_WAIT)
#       K         the tripwire image (-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON)
#       core0     the core-0-probe image (-DAMINDS_CORE0_PROBE=ON)          usbprobe  the USB-probe image (-DAMINDS_USB_PROBE=ON)
#       C         the pre-flip image (-DAMINDS_FLIP_CORE=OFF)                M         the image without the cut (-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF: S's eighteenth term, C-2)
#       boot      the bootstrap default (no option at all: no ROM)
#       xduart    the base's drive-less UART image: B's -DAMINDS_EXT_DRIVES=OFF == R's -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF (ADR-0091 A2.3; not R0569's file since R0575: 2a, C2-3)
#       menuuart  the menu-less UART image: B's -DAMINDS_DISK_MENU=OFF == R's -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF
#       pad4      R0576's research candidate re-spelled (information beyond DS-8.2, the session's: the USB code itself is unchanged): B's four USB options typed ON == R's the same with -DAMINDS_EXT_DRIVES=OFF
#   X   THE CHANGED SET, exactly: F (B's default != R's default, and R's default == R's four typed ON: the pair), xdoff (B's -DAMINDS_EXT_DRIVES=OFF != R's: now a USB image), menuoff (likewise), and H+U
#       (refused at B by R0568-2; built at R) - with their witnesses (the four USB configure lines and banner tokens on R's F, xdoff, menuoff, H+U; none on any image of U)
#   S   no ELF of U at R holds a usbh_, usb0_ or smp_usb symbol or g_usb_cells (the OFF images' rule since R0568); R's pair and H+U hold usb0_status_field
#   V   the frozen view (tests/r0542_frozen_view.py): for every src/ file that differs between B and R, pre_r0542() of R's text == pre_r0542() of B's (R0577's layer off at R only), byte-exact for main.c and
#       the board CMakeLists; `git diff B R -- src` names only those two files
# Output: <out-dir>/identity_record.txt. --only "<cfg ...>" restricts the configurations (the base-fail run, R = B).
# Usage: bash build_identity_r0577.sh <B> <R> <out-dir> [--only "<cfgs>"]        (R0577_J = make jobs, default 3)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0577.sh <B> <R> <out-dir> [--only <cfgs>]}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"; shift 3
ONLY=""; [ "${1:-}" = --only ] && ONLY=" $2 "
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
J="${R0577_J:-3}"
W="${TMPDIR:-/tmp}/r0577-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
UCFGS="rp H W K core0 usbprobe C M boot xduart menuuart pad4"
XCFGS="F xdoff menuoff"
want() { [ -z "${ONLY}" ] && return 0; case "${ONLY}" in *" $1 "*) return 0;; esac; return 1; }
clean() { local x; for x in "${T}" "${W}"/build-*; do [ -e "${x}" ] && rm -r "${x}"; done; return 0; }
trap clean EXIT
pi() {   # pi <side> <cfg> <cmake args...>
    local s="$1" c="$2"; shift 2
    want "${c}" || { [ "${c}" = pair ] && want F; } || { [ "${c}" = HU ] && want HU; } || return 0
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1; then
        if nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"; info "${s} ${c}: built"
        else fail "${s} ${c}: the build failed (${o}/build.log: $(grep -m1 -E 'error|undefined' "${o}/build.log" | cut -c1-160))"; fi
    else echo "refused" > "${o}/refused"; info "${s} ${c}: the configure refused ($(grep -A3 'CMake Error' "${o}/cfg.log" | tr '\n' ' ' | grep -oE 'R0[0-9]{3}: [^.]*' | head -1 | cut -c1-120))"; fi
}
side() {
    local s="$1" c="$2" R="-DAMINDS_KICKSTART_ROM=${ROM}" D="-DAMINDS_DISK_IMAGE=Wb13_1.adf" OFF=""
    local H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
    local U4="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
    [ "${s}" = R ] && OFF="-DAMINDS_USB_HOST=OFF"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    # shellcheck disable=SC2086
    {
    pi "${s}" rp       -DAMINDS_IMAGE_NAME=r0575-f "${R}" "${D}" ${OFF}
    pi "${s}" H        -DAMINDS_IMAGE_NAME=r0577-tid-h "${R}" "${D}" ${H}
    pi "${s}" W        -DAMINDS_IMAGE_NAME=r0577-tid-w "${R}" "${D}" ${H} -DAMINDS_CORES_FORCE_WAIT=ON
    pi "${s}" K        -DAMINDS_IMAGE_NAME=r0577-tid-k "${R}" "${D}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
    pi "${s}" core0    -DAMINDS_IMAGE_NAME=r0577-tid-c0 "${R}" "${D}" -DAMINDS_CORE0_PROBE=ON
    pi "${s}" usbprobe -DAMINDS_IMAGE_NAME=r0567-s1b-usbprobe "${R}" "${D}" -DAMINDS_USB_PROBE=ON
    pi "${s}" C        -DAMINDS_IMAGE_NAME=r0577-tid-c "${R}" "${D}" -DAMINDS_FLIP_CORE=OFF
    pi "${s}" M        -DAMINDS_IMAGE_NAME=r0577-tid-m "${R}" "${D}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF
    pi "${s}" boot
    pi "${s}" xduart   -DAMINDS_IMAGE_NAME=r0577-tid-xd "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF ${OFF}
    pi "${s}" menuuart -DAMINDS_IMAGE_NAME=r0577-tid-mn "${R}" "${D}" -DAMINDS_DISK_MENU=OFF ${OFF}
    if [ "${s}" = R ]; then pi "${s}" pad4 -DAMINDS_IMAGE_NAME=r0577-tid-p4 "${R}" "${D}" ${U4} -DAMINDS_EXT_DRIVES=OFF
    else pi "${s}" pad4 -DAMINDS_IMAGE_NAME=r0577-tid-p4 "${R}" "${D}" ${U4}; fi
    pi "${s}" F        -DAMINDS_IMAGE_NAME=r0577-f "${R}" "${D}"
    [ "${s}" = R ] && pi "${s}" pair -DAMINDS_IMAGE_NAME=r0577-f "${R}" "${D}" ${U4}
    pi "${s}" xdoff    -DAMINDS_IMAGE_NAME=r0577-tid-xd "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF
    pi "${s}" menuoff  -DAMINDS_IMAGE_NAME=r0577-tid-mn "${R}" "${D}" -DAMINDS_DISK_MENU=OFF
    pi "${s}" HU       -DAMINDS_IMAGE_NAME=r0577-h "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4}
    }
    if [ "${s}" = R ]; then
        git -C "${REPO}" diff --name-only "${BC}" "${RC}" -- src include tools > "${OUT}/R/changed_files.txt"
        python3 -I -B - "${T}" "${REPO}" "${BC}" "${OUT}/R/changed_files.txt" > "${OUT}/R/frozen_view.out" 2>&1 <<'PY'
import sys, subprocess, re
root, repo, bc, lst = sys.argv[1:5]
sys.path.insert(0, root + "/tests")
import r0542_frozen_view as V
EXACT = ("src/hal/rpi4/main.c", "src/hal/rpi4/CMakeLists.txt")
bad = 0; n = 0; files = [l.strip() for l in open(lst) if l.strip()]
print("files that differ between B and R under src/ include/ tools/: %s" % files)
if sorted(f for f in files if f.startswith(("src/", "include/"))) != sorted(EXACT):
    print("FAIL  the src/ files that differ are not exactly %s" % (EXACT,)); bad += 1
for rel in files:
    if rel not in EXACT: print("SKIP  %s: not a file R0577 edits" % rel); continue
    r = open(root + "/" + rel, "rb").read()
    b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
    rv = V.pre_r0542(root, rel, r); n += 1
    sv = dict(V.R0577_DECLARED); V.R0577_DECLARED.clear()   # B has no R0577 layer to take off
    bv = V.pre_r0542(root, rel, b); V.R0577_DECLARED.update(sv)
    ok = rv is not None and bv is not None and rv == bv
    print("%-5s %s: R's frozen view %s B's, byte for byte" % ("OK" if ok else "FAIL", rel, "==" if ok else "!="))
    bad += not ok
print("files read through the frozen view: %d, failures: %d" % (n, bad)); sys.exit(1 if bad else 0)
PY
        echo $? > "${OUT}/R/frozen_view.rc"
    fi
}
echo "=== build_identity_r0577.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T}${ONLY:+; only${ONLY}} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); cmake: $(cmake --version | head -1)"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean
norm() { python3 -I -B -c 'import re,sys; sys.stdout.buffer.write(re.sub(rb"[0-9a-f]{40}", b"<id>", open(sys.argv[1],"rb").read()))' "$1"; }
echo "=== U: the images the default switch must not change (DS-8.2, AT-3) ==="
for c in ${UCFGS}; do
    want "${c}" || continue
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "U ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        elif [ -f "${a}" ] && [ -f "${r}" ] && case "${c}" in H|W) cmp -s <(norm "${a}") <(norm "${r}");; *) false;; esac; then pass "U ${c} ${f} identical at B and R with the 40-hex build identity normalised (ADR-0084 D16.3)"
        else fail "U ${c} ${f} differs or is missing (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
done
if want rp; then
    got="$(sha256sum "${OUT}/R/rp/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
    [ "${got}" = "${SHIPPED_SHA}" ] && pass "U rp: R's -DAMINDS_USB_HOST=OFF build (name r0575-f) has kernel8-r0575-shipped.img's sha256 ${SHIPPED_SHA}" || fail "U rp: R's RP2040 build is ${got}, not ${SHIPPED_SHA}: STOP, the question returns to him (D2 a)"
    if [ -f "${SHIPPED_FILE}" ]; then cmp -s "${OUT}/R/rp/kernel8.img" "${SHIPPED_FILE}" && pass "U rp: cmp-identical to ${SHIPPED_FILE} (read only)" || fail "U rp: differs from ${SHIPPED_FILE} in $(cmp -l "${OUT}/R/rp/kernel8.img" "${SHIPPED_FILE}" | wc -l) byte(s)"
    else fail "U rp: ${SHIPPED_FILE} is not present"; fi
fi
echo "=== X: the images that DO change, exactly (DS-8.2) ==="
usbw() { local u="" w; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON"; do grep -qF -- "-- ${w}" "$1/cfg.log" 2>/dev/null && u="${u}1" || u="${u}0"; done; echo "${u}"; }
if want F; then
    a="${OUT}/B/F/kernel8.img"; r="${OUT}/R/F/kernel8.img"; p="${OUT}/R/pair/kernel8.img"
    if [ -f "${a}" ] && [ -f "${r}" ] && ! cmp -s "${a}" "${r}"; then pass "X F: R's default (the pair) differs from B's default (F, UART): sizes $(stat -c %s "${a}") -> $(stat -c %s "${r}")"
    else fail "X F: R's default does not differ from B's (the default switch did not happen)"; fi
    if [ -f "${p}" ] && cmp -s "${r}" "${p}" && cmp -s "${OUT}/R/F/aminds_rpi4_boot.elf" "${OUT}/R/pair/aminds_rpi4_boot.elf"; then pass "X F: R's default == R's default with the four USB options typed ON (kernel8.img and ELF): the pair"
    else fail "X F: R's default and R's four-typed-ON differ or are missing"; fi
    [ "$(usbw "${OUT}/R/F")" = 1111 ] && grep -qaF " usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on " "${r}" && pass "X F: R's default carries the four USB witnesses and ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on '" || fail "X F: R's default lacks a USB witness or token"
    [ "$(usbw "${OUT}/B/F")" = 0000 ] && pass "X F: B's default carries no USB witness (the UART image)" || fail "X F: B's default carries a USB witness"
fi
for c in xdoff menuoff; do
    want "${c}" || continue
    a="${OUT}/B/${c}/kernel8.img"; r="${OUT}/R/${c}/kernel8.img"
    if [ -f "${a}" ] && [ -f "${r}" ] && ! cmp -s "${a}" "${r}" && [ "$(usbw "${OUT}/R/${c}")" = 1111 ] && [ "$(usbw "${OUT}/B/${c}")" = 0000 ]; then pass "X ${c}: the same spelling now builds a USB image (R: the four witnesses; B: none) - DS-3.5"
    else fail "X ${c}: does not change as DS-3.5 says (B $(usbw "${OUT}/B/${c}"), R $(usbw "${OUT}/R/${c}"))"; fi
done
if want HU; then
    [ -f "${OUT}/B/HU/refused" ] && grep -qF "R0568: AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON" "${OUT}/B/HU/cfg.log" && pass "X H+U: refused at B by R0568-2 (it exists nowhere before R0577)" || fail "X H+U: not refused at B as expected"
    [ -f "${OUT}/R/HU/kernel8.img" ] && [ "$(usbw "${OUT}/R/HU")" = 1111 ] && grep -qF "R0522 board hash image: ON" "${OUT}/R/HU/cfg.log" && pass "X H+U: built at R, the four USB witnesses and the board hash ($(stat -c %s "${OUT}/R/HU/kernel8.img") B)" || fail "X H+U: not built at R as expected"
fi
for c in ${UCFGS}; do want "${c}" || continue; [ "$(usbw "${OUT}/R/${c}")" = 0000 ] || { [ "${c}" = pad4 ] && [ "$(usbw "${OUT}/R/${c}")" = 1111 ]; } || fail "X: R's ${c} carries a USB witness ($(usbw "${OUT}/R/${c}"))"; done
echo "=== S: the USB symbols ==="
NM="${TCBIN}/aarch64-none-elf-nm"
for c in ${UCFGS}; do
    want "${c}" || continue; [ "${c}" = pad4 ] && continue
    e="${OUT}/R/${c}/aminds_rpi4_boot.elf"; [ -f "${e}" ] || continue
    s="$("${NM}" "${e}" | awk '{print $NF}' | grep -E '^(usbh_|usb0_|smp_usb)|g_usb_cells' | sort -u | tr '\n' ' ')"; n="$("${NM}" "${e}" | wc -l)"
    [ -z "${s}" ] && [ "${n}" -gt 1000 ] && pass "S R ${c}: none of the ELF's ${n} symbols is usbh_*, usb0_*, smp_usb* or g_usb_cells" || fail "S R ${c}: USB symbols ${s:-?} (${n})"
done
for c in F HU; do
    want "${c}" || continue; e="${OUT}/R/${c}/aminds_rpi4_boot.elf"; [ -f "${e}" ] || continue
    "${NM}" "${e}" | awk '{print $NF}' | grep -qx usb0_status_field && pass "S R ${c}: the ELF defines usb0_status_field" || fail "S R ${c}: no usb0_status_field"
done
if [ -z "${ONLY}" ]; then
    echo "=== V: the frozen view ==="
    sed 's/^/  /' "${OUT}/R/frozen_view.out"
    [ "$(cat "${OUT}/R/frozen_view.rc" 2>/dev/null)" = 0 ] && pass "V the frozen view of main.c and the board CMakeLists is B's at R (R0577_DECLARED, the twentieth layer); no other src/ file differs" || fail "V the frozen view"
fi
for s in B R; do for c in ${UCFGS} ${XCFGS} pair HU; do [ -f "${OUT}/${s}/${c}/kernel8.img" ] && info "${s} ${c} banner: $(grep -aoE 'layout=[a-z0-9]+[ -~]*' "${OUT}/${s}/${c}/kernel8.img" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"; done; done
echo "T-ID: $([ "${FAIL}" -eq 0 ] && echo 'PASS' || echo 'FAIL') ($(grep -c '^  \[PASS\]' "${OUT}/identity_record.txt") [PASS], $(grep -c '^  \[FAIL\]' "${OUT}/identity_record.txt") [FAIL])"
exit "${FAIL}"
