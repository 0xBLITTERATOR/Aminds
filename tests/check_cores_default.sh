#!/usr/bin/env bash
#
# check_cores_default.sh - R0543 (ADR-0082 D1, D2, D10, D11, RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in
# blocco."; releases/R0543_Cores_Default_Flip/specs/cores_default_flip.md 2.5 and 4): THE COMPUTED DEFAULT OF AMINDS_SMP_CORES.
#   CD1 the hunk: src/hal/rpi4/CMakeLists.txt differs from its pre-R0543 blob (9aa01d47...) by R0543's pinned declared patch and nothing else; the
#       hunk is the block of SPEC 2.1 with its fourteen terms in that order, the variable OFF before the if, the option taking ${_aminds_cores_default},
#       Francesco's real date and words in the comment (a placeholder fails)
#   CD2 the matrix: the 32 configurations of SPEC 2.3 configured (never built) in scratch directories outside every work tree, each with its expected
#       rc, `R0542 cores:` token and, for the seven refusals, the message; and the stale-directory row (first configure without the ROM stays OFF)
#   CD3 the built part: a Kickstart configure with no cores option, built once: the cache holds AMINDS_SMP_CORES:BOOL=ON, kernel8.img holds
#       " smp-cores=on" and none of " cores-k=on", " cores-fw=on", "board-hash=on"; the same tree with -DAMINDS_SMP_CORES=OFF holds none of them
#   CD4 main.c's two _Static_asserts (5060736u and 1486112u, R0586: was 1486096u; R0565: was 1486080u; R0563 A3: was 1486096u; R0563 A2: was 1486048u; R0559: was 1486032u) and tools/check_rpi4_boot_image.sh's use of them (1486080 in the bound)
#   CD5 the registration of this check, of default_identity.sh and of the runners in the root CMakeLists.txt (add_test and verify)
#   CD6 tools/check_rpi4_boot_image.sh on the two CD3 ELFs (both pass) and on three doctored `nm` cases (all FAIL, as they must)
#   CD7 the closed-world rule: every AMINDS_* configuration input of src/hal/rpi4/CMakeLists.txt is one of the fourteen terms of the condition (read from
#       the condition itself) or in the named exemption list below, each with its reason; no stale exemption
# [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.5, D16.2, Amends row 9 and SPEC 12.3: CD1 takes R0546's
#   pinned declared patch (the fourth layer, releases/R0546_Flip_Core/tests/host/declared/) off first, then R0543's, and the condition has FIFTEEN terms,
#   the fifteenth NOT AMINDS_FLIP_CAL (D8.5: the calibration image is a deny term of the cores default); CD2 also requires `R0546 flip: OFF` on every
#   row that configures (the flip core's default is OFF through Gate 3, D8.4) and gains the flip-core rows (the M and calibration recipes ON, the
#   refusals (14)-(20) and Gate 3 part A's placeholder - in part B (B2) the F recipe -, and -DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_PROBE=ON); CD7 exempts AMINDS_FLIP_CORE and
#   AMINDS_FLIP_CUT ("dependent option: it cannot turn the cores default on"). The text above is kept.]
# [Amended by R0546 Gate 4 finding B1-HANG, option A (Francesco, 2026-10-16, "1", the first option of section 8): the diagnostic kernels' research-only
#   input AMINDS_FLIP_DIAG is the SIXTEENTH deny term (a diagnostic kernel is never the shipped configuration), so CD1 reads sixteen terms and CD7
#   finds it among them; R0546's declared patch is re-cut with it and its pin moved (tests/r0542_frozen_view.py). The text above is kept.]
# [Amended by R0546 Gate 4 finding B1-HANG, the layout lottery (Francesco, 2026-10-18, "ok test con più disposizioni"; releases/R0546_Flip_Core/docs/
#   gate4_lottery.md): the lottery kernels' input AMINDS_FLIP_LOT is the SEVENTEENTH deny term (a lottery kernel is never the shipped configuration),
#   so CD1 reads seventeen terms and CD7 finds it among them; R0546's declared patch is re-cut with it and its pin moved. The text above is kept.]
# [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.2; its note of 2026-10-31): AMINDS_FLIP_DIAG and AMINDS_FLIP_LOT are removed with their
#   code, so the sixteenth and seventeenth terms go and CD1 reads FIFTEEN terms again; R0546's declared patch is re-cut and its pin moved. The text
#   above is kept.]
# [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.2, D16.3; sitting (b2) read row 10, PASS, 2026-10-31): AMINDS_FLIP_CORE defaults to ON iff
#   the cores default is ON, the effective AMINDS_SMP_CORES is ON and AMINDS_FLIP_CAL is OFF, and AMINDS_FLIP_CUT to ON iff that default is ON and the
#   core is. CD2: the shipped configuration's spellings (ks, ks-explicit-ON, vsyncprobe-off-vsyncalign-off, bench-recipe-F, lineprofile-ignored)
#   and C-explicit now expect ON+FCUT ('R0546 flip: ON, cut: ON, cal: OFF'); two rows type -DAMINDS_FLIP_CORE=OFF and expect the cores ON with the
#   flip OFF (the pre-flip image C, D16.3's rule "a recipe that means image C types -DAMINDS_FLIP_CORE=OFF"); flip-r17-cutnocore types
#   -DAMINDS_FLIP_CORE=OFF (with the ROM alone the core is now ON, so refusal (17) needs the core typed off); every other row is unchanged and still
#   reads 'R0546 flip: OFF' (H, W, K, the bench variants, -DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_PROBE=ON). CD3: the built default also holds the
#   configure line 'R0546 flip: ON, cut: ON', the cache AMINDS_FLIP_CORE:BOOL=ON and the banner tokens ' flip-core=on' ' flip-cut=on' (the third
#   witness, ADR-0084 D8.3); the -DAMINDS_SMP_CORES=OFF build holds neither. The text above is kept.]
# Environment: CD_ROOT (the tree to check; default this repository), CD_RULES="CD1 CD7" (a subset; default all), CD_SKIP_RUN=build (CD3 and CD6 are
#   skipped, for the mutation runner, which supplies the ELFs it needs another way), CD_TMP (scratch parent), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN.
# Usage: bash tests/check_cores_default.sh [--selftest]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${CD_ROOT:-${HERE}/..}" && pwd)"
RULES="${CD_RULES:-CD1 CD2 CD3 CD4 CD5 CD6 CD7}"
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. Every configure types -DAMINDS_KICKSTART_ROM=ON; the ROM variable and the "required and not present" preconditions of CD2 and CD3 are deleted: no configure needs the file.]
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
CML="${ROOT}/src/hal/rpi4/CMakeLists.txt"
PRE_BLOB=9aa01d47f369f50dc898ac651914a08f1e30cb16        # git rev-parse 6c5b1c34:src/hal/rpi4/CMakeLists.txt = the file before R0543 (and R0542's frozen text)
FAIL=0
run() { case " ${RULES} " in *" $1 "*) return 0;; *) return 1;; esac; }
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
X="$(mktemp -d "${CD_TMP:-${TMPDIR:-/tmp}}/r0543_cd.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the work tree"; exit 2;; esac
echo "=== R0543 check_cores_default.sh: the computed default of AMINDS_SMP_CORES (ADR-0082 D1, D2, D10, D11) ==="

# ---------------------------------------------------------------- CD1
if run CD1; then
python3 -I -B - "${ROOT}" "${PRE_BLOB}" > "${X}/cd1.out" 2>&1 <<'PY'
import sys, os, re, hashlib, subprocess, tempfile
root, pre = sys.argv[1], sys.argv[2]
bad = []
p = os.path.join(root, "src/hal/rpi4/CMakeLists.txt")
txt = open(p, encoding="utf-8").read()
TERMS = ["AMINDS_SMP", "AMINDS_KICKSTART_ROM", 'AMINDS_LAYOUT STREQUAL "default"', "NOT AMINDS_SMP_BARRIER", "NOT AMINDS_SMP_FAULT_TEST",
         "NOT AMINDS_SUBSTRATE_PROBE", "NOT AMINDS_ENGINE_PROFILE", "NOT AMINDS_VSYNC_ALIGN", "NOT AMINDS_BOARD_HASH", "NOT AMINDS_CORES_K",
         "NOT AMINDS_CORES_FORCE_WAIT", "NOT AMINDS_NO_MUSIC", "NOT AMINDS_BRINGUP_STAGES", "NOT AMINDS_VSYNC_PROBE",
         "NOT AMINDS_FLIP_CAL"]   # [Amended by ADR-0084 (R0546), D8.5: the fifteenth term] [R0546 Gate 5: the sixteenth and seventeenth terms
                                  #  (NOT AMINDS_FLIP_DIAG, NOT AMINDS_FLIP_LOT, 2026-10-16 and 2026-10-18) removed with their options at the freeze]
# [Amended by ADR-0084 (R0546), D16.2: the fourth layer - R0546's pinned declared patch, the only file of its directory, comes off the file first,
#  zero fuzz; what CD1 reads below is the file before R0546, which R0543's patch must take to exactly the pre-R0543 blob]
# [Amended by ADR-0085 (R0555), RATIFIED by Francesco 2026-11-09 ("R0555: Q1 a, ..."), D8.2: a sixth layer - R0555's pinned declared patch
#  (the AMINDS_CORES_K_ALLP option) comes off first, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0555_DECLARED]
# [Amended by ADR-0085 A3 (R0558), RATIFIED by Francesco 2026-11-14 ("R0558: L1 c0, L2 5, A3 a"): a seventh layer - R0558's pinned declared patch (the AMINDS_CORES_K_PROBE option) comes off
#  first of all, before R0555's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0558_DECLARED]
# [Amended by ADR-0085 A4 (R0562), RATIFIED by Francesco 2026-11-15 ("R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"): an eighth layer - the core-0 probe's pinned declared patch (the AMINDS_CORE0_PROBE option) comes off first of all, before R0558's, zero fuzz,
#  its pin read from tests/r0542_frozen_view.py's R0562_DECLARED]
# [Amended by ADR-0086 and its Amendment A1 (R0564), RATIFIED by Francesco 2026-11-17 and 2026-11-18 ("a: ratifico (Recommended)"): a ninth layer - the Disk Menu's pinned declared patch
#  (the AMINDS_DISK_MENU option, its refusals, banner token, define and sources) comes off first of all, before R0562's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0564_DECLARED]
# [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); spec 10.2: a tenth layer - the USB board probe's
#  pinned declared patch (the AMINDS_USB_PROBE option, its banner token, its refusals R0567-1..5, its define and its sources) comes off first of all,
#  before R0564's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0567_DECLARED. TERMS unchanged: the probe image keeps the cores and the
#  flip core.]
# [Amended by ADR-0090 A3 and ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); spec usb_keyboard.md KB-3, KB-12.7: a seventeenth layer, the first to come off - R0573's
#  pinned declared patch (the AMINDS_USB_KBD option, the refusal R0573-1, the lifted R0568-6 condition, the banner token, the definition and the keyboard sources) comes off first of all, before
#  R0572's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0573_DECLARED (cut by releases/R0573_USB_Keyboard/tests/host/recut_declared_r0573.sh). TERMS unchanged: the keyboard
#  image is the USB-host image plus the keyboard; AMINDS_USB_KBD is not a term of the cores default (CD7 exempts it).]
# [Amended by ADR-0090 A4 and ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); spec usb_mouse_joystick.md MJ-3, MJ-11.1; a DATED NOTE of R0574's Gate 3, 2026-11-29 (MJ-11.1 had
#  said no patch): an eighteenth layer, the first to come off - R0574's pinned declared patch (the AMINDS_USB_PTR option, the refusal R0574-1, the banner token, the definition, the pointing sources and flags)
#  comes off first of all, before R0573's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0574_DECLARED (cut by releases/R0574_USB_Mouse_Joystick/tests/host/recut_declared_r0574.sh). TERMS unchanged:
#  the pointing image is the keyboard image plus the mouse and the joystick; AMINDS_USB_PTR is not a term of the cores default (CD7 exempts it).]
# [Amended by ADR-0090 A5 and ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); spec usb_other_pads.md OP-3; AMENDED BY NAME at R0576's Gate 3, 2026-12-01: a nineteenth layer, the
#  first to come off - R0576's pinned declared patch (the AMINDS_USB_PAD option, the refusal R0576-1, the banner token, the definition, the selection's source and the walk's flags) comes off first of all, before
#  R0574's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0576_DECLARED (cut by releases/R0576_USB_Other_Pads/tests/host/recut_declared_r0576.sh). TERMS unchanged: the pad image is the pointing image
#  plus every standard joystick; AMINDS_USB_PAD is not a term of the cores default (CD7 exempts it).]
# [Amended by ADR-0090 A6, ADR-0091 A2 and ADR-0086 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); spec usb_default_switch.md section 7 item 1; AMENDED BY NAME at R0577's Gate 3, 2026-12-01: a
#  twentieth layer, the first to come off - R0577's pinned declared patch of the board CMakeLists (the computed defaults of the four USB options, the drives' deny term NOT AMINDS_USB_HOST and refusal R0572-1
#  gone, R0568-2 and R0568-4 widened) comes off first of all, before R0576's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0577_DECLARED (cut by
#  releases/R0577_USB_Default_Switch/tests/host/recut_declared_r0577.sh). TERMS unchanged: the cores default does not read the USB options; S, their own default, has its own closed world (R0577's T-DEFAULT, S-CW).]
# [Amended by ADR-0090 A7, ADR-0093 A3 and ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); spec usb_two_players.txt revision 4, TP-3.8 (b); AMENDED BY NAME at R0578's Gate 3,
#  2026-12-03: a twenty-first layer, the first to come off - R0578's pinned declared patch of the board CMakeLists (the option AMINDS_USB_PAD2, its computed default, the refusal R0578-1, the macro on every unit, the
#  banner token) comes off first of all, before R0577's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0578_DECLARED (cut by releases/R0578_USB_Two_Players/tests/host/recut_declared_r0578.sh). TERMS
#  unchanged: the cores default does not read AMINDS_USB_PAD2 (CD7 exempts it).]
# [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B); AMENDED BY NAME at R0583's Gate 3, 2026-12-08 (found by R0583's development pass over the
#  verify recipe): a twenty-fifth layer, the first to come off - R0583's pinned declared patch of the board CMakeLists (the option AMINDS_SIMD_NEON computed from AMINDS_SMP, its refusal, the two .S
#  sources, the definition, the banner token, --expect-simd) comes off first of all, before R0578's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0583_DECLARED (cut by
#  releases/R0583_NEON_Paths/tests/host/recut_declared_r0583.sh). TERMS unchanged: the cores default does not read AMINDS_SIMD_NEON (CD7 exempts it).]
# [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0589's Gate 3, 2026-12-14: a twenty-eighth layer, the first to come off -
#  R0589's pinned declared patch of the board CMakeLists (the option AMINDS_UNPACED, its banner token, its one closed-world refusal, AM_CORES_UNPACED, the witness line) comes off first of all,
#  before R0583's (R0586's and R0587's layers have no CMakeLists entry), zero fuzz, its pin read from tests/r0542_frozen_view.py's R0589_DECLARED (cut by
#  releases/R0589_Unpaced_Capacity/tests/host/recut_declared_r0589.sh). TERMS unchanged: the cores default does not read AMINDS_UNPACED (CD7 exempts it).]
# [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); spec kickstart_from_sd.txt revision 2, KS-5A; AMENDED BY NAME at R0592's Gate 3, 2026-12-15: a twenty-ninth layer,
#  the first to come off - R0592's pinned declared patch of the board CMakeLists (the embedding mechanism replaced by the boolean option, the engine-profile refusal kept, the nine messages, the card's sources) comes
#  off first of all, before R0589's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0592_DECLARED (cut by releases/R0592_Kickstart_From_SD/tests/host/recut_declared_r0592.sh). TERMS unchanged:
#  the cores default reads AMINDS_KICKSTART_ROM as a boolean, as it did as a path (its truthiness was the condition).]
pf92 = os.path.join(root, "releases/R0592_Kickstart_From_SD/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod92 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m92 = re.search(r'R0592_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod92)
if not os.path.exists(pf92) or not m92 or m92.group(1) != hashlib.sha256(open(pf92, "rb").read()).hexdigest():
    bad.append("R0592's declared patch is missing or differs from R0592_DECLARED's pin")
else:
    t92 = tempfile.mkdtemp(prefix="cd1r0592.")
    p92 = os.path.join(t92, "pre_r0592")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p92, p, pf92], capture_output=True).returncode != 0:
        bad.append("R0592's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p92
pf89 = os.path.join(root, "releases/R0589_Unpaced_Capacity/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod89 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m89 = re.search(r'R0589_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod89)
if not os.path.exists(pf89) or not m89 or m89.group(1) != hashlib.sha256(open(pf89, "rb").read()).hexdigest():
    bad.append("R0589's declared patch is missing or differs from R0589_DECLARED's pin")
else:
    t89 = tempfile.mkdtemp(prefix="cd1r0589.")
    p89 = os.path.join(t89, "pre_r0589")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p89, p, pf89], capture_output=True).returncode != 0:
        bad.append("R0589's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p89
pf83 = os.path.join(root, "releases/R0583_NEON_Paths/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod83 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m83 = re.search(r'R0583_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod83)
if not os.path.exists(pf83) or not m83 or m83.group(1) != hashlib.sha256(open(pf83, "rb").read()).hexdigest():
    bad.append("R0583's declared patch is missing or differs from R0583_DECLARED's pin")
else:
    t83 = tempfile.mkdtemp(prefix="cd1r0583.")
    p83 = os.path.join(t83, "pre_r0583")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p83, p, pf83], capture_output=True).returncode != 0:
        bad.append("R0583's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p83
pf78 = os.path.join(root, "releases/R0578_USB_Two_Players/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod78 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m78 = re.search(r'R0578_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod78)
if not os.path.exists(pf78) or not m78 or m78.group(1) != hashlib.sha256(open(pf78, "rb").read()).hexdigest():
    bad.append("R0578's declared patch is missing or differs from R0578_DECLARED's pin")
else:
    t78 = tempfile.mkdtemp(prefix="cd1r0578.")
    p78 = os.path.join(t78, "pre_r0578")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p78, p, pf78], capture_output=True).returncode != 0:
        bad.append("R0578's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p78
pf77 = os.path.join(root, "releases/R0577_USB_Default_Switch/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod77 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m77 = re.search(r'R0577_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod77)
if not os.path.exists(pf77) or not m77 or m77.group(1) != hashlib.sha256(open(pf77, "rb").read()).hexdigest():
    bad.append("R0577's declared patch is missing or differs from R0577_DECLARED's pin")
else:
    t77 = tempfile.mkdtemp(prefix="cd1r0577.")
    p77 = os.path.join(t77, "pre_r0577")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p77, p, pf77], capture_output=True).returncode != 0:
        bad.append("R0577's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p77
pf76 = os.path.join(root, "releases/R0576_USB_Other_Pads/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod76 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m76 = re.search(r'R0576_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod76)
if not os.path.exists(pf76) or not m76 or m76.group(1) != hashlib.sha256(open(pf76, "rb").read()).hexdigest():
    bad.append("R0576's declared patch is missing or differs from R0576_DECLARED's pin")
else:
    t76 = tempfile.mkdtemp(prefix="cd1r0576.")
    p76 = os.path.join(t76, "pre_r0576")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p76, p, pf76], capture_output=True).returncode != 0:
        bad.append("R0576's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p76
pf74 = os.path.join(root, "releases/R0574_USB_Mouse_Joystick/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod74 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m74 = re.search(r'R0574_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod74)
if not os.path.exists(pf74) or not m74 or m74.group(1) != hashlib.sha256(open(pf74, "rb").read()).hexdigest():
    bad.append("R0574's declared patch is missing or differs from R0574_DECLARED's pin")
else:
    t74 = tempfile.mkdtemp(prefix="cd1r0574.")
    p74 = os.path.join(t74, "pre_r0574")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p74, p, pf74], capture_output=True).returncode != 0:
        bad.append("R0574's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p74
pf73 = os.path.join(root, "releases/R0573_USB_Keyboard/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod73 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m73 = re.search(r'R0573_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod73)
if not os.path.exists(pf73) or not m73 or m73.group(1) != hashlib.sha256(open(pf73, "rb").read()).hexdigest():
    bad.append("R0573's declared patch is missing or differs from R0573_DECLARED's pin")
else:
    t73 = tempfile.mkdtemp(prefix="cd1r0573.")
    p73 = os.path.join(t73, "pre_r0573")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p73, p, pf73], capture_output=True).returncode != 0:
        bad.append("R0573's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p73
# [Amended by ADR-0086 A3 and ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); spec 13.2: a sixteenth layer, the first to come off - R0572's
#  pinned declared patch (the computed default of AMINDS_EXT_DRIVES above the freeze of `_img_cfg`, its banner token, the lifted refusal R0571-1, the new refusal R0572-1) comes off
#  first of all, before R0568's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0572_DECLARED. TERMS unchanged: AMINDS_EXT_DRIVES is not a term of the cores default
#  (CD7 exempts it); its own default is T-DEFAULT's (releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh).]
pf72 = os.path.join(root, "releases/R0572_External_Drives_Menu/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod72 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m72 = re.search(r'R0572_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod72)
if not os.path.exists(pf72) or not m72 or m72.group(1) != hashlib.sha256(open(pf72, "rb").read()).hexdigest():
    bad.append("R0572's declared patch is missing or differs from R0572_DECLARED's pin")
else:
    t72 = tempfile.mkdtemp(prefix="cd1r0572.")
    p72 = os.path.join(t72, "pre_r0572")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p72, p, pf72], capture_output=True).returncode != 0:
        bad.append("R0572's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p72
# [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); spec revision 5, 10.2: a fifteenth layer, the first to come off (R0568 integrated after R0570 and R0571, ADR-0092 D13.3) - the USB
#  host's pinned declared patch (the AMINDS_USB_HOST option, its banner token, its refusals R0568-1..6, its define and its sources) comes off first of
#  all, before R0571's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0568_DECLARED. TERMS unchanged: the USB-host image keeps the cores
#  and the flip core.]
pf68 = os.path.join(root, "releases/R0568_USB_Enumeration/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod68 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m68 = re.search(r'R0568_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod68)
if not os.path.exists(pf68) or not m68 or m68.group(1) != hashlib.sha256(open(pf68, "rb").read()).hexdigest():
    bad.append("R0568's declared patch is missing or differs from R0568_DECLARED's pin")
else:
    t68 = tempfile.mkdtemp(prefix="cd1r0568.")
    p68 = os.path.join(t68, "pre_r0568")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p68, p, pf68], capture_output=True).returncode != 0:
        bad.append("R0568's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p68
# [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"); spec 1.3: an eleventh layer - R0570's
#  pinned declared patch (the AMINDS_EXT_DRIVES option and its definition block, OFF by default) comes off first of all, before R0567's, zero
#  fuzz, its pin read from tests/r0542_frozen_view.py's R0570_DECLARED. TERMS unchanged: the option is not a term of the cores default (CD7
#  exempts it).]
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 1.2-1.3: a twelfth layer - R0571's
#  pinned declared patch (the refusal of AMINDS_EXT_DRIVES with AMINDS_DISK_MENU, the parser's source under the option) comes off first of all,
#  before R0570's, zero fuzz, its pin read from tests/r0542_frozen_view.py's R0571_DECLARED. TERMS unchanged.]
pf71 = os.path.join(root, "releases/R0571_External_Drives_Board/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod71 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m71 = re.search(r'R0571_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod71)
if not os.path.exists(pf71) or not m71 or m71.group(1) != hashlib.sha256(open(pf71, "rb").read()).hexdigest():
    bad.append("R0571's declared patch is missing or differs from R0571_DECLARED's pin")
else:
    t71 = tempfile.mkdtemp(prefix="cd1r0571.")
    p71 = os.path.join(t71, "pre_r0571")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p71, p, pf71], capture_output=True).returncode != 0:
        bad.append("R0571's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p71
pf70 = os.path.join(root, "releases/R0570_External_Drives_Profile/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod70 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m70 = re.search(r'R0570_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod70)
if not os.path.exists(pf70) or not m70 or m70.group(1) != hashlib.sha256(open(pf70, "rb").read()).hexdigest():
    bad.append("R0570's declared patch is missing or differs from R0570_DECLARED's pin")
else:
    t70 = tempfile.mkdtemp(prefix="cd1r0570.")
    p70 = os.path.join(t70, "pre_r0570")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p70, p, pf70], capture_output=True).returncode != 0:
        bad.append("R0570's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p70
pf67 = os.path.join(root, "releases/R0567_USB_Board_Probe/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod67 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m67 = re.search(r'R0567_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod67)
if not os.path.exists(pf67) or not m67 or m67.group(1) != hashlib.sha256(open(pf67, "rb").read()).hexdigest():
    bad.append("R0567's declared patch is missing or differs from R0567_DECLARED's pin")
else:
    t67 = tempfile.mkdtemp(prefix="cd1r0567.")
    p67 = os.path.join(t67, "pre_r0567")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p67, p, pf67], capture_output=True).returncode != 0:
        bad.append("R0567's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p67
pf64 = os.path.join(root, "releases/R0564_Disk_Menu/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod64 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m64 = re.search(r'R0564_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod64)
if not os.path.exists(pf64) or not m64 or m64.group(1) != hashlib.sha256(open(pf64, "rb").read()).hexdigest():
    bad.append("R0564's declared patch is missing or differs from R0564_DECLARED's pin")
else:
    t64 = tempfile.mkdtemp(prefix="cd1r0564.")
    p64 = os.path.join(t64, "pre_r0564")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p64, p, pf64], capture_output=True).returncode != 0:
        bad.append("R0564's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p64
pf62 = os.path.join(root, "releases/R0562_Core0_HAL/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod62 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m62 = re.search(r'R0562_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod62)
if not os.path.exists(pf62) or not m62 or m62.group(1) != hashlib.sha256(open(pf62, "rb").read()).hexdigest():
    bad.append("R0562's declared patch is missing or differs from R0562_DECLARED's pin")
else:
    t62 = tempfile.mkdtemp(prefix="cd1r0562.")
    p62 = os.path.join(t62, "pre_r0562")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p62, p, pf62], capture_output=True).returncode != 0:
        bad.append("R0562's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p62
pf58 = os.path.join(root, "releases/R0558_Spooky_Core0/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod58 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m58 = re.search(r'R0558_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod58)
if not os.path.exists(pf58) or not m58 or m58.group(1) != hashlib.sha256(open(pf58, "rb").read()).hexdigest():
    bad.append("R0558's declared patch is missing or differs from R0558_DECLARED's pin")
else:
    t58 = tempfile.mkdtemp(prefix="cd1r0558.")
    p58 = os.path.join(t58, "pre_r0558")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p58, p, pf58], capture_output=True).returncode != 0:
        bad.append("R0558's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p58
p0 = p
pf55 = os.path.join(root, "releases/R0555_Spooky_Real_Time/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch")
mod55 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
m55 = re.search(r'R0555_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod55)
if not os.path.exists(pf55) or not m55 or m55.group(1) != hashlib.sha256(open(pf55, "rb").read()).hexdigest():
    bad.append("R0555's declared patch is missing or differs from R0555_DECLARED's pin")
else:
    t55 = tempfile.mkdtemp(prefix="cd1r0555.")
    p55 = os.path.join(t55, "pre_r0555")
    if subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p55, p, pf55], capture_output=True).returncode != 0:
        bad.append("R0555's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
    else:
        p = p55
d46 = os.path.join(root, "releases/R0546_Flip_Core/tests/host/declared")
f46 = sorted(os.listdir(d46)) if os.path.isdir(d46) else []
p_cur = p
if f46 != ["src__hal__rpi4__CMakeLists.txt.patch"]:
    bad.append("R0546's declared directory holds %r, want exactly src__hal__rpi4__CMakeLists.txt.patch" % f46)
else:
    pf46 = os.path.join(d46, f46[0]); sha46 = hashlib.sha256(open(pf46, "rb").read()).hexdigest()
    mod46 = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
    m46 = re.search(r'R0546_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod46)
    if not m46 or m46.group(1) != sha46:
        bad.append("R0546_DECLARED's pin in tests/r0542_frozen_view.py is %s, the patch is %s" % (m46.group(1)[:16] if m46 else None, sha46[:16]))
    t46 = tempfile.mkdtemp(prefix="cd1r0546.")
    p_cur = os.path.join(t46, "pre_r0546")
    r46 = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", p_cur, p, pf46], capture_output=True)
    if r46.returncode != 0:
        bad.append("R0546's declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
        p_cur = p
# (a) the patch: pinned, the only file of its directory, reverse-applying with zero fuzz to exactly the pre-R0543 blob
d = os.path.join(root, "releases/R0543_Cores_Default_Flip/tests/host/declared")
files = sorted(os.listdir(d)) if os.path.isdir(d) else []
if files != ["src__hal__rpi4__CMakeLists.txt.patch"]:
    bad.append("the declared directory holds %r, want exactly src__hal__rpi4__CMakeLists.txt.patch" % files)
else:
    pf = os.path.join(d, files[0]); sha = hashlib.sha256(open(pf, "rb").read()).hexdigest()
    mod = open(os.path.join(root, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
    m = re.search(r'R0543_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*"([0-9a-f]{64})"', mod)
    if not m or m.group(1) != sha:
        bad.append("R0543_DECLARED's pin in tests/r0542_frozen_view.py is %s, the patch is %s" % (m.group(1)[:16] if m else None, sha[:16]))
    t = tempfile.mkdtemp(prefix="cd1.")
    try:
        out = os.path.join(t, "out")
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, p_cur, pf], capture_output=True)   # [R0546: p_cur, the file before R0546]
        if r.returncode != 0:
            bad.append("the declared patch does not reverse-apply (patch -R -F 0) to src/hal/rpi4/CMakeLists.txt")
        else:
            blob = subprocess.run(["git", "hash-object", out], capture_output=True, text=True).stdout.strip()
            if blob != pre:
                bad.append("the file with the declared patch off is blob %s, want %s (the pre-R0543 file): the file differs from it by more than the hunk" % (blob[:8], pre[:8]))
    finally:
        subprocess.run(["rm", "-rf", t])
# (b) the hunk's text
m = re.search(r'^set\(_aminds_cores_default OFF\)\nif\((.*?)\)\n    set\(_aminds_cores_default ON\)\nendif\(\)\noption\(AMINDS_SMP_CORES "([^"]*)" \$\{_aminds_cores_default\}\)\n', txt, re.S | re.M)
if not m:
    bad.append("the block 'set(_aminds_cores_default OFF) / if(...) / set(... ON) / endif() / option(AMINDS_SMP_CORES \"...\" ${_aminds_cores_default})' is not in the file")
else:
    cond = re.sub(r"\s+", " ", m.group(1)).strip()
    want = " AND ".join(TERMS)
    if cond != want:
        got = [x.strip() for x in cond.split(" AND ")]
        bad.append("the condition's terms are not the %d in order: missing %s, extra %s" % (len(TERMS), [t for t in TERMS if t not in got], [t for t in got if t not in TERMS]) if sorted(got) != sorted(TERMS) else "the condition's terms are the %d but not in the declared order" % len(TERMS))
    if txt.count("set(_aminds_cores_default") != 2: bad.append("set(_aminds_cores_default ...) occurs %d time(s), want 2 (OFF before the if, ON inside it)" % txt.count("set(_aminds_cores_default"))
    if txt.count("option(AMINDS_SMP_CORES ") != 1: bad.append("option(AMINDS_SMP_CORES ...) occurs %d time(s), want 1" % txt.count("option(AMINDS_SMP_CORES "))
    pre_ctx = txt[:m.start()]
    cm = pre_ctx.rstrip("\n").split("\n")[-4:]
    ctext = "\n".join(cm)
    for need in ("2026-10-13", "S5 sì in blocco", "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig", "ADR-0082", "RATIFIED by Francesco"):
        if need not in ctext: bad.append("the comment above the hunk does not hold %r (Francesco's real date and words)" % need)
    for ph in ("<date>", "<his words>", "TBD", "XXX"):
        if ph in txt[max(0, m.start() - 1500):m.end()]: bad.append("a placeholder %r is left in the hunk's comment" % ph)
if bad:
    print("FAIL\t" + "; ".join(bad))
else:
    print("OK\tthe file is the pre-R0543 blob (%s) plus R0543's and R0546's pinned declared patches and nothing else; the hunk holds the %d terms in order, the variable OFF before the if, the option on ${_aminds_cores_default}, and Francesco's date and words in the comment" % (pre[:8], len(TERMS)))
PY
R="$(head -1 "${X}/cd1.out")"; if [ "${R%%$'\t'*}" = OK ]; then rule CD1 ok "${R#*$'\t'}"; else rule CD1 bad "${R#*$'\t'}"; fi
fi

# ---------------------------------------------------------------- CD2
cfg_one() {   # cfg_one <args...> -> RC, OUT (whitespace-collapsed), TOK
    rm -rf "${X}/b"
    cmake -B "${X}/b" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0543-cd "$@" > "${X}/out" 2>&1
    RC=$?; OUT=$(tr -s ' \n\t' '   ' < "${X}/out"); TOK=$(grep -o 'R0542 cores: [A-Z]*' "${X}/out" | head -1)
    FTOK=$(grep -o 'R0546 flip: [A-Z]*' "${X}/out" | head -1)   # [Amended by ADR-0084 (R0546), D8.4: the flip core's configure line]
    FLINE=$(grep -o 'R0546 flip: [A-Z]*, cut: [A-Z]*, cal: [A-Z]*' "${X}/out" | head -1)   # [R0546 Gate 5: the whole line, for ON+FCUT]
}
if run CD2; then
    R="-DAMINDS_KICKSTART_ROM=ON"; N=0; BADN=0; BADL=""
    R0535H="R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused"
    # label | expect (ON, OFF or REFUSED:<message>) | arguments
    while IFS='|' read -r lab exp args; do
        [ -n "${lab}" ] || continue
        if [ -n "${CD2_ONLY:-}" ]; then case " ${CD2_ONLY} " in *" ${lab} "*) ;; *) continue;; esac; fi
        N=$((N + 1))
        # shellcheck disable=SC2086
        cfg_one ${args}
        case "${exp}" in
            REFUSED:*) msg="${exp#REFUSED:}"; if [ "${RC}" -ne 0 ] && printf '%s' "${OUT}" | grep -qF -- "${msg}" && [ -z "${TOK}" ]; then :; else BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; want refusal '${msg:0:40}')"; fi;;
            ON|OFF) if [ "${RC}" -eq 0 ] && [ "${TOK}" = "R0542 cores: ${exp}" ] && [ "${FTOK}" = "R0546 flip: OFF" ]; then :; else BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; '${TOK}', '${FTOK}', want ${exp} and flip OFF)"; fi;;   # [R0546: and flip OFF, D8.4]
            ON+FCUT) if [ "${RC}" -eq 0 ] && [ "${TOK}" = "R0542 cores: ON" ] && [ "${FLINE}" = "R0546 flip: ON, cut: ON, cal: OFF" ]; then :; else BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; '${TOK}', '${FLINE}', want ON+FCUT)"; fi;;   # [R0546 Gate 5: the shipped image, D8.5]
            ON+FON|OFF+FON) if [ "${RC}" -eq 0 ] && [ "${TOK}" = "R0542 cores: ${exp%+FON}" ] && [ "${FTOK}" = "R0546 flip: ON" ]; then :; else BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; '${TOK}', '${FTOK}', want ${exp})"; fi;;   # [R0546: a flip-core recipe]
        esac
    done <<TABLE
plain|OFF|
ks|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON
ks-explicit-ON|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON
ks-explicit-OFF|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=OFF
hash-SMPOFF|OFF|-DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=ON
hash-default|REFUSED:${R0535H}|-DAMINDS_BOARD_HASH=ON -DAMINDS_KICKSTART_ROM=ON
probe-SMPOFF|OFF|-DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON
probe-default|REFUSED:R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused|-DAMINDS_SUBSTRATE_PROBE=ON
off-plain|OFF|-DAMINDS_SMP=OFF
off-ks|OFF|-DAMINDS_SMP=OFF -DAMINDS_KICKSTART_ROM=ON
k-bar|OFF|-DAMINDS_SMP_BARRIER=ON -DAMINDS_KICKSTART_ROM=ON
k-fault|OFF|-DAMINDS_SMP_FAULT_TEST=ON -DAMINDS_KICKSTART_ROM=ON
engprof|OFF|-DAMINDS_ENGINE_PROFILE=ON
engprof-ks|REFUSED:REFUSED - AMINDS_ENGINE_PROFILE is ON|-DAMINDS_ENGINE_PROFILE=ON -DAMINDS_KICKSTART_ROM=ON
layout-pin|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_LAYOUT=pin
layout-align64|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_LAYOUT=align64
vsync-align|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_ALIGN=ON
nomusic|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_NO_MUSIC=ON
bringup|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BRINGUP_STAGES=ON
vsyncprobe-on|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_PROBE=ON
vsyncprobe-off-vsyncalign-off|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
bench-recipe-S|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=OFF -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
bench-recipe-F|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
lineprofile-ignored|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_LINE_PROFILE=ON
H|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
C-explicit|ON+FCUT|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON
K|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
Kprobe|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON
Kprobe-noallp|REFUSED:R0558: AMINDS_CORES_K_PROBE=ON needs AMINDS_CORES_K_ALLP=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_PROBE=ON
K-nocores-flag|REFUSED:R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORES_K=ON
K-cores-off|REFUSED:R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=OFF -DAMINDS_CORES_K=ON
W|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON
W-nocores-flag|REFUSED:${R0535H}|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON
smpoff-cores-on|REFUSED:R0542: AMINDS_SMP_CORES=ON needs AMINDS_SMP=ON|-DAMINDS_SMP=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_KICKSTART_ROM=ON
flip-M|ON+FON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=ON
flip-M-cores-explicit|ON+FON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-cal|OFF+FON|-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON
vsyncprobe-cores-on|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_PROBE=ON
flip-r14-smpoff|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP=ON|-DAMINDS_SMP=OFF -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON
flip-r15-nocores|REFUSED:R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=OFF -DAMINDS_FLIP_CORE=ON
flip-r16-hash|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-k|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_CORES_K=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORES_K=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-fw|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-bar|REFUSED:R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_BARRIER=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_BARRIER=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-fault|REFUSED:R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_FAULT_TEST=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_FAULT_TEST=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-probe|REFUSED:R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused|-DAMINDS_SUBSTRATE_PROBE=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON
flip-r16-engprof|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_ENGINE_PROFILE=ON is refused|-DAMINDS_ENGINE_PROFILE=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON
flip-r16-bringup|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_BRINGUP_STAGES=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BRINGUP_STAGES=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-nomusic|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_NO_MUSIC=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_NO_MUSIC=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON
flip-r16-vsyncalign|REFUSED:R0546: AMINDS_FLIP_CORE=ON with AMINDS_VSYNC_ALIGN=ON is refused|-DAMINDS_VSYNC_ALIGN=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON
flip-r17-cutnocore|REFUSED:R0546: AMINDS_FLIP_CUT=ON needs AMINDS_FLIP_CORE=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=OFF -DAMINDS_FLIP_CUT=ON
flip-r18-cutnorom|REFUSED:R0546: AMINDS_FLIP_CUT=ON needs AMINDS_KICKSTART_ROM|-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_FLIP_CUT=ON
flip-r20-calnocore|REFUSED:R0546: AMINDS_FLIP_CAL=ON needs AMINDS_FLIP_CORE=ON|-DAMINDS_FLIP_CAL=ON
flip-r20-calrom|REFUSED:R0546: AMINDS_FLIP_CAL=ON with AMINDS_KICKSTART_ROM is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=OFF -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON
flip-F|ON+FON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON
ks-flip-off|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=OFF
C-explicit-flip-off|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=OFF
TABLE
    # the stale directory: first configure without the ROM, second with it, the same directory (CMake caches the option: D2's trap)
    if [ -z "${CD2_ONLY:-}" ] || case " ${CD2_ONLY} " in *" stale-dir "*) true;; *) false;; esac; then
    N=$((N + 1)); rm -rf "${X}/s"
    cmake -B "${X}/s" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0543-cd > "${X}/s1.log" 2>&1
    cmake -B "${X}/s" -S "${ROOT}/src/hal/rpi4" -DAMINDS_KICKSTART_ROM=ON > "${X}/s2.log" 2>&1; SRC=$?
    STOK=$(grep -o 'R0542 cores: [A-Z]*' "${X}/s2.log" | head -1)
    if [ "${SRC}" -ne 0 ] || [ "${STOK}" != "R0542 cores: OFF" ]; then BADN=$((BADN + 1)); BADL="${BADL} stale-dir(rc ${SRC}; '${STOK}', want OFF)"; fi
    fi
    if [ "${BADN}" -eq 0 ]; then rule CD2 ok "${N} configurations (32 + the stale-directory row + R0546's 21 flip-core rows) configured as declared: the same seven refused with the same messages, nine ON (the shipped configuration in four spellings and H, W, K, C-explicit... as SPEC 2.3), the rest OFF, the stale directory stays OFF; R0546: every configuring row reads 'R0546 flip: OFF' but the M, F and calibration recipes (ON) and, from the freeze, the shipped spellings and C-explicit (ON, cut ON), and the refusals (14)-(20) fire (or an earlier refusal of the same combination); part A's placeholder row is part B's F recipe; the two flip-off rows (image C) read cores ON, flip OFF"
    else rule CD2 bad "${BADN} of ${N} configurations differ from SPEC 2.3:${BADL}"; fi
fi

# ---------------------------------------------------------------- CD3 and CD6 (built)
if { run CD3 || run CD6; } && [ "${CD_SKIP_RUN:-}" != build ]; then
        TCF="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
        BD="${X}"
        if [ -n "${CD_PREBUILT:-}" ]; then   # the mutation runner builds the two images once from the unmutated tree and reuses them for the mutants that edit only a script
            BD="${CD_PREBUILT}"
        else
        for v in on off; do
            # [Amended by R0572 (ADR-0091 A1.2, the default-flip sweep, spec 9.3): the OFF image is the pre-flip, pre-P3 cores-off image, whose promise is "byte for byte what it
            #  was", so it types -DAMINDS_EXT_DRIVES=OFF too (the computed default would turn the drives on); the ON image is the shipped image C and follows the default]
            A=""; [ "${v}" = off ] && A="-DAMINDS_SMP_CORES=OFF -DAMINDS_EXT_DRIVES=OFF"
            rm -rf "${X}/b-${v}"
            cmake -B "${X}/b-${v}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TCF}" -DAMINDS_IMAGE_NAME=r0543-cd -DAMINDS_KICKSTART_ROM=ON ${A} > "${X}/b-${v}.cfg" 2>&1 && \
            cmake --build "${X}/b-${v}" -j4 > "${X}/b-${v}.log" 2>&1 || { echo "  [FAIL] CD3: the ${v} build failed (${X}/b-${v}.log)"; tail -3 "${X}/b-${v}.log"; FAIL=1; }
        done
        fi
        if run CD3; then
            ok=1; why=""
            grep -q '^AMINDS_SMP_CORES:BOOL=ON$' "${BD}/b-on/CMakeCache.txt" 2>/dev/null || { ok=0; why="${why} cache(on)"; }
            grep -q '^AMINDS_SMP_CORES:BOOL=OFF$' "${BD}/b-off/CMakeCache.txt" 2>/dev/null || { ok=0; why="${why} cache(off)"; }
            grep -qa -- ' smp-cores=on' "${BD}/b-on/kernel8.img" 2>/dev/null || { ok=0; why="${why} token(on)"; }
            for t in ' cores-k=on' ' cores-fw=on' 'board-hash=on'; do
                grep -qa -- "${t}" "${BD}/b-on/kernel8.img" 2>/dev/null && { ok=0; why="${why} on-has(${t})"; }
                grep -qa -- "${t}" "${BD}/b-off/kernel8.img" 2>/dev/null && { ok=0; why="${why} off-has(${t})"; }
            done
            grep -qa -- ' smp-cores=on' "${BD}/b-off/kernel8.img" 2>/dev/null && { ok=0; why="${why} off-has(smp-cores)"; }
            grep -q 'R0542 cores: ON' "${BD}/b-on.cfg" && grep -q 'R0542 cores: OFF' "${BD}/b-off.cfg" || { ok=0; why="${why} witness(configure line)"; }
            # [R0546 Gate 5 (ADR-0084 D8.3, D8.5): the default is the flip image - its three witnesses present; the cores-off image holds none]
            grep -q '^AMINDS_FLIP_CORE:BOOL=ON$' "${BD}/b-on/CMakeCache.txt" 2>/dev/null || { ok=0; why="${why} flip-cache(on)"; }
            grep -q 'R0546 flip: ON, cut: ON, cal: OFF' "${BD}/b-on.cfg" && grep -q 'R0546 flip: OFF, cut: OFF, cal: OFF' "${BD}/b-off.cfg" || { ok=0; why="${why} flip-witness(configure line)"; }
            for t in ' flip-core=on' ' flip-cut=on'; do
                grep -qa -- "${t}" "${BD}/b-on/kernel8.img" 2>/dev/null || { ok=0; why="${why} on-lacks(${t})"; }
                grep -qa -- "${t}" "${BD}/b-off/kernel8.img" 2>/dev/null && { ok=0; why="${why} off-has(${t})"; }
            done
            if [ "${ok}" = 1 ]; then rule CD3 ok "a Kickstart configure with no cores option and built: the cache holds AMINDS_SMP_CORES:BOOL=ON, the configure line reads R0542 cores: ON, kernel8.img ($(stat -c %s "${BD}/b-on/kernel8.img") bytes) holds ' smp-cores=on' and none of ' cores-k=on', ' cores-fw=on', 'board-hash=on' (R0546 Gate 5: and ' flip-core=on' ' flip-cut=on', the cache AMINDS_FLIP_CORE:BOOL=ON, 'R0546 flip: ON, cut: ON'); the same tree with -DAMINDS_SMP_CORES=OFF ($(stat -c %s "${BD}/b-off/kernel8.img") bytes) holds none of them"
            else rule CD3 bad "the built default is not as declared:${why}"; fi
        fi
        if run CD6; then
            BI="${ROOT}/tools/check_rpi4_boot_image.sh"; ok=1; why=""
            for v in on off; do
                bash "${BI}" "${BD}/b-${v}/aminds_rpi4_boot.elf" "${BD}/b-${v}/kernel8.img" > "${X}/bi-${v}.out" 2>&1; birc=$?
                if [ "${birc}" -eq 0 ] && ! grep -q '\[FAIL\]' "${X}/bi-${v}.out" && grep -q '\[PASS\] \.bss is' "${X}/bi-${v}.out"; then :; else ok=0; why="${why} ${v}-image-fails(rc ${birc}: $(grep -m1 '\[FAIL\]' "${X}/bi-${v}.out" | cut -c1-120))"; fi
            done
            L1=$(grep -h '\.bss is' "${X}/bi-on.out" | sed 's/^ *\[PASS\] //'); L2=$(grep -h '\.bss is' "${X}/bi-off.out" | sed 's/^ *\[PASS\] //')
            # three doctored nm wrappers (the script's RPI4_NM hook): each rewrites one nm -S line
            NMB="${TCB}/aarch64-none-elf-nm"; GON=$("${NMB}" -S "${BD}/b-on/aminds_rpi4_boot.elf" | awk '$4 ~ /^g_machine/ {print $2; exit}')
            GOFF=$("${NMB}" -S "${BD}/b-off/aminds_rpi4_boot.elf" | awk '$4 ~ /^g_machine/ {print $2; exit}')
            printf '#!/usr/bin/env bash\n%s "$@" | sed "s/%s B g_machine/0000000000800000 B g_machine/"\n' "${NMB}" "${GOFF}" > "${X}/nm_big.sh"
            printf '#!/usr/bin/env bash\n%s "$@" | sed "s/ g_machine/ g_mach1ne/"\n' "${NMB}" > "${X}/nm_none.sh"
            printf '#!/usr/bin/env bash\n%s "$@" | sed "s/%s B g_machine/%s B g_machine/"\n' "${NMB}" "${GON}" "${GOFF}" > "${X}/nm_small.sh"
            chmod +x "${X}"/nm_*.sh
            dok=1
            RPI4_NM="${X}/nm_big.sh"   bash "${BI}" "${BD}/b-off/aminds_rpi4_boot.elf" "${BD}/b-off/kernel8.img" 2>&1 | grep -q '\[FAIL\] \.bss is' || { dok=0; why="${why} doctored(ks, g_machine claimed 8 MiB) not refused"; }
            RPI4_NM="${X}/nm_none.sh"  bash "${BI}" "${BD}/b-off/aminds_rpi4_boot.elf" "${BD}/b-off/kernel8.img" 2>&1 | grep -q '\[FAIL\] g_machine' || { dok=0; why="${why} doctored(g_machine absent) not refused"; }
            RPI4_NM="${X}/nm_small.sh" bash "${BI}" "${BD}/b-on/aminds_rpi4_boot.elf" "${BD}/b-on/kernel8.img" 2>&1 | grep -q '\[FAIL\] \.bss is' || { dok=0; why="${why} doctored(C, g_machine claimed the OFF size) not refused"; }
            [ "${dok}" = 1 ] || ok=0
            if [ "${ok}" = 1 ]; then rule CD6 ok "tools/check_rpi4_boot_image.sh passes on the shipped image C (${L1}) and on the OFF image (${L2}) and FAILS on the three doctored nm cases (g_machine claimed 8 MiB, g_machine absent, C with the OFF size)"
            else rule CD6 bad "the boot-image check's .bss rule:${why}"; fi
        fi
fi

# ---------------------------------------------------------------- CD4
if run CD4; then
    ok=1; why=""
    grep -q '_Static_assert(sizeof(am_machine_t) == 5060736u' "${ROOT}/src/hal/rpi4/main.c" || { ok=0; why="${why} main.c lacks the 5060736u assert;"; }
    # R0559 (ADR-0041 Amendment A1 D8 T6, RATIFIED 2026-11-15): the OFF figure moved 1486032 -> 1486048 (the measured figure); the cores figure did not
    # R0563 (ADR-0023 Amendment A2, RATIFIED 2026-11-18): the OFF figure moved 1486048 -> 1486096 (the measured figure); the cores figure did not. Amended where it lives.
    # R0563 (ADR-0023 Amendment A3, RATIFIED 2026-11-21): the OFF figure moved 1486096 -> 1486080 (the measured figure); the cores figure did not. Amended where it lives.
    # R0565 (ADR-0011 A1, ADR-0087, RATIFIED 2026-11-22): the OFF figure moved 1486080 -> 1486096 (the measured figure); the cores figure did not. Amended where it lives.
    # R0586 (ADR-0035 A1, RATIFIED 2026-12-12): the OFF figure moved 1486096 -> 1486112 (the measured figure); the cores figure did not. Amended where it lives.
    grep -q '_Static_assert(sizeof(am_machine_t) == 1486112u' "${ROOT}/src/hal/rpi4/main.c" || { ok=0; why="${why} main.c lacks the 1486112u assert;"; }
    # R0571 (ADR-0092 D9.1-D9.2, RATIFIED 2026-11-24; spec 9.2, 11.6): main.c's XD arm (5099392u with AM_CORES, 1524704u without) and the bound's
    # XD term (0 for a default image, so its bound is today's). Amended where it lives.
    grep -q 'BSS_MAX=\$(( 8388608 + GM_SIZE - 1486112 + XD_SIZE ))' "${ROOT}/tools/check_rpi4_boot_image.sh" || { ok=0; why="${why} the script's bound is not 8388608 + GM_SIZE - 1486112 + XD_SIZE;"; }
    grep -q '_Static_assert(sizeof(am_machine_t) == 5099392u' "${ROOT}/src/hal/rpi4/main.c" || { ok=0; why="${why} main.c lacks the XD cores 5099392u assert;"; }
    # [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A1 D2, RATIFIED 2026-11-15): the XD figure without AM_CORES moved 1524704 -> 1524720
    #  (the measured figure: am_chipset_t 592 -> 600 with cia_lazy_debt/left); the other three did not. Amended where it lives.]
    grep -q '_Static_assert(sizeof(am_machine_t) == 1524720u' "${ROOT}/src/hal/rpi4/main.c" || { ok=0; why="${why} main.c lacks the XD 1524720u assert;"; }
    grep -q 'GM_SIZE=\$("\${NM}" -S "\${ELF}"' "${ROOT}/tools/check_rpi4_boot_image.sh" || { ok=0; why="${why} the script does not read g_machine's size from nm -S;"; }
    grep -q 'BSS_MIN=1400000; \[ "\${GM_SIZE}" -gt "\${BSS_MIN}" \] && BSS_MIN="\${GM_SIZE}"' "${ROOT}/tools/check_rpi4_boot_image.sh" || { ok=0; why="${why} the script's lower bound is not max(1400000, GM_SIZE);"; }
    if [ "${ok}" = 1 ]; then rule CD4 ok "main.c holds the _Static_asserts of 5060736u (cores) and 1486112u (OFF) and the boot-image check derives its .bss bound from nm -S (lower max(1,400,000, g_machine), upper 8,388,608 + g_machine - 1,486,080)"
    else rule CD4 bad "${why}"; fi
fi

# ---------------------------------------------------------------- CD5
if run CD5; then
    ok=1; why=""; RC_="${ROOT}/CMakeLists.txt"
    for pat in 'add_test(NAME cores_default_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_default.sh)' \
               '# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: cores_default_identity compared' \
               'add_test(NAME r0543_default_flip_mutants COMMAND bash ${R0543_TESTS}/mutate_default_flip.sh)' \
               'add_test(NAME r0543_observation_7d_mutants COMMAND bash ${R0543_TESTS}/mutate_observation_7d.sh)' \
               'COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_default.sh' \
               'COMMAND bash ${R0543_TESTS}/mutate_default_flip.sh' \
               'COMMAND bash ${R0543_TESTS}/mutate_observation_7d.sh' \
               'COMMAND bash ${R0543_TESTS}/default_flip_rule_2.sh --selftest' \
               'COMMAND python3 -I -B ${R0543_TESTS}/default_flip_rule.py --selftest'; do
        grep -qF -- "${pat}" "${RC_}" || { ok=0; why="${why} [${pat:0:70}]"; }
    done
    # [Amended by ADR-0097 (R0592), RATIFIED 2026-12-15, KS-5.3(b): the identity test is RETIRED - its add_test is a comment naming ADR-0097 and dd7689d3 (checked above), and it must not be registered any more]
    grep -qF 'add_test(NAME cores_default_identity' "${RC_}" && { ok=0; why="${why} [cores_default_identity is registered again]"; }
    if [ "${ok}" = 1 ]; then rule CD5 ok "check_cores_default.sh, the identity test (RETIRED by ADR-0097: its registration is a comment naming it), the runner, the 7d mutants and the rule script with its second reader's self-test are registered in the root CMakeLists.txt (add_test, and verify for the runnable ones)"
    else rule CD5 bad "not registered:${why}"; fi
fi

# ---------------------------------------------------------------- CD7
if run CD7; then
python3 -I -B - "${ROOT}" > "${X}/cd7.out" 2>&1 <<'PY'
import sys, os, re
root = sys.argv[1]
txt = open(os.path.join(root, "src/hal/rpi4/CMakeLists.txt"), encoding="utf-8").read()
bad = []
# the terms are read from the condition itself, so CD7 and CD1 cannot drift apart
m = re.search(r'^set\(_aminds_cores_default OFF\)\nif\((.*?)\)\n', txt, re.S | re.M)
if not m: print("FAIL\tthe condition of the computed default is not in the file"); sys.exit(0)
terms = set(re.findall(r"AMINDS_[A-Z0-9_]+", m.group(1)))
# the named exemption list, each with its reason (the reviewed place; a new input is added here only with a reason)
EXEMPT = {
    "AMINDS_SMP_CORES": "the option itself (its default is what the condition computes)",
    "AMINDS_IMAGE_NAME": "a name string in the image; the same recipe with another name is the same image up to that string",
    "AMINDS_DISK_IMAGE": "a name string in the image (the diskette's file name); the same recipe with another diskette is the same image up to that string",
    "AMINDS_VSYNC_LEAD_US": "a numeric parameter read only with the AMINDS_VSYNC_ALIGN term (which forces OFF)",
    "AMINDS_SUBSTRATE_PROBE_SKIP": "a parameter of the AMINDS_SUBSTRATE_PROBE term (which forces OFF)",
    # [Amended by ADR-0084 (R0546), D8.5, Amends row 9: AMINDS_FLIP_CAL is the fifteenth term; the other two are exempt]
    "AMINDS_FLIP_CORE": "dependent option: it cannot turn the cores default on (R0546, ADR-0084 D8.5; it needs AMINDS_SMP_CORES or AMINDS_FLIP_CAL)",
    "AMINDS_FLIP_CUT": "dependent option: it cannot turn the cores default on (R0546, ADR-0084 D8.5; it needs AMINDS_FLIP_CORE)",
    # [Amended by ADR-0085 (R0555), D8.2]
    "AMINDS_CORES_K_PROBE": "dependent option: it needs AMINDS_CORES_K_ALLP and so AMINDS_CORES_K, a deny term, so it cannot be on in the shipped configuration (R0558, ADR-0085 A3 S1)",   # [Amended by ADR-0085 A3 (R0558)]
    "AMINDS_CORE0_PROBE": "an instrument ADDED to the shipped configuration, not a deny term: the image it measures is the shipped flip-core image plus the probe (OFF by default; refused without AMINDS_FLIP_CORE, AMINDS_FLIP_CUT or the ROM, and with the hash and K images); it cannot turn the cores default on or off (R0562, ADR-0085 A4 PROPOSED, CD7 classification pending his ratification)",   # [Amended by ADR-0085 A4 (R0562), PROPOSED]
    "AMINDS_CORES_K_ALLP": "dependent option: it needs AMINDS_CORES_K, a deny term, so it cannot be on in the shipped configuration (R0555, ADR-0085 D8.2)",
    "AMINDS_DISK_MENU": "a feature OF the shipped configuration, not a deny term: ON by default in every Kickstart-ROM image but the calibration one, the shipped flip-core image included (R0564, ADR-0086 D8; refused without the ROM and with AMINDS_FLIP_CAL); the condition does not read it, so it cannot turn the cores default on or off",   # [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17]
    "AMINDS_USB_PROBE": "an instrument ADDED to the shipped configuration, not a deny term: the probe image is the shipped flip-core image plus the probe (OFF by default; refused without AMINDS_FLIP_CORE or the ROM, and with the hash, K and core-0 probe images, R0567-1..5); the condition does not read it, so it cannot turn the cores default on or off (spec 2: TERMS unchanged)",   # [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23]
    # [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"), D3.4]
    "AMINDS_EXT_DRIVES": "a machine option, not a deny term: DF1-DF3 in the machine behind AM_EXT_DRIVES, OFF by default, no delivered image turns it on before P3 (R0570, ADR-0091 D3.4); it changes the machine's layout, not whether the cores are on",
    # [Re-worded BY NAME at R0577's Gate 3, 2026-12-01 (ADR-0090 A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 1, own finding d): the four USB reasons said "OFF by default ... research
    #  image until P6", false from P6; the exemptions are kept (the four options are still not terms of the cores default). The reasons of R0568, R0573, R0574 and R0576 were, in order: "an instrument ADDED to the shipped
    #  configuration, not a deny term: the USB-host image is the shipped flip-core image plus the host on core 3 (OFF by default; ...)"; "a feature ADDED to the USB-host image, not a deny term: ... (OFF by default; ...
    #  research image until P6, ...)"; and the same form for AMINDS_USB_PTR and AMINDS_USB_PAD.]
    "AMINDS_USB_HOST": "a feature of the shipped configuration since P6 (R0577, ADR-0090 A6.1), default computed by S, a dependent of AMINDS_FLIP_CORE through S; the cores condition does not read it (R0568, ADR-0090 D2; refused with the probe, without AMINDS_FLIP_CORE or the cores hash image, without the ROM, with K, R0568-1..6)",
    # [Amended by R0573 (ADR-0093; spec usb_keyboard.md KB-3, KB-12.7; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"): the new input AMINDS_USB_KBD, by name]
    "AMINDS_USB_KBD": "a feature of the shipped configuration since P6 (R0577, ADR-0090 A6.1), default computed by S, a dependent of AMINDS_FLIP_CORE through S; the cores condition does not read it: the keyboard on core 3 and the virtual wire (R0573; refused without AMINDS_USB_HOST, R0573-1)",
    # [Amended by R0574 (ADR-0090 A4, ADR-0093 A1; spec usb_mouse_joystick.md MJ-3, MJ-11.1; RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; a dated note of Gate 3, 2026-11-29): the new input AMINDS_USB_PTR, by name]
    # [Amended by R0576 (ADR-0090 A5, ADR-0093 A2; spec usb_other_pads.md OP-3; RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; Gate 3, 2026-12-01): the new input AMINDS_USB_PAD, by name]
    "AMINDS_USB_PAD": "a feature of the shipped configuration since P6 (R0577, ADR-0090 A6.1), default computed by S, a dependent of AMINDS_FLIP_CORE through S; the cores condition does not read it: every standard USB HID joystick and gamepad on core 3 (R0576; refused without AMINDS_USB_PTR, R0576-1)",
    "AMINDS_USB_PTR": "a feature of the shipped configuration since P6 (R0577, ADR-0090 A6.1), default computed by S, a dependent of AMINDS_FLIP_CORE through S; the cores condition does not read it: the mouse and the Competition Pro joystick on core 3 (R0574; refused without AMINDS_USB_KBD, R0574-1)",
    # [Amended by R0578 (ADR-0090 A7, ADR-0093 A3; spec usb_two_players.txt revision 4, TP-3.2; RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; Gate 3, 2026-12-03): the new input AMINDS_USB_PAD2, by name]
    "AMINDS_USB_PAD2": "a feature of the shipped configuration from R0578 (ADR-0090 A7), default computed by S AND the effective AMINDS_USB_PAD, a dependent of AMINDS_FLIP_CORE through S; the cores condition does not read it: two USB joysticks as two players (R0578; refused without AMINDS_USB_PAD, R0578-1)",
    # [Amended by R0583 (ADR-0094 D3, D4.2; spec neon_paths.md revision 4, NP-5.6; RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; Gate 3, 2026-12-08): the new input AMINDS_SIMD_NEON, by name]
    "AMINDS_SIMD_NEON": "a machine-build option of the shipped configuration from R0583 (ADR-0094 D3), default AUTO computed from AMINDS_SMP (NEON in every AMINDS_SMP image, the scalar text otherwise; ON refused without AMINDS_SMP); the cores condition does not read it: the two NEON kernels change how Denise's sprite steps and Paula's tap compute the same integers, not whether the cores are on",
    # [Amended by R0589 (ADR-0095 D1, D6; spec unpaced_capacity.md revision 2, AU-1, AT-6; RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; Gate 3, 2026-12-14): the new input AMINDS_UNPACED, by name]
    "AMINDS_UNPACED": "an instrument ADDED to the shipped configuration, not a deny term: the unpaced image is the shipped configuration plus the option and nothing else (OFF by default; one closed-world refusal names any other input off its shipped value, and any computed default that is OFF, so it can only be ON where the cores default is ON; R0589, ADR-0095 D1, D6); the condition does not read it, so it cannot turn the cores default on or off; never shipped (check_not_shipped_r0589.sh)",
}
inputs = set()
inputs |= set(re.findall(r"^\s*option\((AMINDS_[A-Z0-9_]+)\b", txt, re.M))
inputs |= set(re.findall(r"^\s*set\((AMINDS_[A-Z0-9_]+)\s[^\n]*?\bCACHE\b", txt, re.M))
inputs |= set(re.findall(r"if\(NOT (AMINDS_[A-Z0-9_]+)\)\s*\n\s*set\(\1\s", txt))
unclassified = sorted(inputs - terms - set(EXEMPT))
stale = sorted(n for n in EXEMPT if not re.search(r"\b%s\b" % n, txt) or (n not in inputs and n != "AMINDS_SMP_CORES"))
termsgone = sorted(t for t in terms if t not in inputs)
if unclassified: bad.append("configuration input(s) that are neither a term of the condition nor exempt: %s (add the term, or the name with its reason to the exemption list)" % unclassified)
if stale: bad.append("exempt name(s) that are no longer inputs of the file (no stale exemptions): %s" % stale)
if termsgone: bad.append("term(s) of the condition that are not inputs of the file: %s" % termsgone)
if bad: print("FAIL\t" + "; ".join(bad))
else: print("OK\t%d AMINDS_* configuration inputs: the %d terms of the condition read from it, the %d exempt (%s) with their reasons; none unclassified, none stale" % (len(inputs), len(terms), len(EXEMPT), ", ".join(sorted(EXEMPT))))
PY
R="$(head -1 "${X}/cd7.out")"; if [ "${R%%$'\t'*}" = OK ]; then rule CD7 ok "${R#*$'\t'}"; else rule CD7 bad "${R#*$'\t'}"; fi
fi
echo "check_cores_default: $([ "${FAIL}" -eq 0 ] && echo 'every rule holds' || echo 'FAILURES above')"
exit "${FAIL}"
