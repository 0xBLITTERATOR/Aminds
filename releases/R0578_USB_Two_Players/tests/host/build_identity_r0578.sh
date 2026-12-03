#!/usr/bin/env bash
#
# build_identity_r0578.sh - R0578 T-ID, the board half, and T-ELF (ADR-0090 Amendment A7, ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)";
# specs/usb_two_players.txt revision 4, TP-3.5 (a)-(c), TP-3.8 (a), section 10 T-ID and T-ELF, AT-1): THE IMAGES TWO PLAYERS MUST NOT CHANGE, AND THE ONES IT DOES. A release-local adaptation of
# releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh (which it does not edit). R0566's differential method: B = the base (5af848a1, R0577's freeze; main 16762947 at Gate 3's start has
# the same src/ include/ tools/ firmware/), R = the candidate; each image built at B and at R from a `git archive` into the SAME build-directory paths, SOURCE_DATE_EPOCH=1795003200, nice -n 19, the
# toolchain from ~/.local/opt, the ROM read in place; nothing written to /home/francesco/aminds-target-images (the two shipped files are READ only).
#   U   THE UNCHANGED SET, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (the hash images with any 40-hex build identity normalised, ADR-0084 D16.3; from an archive there is none):
#       rp        TP-3.5 (a): -DAMINDS_USB_HOST=OFF named r0575-f, Wb13_1.adf, at B and at R; R's == kernel8-r0575-shipped.img (854bb47b..., read only)
#       f77       TP-3.5 (b): B's default named r0577-f == R's default with -DAMINDS_USB_PAD2=OFF named r0577-f, Wb13_1.adf; R's == kernel8-r0577-shipped.img (9fb6c822..., read only)
#       H, W, K, core0, usbprobe, C, M, boot   TP-3.5 (c): R0577's matrix re-run (the same spellings)
#       xduart    the base's drive-less UART image: -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF at both     menuuart  -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF at both
#       kbdonly   the keyboard alone: -DAMINDS_USB_PTR=OFF (the chain turns PAD and PAD2 off)                    ptronly   keyboard and mouse, the pad off: -DAMINDS_USB_PAD=OFF (PAD2 off through the chain)
#       HU        the hash image with the four USB options typed (R0577's H+U; S is false on H, so PAD2's computed default is OFF: unchanged)
#   X   THE CHANGED SET, exactly (TP-3.5's first paragraph): F (B's default != R's default; R's default == R's default with AMINDS_USB_PAD2 typed ON: the pair), xdoff and menuoff (the same spelling at B
#       and R, R's carrying the pad2 witness), HU2 (R: H+U with AMINDS_USB_PAD2 typed ON, "only if typed"; B, which has no such option, builds the same H+U spelling) - each with its witnesses
#       (the configure line "R0578 usb pad2: ON" and the banner token " usb-pad2=on" on R's F, pair, xdoff, menuoff, HU2; on no image of U)
#   S   no ELF of U at R holds the string "usb-pad2" nor a symbol usbh_pad_publish/usbh_pad_order. HONEST NOTE [G3]: both functions are static always_inline in usb_ptr.c, so NO ELF (ON or
#       OFF) carries their names; the symbol half of S is therefore weak, and the macro's reach into an OFF image (M23) is caught by U's cmp - (b) above, the PAD2-OFF default == R0577's shipped image
#   V   the frozen view (tests/r0542_frozen_view.py): for every src/hal/rpi4 file pinned by the chain that differs between B and R (the board CMakeLists only), pre_r0542() of R's text == pre_r0542() of B's
#       (R0578's layer off at R only); `git diff B R -- src include` names only the files of the spec's section 2
#   E   T-ELF: releases/R0577_USB_Default_Switch/tests/host/check_hu_elf.sh (not edited: check_usb_worker.sh U1-U12/K1-K8/X1-X3, check_rpi4_boot_image.sh, the den scan, check_cores_board_structure.sh,
#       check_usbh_structure.sh --elf (g), check_kbd_drain.sh, check_flip_worker.sh on the pair) on R's HU with --pair R's F, and again on R's HU2 with --pair R's F (unchanged results: TP-7.11)
# Output: <out-dir>/identity_record.txt. --only "<cfg ...>" restricts the configurations (the base-fail run, R = B).
# Usage: bash build_identity_r0578.sh <B> <R> <out-dir> [--only "<cfgs>"]        (R0578_J = make jobs, default 3)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0578.sh <B> <R> <out-dir> [--only <cfgs>]}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"; shift 3
ONLY=""; [ "${1:-}" = --only ] && ONLY=" $2 "
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
RP_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"
RP_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
F77_SHA="9fb6c8220b4bba52c073c33cac28517813e341dfcc6ccc5ad626354ab589e8bf"
F77_FILE="/home/francesco/aminds-target-images/kernel8-r0577-shipped/kernel8-r0577-shipped.img"   # read only
J="${R0578_J:-3}"
W="${TMPDIR:-/tmp}/r0578-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
UCFGS="rp f77 H W K core0 usbprobe C M boot xduart menuuart kbdonly ptronly HU"
XCFGS="F xdoff menuoff HU2"
want() { [ -z "${ONLY}" ] && return 0; case "${ONLY}" in *" $1 "*) return 0;; esac; return 1; }
clean() { local x; for x in "${T}" "${W}"/build-*; do [ -e "${x}" ] && rm -r "${x}"; done; return 0; }
trap clean EXIT
pi() {   # pi <side> <cfg> <cmake args...>
    local s="$1" c="$2"; shift 2
    want "${c}" || { [ "${c}" = pair ] && want F; } || return 0
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1; then
        if nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
            cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"; info "${s} ${c}: built"
            [ "${s}" = R ] && case "${c}" in F|HU|HU2) mkdir -p "${o}/dir/CMakeFiles" && cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/dir/" && cp -r "${b}/CMakeFiles/aminds_rpi4_boot.dir" "${o}/dir/CMakeFiles/";; esac   # the objects too: check_usb_worker.sh (E1) reads <elf dir>/CMakeFiles/aminds_rpi4_boot.dir (Gate 3 test-authoring defect, fixed)
        else fail "${s} ${c}: the build failed (${o}/build.log: $(grep -m1 -E 'error|undefined' "${o}/build.log" | cut -c1-160))"; fi
    else echo "refused" > "${o}/refused"; info "${s} ${c}: the configure refused ($(grep -A3 'CMake Error' "${o}/cfg.log" | tr '\n' ' ' | grep -oE 'R0[0-9]{3}: [^.]*' | head -1 | cut -c1-120))"; fi
}
side() {
    local s="$1" c="$2" R="-DAMINDS_KICKSTART_ROM=${ROM}" D="-DAMINDS_DISK_IMAGE=Wb13_1.adf" P2OFF=""
    local H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
    local U4="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
    [ "${s}" = R ] && P2OFF="-DAMINDS_USB_PAD2=OFF"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    # shellcheck disable=SC2086
    {
    pi "${s}" rp       -DAMINDS_IMAGE_NAME=r0575-f "${R}" "${D}" -DAMINDS_USB_HOST=OFF
    pi "${s}" f77      -DAMINDS_IMAGE_NAME=r0577-f "${R}" "${D}" ${P2OFF}
    pi "${s}" H        -DAMINDS_IMAGE_NAME=r0578-tid-h "${R}" "${D}" ${H}
    pi "${s}" W        -DAMINDS_IMAGE_NAME=r0578-tid-w "${R}" "${D}" ${H} -DAMINDS_CORES_FORCE_WAIT=ON
    pi "${s}" K        -DAMINDS_IMAGE_NAME=r0578-tid-k "${R}" "${D}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
    pi "${s}" core0    -DAMINDS_IMAGE_NAME=r0578-tid-c0 "${R}" "${D}" -DAMINDS_CORE0_PROBE=ON
    pi "${s}" usbprobe -DAMINDS_IMAGE_NAME=r0567-s1b-usbprobe "${R}" "${D}" -DAMINDS_USB_PROBE=ON
    pi "${s}" C        -DAMINDS_IMAGE_NAME=r0578-tid-c "${R}" "${D}" -DAMINDS_FLIP_CORE=OFF
    pi "${s}" M        -DAMINDS_IMAGE_NAME=r0578-tid-m "${R}" "${D}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF
    pi "${s}" boot
    pi "${s}" xduart   -DAMINDS_IMAGE_NAME=r0578-tid-xd "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF
    pi "${s}" menuuart -DAMINDS_IMAGE_NAME=r0578-tid-mn "${R}" "${D}" -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF
    pi "${s}" kbdonly  -DAMINDS_IMAGE_NAME=r0578-tid-kb "${R}" "${D}" -DAMINDS_USB_PTR=OFF
    pi "${s}" ptronly  -DAMINDS_IMAGE_NAME=r0578-tid-pt "${R}" "${D}" -DAMINDS_USB_PAD=OFF
    pi "${s}" HU       -DAMINDS_IMAGE_NAME=r0578-h "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4}
    pi "${s}" F        -DAMINDS_IMAGE_NAME=r0578-f "${R}" "${D}"
    [ "${s}" = R ] && pi "${s}" pair -DAMINDS_IMAGE_NAME=r0578-f "${R}" "${D}" ${U4} -DAMINDS_USB_PAD2=ON
    pi "${s}" xdoff    -DAMINDS_IMAGE_NAME=r0578-tid-xd "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF
    pi "${s}" menuoff  -DAMINDS_IMAGE_NAME=r0578-tid-mn "${R}" "${D}" -DAMINDS_DISK_MENU=OFF
    if [ "${s}" = R ]; then pi "${s}" HU2 -DAMINDS_IMAGE_NAME=r0578-h "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4} -DAMINDS_USB_PAD2=ON
    else pi "${s}" HU2 -DAMINDS_IMAGE_NAME=r0578-h "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4}; fi
    }
    if [ "${s}" = R ]; then
        git -C "${REPO}" diff --name-only "${BC}" "${RC}" -- src include tools firmware > "${OUT}/R/changed_files.txt"
        python3 -I -B - "${T}" "${REPO}" "${BC}" "${OUT}/R/changed_files.txt" > "${OUT}/R/frozen_view.out" 2>&1 <<'PY'
import sys, subprocess
root, repo, bc, lst = sys.argv[1:5]
sys.path.insert(0, root + "/tests")
import r0542_frozen_view as V
SECTION2 = sorted(["include/aminds/am_packet.h", "include/aminds/am_pointing_model.h", "include/aminds/am_input_port.h", "src/machine/am_pointing_model.c",
    "src/hal/am_input_bridge.c", "src/hal/am_input_port.c", "src/hal/rpi4/am_disk_menu.c", "src/hal/rpi4/am_disk_menu.h", "src/hal/rpi4/usb_ptr.c", "src/hal/rpi4/usb_host.h",
    "src/hal/rpi4/usb_cells.h", "src/hal/rpi4/usb_boot.c", "src/hal/rpi4/CMakeLists.txt"])
EXACT = ("src/hal/rpi4/CMakeLists.txt",)
bad = 0; n = 0; files = [l.strip() for l in open(lst) if l.strip()]
print("files that differ between B and R under src/ include/ tools/ firmware/: %s" % files)
extra = sorted(set(files) - set(SECTION2))
if extra:
    print("FAIL  files outside the spec's section 2 differ: %s" % extra); bad += 1
for rel in files:
    if rel not in EXACT: print("SKIP  %s: no R0578 layer (every R0578 line is under AM_CORES_USB_PAD2, resolved OFF: TP-3.8 (a))" % rel)
for rel in EXACT:
    r = open(root + "/" + rel, "rb").read()
    b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
    rv = V.pre_r0542(root, rel, r); n += 1
    sv = dict(V.R0578_DECLARED); V.R0578_DECLARED.clear()   # B has no R0578 layer to take off
    bv = V.pre_r0542(root, rel, b); V.R0578_DECLARED.update(sv)
    ok = rv is not None and bv is not None and rv == bv
    print("%-5s %s: R's frozen view %s B's, byte for byte" % ("OK" if ok else "FAIL", rel, "==" if ok else "!="))
    bad += not ok
for rel in [f for f in files if f.startswith("src/hal/rpi4/") and f.endswith((".c", ".h"))]:
    r = open(root + "/" + rel, "rb").read()
    b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
    rv = V.pre_r0542(root, rel, r); bv = V.pre_r0542(root, rel, b); n += 1
    ok = rv is not None and bv is not None and rv == bv
    print("%-5s %s: the frozen view (AM_CORES_USB_PAD2 resolved OFF, no layer) of R %s B's" % ("OK" if ok else "FAIL", rel, "==" if ok else "!="))
    bad += not ok
print("files read through the frozen view: %d, failures: %d" % (n, bad)); sys.exit(1 if bad else 0)
PY
        echo $? > "${OUT}/R/frozen_view.rc"
    fi
}
echo "=== build_identity_r0578.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T}${ONLY:+; only${ONLY}} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); cmake: $(cmake --version | head -1)"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean
norm() { python3 -I -B -c 'import re,sys; sys.stdout.buffer.write(re.sub(rb"[0-9a-f]{40}", b"<id>", open(sys.argv[1],"rb").read()))' "$1"; }
p2w() { grep -qF -- "-- R0578 usb pad2: ON" "$1/cfg.log" 2>/dev/null && echo 1 || echo 0; }
p2t() { grep -qaF " usb-pad2=on" "$1/kernel8.img" 2>/dev/null && echo 1 || echo 0; }
echo "=== U: the images two players must not change (TP-3.5 (a)-(c), AT-1) ==="
for c in ${UCFGS}; do
    want "${c}" || continue
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "U ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        elif [ -f "${a}" ] && [ -f "${r}" ] && case "${c}" in H|W|HU) cmp -s <(norm "${a}") <(norm "${r}");; *) false;; esac; then pass "U ${c} ${f} identical at B and R with the 40-hex build identity normalised (ADR-0084 D16.3)"
        elif [ -f "${OUT}/B/${c}/refused" ] && [ -f "${OUT}/R/${c}/refused" ]; then pass "U ${c}: refused at B and at R alike"; break
        else fail "U ${c} ${f} differs or is missing (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
    [ -d "${OUT}/R/${c}" ] && { [ "$(p2w "${OUT}/R/${c}")$(p2t "${OUT}/R/${c}")" = 00 ] || fail "U ${c}: R's image carries the pad2 witness or token"; }
done
chk_ship() {   # chk_ship <cfg> <sha> <file> <what>
    want "$1" || return 0
    local got; got="$(sha256sum "${OUT}/R/$1/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
    [ "${got}" = "$2" ] && pass "U $1: R's build has $4's sha256 $2" || fail "U $1: R's build is ${got:-missing}, not $4's $2: STOP, the question returns to him"
    if [ -f "$3" ]; then cmp -s "${OUT}/R/$1/kernel8.img" "$3" && pass "U $1: cmp-identical to $3 (read only)" || fail "U $1: differs from $3"
    else fail "U $1: $3 is not present"; fi
}
chk_ship rp "${RP_SHA}" "${RP_FILE}" kernel8-r0575-shipped.img
chk_ship f77 "${F77_SHA}" "${F77_FILE}" kernel8-r0577-shipped.img
echo "=== X: the images that DO change, exactly (TP-3.5) ==="
if want F; then
    a="${OUT}/B/F/kernel8.img"; r="${OUT}/R/F/kernel8.img"; p="${OUT}/R/pair/kernel8.img"
    if [ -f "${a}" ] && [ -f "${r}" ] && ! cmp -s "${a}" "${r}"; then pass "X F: R's default differs from B's default: sizes $(stat -c %s "${a}") -> $(stat -c %s "${r}")"
    else fail "X F: R's default does not differ from B's (AMINDS_USB_PAD2 is not on by default)"; fi
    if [ -f "${p}" ] && cmp -s "${r}" "${p}" && cmp -s "${OUT}/R/F/aminds_rpi4_boot.elf" "${OUT}/R/pair/aminds_rpi4_boot.elf"; then pass "X F: R's default == R's default with the four USB options and AMINDS_USB_PAD2 typed ON (kernel8.img and ELF): the pair"
    else fail "X F: R's default and R's five-typed-ON differ or are missing"; fi
    [ "$(p2w "${OUT}/R/F")$(p2t "${OUT}/R/F")" = 11 ] && grep -qaF " usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on " "${r}" && pass "X F: R's default carries 'R0578 usb pad2: ON' and ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on '" || fail "X F: R's default lacks the pad2 witness or the token order"
    [ "$(p2w "${OUT}/B/F")$(p2t "${OUT}/B/F")" = 00 ] && pass "X F: B's default carries no pad2 witness" || fail "X F: B's default carries a pad2 witness"
fi
for c in xdoff menuoff HU2; do
    want "${c}" || continue
    a="${OUT}/B/${c}/kernel8.img"; r="${OUT}/R/${c}/kernel8.img"
    if [ -f "${a}" ] && [ -f "${r}" ] && ! cmp -s "${a}" "${r}" && [ "$(p2w "${OUT}/R/${c}")$(p2t "${OUT}/R/${c}")" = 11 ] && [ "$(p2w "${OUT}/B/${c}")$(p2t "${OUT}/B/${c}")" = 00 ]; then pass "X ${c}: R's image carries the second player (witness and token; B's: none) and differs from B's - TP-3.5"
    else fail "X ${c}: does not change as TP-3.5 says"; fi
done
echo "=== S: the release's symbols (M23) ==="
NM="${TCBIN}/aarch64-none-elf-nm"
for c in ${UCFGS}; do
    want "${c}" || continue
    e="${OUT}/R/${c}/aminds_rpi4_boot.elf"; [ -f "${e}" ] || continue
    s="$("${NM}" "${e}" | awk '{print $NF}' | grep -E '^usbh_pad_(publish|order)' | sort -u | tr '\n' ' ')"; n="$("${NM}" "${e}" | wc -l)"
    [ -z "${s}" ] && [ "${n}" -gt 1000 ] && ! grep -qaF "usb-pad2" "${e}" && pass "S R ${c}: none of the ELF's ${n} symbols is usbh_pad_publish/usbh_pad_order, no 'usb-pad2' string" || fail "S R ${c}: R0578 symbols ${s:-?} or the token (${n})"
done
if [ -z "${ONLY}" ]; then
    echo "=== V: the frozen view ==="
    sed 's/^/  /' "${OUT}/R/frozen_view.out"
    [ "$(cat "${OUT}/R/frozen_view.rc" 2>/dev/null)" = 0 ] && pass "V the frozen view of the board CMakeLists is B's at R (R0578_DECLARED, the twenty-first layer); the board C files' frozen views are B's; no file outside section 2 differs" || fail "V the frozen view"
    echo "=== E: T-ELF (check_hu_elf.sh, not edited, on R's HU and HU2 with --pair R's F) ==="
    for c in HU HU2; do
        if HU_ROOT="${REPO}" bash "${REPO}/releases/R0577_USB_Default_Switch/tests/host/check_hu_elf.sh" "${OUT}/R/${c}/dir" "${OUT}/R/rp/aminds_rpi4_boot.elf" --pair "${OUT}/R/F/dir" > "${OUT}/R/${c}.elf.txt" 2>&1; then
            pass "E ${c}: check_hu_elf.sh E1-E8 and P1-P7 on R's ${c} and R's F: $(grep -c '\[PASS\]' "${OUT}/R/${c}.elf.txt") [PASS], 0 [FAIL]"
        else fail "E ${c}: check_hu_elf.sh: $(grep '\[FAIL\]' "${OUT}/R/${c}.elf.txt" | head -3 | tr '\n' ' ' | cut -c1-300)"; fi
    done
fi
for s in B R; do for c in ${UCFGS} ${XCFGS} pair; do [ -f "${OUT}/${s}/${c}/kernel8.img" ] && info "${s} ${c} banner: $(grep -aoE 'layout=[a-z0-9]+[ -~]*' "${OUT}/${s}/${c}/kernel8.img" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"; done; done
echo "T-ID (board) and T-ELF: $([ "${FAIL}" -eq 0 ] && echo 'PASS' || echo 'FAIL') ($(grep -c '^  \[PASS\]' "${OUT}/identity_record.txt") [PASS], $(grep -c '^  \[FAIL\]' "${OUT}/identity_record.txt") [FAIL])"
exit "${FAIL}"
