#!/usr/bin/env bash
#
# check_usbh_structure.sh - R0568 Gate 3, T-STRUCT-U (spec revision 5, 11.2; 10.8 (c); AT-8). Model in force: Opus 5.5. R0567's
# check_usbp_structure.sh's form (releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh), for the USB host.
#   (a) every EDITED EXISTING file's added lines (blank lines aside) are under #ifdef AM_CORES_USB (C and assembly: mmu.c, main.c,
#       am_fb_rpi4.c, am_fb_rpi4.h, smp_entry.S, guest.c) or inside an if(AMINDS_USB_HOST ...) block (src/hal/rpi4/CMakeLists.txt; the
#       option() line and the R0568 comment lines above each addition excepted), the widened directives of spec 3.1-3.2 excepted and named
#       (each must be exactly `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)` with its R0568 comment, standing where B had
#       `#ifdef AM_USB_PROBE`), and none of their lines is removed, against B (BASE below); and main.c fills g_usb_ctx once, by the
#       address-of form, before smp_rpi4_release_all() (K37);
#   (b) the four worker units (usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c) hold no asm, mrs or msr and no volatile MMIO cast outside
#       usb_xhci.c's two noinline maintenance helpers (usbh_hw_clean, usbh_hw_civac) and two MMIO accessors (usbh_hw_rd32, usbh_hw_wr32)
#       and usb_host_hw.h; usb_boot.c holds no MMIO cast and no asm outside its board seams (usb0_fetch's civac read of the smp record),
#       and reaches the PCIe path only through pcie_rpi4_* functions and usb0_prop (it names no PCIE_RPI4_RC_BASE/OUT_CPU address);
#   (c) no "msr daif", daifclr, daifset, no ISR_EL1 write and no msr at all in any new file but smp_usb_worker.S's one msr cntkctl_el1;
#       every constant written to USBCMD is CMD_RS, CMD_HCRST or a read with R/S cleared (INTE, bit 2, and HSEE, bit 3, never set) and IMAN
#       is written only IMAN_IP (IE, bit 1, clear);
#   (d) no exclusive or LSE instruction in the new units' objects (compiled with the image's flags by the cross compiler);
#   (e) no memset/memcpy/memmove call or undefined symbol in them;
#   (f) no literal of the PCIe path (0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000, 0xC0000000) in any new file;
#   (g) [ELF, with --elf <U's ELF>] spec 10.8 (c): the functions reachable by direct branches from enter_one_cck.part.0 and the per-line
#       hand-overs (check_cck_structure.sh's SC1 and SC2 list) name no usbh_, usb0_ or smp_usb symbol; usb0_status_field is reached only
#       from ks_on_status (its one bl site), and usb0_after_status only from guest_run_kickstart (G3-F1 a).
#       [AMENDED BY NAME by R0573 (KB-12.4, ADR-0090 A3.2) for AMINDS_USB_KBD: the reachable set may name the DATA symbol g_usb_cells (the wire's cells) and no
#        function symbol of the usbh_, usb0_, smp_usb prefixes; the amended form also reads every symbol the reachable functions' instructions name (an adrp, a
#        load, a call): none of those prefixes, g_usb_cells excepted. It holds on the usb-kbd candidate's ELF and on every image without the option.]
# Usage: bash check_usbh_structure.sh [--root <tree>] [--base <commit>] [--elf <USB-host aminds_rpi4_boot.elf>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE=734a621826d64aa29470599ef24e6a57c74fc157   # B: R0568's Gate 3 base (main 74e5a65c merged; R0567 and R0569 frozen)
ELF=""
DIS=""   # R0573: --dis <objdump -d listing> reads (g) from a listing (the amendment's mutants)
while [ $# -gt 0 ]; do case "$1" in --root) ROOT="$2"; shift 2;; --base) BASE="$2"; shift 2;; --elf) ELF="$2"; shift 2;; --dis) DIS="$2"; ELF="${2}"; shift 2;; *) echo "usage"; exit 2;; esac; done
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0568_struct.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
FAIL=0
row() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
echo "=== R0568 check_usbh_structure.sh: the USB host's structure (spec 11.2, T-STRUCT-U) ==="
P="${ROOT}/src/hal/rpi4"
NEW_C="usb_boot.c usb_boot.h smp_usb_ctx.c smp_usb_ctx.h usb_cells.h usb_worker.c usb_xhci.c usb_enum.c usb_hub.c usb_host.h usb_host_hw.h"
NEW_ALL="${NEW_C} smp_usb_worker.S"

# (a)
out="$(cd "${ROOT}" && for f in src/hal/rpi4/mmu.c src/hal/rpi4/main.c src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/smp_entry.S src/hal/rpi4/guest.c src/hal/rpi4/CMakeLists.txt; do
    git cat-file -e "${BASE}:${f}" 2>/dev/null || { echo "NOBASE ${f}"; continue; }
    git show "${BASE}:${f}" > "${X}/base"; cp "${f}" "${X}/cur"
    python3 -I -B - "${X}/base" "${X}/cur" "${f}" <<'PY'
import sys, re
b = open(sys.argv[1], encoding="utf-8").read().split("\n"); c = open(sys.argv[2], encoding="utf-8").read().split("\n"); f = sys.argv[3]
WIDE = {"src/hal/rpi4/mmu.c": "#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 7): the probe or the USB host */",
        "src/hal/rpi4/am_fb_rpi4.c": "#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */",
        "src/hal/rpi4/am_fb_rpi4.h": "#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */"}
NWIDE = {"src/hal/rpi4/mmu.c": 3, "src/hal/rpi4/am_fb_rpi4.c": 1, "src/hal/rpi4/am_fb_rpi4.h": 1}
keep, n_out, bad, nw = [], 0, [], 0
# [Amended at R0568's integration after R0571 (ADR-0092 D13.3, the order inverted; releases/R0568_USB_Enumeration/docs/gate5/integration_trial.txt): B is
#  R0568's Gate 3 base, which R0570 and R0571 precede in main. (a) therefore takes THEIR edits off the current text first - R0571's AM_EXT_DRIVES OFF
#  view for the C and header files it names (tests/r0542_frozen_view.py's off_r0571, before R0568's blocks come out) and, for the board CMakeLists,
#  R0571's and then R0570's pinned declared patches (undo_r0571, undo_r0570, zero fuzz) AFTER R0568's own blocks have come out, which is the
#  order they were cut in. Nothing else about the row changes; a failed peel is reported as BAD.]
sys.path.insert(0, "tests")
import r0542_frozen_view as V
# [Amended by R0572 (ADR-0086 A3, ADR-0091 A1), RATIFIED by Francesco 2026-11-25: R0572 is the latest layer, so its pinned declared patch (undo_r0572, the board CMakeLists) comes off FIRST,
#  before R0568's blocks; R0572's C and header edits are under AM_EXT_DRIVES and are taken off by the OFF view below (am_fb_rpi4.c and .h are in V.R0571_OFF now).]
# [Amended by R0573 (ADR-0090 A3, ADR-0093), RATIFIED by Francesco 2026-11-26; spec usb_keyboard.md KB-3.1, KB-12.4: the SEVENTEENTH LAYER, the very first - R0573's pinned declared patch of the
#  board CMakeLists comes off before R0572's (tests/r0542_frozen_view.py's R0573_DECLARED), and in the C files R0573's #ifdef AM_CORES_USB_KBD blocks are resolved OFF (the #else branch, if any, stands:
#  the base's text) before R0568's blocks are taken out. Nothing else about the row changes.]
# [Amended by R0574 (ADR-0090 A4, ADR-0093 A1), RATIFIED by Francesco 2026-11-26; a DATED NOTE of R0574's Gate 3, 2026-11-29 (MJ-11.1 had said no declared patch): the EIGHTEENTH LAYER, the very first - R0574's pinned declared
#  patch of the board CMakeLists comes off before R0573's (tests/r0542_frozen_view.py's R0574_DECLARED); its C edits are under AM_CORES_USB_PTR (OFF in every frozen view: it begins AM_CORES).]
# [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30; AMENDED BY NAME at R0576's Gate 3, 2026-12-01: the NINETEENTH LAYER, the very first - R0576's pinned declared patch of the board
#  CMakeLists comes off before R0574's (tests/r0542_frozen_view.py's R0576_DECLARED); its C edits are under AM_CORES_USB_PAD (OFF in every frozen view: it begins AM_CORES).]
# [Amended by R0577 (ADR-0090 A6, ADR-0091 A2, ADR-0086 A6), RATIFIED by Francesco 2026-12-01; AMENDED BY NAME at R0577's Gate 3, 2026-12-01 (spec usb_default_switch.md section 7 item 18): the TWENTIETH LAYER, the very
#  first - R0577's pinned declared patches of the board CMakeLists AND main.c come off before R0576's (tests/r0542_frozen_view.py's R0577_DECLARED), so that (a) reads the two files as they were at R0576's freeze. R0577's
#  main.c hunk (usb0_status_field() in the no-flip branch, DS-5.9) is under AM_CORES_USB but sits next to R0568's own hunk, so it is taken off by its patch, not left to the block removal below.]
# [Amended by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0579's Gate 3, 2026-12-04 (found by R0579's host ctest; spec visible_area.txt 4 had not
#  listed it, R0575's precedent): the TWENTY-SECOND LAYER since R0578's merge (2026-12-04, R0579's merge of main: R0578's layer is the twenty-first; the two patch disjoint files - R0578's the board CMakeLists, R0579's am_fb_rpi4.c, .h and main.c - so their order changes no byte), the very first - R0579's pinned declared patches of am_fb_rpi4.c, am_fb_rpi4.h and main.c (none under an option) come off before R0577's and R0575's
#  (tests/r0542_frozen_view.py's R0579_DECLARED). Nothing else about the row changes.]
# [Amended by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); AMENDED BY NAME at R0581's Gate 3, 2026-12-06 (found by R0581's development
#  pass over the verify recipe; spec full_height.txt 4 had not listed it, R0575's and R0579's precedent): the TWENTY-THIRD LAYER, the very first - R0581's pinned declared patches of am_fb_rpi4.c, am_fb_rpi4.h
#  and main.c (none under an option) come off before R0579's (tests/r0542_frozen_view.py's R0581_DECLARED; its config.txt patch is not read here). Nothing else about the row changes.]
# [Amended by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); L1; AMENDED BY NAME at R0582's Gate 3, 2026-12-07 (releases/R0582_Clean_Core2/specs/
#  clean_core2.md CC-15.12 row 10): the TWENTY-FOURTH LAYER, the very first - R0582's pinned declared patches of am_fb_rpi4.c, am_fb_rpi4.h and main.c (none under an option) come off before R0581's
#  (tests/r0542_frozen_view.py's R0582_DECLARED). Nothing else about the row changes.]
# [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B); AMENDED BY NAME at R0583's Gate 3, 2026-12-08 (found by R0583's development pass over the
#  verify recipe; NP-10.6 (c) names the layer, not this reader): the TWENTY-FIFTH LAYER, the very first - R0583's pinned declared patch of the board CMakeLists (the option AMINDS_SIMD_NEON, computed
#  from AMINDS_SMP, the two .S sources, the banner token) comes off before R0582's (tests/r0542_frozen_view.py's R0583_DECLARED). Nothing else about the row changes.]
# [Amended by ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0586's Gate 3, 2026-12-12 (found by R0586's full host ctest,
#  CC-51): the TWENTY-SIXTH LAYER, the very first - R0586's pinned declared patch of main.c (the OFF size assertion at the measured 1,486,112, was 1,486,096, and its history line; not under an
#  option) comes off before R0583's (tests/r0542_frozen_view.py's R0586_DECLARED; its mmu.h patch is not read here). Nothing else about the row changes.]
# [R0586's merge of main, 2026-12-13 (R0587 merged first, 65bf8d65): R0586's layer is now the TWENTY-SEVENTH (R0587's, config.txt only, the twenty-sixth); still the very first.
#  R0587 does not touch main.c, so nothing here changes.]
# [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0589's Gate 3, 2026-12-14 (found by R0589's development pass over the verify
#  recipe; R0573's precedent for a C block, R0583's for the CMakeLists layer): the TWENTY-EIGHTH LAYER, the very first - R0589's pinned declared patch of the board CMakeLists (the option AMINDS_UNPACED,
#  its banner token, its refusal, AM_CORES_UNPACED, the witness) comes off before R0586's (tests/r0542_frozen_view.py's R0589_DECLARED), and main.c's one #ifdef AM_CORES_UNPACED block is resolved
#  OFF (the #else branch stands: the base's exit test). Nothing else about the row changes.]
# [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0592's Gate 3, 2026-12-15 (found by its verify): the TWENTY-NINTH LAYER, the very
#  first - R0592's pinned declared patches (tests/r0542_frozen_view.py's R0592_DECLARED) come off before R0589's. Nothing else about the row changes.]
if f in V.R0592_DECLARED:
    _u = V.undo_r0592(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0592's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0589_DECLARED:
    _u = V.undo_r0589(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0589's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if not f.endswith("CMakeLists.txt"):
    _o, _st = [], []   # the stack of open conditionals: (is_unpaced, in_else)
    for _l in c:
        _m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(.*)$", _l)
        if _m:
            _k, _a = _m.group(1), _m.group(2).strip()
            if _k in ("ifdef", "ifndef", "if"): _st.append([_k == "ifdef" and _a.split()[0] == "AM_CORES_UNPACED" if _a else False, False])
            elif _k == "else" and _st: _st[-1][1] = True
            if _k == "endif" and _st:
                _x = _st.pop()
                if _x[0]: continue
            if _k in ("ifdef", "ifndef", "if") and _st[-1][0]: continue
            if _k == "else" and _st and _st[-1][0]: continue
        if any(x[0] and not x[1] for x in _st): continue
        _o.append(_l)
    c = _o
if f in V.R0586_DECLARED:
    _u = V.undo_r0586(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0586's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0583_DECLARED:
    _u = V.undo_r0583(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0583's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0582_DECLARED:
    _u = V.undo_r0582(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0582's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0581_DECLARED and f != "src/hal/rpi4/config.txt":
    _u = V.undo_r0581(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0581's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0579_DECLARED:
    _u = V.undo_r0579(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0579's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
# [Amended by R0578 (ADR-0090 A7, ADR-0093 A3, ADR-0034 A3), RATIFIED by Francesco 2026-12-03; AMENDED BY NAME at R0578's Gate 3, 2026-12-03 (spec usb_two_players.txt revision 4, TP-3.8 (b)): the TWENTY-FIRST LAYER,
#  the very first - R0578's pinned declared patch of the board CMakeLists comes off before R0577's (tests/r0542_frozen_view.py's R0578_DECLARED); its C edits are under AM_CORES_USB_PAD2 (OFF in every frozen view:
#  it begins AM_CORES).]
if f in V.R0578_DECLARED:
    _u = V.undo_r0578(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0578's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0577_DECLARED:
    _u = V.undo_r0577(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0577's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0576_DECLARED:
    _u = V.undo_r0576(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0576's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0574_DECLARED:
    _u = V.undo_r0574(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0574's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
# [Amended by ADR-0086 A5 (R0575), RATIFIED by Francesco 2026-11-29 ("a: ratifico, due avvii (Recommended)"); spec menu_frame.txt 13.0: the EIGHTEENTH LAYER, the very first - R0575's pinned declared patches of am_fb_rpi4.c and .h (the panel's
#  constants and the frame's draw, not under an option) come off before R0573's (tests/r0542_frozen_view.py's R0575_DECLARED). Found by R0575's verify script steps. Nothing else about the row changes.]
if f in V.R0575_DECLARED:
    _w = V.undo_r0575(".", f, "\n".join(c).encode("utf-8"))
    if _w is None: bad.append("%s: R0575's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _w.decode("utf-8").split("\n")
if f in V.R0573_DECLARED:
    _u = V.undo_r0573(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0573's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if not f.endswith("CMakeLists.txt"):
    _o, _st = [], []   # the stack of open conditionals: (is_kbd, in_else)
    for _l in c:
        _m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(.*)$", _l)
        if _m:
            _k, _a = _m.group(1), _m.group(2).strip()
            if _k in ("ifdef", "ifndef", "if"): _st.append([_k == "ifdef" and _a.split()[0] == "AM_CORES_USB_KBD" if _a else False, False])
            elif _k == "else" and _st: _st[-1][1] = True
            if _k == "endif" and _st:
                _x = _st.pop()
                if _x[0]: continue
            if _k in ("ifdef", "ifndef", "if") and _st[-1][0]: continue
            if _k == "else" and _st and _st[-1][0]: continue
        if any(x[0] and not x[1] for x in _st): continue
        _o.append(_l)
    c = _o
if f in V.R0572_DECLARED:
    _u = V.undo_r0572(".", f, "\n".join(c).encode("utf-8"))
    if _u is None: bad.append("%s: R0572's declared patch is missing, differs from its pin or does not reverse-apply" % f)
    else: c = _u.decode("utf-8").split("\n")
if f in V.R0571_OFF:
    _o = V.off_r0571("\n".join(c).encode("utf-8"))
    if _o is None: bad.append("%s: R0571's AM_EXT_DRIVES OFF view cannot be made" % f); _o = "\n".join(c).encode("utf-8")
    c = _o.decode("utf-8").split("\n")
def peel_older(keep):
    t = "\n".join(keep).encode("utf-8")
    for nm, tab, fn in (("R0571", V.R0571_DECLARED, V.undo_r0571), ("R0570", V.R0570_DECLARED, V.undo_r0570)):
        if f in tab:
            t2 = fn(".", f, t)
            if t2 is None: bad.append("%s: %s's declared patch is missing, differs from its pin or does not reverse-apply" % (f, nm)); return keep
            t = t2
    return t.decode("utf-8").split("\n")
def pop_comments():
    global n_out
    j = len(keep)
    while j > 0 and keep[j - 1].strip().startswith("#"):
        j -= 1
        if keep[j].strip().startswith("# R0568"):
            n_out += len(keep) - j; del keep[j:]; return
i = 0
if f.endswith("CMakeLists.txt"):
    while i < len(c):
        s = c[i].strip()
        if re.match(r"if\s*\(\s*AMINDS_USB_HOST\b", s) or s.startswith("option(AMINDS_USB_HOST "):
            pop_comments()
            if s.startswith("option("):
                i += 1; n_out += 1; continue
            depth = 0
            while i < len(c):
                t = c[i].strip()
                if re.match(r"if\s*\(", t): depth += 1
                elif re.match(r"endif\s*\(", t): depth -= 1
                i += 1; n_out += 1
                if depth == 0: break
            continue
        keep.append(c[i]); i += 1
else:
    while i < len(c):
        if re.match(r"^\s*#\s*ifdef\s+AM_CORES_USB\b", c[i]):
            depth = 0
            while i < len(c):
                m = re.match(r"^\s*#\s*(ifdef|ifndef|if|endif)\b", c[i])
                if m and m.group(1) != "endif": depth += 1
                elif m: depth -= 1
                i += 1; n_out += 1
                if depth == 0: break
            continue
        if f in WIDE and c[i] == WIDE[f]:
            keep.append("#ifdef AM_USB_PROBE"); nw += 1; i += 1; continue   # the widened directive stands where B's was
        keep.append(c[i]); i += 1
if f.endswith("CMakeLists.txt"): keep = peel_older(keep)
if f in NWIDE and nw != NWIDE[f]: bad.append("%s: %d widened directive(s), want %d" % (f, nw, NWIDE[f]))
keep = [x for x in keep if x.strip()]; b = [x for x in b if x.strip()]
if keep != b:
    k = next((n for n, (x, y) in enumerate(zip(keep, b)) if x != y), min(len(keep), len(b)))
    bad.append("%s: without its AM_CORES_USB blocks the file is not the base (first difference at base line %d of the blank-free text: %r)" % (f, k + 1, (b[k] if k < len(b) else "<end>")[:70]))
if f.endswith("main.c"):
    t = open(sys.argv[2], encoding="utf-8").read()
    km = t[t.find("void kernel_main("):]
    a = [m.start() for m in re.finditer(r"g_usb_ctx\.cells = \(uint64_t\)\(uintptr_t\)&g_usb_cells;", km)]
    anyw = re.findall(r"\bg_usb_ctx\b[^;]*=(?!=)", km)
    r = km.find("smp_rpi4_release_all();"); fl = km.find("g_flip_ctx.shared = ")
    if len(a) != 1 or len(anyw) != 1 or r < 0 or a[0] > r or fl < 0 or fl > a[0]:
        bad.append("main.c: g_usb_ctx is not filled once, by the address-of form, after the flip descriptor and before smp_rpi4_release_all() (K37)")
print("%s %d" % (f, n_out))
for x in bad: print("BAD " + x)
PY
done)"
nb="$(printf '%s\n' "${out}" | grep -c '^BAD\|^NOBASE')"
row "(a)" "$([ "${nb}" = 0 ] && echo ok)" "$( [ "${nb}" = 0 ] && echo "every added line under AM_CORES_USB / if(AMINDS_USB_HOST), the widened directives named (mmu.c 3, am_fb_rpi4.c 1, am_fb_rpi4.h 1), none removed, g_usb_ctx filled before the release ($(printf '%s\n' "${out}" | grep -v '^BAD' | sed 's#src/hal/rpi4/##' | tr '\n' ';' | sed 's/;$//; s/;/; /g') lines)" || printf '%s\n' "${out}" | grep '^BAD\|^NOBASE' | head -4 | tr '\n' ' ')"

# (b), (c), (f): the sources, comment- and string-blind
src_out="$(python3 -I -B - "${P}" ${NEW_ALL} <<'PY'
import os, re, sys
P, files = sys.argv[1], sys.argv[2:]
def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    return re.sub(r'"(\\.|[^"\\\n])*"', '""', s)
def funcs(code):
    out, depth, name, start = {}, 0, None, 0
    for m in re.finditer(r"[{}]", code):
        pos = m.start()
        if m.group() == "{":
            if depth == 0:
                head = code[max(code.rfind(";", 0, pos), code.rfind("}", 0, pos)) + 1:pos]
                mm = re.findall(r"([A-Za-z_]\w*)\s*\(", head)
                name = mm[-1] if mm and "=" not in head and not re.match(r"\s*(typedef|struct|union|enum)\b[^()]*$", head) else None
                start = pos
            depth += 1
        else:
            depth -= 1
            if depth == 0 and name: out.setdefault(name, []).append(code[start:pos + 1]); name = None
    return out
T = {f: strip(open(os.path.join(P, f), encoding="utf-8").read()) for f in files}
bad = {"b": [], "c": [], "f": []}
HW = re.compile(r"__asm__|\basm\b|\bmrs\b|\bmsr\b|\(\s*volatile\s+uint32_t\s*\*\s*\)\s*\(\s*uintptr_t\s*\)")
ALLOWED = {"usb_xhci.c": {"usbh_hw_rd32", "usbh_hw_wr32", "usbh_hw_clean", "usbh_hw_civac"}}
for f in ("usb_worker.c", "usb_xhci.c", "usb_enum.c", "usb_hub.c"):
    fs = funcs(T[f])
    for n, bs in fs.items():
        if n in ALLOWED.get(f, ()): continue
        for body in bs:
            if HW.search(body): bad["b"].append("%s's %s touches hardware outside the seam" % (f, n))
    outside = T[f]
    for n in ALLOWED.get(f, ()):
        for body in fs.get(n, []): outside = outside.replace(body, "")
    if HW.search(re.sub(r"^\s*#[^\n]*", "", outside, flags=re.M)) and not any(bad["b"]): bad["b"].append("%s holds hardware access at file scope" % f)
for n in ("usbh_hw_rd32", "usbh_hw_wr32", "usbh_hw_clean", "usbh_hw_civac"):
    if n not in funcs(T["usb_xhci.c"]): bad["b"].append("usb_xhci.c does not define %s" % n)
    elif not re.search(r"__attribute__\s*\(\s*\(\s*noinline\s*\)\s*\)[^;{]*\b%s\s*\(" % n, T["usb_xhci.c"]): bad["b"].append("%s is not noinline" % n)
ub = funcs(T["usb_boot.c"])
for n, bs in ub.items():
    for body in bs:
        if re.search(r"\(\s*volatile\s+uint32_t\s*\*\s*\)", body): bad["b"].append("usb_boot.c's %s casts an MMIO address" % n)
        if re.search(r"__asm__|\basm\b", body) and n != "usb0_fetch": bad["b"].append("usb_boot.c's %s holds asm" % n)
        if re.search(r"\bPCIE_RPI4_(RC_BASE|OUT_CPU_BASE)\b|\busbp_hw_(rd32|wr32)\s*\(", body): bad["b"].append("usb_boot.c's %s touches the PCIe path outside pcie_rpi4's functions" % n)
for f in files:
    t = T[f]
    for m in re.finditer(r"\bmsr\b[^\n;\"]*", t):
        line = m.group(0)
        if f == "smp_usb_worker.S" and re.match(r"msr\s+cntkctl_el1\s*,\s*x0\s*$", line.strip()): continue
        bad["c"].append("%s: %s" % (f, line.strip()[:50]))
    if re.search(r"\bdaif(clr|set)?\b|\bisr_el1\b", t, re.I): bad["c"].append("%s names daif or isr_el1" % f)
if len([1 for m in re.finditer(r"\bmsr\s+cntkctl_el1", T["smp_usb_worker.S"])]) != 1: bad["c"].append("smp_usb_worker.S does not hold exactly one msr cntkctl_el1")
x = T["usb_xhci.c"] + T["usb_host.h"]
for m in re.finditer(r"usbh(?:_hw)?_wr32?\s*\(\s*S\.(?:xb\s*\+\s*S\.)?op\s*\+\s*XO_USBCMD\s*,\s*([^;]*)\)\s*;", x):
    v = m.group(1).strip()
    if not (v in ("CMD_RS", "CMD_HCRST") or re.search(r"&\s*~\s*CMD_RS\s*\)?$", v)): bad["c"].append("USBCMD written with '%s'" % v)
for m in re.finditer(r"usbh_wr\s*\(\s*S\.ir\s*\+\s*XI_IMAN\s*,\s*([^;]*)\)\s*;", x):
    if m.group(1).strip() != "IMAN_IP": bad["c"].append("IMAN written with '%s'" % m.group(1).strip())
for nm, val in (("CMD_INTE", 4), ("CMD_HSEE", 8), ("IMAN_IE", 2)):
    mm = re.search(r"#\s*define\s+%s\s+\(?\s*(0x[0-9a-fA-F]+|\d+)u?" % nm, x)
    if not mm: mm2 = re.search(r"#\s*define\s+%s\s+\(\s*1u?\s*<<\s*(\d+)\s*\)" % nm, x)
    else: mm2 = None
    got = int(mm.group(1), 0) if mm else (1 << int(mm2.group(1)) if mm2 else None)
    if got != val: bad["c"].append("%s is %s, want %d (its bit is never written)" % (nm, got, val))
VALS = {0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000, 0xC0000000}
for f in files:
    for m in re.finditer(r"\b0[xX]([0-9a-fA-F]+)[uUlL]*\b", T[f]):
        if int(m.group(1), 16) in VALS: bad["f"].append("%s spells %s" % (f, m.group(0)))
for k in ("b", "c", "f"): print("%s\t%s" % (k, "; ".join(bad[k][:4])))
PY
)"
g() { printf '%s\n' "${src_out}" | awk -F'\t' -v k="$1" '$1 == k {print $2}'; }
row "(b)" "$([ -z "$(g b)" ] && echo ok)" "$([ -z "$(g b)" ] && echo "the worker units touch hardware only in usb_xhci.c's four noinline seam functions and usb_host_hw.h; usb_boot.c only through pcie_rpi4_*, usb0_prop and usb0_fetch" || g b)"
row "(c)" "$([ -z "$(g c)" ] && echo ok)" "$([ -z "$(g c)" ] && echo "no daif, ISR_EL1 or msr in the new files but smp_usb_worker.S's one msr cntkctl_el1; USBCMD written only CMD_RS, CMD_HCRST or a read with R/S cleared (INTE bit 2, HSEE bit 3 never set); IMAN written only IMAN_IP (IE bit 1 clear)" || g c)"
row "(f)" "$([ -z "$(g f)" ] && echo ok)" "$([ -z "$(g f)" ] && echo "no literal of the PCIe path in any new file" || g f)"

# (d), (e): the objects, compiled with the image's flags (no LTO, so the objects hold code)
CC="${TCBIN}/aarch64-none-elf-gcc"; OD="${TCBIN}/aarch64-none-elf-objdump"; NM="${TCBIN}/aarch64-none-elf-nm"
if [ -x "${CC}" ]; then
    de=""; ee=""
    for u in usb_boot smp_usb_ctx usb_worker usb_xhci usb_enum usb_hub; do
        fl="-O3 -mcpu=cortex-a72 -mgeneral-regs-only -ffreestanding -fno-lto -mno-outline-atomics"
        case "${u}" in usb_worker|usb_xhci|usb_enum|usb_hub) fl="${fl} -fno-jump-tables -fno-tree-switch-conversion";; esac
        "${CC}" -c ${fl} -std=gnu11 -DAMINDS_SMP=1 -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1 -I"${P}" -I"${ROOT}/include" -o "${X}/${u}.o" "${P}/${u}.c" 2> "${X}/${u}.err" \
            || { de="${de} ${u}.c does not compile ($(head -1 "${X}/${u}.err"))"; continue; }
        h="$("${OD}" -d "${X}/${u}.o" | grep -E $'\t(ldxr|stxr|ldaxr|stlxr|ldxp|stxp|ldaxp|stlxp|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*)\b' | head -2 | tr '\n' ' ')"
        [ -n "${h}" ] && de="${de} ${u}: ${h}"
        m="$("${NM}" -u "${X}/${u}.o" | grep -E ' (memset|memcpy|memmove)$' | tr '\n' ' ')"
        [ -n "${m}" ] && ee="${ee} ${u}: ${m}"
    done
    row "(d)" "$([ -z "${de}" ] && echo ok)" "$([ -z "${de}" ] && echo "no exclusive or LSE instruction in the six objects (usb_boot, smp_usb_ctx, the four worker units)" || echo "${de}" | cut -c1-200)"
    row "(e)" "$([ -z "${ee}" ] && echo ok)" "$([ -z "${ee}" ] && echo "no memset, memcpy or memmove in the six objects" || echo "${ee}")"
else
    echo "  [SKIP] (d), (e): the cross compiler ${CC} is not present"
fi

# (g) [ELF]
if [ -n "${ELF}" ]; then
    if [ -n "${DIS}" ]; then cp "${DIS}" "${X}/dis"; else "${TCBIN}/aarch64-none-elf-objdump" -d --no-show-raw-insn "${ELF}" > "${X}/dis" 2>/dev/null || { echo "[FAIL] objdump cannot read ${ELF}"; exit 2; }; fi
    g_out="$(python3 -I -B - "${X}/dis" <<'PY'
import re, sys, collections
F, cur = collections.defaultdict(list), None
for l in open(sys.argv[1], errors="replace"):
    m = re.match(r"^[0-9a-f]+ <(.+)>:$", l.strip())
    if m: cur = m.group(1); continue
    m = re.match(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{8}\s+)?(\S+)\s*(.*)$", l)
    if m and cur: F[cur].append((m.group(1), m.group(2)))
ROOTS = ['enter_one_cck.part.0', 'enter_one_cck.lto_priv.0', 'enter_one_cck.constprop.0', 'am_bus_present', 'am_bus_settle.constprop.0',
         'am_bus_instruction_boundary.constprop.0', 'am_bus_deliver_rows', 'cores_spin.lto_priv.0', 'bus_den_hand_over.lto_priv.0',
         'am_memory_read16', 'am_memory_write16']
bad = []
seen, todo = set(), [r for r in ROOTS if r in F]
if len(todo) != len(ROOTS): bad.append("missing roots: %s" % [r for r in ROOTS if r not in F])
while todo:
    f = todo.pop()
    if f in seen or f not in F: continue
    seen.add(f)
    for op, a in F[f]:
        if op in ("bl", "b") or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
            m = re.search(r"<([^>+]+)(\+0x[0-9a-f]+)?>", a)
            if m and m.group(1) != f: todo.append(m.group(1))
hit = sorted(f for f in seen if re.match(r"(usbh_|usb0_|smp_usb)", f))
if hit: bad.append("the per-line paths reach %s" % hit)
# R0573's amendment (KB-12.4): the symbols the reachable functions' instructions name: g_usb_cells (data) may be named, nothing else of the three prefixes
named, cells = set(), set()
for f in seen:
    for op, a in F[f]:
        for mm in re.finditer(r"<([^>+]+)(?:\+0x[0-9a-f]+)?>", a):
            n = mm.group(1)
            if n == "g_usb_cells": cells.add(f)
            elif re.match(r"(usbh_|usb0_|smp_usb)", n) and n != f: named.add("%s names %s" % (f, n))
if named: bad.append("the per-line paths name %s" % sorted(named)[:4])
def callers(sym):
    return sorted(set(f for f, ins in F.items() for op, a in ins if op in ("bl", "b") and re.search(r"<%s>" % re.escape(sym), a)))
c1, c2 = callers("usb0_status_field"), callers("usb0_after_status")
if not c1 or any(not c.startswith("ks_on_status") for c in c1): bad.append("usb0_status_field is called from %s, want ks_on_status only" % c1)
if not c2 or any(not c.startswith("guest_run_kickstart") for c in c2): bad.append("usb0_after_status is called from %s, want guest_run_kickstart only" % c2)
print("; ".join(bad) if bad else "OK %d functions reachable from the %d per-line roots%s; usb0_status_field from %s; usb0_after_status from %s" % (len(seen), len(ROOTS), ("; g_usb_cells named by %s" % sorted(cells)) if cells else "", c1, c2))
PY
)"
    row "(g)" "$(case "${g_out}" in OK*) echo ok;; esac)" "${g_out}"
else
    echo "  [SKIP] (g) the ELF row (no --elf given; run on U's ELF at Gate 3 and Gate 4, and by build_identity_r0568.sh)"
fi
[ "${FAIL}" = 0 ] && echo "check_usbh_structure: PASS" || echo "check_usbh_structure: FAIL"
exit "${FAIL}"
