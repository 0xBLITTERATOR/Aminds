#!/usr/bin/env bash
#
# build_identity_r0574.sh - R0574's byte-identity proof, differential (specs/usb_mouse_joystick.md MJ-3.6, MJ-11.1; AT-2): R0573's build_identity_r0573.sh by citation, with SEVEN images (the six of R0573 and R0573's own
# keyboard image, kbd = F + USB_HOST + USB_KBD). B = the base (f3ff88b2: its src/ is main's 770167b9, R0573 FROZEN and merged), R = the code commit; AMINDS_USB_PTR is OFF (its default) at both. Below: R0573's text, where it says six read seven.
# ONE fixed directory outside every repository and built into the SAME build-directory paths, B first, its outputs copied out, then R; SOURCE_DATE_EPOCH=1795003200, nice -n 19, the toolchain
# from ~/.local/opt, the ROM read in place, nothing written to /home/francesco/aminds-target-images/.
#   P-1 (a) SIX images, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R: F (the shipped recipe at B, build_shipped_r0572.sh's configuration: name r0572-f, Wb13_1.adf, NO
#       flag for the drives: AMINDS_EXT_DRIVES takes its computed default, ON), H (the board hash, name r0573-h, default drives), the bootstrap default (no ROM), R0567's probe image (F +
#       -DAMINDS_USB_PROBE=ON), the core-0 probe image (F + -DAMINDS_CORE0_PROBE=ON), the USB-host image (F + -DAMINDS_USB_HOST=ON: the drives are a deny term, so drive-less);
#       (b) the configure witnesses; the banners (no usb-kbd=on anywhere; ext-drives=on on F, H, probe and core0-probe images only);
#   P-2 the host default build's machine objects, refexport and refexport_new identical after objcopy --strip-debug -R .note.gnu.build-id;
#   P-3 check_rpi4_boot_image.sh's output on F identical at B and R;
#   I1  F's kernel8.img at R has the shipped image's sha256 (kernel8-r0572-shipped.img, 6366562a...) and is cmp-identical to the delivered file (read only);
#   I2  at R, nm of each of the six ELFs holds no symbol matching usbh_kbd_|usb_kbd|kbw|kbr|kbt|wire; and, when a candidate ELF is given (4th argument, the USB-host + USB-keyboard ELF),
#       tests/host/check_kbd_drain.sh with the six R ELFs as --off references: kbd_input_poll holds uart0_getc_nb (UART0's data register, inlined) and no wire form in each, and the candidate
#       the wire (D1-D5);
#   I3  the frozen view (tests/r0542_frozen_view.py): for every src/ file that differs between B and R, pre_r0542() of R's text equals pre_r0542() of B's text (the AM_CORES_USB_PTR conditionals resolve OFF), and none of R's views holds AM_CORES_USB_PTR.
# [2026-11-30, N-4 (R-USB-EPRESET-IDX; docs/gate3/n4_epreset_note.txt): the fix is in R0568's usb_enum.c, outside every option, so TWO of the seven images, the ones that compile usb_enum.c (usb = the USB-host
#  image, kbd = R0573's keyboard image), are NOT identical at B and R by design. The other five (F, H, bootstrap, R0567 probe, core-0 probe) stay cmp-identical, F equal to the shipped image. The usb and kbd rows
#  become: kernel8.img and ELF DIFFER, and a masked per-function disassembly comparison (addresses, immediates and symbolic operands masked) finds EXACTLY ONE differing function, usbh_enum_run, where the static
#  usbh_epreset_run is inlined (N4_FUNCS below); I3 reads usb_enum.c as B's view with the N-4 hunks applied (N4_HUNKS below, an exact declared patch, each hunk present once). Amended by name where it lives.
#  Also fixed: the drain rows called check_kbd_drain.sh from this directory; it lives in R0573's tests/host (the rows had not run before: no candidate ELF was given). Fixed, not worked around.]
# Output: <out-dir>/identity_record.txt.
# Usage: bash build_identity_r0574.sh <B> <R> <out-dir> [<candidate aminds_rpi4_boot.elf>]        (R0574_J = make jobs, default 3)
# [A DATED NOTE of R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 6): SUPERSEDED FOR THE DEFAULT BY R0577's T-ID
#  (releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh). From P6 the default configure builds the pair (the four USB options and the drives ON), not the UART image F this script builds "as the
#  default" and compares with its shipped sha; run as written on a post-P6 tree it reads a different image. It is frozen history, registered DISABLED and run by name, and archives its own pinned commits; it is
#  NOT edited and NOT run again on a post-P6 tree. The RP2040 image's bytes are R0577's T-RP's.]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0574.sh <B> <R> <out-dir> [<cand.elf>]}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
CAND="${4:-}"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
# [2026-11-30, after the merge of main with R0575 FROZEN (d518c5d6): the shipped image is kernel8-r0575-shipped.img, F built under the name r0575-f (R0575's gate5_freeze.txt section 3; the banner carries the name). B is main at d518c5d6. Pinned by name, dated.]
SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (R0575's freeze record)
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
WB13="Wb13_1.adf"; PROBE_NAME="r0567-s1b-usbprobe"; H_NAME="r0574-h"; C0_NAME="r0574-c0"; U_NAME="r0574-u"; K_NAME="r0574-k"
J="${R0574_J:-3}"
W="${TMPDIR:-/tmp}/r0574-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
# F's name: the shipped recipe's at B (R0572's: no flag for the drives)
F_RECIPE="releases/R0572_External_Drives_Menu/tests/target/build_shipped_r0572.sh"; F_PAT="r0572-f"
later="$(git -C "${REPO}" ls-tree -r --name-only "${BC}" -- releases | grep -E '/build_shipped_r05(7[3-9]|[89][0-9])\.sh$' || true)"
[ -z "${later}" ] || { echo "[FAIL] B carries a shipped recipe later than R0572's (${later}); the F name must be re-read from it"; exit 2; }
F_NAME="$(git -C "${REPO}" show "${BC}:${F_RECIPE}" | sed -n "s/.*NAME=\"\(${F_PAT}\)\".*/\1/p" | head -1)"
[ "${F_NAME}" = "${F_PAT}" ] || { echo "[FAIL] cannot read the F name from ${F_RECIPE} at B"; exit 2; }
F_NAME="r0575-f"   # R0575's shipped image keeps its build name (the recipe's configuration is the same: cores on, flip, cut, disk menu, drives at the computed default, Wb13_1.adf)
git -C "${REPO}" show "${BC}:${F_RECIPE}" | grep -q 'EXT_DRIVES=' && info "note: ${F_RECIPE} mentions EXT_DRIVES in comments only (its cmake line carries no drives flag)"
HOSTT="aminds_machine refexport refexport_new"
MOBJ="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
CFGS="F H boot probe core0 usb kbd"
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
# N-4 (R-USB-EPRESET-IDX): the declared hunks of usb_enum.c outside every option: B's text -> R's text, exact (docs/gate3/n4_epreset_note.txt section 4). The four lines under AM_CORES_USB_KBD or AM_CORES_USB_PTR (usbh_kbd_unmount, usbh_kbd_arm_ok, R0574's usbh_ptr_unmount, usbh_ptr_arm_ok) are not seen by the view (it resolves those options OFF in both): the kbd ones are optional hunks.
N4_HUNKS = {"src/hal/rpi4/usb_enum.c": [
    ("    usbh_pipe_t *p = &d->p[C.pref & 1u];\n    uint64_t now = usbh_hw_now();\n\n    if (!d->used || d->removing || p->dci == 0u) {",
     "    usbh_pipe_t *p;\n    uint64_t now = usbh_hw_now();\n\n    if (C.pref >= USBH_PIPES) {                          /* R-USB-EPRESET-IDX (N-4): a job names a pipe 0..USBH_PIPES-1; no other index is ever pushed */\n        usbh_job_end();\n        return;\n    }\n    p = &d->p[C.pref];\n    if (!d->used || d->removing || p->dci == 0u) {"),
    ("usbh_kbd_unmount(ws, C.pref & 1u);       /*", "usbh_kbd_unmount(ws, C.pref);       /*", 1),
    ("(void)usbh_kbd_arm_ok(ws, C.pref & 1u);", "(void)usbh_kbd_arm_ok(ws, C.pref);", 1),
    ("usbh_pipe_arm(ws, C.pref & 1u);\n        return;", "usbh_pipe_arm(ws, C.pref);\n        return;")]}
EXACT = ("src/hal/rpi4/main.c", "src/hal/rpi4/CMakeLists.txt")   # the files the frozen checks pin (R8, B11, B12, F3): byte-exact views
bad = 0; n = 0
for rel in [l.strip() for l in open(lst) if l.strip()]:
    if not rel.startswith("src/hal/rpi4/") or not rel.endswith((".c", ".h", ".S", ".txt", ".ld")): continue
    try: r = open(root + "/" + rel, "rb").read()
    except FileNotFoundError: print("ABSENT-AT-R %s" % rel); continue
    b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
    rv = V.pre_r0542(root, rel, r); n += 1
    if rv is None: print("FAIL  %s: R's view is None (a declared patch does not reverse-apply)" % rel); bad += 1; continue
    code_leak = b"AM_CORES_USB_PTR" in norm(rv).encode()
    if not b:
        print("%-5s %s: a new file at R (not in B); AM_CORES_USB_PTR in its code (comments removed): %s" % ("FAIL" if code_leak else "OK", rel, "yes" if code_leak else "no")); bad += code_leak; continue
    sv = dict(V.R0574_DECLARED); V.R0574_DECLARED.clear()   # B has no R0574 layer to take off; it carries R0573's (merged), which both views take off
    bv = V.pre_r0542(root, rel, b); V.R0574_DECLARED.update(sv)
    if rel in N4_HUNKS and bv is not None:   # N-4: B's view with the declared hunks applied (each present exactly once), then the same comparison
        bt = bv.decode("utf-8", "surrogateescape")
        for (bh, rh, *opt) in N4_HUNKS[rel]:
            if opt and bt.count(bh) == 0: continue   # optional: under AM_CORES_USB_KBD, which the frozen view resolves OFF
            if bt.count(bh) != 1: print("FAIL  %s: the N-4 hunk's B text is present %d times in B's view" % (rel, bt.count(bh))); bad += 1; bt = None; break
            bt = bt.replace(bh, rh)
        if bt is None: continue
        bv = bt.encode("utf-8", "surrogateescape")
    ex = rv == bv; nm = bv is not None and norm(rv) == norm(bv)
    ok = (ex if rel in EXACT else nm) and not code_leak
    print("%-5s %s: R view %s B view byte-exact, %s after comments and whitespace are removed; AM_CORES_USB_PTR in R's code: %s%s" % ("OK" if ok else "FAIL", rel, "==" if ex else "!=", "==" if nm else "!=", "yes" if code_leak else "no", " [required byte-exact: pinned by a frozen check]" if rel in EXACT else ""))
    bad += not ok
print("files read through the frozen view: %d, failures: %d" % (n, bad)); sys.exit(1 if bad else 0)
PY
        echo $? > "${OUT}/R/frozen_view.rc"
    fi
}
echo "=== build_identity_r0574.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); host cc: $(cc --version | head -1)"
echo "  cmake:     $(cmake --version | head -1); objcopy: $(objcopy --version | head -1)"
echo "  F name ${F_NAME} (from ${F_RECIPE} at B), H ${H_NAME}, probe ${PROBE_NAME}, core0 ${C0_NAME}, usb ${U_NAME}; ROM and diskette by name only"
for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r "${x}"; done
side B "${BC}"
side R "${RC}"
clean

echo "=== P-1: the six images ==="
N4_IMAGES="usb kbd"     # N-4: the images that compile usb_enum.c
N4_FUNCS="usbh_enum_run"   # N-4: the ONLY function whose masked disassembly differs (usbh_epreset_run is static and inlined into it)
n4_fdiff() {   # n4_fdiff <B elf> <R elf>: the masked per-function comparison; prints the differing function names, space separated
    python3 -I -B - "$1" "$2" "${TCBIN}/aarch64-none-elf-objdump" <<'PY'
import sys, subprocess, re
def funcs(elf, od):
    out = subprocess.run([od, "-d", "--no-show-raw-insn", elf], capture_output=True, text=True).stdout
    d = {}; cur = None
    for l in out.split("\n"):
        m = re.match(r"^[0-9a-f]+ <(.+)>:$", l)
        if m: cur = m.group(1); d[cur] = []; continue
        if cur and re.match(r"^\s+[0-9a-f]+:\s", l):
            t = l.split(":", 1)[1].strip()
            t = re.sub(r"#[-0-9a-fx]+", "#", t); t = re.sub(r"<[^>]*>", "<>", t); t = re.sub(r"\b0x[0-9a-f]+\b", "0x", t); t = re.sub(r"\b[0-9a-f]{4,}\b", "A", t)
            d[cur].append(t)
    return d
a = funcs(sys.argv[1], sys.argv[3]); b = funcs(sys.argv[2], sys.argv[3])
print(" ".join(k for k in sorted(set(a) | set(b)) if a.get(k) != b.get(k)))
PY
}
for c in ${CFGS}; do
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        case " ${N4_IMAGES} " in *" ${c} "*)
            if [ -f "${a}" ] && [ -f "${r}" ] && ! cmp -s "${a}" "${r}"; then pass "P-1 (a) ${c} ${f} DIFFERS at B and R, as N-4 declares (B $(sha256sum "${a}" | cut -c1-16)..., R $(sha256sum "${r}" | cut -c1-16)...)"
            else fail "P-1 (a) ${c} ${f}: N-4 declares it differs (it compiles usb_enum.c), it does not (or is missing)"; fi
            if [ "${f}" = aminds_rpi4_boot.elf ]; then
                got="$(n4_fdiff "${a}" "${r}")"
                if [ "${got}" = "${N4_FUNCS}" ]; then pass "P-1 (a) ${c}: the masked per-function disassembly differs in exactly [${N4_FUNCS}] (usbh_epreset_run, inlined): nothing else of the image moved"
                else fail "P-1 (a) ${c}: the masked per-function disassembly differs in [${got}], N-4 declares [${N4_FUNCS}]"; fi
            fi
            continue;;
        esac
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "P-1 (a) ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        else fail "P-1 (a) ${c} ${f} differs (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
done
for s in B R; do
    ok=1; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0572 ext drives: ON"; do grep -qF -- "${w}" "${OUT}/${s}/F/cfg.log" || ok=0; done
    [ "${ok}" -eq 1 ] && pass "P-1 (b) ${s} F's configure log carries the flip, cores, disk menu and 'R0572 ext drives: ON' witnesses" || fail "P-1 (b) ${s} F's configure log lacks a witness"
    grep -qF "R0574 usb ptr" "${OUT}/${s}/F/cfg.log" && fail "P-1 (b) ${s} F's configure log carries an 'R0574 usb ptr' line"
    for c in ${CFGS}; do
        grep -qaF " usb-ptr=on" "${OUT}/${s}/${c}/kernel8.img" && fail "P-1 (b) ${s} ${c} carries usb-ptr=on" ; done
    pass "P-1 (b) ${s}: no image of the seven carries ' usb-ptr=on'"
    grep -qaF " usb-kbd=on" "${OUT}/${s}/kbd/kernel8.img" && pass "P-1 (b) ${s} the R0573 keyboard image carries usb-kbd=on" || fail "P-1 (b) ${s} the keyboard image lacks usb-kbd=on"
    for c in F H boot probe core0 usb; do grep -qaF " usb-kbd=on" "${OUT}/${s}/${c}/kernel8.img" && fail "P-1 (b) ${s} ${c} carries usb-kbd=on"; done
    grep -qaF " ext-drives=on " "${OUT}/${s}/F/kernel8.img" && pass "P-1 (b) ${s} F carries ext-drives=on" || fail "P-1 (b) ${s} F lacks ext-drives=on"
    grep -qaF " ext-drives=on" "${OUT}/${s}/usb/kernel8.img" && fail "P-1 (b) ${s} the USB-host image carries ext-drives=on" || pass "P-1 (b) ${s} the USB-host image carries no ext-drives=on (drive-less: ADR-0091 A1.2)"
    grep -qaF "usb-host=on" "${OUT}/${s}/usb/kernel8.img" && pass "P-1 (b) ${s} the USB-host image carries usb-host=on" || fail "P-1 (b) ${s} the USB-host image lacks usb-host=on"
    grep -qaF "core0-probe=on" "${OUT}/${s}/core0/kernel8.img" && pass "P-1 (b) ${s} the core-0 probe image carries core0-probe=on" || fail "P-1 (b) ${s} core0 lacks core0-probe=on"
    grep -qaF "board-hash=on" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H carries board-hash=on" || fail "P-1 ${s} H lacks board-hash=on"
    grep -qaF "unknown-dirty" "${OUT}/${s}/H/kernel8.img" && pass "P-1 ${s} H's build identity reads unknown-dirty (an extract, not a repository)" || fail "P-1 ${s} H's build identity is not unknown-dirty"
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

echo "=== R0573's rows ==="
got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
[ "${got}" = "${SHIPPED_SHA}" ] && pass "I1 F's kernel8.img at R has the shipped image's sha256 ${SHIPPED_SHA} (kernel8-r0575-shipped.img)" || fail "I1 F's kernel8.img at R is ${got}, not the shipped ${SHIPPED_SHA}"
if [ -f "${SHIPPED_FILE}" ]; then
    cmp -s "${OUT}/R/F/kernel8.img" "${SHIPPED_FILE}" && pass "I1 F's kernel8.img is cmp-identical to ${SHIPPED_FILE} (read only; its sha256 $(sha256sum "${SHIPPED_FILE}" | cut -d' ' -f1))" || fail "I1 F differs from ${SHIPPED_FILE}"
else info "I1 ${SHIPPED_FILE} is not present; the sha256 stands alone"; fi
NM="${TCBIN}/aarch64-none-elf-nm"
PATN='usbh_ptr_|usb_ptr|am_mouse_report_|am_pad_report_|am_hid_descriptor_|am_pad_quirk_|(^|_)ptt(_|$)|usbh_named|usbh_kbd_free|usbh_kbd_stage_guard|usbh_pub_t'
for c in ${CFGS}; do
    n="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | wc -l)"
    lit="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PATN}" | sort | tr '\n' ' ')"
    litb="$("${NM}" "${OUT}/B/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E "${PATN}" | sort | tr '\n' ' ')"
    if [ -z "${lit}" ] && [ "${lit}" = "${litb}" ] && [ "${n}" -gt 1000 ]; then pass "I2 R ${c}: none of the ELF's ${n} symbols is a pointing-wire symbol (${PATN}); the matched set equals B's (empty)"
    elif [ "${lit}" = "${litb}" ] && [ "${n}" -gt 1000 ]; then pass "I2 R ${c}: the matched set (${lit}) equals B's (the base's own symbols, the same at B), ${n} symbols"
    else fail "I2 R ${c}: a pointing-wire symbol absent at B (R: ${lit:-none}; B: ${litb:-none}) or no symbol table (${n})"; fi
    # the keyboard's own: the kbd image holds them (R0573's), the other six hold none (R0573's I2, re-read)
    kw="$("${NM}" "${OUT}/R/${c}/aminds_rpi4_boot.elf" 2>/dev/null | awk '{print $NF}' | grep -E 'usbh_kbd_|usb_kbd' | wc -l)"
    if [ "${c}" = kbd ]; then [ "${kw}" -gt 0 ] && pass "I2 R kbd: the R0573 keyboard image holds ${kw} usbh_kbd_ symbols (as at B)" || fail "I2 R kbd holds no keyboard symbol"
    else [ "${kw}" -eq 0 ] && pass "I2 R ${c}: no usbh_kbd_ or usb_kbd symbol" || fail "I2 R ${c}: ${kw} keyboard symbols"; fi
done
if [ -n "${CAND}" ]; then
    offs=(); for c in ${CFGS}; do [ "${c}" = boot ] && continue; [ "${c}" = kbd ] && continue; offs+=(--off "${OUT}/R/${c}/aminds_rpi4_boot.elf"); done   # the bootstrap default has no Kickstart input path: no kbd_input_poll
    RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${HERE}/../../../R0573_USB_Keyboard/tests/host/check_kbd_drain.sh" "${offs[@]}" "${CAND}" > "${OUT}/R/drain.out" 2>&1; rc=$?
    if [ "${rc}" -eq 0 ]; then pass "I2 check_kbd_drain.sh, the five Kickstart R ELFs as OFF references (the bootstrap default has no kbd_input_poll) against the candidate $(sha256sum "${CAND}" | cut -c1-16)...: $(grep -c '\[PASS\]' "${OUT}/R/drain.out") PASS (in each OFF ELF kbd_input_poll holds uart0_getc_nb and no wire form)"
    else fail "I2 check_kbd_drain.sh exit ${rc}: $(grep '\[FAIL\]' "${OUT}/R/drain.out" | head -3 | tr '\n' ' ')"; fi
    sed 's/^/      /' "${OUT}/R/drain.out"
else info "I2 no candidate ELF given: the drain rows (check_kbd_drain.sh) are not run here"; fi
if [ "$(cat "${OUT}/R/frozen_view.rc" 2>/dev/null)" = 0 ]; then pass "I3 the frozen view: $(tail -1 "${OUT}/R/frozen_view.out")"; else fail "I3 the frozen view: $(grep -E '^(FAIL|ABSENT)' "${OUT}/R/frozen_view.out" | head -3 | tr '\n' ' ') $(tail -1 "${OUT}/R/frozen_view.out")"; fi
sed 's/^/      /' "${OUT}/R/frozen_view.out"
[ "${FAIL}" -eq 0 ] && echo "R0574 IDENTITY (OFF = today): PASS" || echo "R0574 IDENTITY: FAIL"
exit "${FAIL}"
