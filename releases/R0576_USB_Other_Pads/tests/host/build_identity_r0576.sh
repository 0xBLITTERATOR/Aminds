#!/usr/bin/env bash
#
# build_identity_r0576.sh - R0576's byte-identity proof, differential (specs/usb_other_pads.md OP-3.5, AT-2; ADR-0090 A5, ADR-0093 A2, RATIFIED by Francesco 2026-11-30): a release-local
# adaptation of releases/R0574_USB_Mouse_Joystick/tests/host/build_identity_r0574.sh (which it does not edit), with NINE images: R0574's seven (F, H, the bootstrap default, R0567's probe,
# the core-0 probe, the USB-host image, R0573's keyboard image) and R0574's two candidates (ptr = F + USB_HOST + USB_KBD + USB_PTR; ptrc0 = the same + AMINDS_CORE0_PROBE). B = the base
# (365e22b7, main after R0574's freeze-merge), R = the code commit; AMINDS_USB_PAD is OFF (its default) at both. Unlike R0574's N-4 run there is NO declared exception: every R0576 line is
# under AM_CORES_USB_PAD or if(AMINDS_USB_PAD), so EVERY image is cmp-identical at B and R.
# ONE fixed directory outside every repository and built into the SAME build-directory paths, B first, its outputs copied out, then R; SOURCE_DATE_EPOCH=1795003200, nice -n 19, the toolchain
# from ~/.local/opt, the ROM read in place, nothing written to /home/francesco/aminds-target-images/.
#   P-1 (a) the nine images, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R; (b) the configure witnesses and the banners (no usb-pad=on anywhere, no 'R0576 usb pad' line;
#       usb-ptr=on on ptr and ptrc0 only; usb-kbd=on on kbd, ptr, ptrc0 only; ext-drives=on on F);
#   P-2 the host default build's machine objects, refexport and refexport_new identical after objcopy --strip-debug -R .note.gnu.build-id;
#   P-3 check_rpi4_boot_image.sh's output on F identical at B and R;
#   I1  F's kernel8.img at R has the shipped image's sha256 (kernel8-r0575-shipped.img, 854bb47b...) and is cmp-identical to the delivered file (read only);
#   I2  at R, nm of each of the nine ELFs holds no symbol of the pad selection (usbh_ptr_pad_walk, am_hid_select*, usbh_pad_*, a px symbol, padcls); the matched sets of the pad pattern and of
#       R0574's pointing pattern equal B's; with the PAD candidate (built here at R): check_kbd_drain.sh with the five Kickstart non-wire R ELFs as --off references;
#   I3  the frozen view (tests/r0542_frozen_view.py): for every src/ file that differs between B and R, pre_r0542() of R's text equals pre_r0542() of B's (the AM_CORES_USB_PAD conditionals
#       resolve OFF; the board CMakeLists through R0576_DECLARED, the nineteenth layer), and no R view holds AM_CORES_USB_PAD in its code; git diff B R -- src/hal/usbhid firmware is EMPTY (the
#       ten units and the firmware unchanged: his D6 a, OP-1.3, AT-2);
#   C   the PAD candidate (F + USB_HOST + USB_KBD + USB_PTR + USB_PAD, name r0576-f, spooky_town_fixed.adf) built at R: configure witness 'R0576 usb pad: ON', banner '... usb-host=on usb-kbd=on
#       usb-ptr=on usb-pad=on disk=spooky_town_fixed.adf' (information for the structure reading and the drain rows; the sitting image is built by tests/target/build_s4_r0576.sh).
# Output: <out-dir>/identity_record.txt.
# Usage: bash build_identity_r0576.sh <B> <R> <out-dir>        (R0576_J = make jobs, default 3)
# [A DATED NOTE of R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 6): SUPERSEDED FOR THE DEFAULT BY R0577's T-ID
#  (releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh). From P6 the default configure builds the pair (the four USB options and the drives ON), not the UART image F this script builds "as the
#  default" and compares with its shipped sha; run as written on a post-P6 tree it reads a different image. It is frozen history, registered DISABLED and run by name, and archives its own pinned commits; it is
#  NOT edited and NOT run again on a post-P6 tree. The RP2040 image's bytes are R0577's T-RP's.]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0576.sh <B> <R> <out-dir>}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (R0575's freeze record; R0574's gate5_freeze.txt: unchanged)
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"
F_NAME="r0575-f"   # the shipped image's build name (R0574's build_identity_r0574.sh, dated 2026-11-30: the recipe is R0572's build_shipped_r0572.sh, the name R0575's); the banner carries it
PROBE_NAME="r0567-s1b-usbprobe"; H_NAME="r0576-h"; C0_NAME="r0576-c0"; U_NAME="r0576-u"; K_NAME="r0576-k"; P_NAME="r0576-p"; PC_NAME="r0576-pc0"; CAND_NAME="r0576-f"
J="${R0576_J:-3}"
W="${TMPDIR:-/tmp}/r0576-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
later="$(git -C "${REPO}" ls-tree -r --name-only "${BC}" -- releases | grep -E '/build_shipped_r05(7[3-9]|[89][0-9])\.sh$' || true)"
[ -z "${later}" ] || { echo "[FAIL] B carries a shipped recipe later than R0572's (${later}); the F configuration must be re-read from it"; exit 2; }
HOSTT="aminds_machine refexport refexport_new"
MOBJ="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
CFGS="F H boot probe core0 usb kbd ptr ptrc0"
clean() { local x; for x in "${T}" "${W}"/build-*; do [ -e "${x}" ] && rm -r "${x}"; done; return 0; }
trap clean EXIT
pi() {   # pi <side> <cfg> <cmake args...>
    local s="$1" c="$2"; shift 2
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1 \
       && nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
        cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"; echo "  [INFO] ${s} ${c}: built"
    else fail "${s} ${c}: configure or build failed (${o}/cfg.log, build.log)"; fi
}
host() {
    local s="$1" b="${W}/build-host" o="${OUT}/${1}/host" u
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}" > "${o}/cfg.log" 2>&1 && nice -n 19 cmake --build "${b}" -j"${J}" --target ${HOSTT} > "${o}/build.log" 2>&1; then
        for u in ${MOBJ}; do cp "${b}/CMakeFiles/aminds_machine.dir/src/machine/${u}.c.o" "${o}/${u}.c.o"; done
        cp "${b}/refexport" "${b}/refexport_new" "${o}/"; echo "  [INFO] ${s} host: built"
    else fail "${s} host: configure or build failed (${o}/cfg.log, build.log)"; fi
}
side() {
    local s="$1" c="$2" R="-DAMINDS_KICKSTART_ROM=${ROM}" D="-DAMINDS_DISK_IMAGE=${WB13}"
    local U3="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    pi "${s}" F "-DAMINDS_IMAGE_NAME=${F_NAME}" "${R}" "${D}"
    pi "${s}" H "-DAMINDS_IMAGE_NAME=${H_NAME}" "${R}" "${D}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
    pi "${s}" boot
    pi "${s}" probe "-DAMINDS_IMAGE_NAME=${PROBE_NAME}" "${R}" "${D}" -DAMINDS_USB_PROBE=ON
    pi "${s}" core0 "-DAMINDS_IMAGE_NAME=${C0_NAME}" "${R}" "${D}" -DAMINDS_CORE0_PROBE=ON
    pi "${s}" usb "-DAMINDS_IMAGE_NAME=${U_NAME}" "${R}" "${D}" -DAMINDS_USB_HOST=ON
    pi "${s}" kbd "-DAMINDS_IMAGE_NAME=${K_NAME}" "${R}" "${D}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
    pi "${s}" ptr "-DAMINDS_IMAGE_NAME=${P_NAME}" "${R}" "${D}" ${U3}
    pi "${s}" ptrc0 "-DAMINDS_IMAGE_NAME=${PC_NAME}" "${R}" "${D}" ${U3} -DAMINDS_CORE0_PROBE=ON
    [ "${s}" = R ] && pi "${s}" pad "-DAMINDS_IMAGE_NAME=${CAND_NAME}" "${R}" "-DAMINDS_DISK_IMAGE=${SPOOKY}" ${U3} -DAMINDS_USB_PAD=ON
    host "${s}"
    if [ -f "${OUT}/${s}/F/aminds_rpi4_boot.elf" ]; then
        bash "${T}/tools/check_rpi4_boot_image.sh" "${OUT}/${s}/F/aminds_rpi4_boot.elf" "${OUT}/${s}/F/kernel8.img" 2>&1 \
            | sed -e "s|${OUT}/${s}|<side>|g" -e "s|${T}|<tree>|g" > "${OUT}/${s}/F/bootcheck.txt"; echo "  [INFO] ${s} F: check_rpi4_boot_image.sh exit ${PIPESTATUS[0]}"
    fi
    if [ "${s}" = R ]; then   # I3 needs the tree's own tests/r0542_frozen_view.py: run it while <T> exists, B's files read from git
        git -C "${REPO}" diff --name-only "${BC}" "${RC}" -- src include tools > "${OUT}/R/changed_files.txt"
        python3 -I -B - "${T}" "${REPO}" "${BC}" "${OUT}/R/changed_files.txt" > "${OUT}/R/frozen_view.out" 2>&1 <<'PY'
import sys, subprocess, re
root, repo, bc, lst = sys.argv[1:5]
sys.path.insert(0, root + "/tests")
import r0542_frozen_view as V
def norm(b):   # comments and whitespace removed: what the compiler sees
    t = b.decode("utf-8", "surrogateescape")
    t = re.sub(r"/\*.*?\*/", "", t, flags=re.S); t = re.sub(r"//[^\n]*", "", t)
    return re.sub(r"\s+", "", t)
EXACT = ("src/hal/rpi4/main.c", "src/hal/rpi4/CMakeLists.txt")   # the files the frozen checks pin (R8, B11, B12, F3): byte-exact views
bad = 0; n = 0
for rel in [l.strip() for l in open(lst) if l.strip()]:
    if not rel.startswith("src/hal/rpi4/") or not rel.endswith((".c", ".h", ".S", ".txt", ".ld")):
        print("SKIP  %s: not a src/hal/rpi4 source the frozen view reads" % rel); continue
    try: r = open(root + "/" + rel, "rb").read()
    except FileNotFoundError: print("ABSENT-AT-R %s" % rel); continue
    b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
    rv = V.pre_r0542(root, rel, r); n += 1
    if rv is None: print("FAIL  %s: R's view is None (a declared patch does not reverse-apply)" % rel); bad += 1; continue
    code_leak = b"AM_CORES_USB_PAD" in norm(rv).encode()
    if not b:
        print("%-5s %s: a new file at R (not in B; compiled only under if(AMINDS_USB_PAD)); AM_CORES_USB_PAD in its code (comments removed): %s" % ("FAIL" if code_leak else "OK", rel, "yes" if code_leak else "no")); bad += code_leak; continue
    sv = dict(V.R0576_DECLARED); V.R0576_DECLARED.clear()   # B has no R0576 layer to take off; it carries R0574's (merged), which both views take off
    bv = V.pre_r0542(root, rel, b); V.R0576_DECLARED.update(sv)
    ex = rv == bv; nm = bv is not None and norm(rv) == norm(bv)
    ok = (ex if rel in EXACT else nm) and not code_leak
    print("%-5s %s: R view %s B view byte-exact, %s after comments and whitespace are removed; AM_CORES_USB_PAD in R's code: %s%s" % ("OK" if ok else "FAIL", rel, "==" if ex else "!=", "==" if nm else "!=", "yes" if code_leak else "no", " [required byte-exact: pinned by a frozen check]" if rel in EXACT else ""))
    bad += not ok
print("files read through the frozen view: %d, failures: %d" % (n, bad)); sys.exit(1 if bad else 0)
PY
        echo $? > "${OUT}/R/frozen_view.rc"
    fi
}
echo "=== build_identity_r0576.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); host cc: $(cc --version | head -1)"
echo "  cmake:     $(cmake --version | head -1); objcopy: $(objcopy --version | head -1)"
echo "  F name ${F_NAME}, H ${H_NAME}, probe ${PROBE_NAME}, core0 ${C0_NAME}, usb ${U_NAME}, kbd ${K_NAME}, ptr ${P_NAME}, ptrc0 ${PC_NAME}, candidate ${CAND_NAME}; ROM and diskettes by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the nine images (AMINDS_USB_PAD OFF) ==="
for c in ${CFGS}; do
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "P-1 (a) ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        else fail "P-1 (a) ${c} ${f} differs (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
done
for s in B R; do
    ok=1; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0572 ext drives: ON"; do grep -qF -- "${w}" "${OUT}/${s}/F/cfg.log" || ok=0; done
    [ "${ok}" -eq 1 ] && pass "P-1 (b) ${s} F's configure log carries the flip, cores, disk menu and 'R0572 ext drives: ON' witnesses" || fail "P-1 (b) ${s} F's configure log lacks a witness"
    k=0; for c in ${CFGS}; do grep -qF "R0576 usb pad" "${OUT}/${s}/${c}/cfg.log" && { fail "P-1 (b) ${s} ${c}'s configure log carries an 'R0576 usb pad' line"; k=1; }; done
    [ "${k}" -eq 0 ] && pass "P-1 (b) ${s}: no configure log of the nine carries an 'R0576 usb pad' line"
    k=0; for c in ${CFGS}; do grep -qaF " usb-pad=on" "${OUT}/${s}/${c}/kernel8.img" && { fail "P-1 (b) ${s} ${c} carries usb-pad=on"; k=1; }; done
    [ "${k}" -eq 0 ] && pass "P-1 (b) ${s}: no image of the nine carries ' usb-pad=on'"
    for c in ptr ptrc0; do grep -qaF " usb-ptr=on" "${OUT}/${s}/${c}/kernel8.img" && grep -qaF " usb-kbd=on" "${OUT}/${s}/${c}/kernel8.img" \
        && pass "P-1 (b) ${s} R0574's candidate ${c} carries usb-kbd=on and usb-ptr=on" || fail "P-1 (b) ${s} ${c} lacks usb-kbd=on or usb-ptr=on"; done
    for c in F H boot probe core0 usb kbd; do grep -qaF " usb-ptr=on" "${OUT}/${s}/${c}/kernel8.img" && fail "P-1 (b) ${s} ${c} carries usb-ptr=on"; done
    grep -qaF " usb-kbd=on" "${OUT}/${s}/kbd/kernel8.img" && pass "P-1 (b) ${s} the R0573 keyboard image carries usb-kbd=on" || fail "P-1 (b) ${s} the keyboard image lacks usb-kbd=on"
    for c in F H boot probe core0 usb; do grep -qaF " usb-kbd=on" "${OUT}/${s}/${c}/kernel8.img" && fail "P-1 (b) ${s} ${c} carries usb-kbd=on"; done
    grep -qaF " ext-drives=on " "${OUT}/${s}/F/kernel8.img" && pass "P-1 (b) ${s} F carries ext-drives=on" || fail "P-1 (b) ${s} F lacks ext-drives=on"
    grep -qaF " ext-drives=on" "${OUT}/${s}/usb/kernel8.img" && fail "P-1 (b) ${s} the USB-host image carries ext-drives=on" || pass "P-1 (b) ${s} the USB-host image carries no ext-drives=on (drive-less: ADR-0091 A1.2)"
    grep -qaF "core0-probe=on" "${OUT}/${s}/core0/kernel8.img" && grep -qaF "core0-probe=on" "${OUT}/${s}/ptrc0/kernel8.img" && pass "P-1 (b) ${s} core0 and ptrc0 carry core0-probe=on" || fail "P-1 (b) ${s} core0 or ptrc0 lacks core0-probe=on"
    grep -qaF "board-hash=on" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H carries board-hash=on" || fail "P-1 ${s} H lacks board-hash=on"
    for c in ${CFGS}; do info "${s} ${c} banner: $(grep -aoE 'layout=default[ -~]*' "${OUT}/${s}/${c}/kernel8.img" | head -1)"; done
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

echo "=== P-3: check_rpi4_boot_image.sh's output on F ==="
if [ -s "${OUT}/B/F/bootcheck.txt" ] && cmp -s "${OUT}/B/F/bootcheck.txt" "${OUT}/R/F/bootcheck.txt"; then
    pass "P-3 check_rpi4_boot_image.sh's output on F is identical at B and R ($(grep -c . "${OUT}/R/F/bootcheck.txt") lines, $(grep -c '\[PASS\]' "${OUT}/R/F/bootcheck.txt") PASS, $(grep -c '\[FAIL\]' "${OUT}/R/F/bootcheck.txt") FAIL)"
else fail "P-3 check_rpi4_boot_image.sh's output on F differs at B and R ($(diff "${OUT}/B/F/bootcheck.txt" "${OUT}/R/F/bootcheck.txt" 2>&1 | head -4 | tr '\n' ' '))"; fi

echo "=== I1-I3 ==="
got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
[ "${got}" = "${SHIPPED_SHA}" ] && pass "I1 F's kernel8.img at R has the shipped image's sha256 ${SHIPPED_SHA} (kernel8-r0575-shipped.img)" || fail "I1 F's kernel8.img at R is ${got}, not the shipped ${SHIPPED_SHA}"
if [ -f "${SHIPPED_FILE}" ]; then
    cmp -s "${OUT}/R/F/kernel8.img" "${SHIPPED_FILE}" && pass "I1 F's kernel8.img is cmp-identical to ${SHIPPED_FILE} (read only; its sha256 $(sha256sum "${SHIPPED_FILE}" | cut -d' ' -f1))" || fail "I1 F differs from ${SHIPPED_FILE}"
else info "I1 ${SHIPPED_FILE} is not present; the sha256 stands alone"; fi
NM="${TCBIN}/aarch64-none-elf-nm"
PADPAT='usbh_ptr_pad_walk|am_hid_select|usbh_pad_|usbh_padcls|padcls|(^|_)px(_|$)'
PTRPAT='usbh_ptr_|usb_ptr|am_mouse_report_|am_pad_report_|am_hid_descriptor_|am_pad_quirk_|(^|_)ptt(_|$)|usbh_named|usbh_kbd_free|usbh_kbd_stage_guard'
for c in ${CFGS}; do
    n="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | wc -l)"
    lit="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PADPAT}" | sort | tr '\n' ' ')"
    litb="$("${NM}" "${OUT}/B/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PADPAT}" | sort | tr '\n' ' ')"
    if [ -z "${lit}" ] && [ "${lit}" = "${litb}" ] && [ "${n}" -gt 1000 ]; then pass "I2 R ${c}: none of the ELF's ${n} symbols is a pad-selection symbol (${PADPAT}); the matched set equals B's (empty)"
    else fail "I2 R ${c}: a pad-selection symbol (R: ${lit:-none}; B: ${litb:-none}) or no symbol table (${n})"; fi
    pt="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PTRPAT}" | sort | md5sum | cut -c1-12)"
    ptb="$("${NM}" "${OUT}/B/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PTRPAT}" | sort | md5sum | cut -c1-12)"
    np="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -cE "${PTRPAT}")"
    [ "${pt}" = "${ptb}" ] && pass "I2 R ${c}: R0574's pointing-symbol set (${np} symbols) equals B's" || fail "I2 R ${c}: R0574's pointing-symbol set differs from B's"
done
CAND="${OUT}/R/pad/aminds_rpi4_boot.elf"
if [ -f "${CAND}" ]; then
    grep -qF "R0576 usb pad: ON" "${OUT}/R/pad/cfg.log" && pass "C the PAD candidate's configure log carries 'R0576 usb pad: ON'" || fail "C the PAD candidate's configure log lacks 'R0576 usb pad: ON'"
    bn="$(grep -aoE 'layout=default[ -~]*' "${OUT}/R/pad/kernel8.img" | grep -m1 ' usb-host=on')"
    case "${bn}" in *" usb-host=on usb-kbd=on usb-ptr=on usb-pad=on disk=${SPOOKY}") pass "C the PAD candidate's banner ends ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on disk=${SPOOKY}'";;
        *) fail "C the PAD candidate's banner is '${bn}'";; esac
    info "C the PAD candidate (r0576-f, ${SPOOKY}): kernel8.img $(stat -c %s "${OUT}/R/pad/kernel8.img") B sha256 $(sha256sum "${OUT}/R/pad/kernel8.img" | cut -d' ' -f1), ELF $(sha256sum "${CAND}" | cut -d' ' -f1)"
    offs=(); for c in F H probe core0 usb; do offs+=(--off "${OUT}/R/${c}/aminds_rpi4_boot.elf"); done   # the Kickstart images without the wire (boot has no kbd_input_poll; kbd, ptr, ptrc0 carry the wire)
    RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${REPO}/releases/R0573_USB_Keyboard/tests/host/check_kbd_drain.sh" "${offs[@]}" "${CAND}" > "${OUT}/R/drain.out" 2>&1; rc=$?
    if [ "${rc}" -eq 0 ]; then pass "I2 check_kbd_drain.sh, five Kickstart non-wire R ELFs as OFF references against the PAD candidate $(sha256sum "${CAND}" | cut -c1-16)...: $(grep -c '\[PASS\]' "${OUT}/R/drain.out") PASS"
    else fail "I2 check_kbd_drain.sh exit ${rc}: $(grep '\[FAIL\]' "${OUT}/R/drain.out" | head -3 | tr '\n' ' ')"; fi
    sed 's/^/      /' "${OUT}/R/drain.out"
else fail "C the PAD candidate was not built"; fi
if [ "$(cat "${OUT}/R/frozen_view.rc" 2>/dev/null)" = 0 ]; then pass "I3 the frozen view: $(tail -1 "${OUT}/R/frozen_view.out")"; else fail "I3 the frozen view: $(grep -E '^(FAIL|ABSENT)' "${OUT}/R/frozen_view.out" | head -3 | tr '\n' ' ') $(tail -1 "${OUT}/R/frozen_view.out")"; fi
sed 's/^/      /' "${OUT}/R/frozen_view.out"
dd="$(git -C "${REPO}" diff --stat "${BC}" "${RC}" -- src/hal/usbhid firmware)"
[ -z "${dd}" ] && pass "I3 git diff B R -- src/hal/usbhid firmware is empty: the ten units and the RP2040 firmware unchanged (his D6 a; the firmware's compiled units are those of B)" || fail "I3 src/hal/usbhid or firmware changed: ${dd}"
[ "${FAIL}" -eq 0 ] && echo "R0576 IDENTITY (OFF = today): PASS" || echo "R0576 IDENTITY: FAIL"
exit "${FAIL}"
