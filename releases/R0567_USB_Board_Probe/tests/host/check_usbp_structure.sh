#!/usr/bin/env bash
#
# check_usbp_structure.sh - R0567 Gate 3, T-STRUCT (spec 11; AT-7). Model in force: Opus 5.5.
#   (a) every EDITED EXISTING file's added lines (blank lines aside) are under #ifdef AM_USB_PROBE (C: mmu.c, main.c, am_fb_rpi4.c, am_fb_rpi4.h) or inside an
#       if(AMINDS_USB_PROBE ...) block (src/hal/rpi4/CMakeLists.txt; the option() line itself and comment lines excepted), and none of their
#       lines is removed, against B (BASE below, main when Gate 3 began, R0566 merged): the current file with its AM_USB_PROBE blocks (and the
#       option() line with its R0567 comment lines) taken out must equal B's text, compared without blank lines;
#   (b) the probe's files (pcie_rpi4.c, pcie_rpi4.h, usb_probe.c, usb_probe.h) name no MMIO32, no uart0_, no asm and no mrs/msr: every
#       hardware touch is usb_probe_hw.h's (the usbp_prop wrapper of usb_probe.c calls a C function, not hardware);
#   (c) no "msr daif", daifclr, daifset, no msr to ISR_EL1 and no msr at all in the probe's files and usb_probe_hw.h; every value written
#       to USBCMD is 0, USBP_CMD_RS or USBP_CMD_HCRST (INTE, bit 2, and HSEE written 0 by the Run rmw's mask), DISABLE's write only clears
#       R/S, and IMAN is written 0 (IE, bit 1, clear);
#   (d) no ldxr/stxr/ldaxr/stlxr/cas/ldadd/swp in the probe's objects: pcie_rpi4.c and usb_probe.c compiled with the board's flags (the
#       cross compiler, -O3 -mcpu=cortex-a72 -mno-outline-atomics, without -flto so that the object holds code) and, with --elf <probe ELF>,
#       in the probe image's functions usbp_*, pcie_rpi4_*, usb_probe_run and am_fb_rpi4_probe_property;
#   (e) no memset/memcpy/memmove call in those objects (no such undefined symbol, no such call) and, with --elf, none in those functions;
#   (f) every address of the path is spelled once (Gate 2 C-4, C-7, N-13): each of the seven PCIE_RPI4_* address constants is #defined
#       exactly once in src/hal/rpi4, in pcie_rpi4.h; their values (0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000,
#       0xC0000000, compared by value, comment-blind) appear as a literal in no other probe file (usb_probe.c, usb_probe.h, pcie_rpi4.c,
#       usb_probe_hw.h) and, in mmu.c and am_fb_rpi4.c, in none of their #ifdef AM_USB_PROBE blocks (am_fb_rpi4.c's ARM_TO_VC_BUS spells
#       0xC0000000u outside the option: the VideoCore bus alias, not an address of the path);
#   (g) usb_probe.c calls no am_fb_rpi4_query_firmware_revision (Gate 2 B-2).
# [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); spec revision 5, 10.6, 2026-11-24: R0568 widens the
#  probe's directive lines in mmu.c (three: the include, the constants, the assignments) and am_fb_rpi4.c/.h to
#  `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)`; (a) and (f) accept that directive as the same block. And (a) takes R0568's OWN additions
#  out before it compares with B - its #ifdef AM_CORES_USB blocks (main.c), and in the board CMakeLists its if(AMINDS_USB_HOST ...) blocks and
#  its option() line, each with the R0568 comment lines above it - since every line R0568 adds is R0568's to account for (its T-STRUCT-U (a)),
#  not R0567's; this second part is the session's extension of 10.6's "accept the widened directive", recorded in R0568's Gate 3 record. The
#  rows' texts are otherwise unchanged.]
# Usage: bash check_usbp_structure.sh [--root <tree>] [--base <commit>] [--elf <probe aminds_rpi4_boot.elf>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE=70ea5d1235aa639a02a6307f08e934c4040354e5   # B: R0567's AT-1 commit (docs only), whose code is main 09a66ad7's (R0566 merged)
ELF=""
while [ $# -gt 0 ]; do case "$1" in --root) ROOT="$2"; shift 2;; --base) BASE="$2"; shift 2;; --elf) ELF="$2"; shift 2;; *) echo "usage"; exit 2;; esac; done
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0567_struct.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
FAIL=0
row() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
echo "=== R0567 check_usbp_structure.sh: the probe's structure (spec 11, T-STRUCT) ==="

# (a)
out="$(cd "${ROOT}" && for f in src/hal/rpi4/mmu.c src/hal/rpi4/main.c src/hal/rpi4/am_fb_rpi4.c src/hal/rpi4/am_fb_rpi4.h src/hal/rpi4/CMakeLists.txt; do
    git cat-file -e "${BASE}:${f}" 2>/dev/null || { echo "NOBASE ${f}"; continue; }
    git show "${BASE}:${f}" > "${X}/base"; cp "${f}" "${X}/cur"
    # [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0592's Gate 3, 2026-12-15 (found by its verify): the TWENTY-NINTH LAYER, the very
    #  first - R0592's pinned declared patch of each of the five files (r0542_frozen_view.py's undo_r0592) comes off FIRST, zero fuzz, before R0589's. Nothing else about the row changes.]
    python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; b = open(sys.argv[1], "rb").read(); d = v.undo_r0592(".", sys.argv[2], b) if sys.argv[2] in v.R0592_DECLARED else b; sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
        || { echo "BAD ${f}: R0592's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    # [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0589's Gate 3, 2026-12-14 (found by R0589's development pass over the
    #  verify recipe; R0573's precedent for a C block, R0583's for the CMakeLists layer): R0589 is the latest layer (the TWENTY-EIGHTH): its pinned declared patch of the board CMakeLists
    #  (r0542_frozen_view.py's undo_r0589) comes off FIRST, zero fuzz, and main.c's one #ifdef AM_CORES_UNPACED block is resolved OFF (the #else text stands: the base's exit test), before
    #  R0586's, so that (a) compares R0567's own blocks with B as before.]
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0589(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0589's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B - "${X}/cur" <<'PYU' || { echo "BAD ${f}: R0589's AM_CORES_UNPACED OFF view cannot be made"; continue; }
import re, sys
c = open(sys.argv[1], encoding="utf-8").read().split("\n"); o = []; st = []
for l in c:
    m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(.*)$", l)
    if m:
        k, a = m.group(1), m.group(2).strip()
        if k in ("ifdef", "ifndef", "if"): st.append([k == "ifdef" and a.split()[0] == "AM_CORES_UNPACED" if a else False, False])
        elif k == "else" and st: st[-1][1] = True
        if k == "endif" and st:
            x = st.pop()
            if x[0]: continue
        if k in ("ifdef", "ifndef", "if") and st[-1][0]: continue
        if k == "else" and st and st[-1][0]: continue
    if any(x[0] and not x[1] for x in st): continue
    o.append(l)
open(sys.argv[1], "w", encoding="utf-8").write("\n".join(o))
PYU
    fi
    # [Amended by ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0586's Gate 3, 2026-12-12 (found by R0586's full host ctest,
    #  CC-51; R0581's, R0582's and R0583's precedent): R0586's edit of main.c (the OFF size assertion at the measured 1,486,112, was 1,486,096, and its history line) is not under an option, so R0586
    #  is the latest layer (the TWENTY-SIXTH): its pinned declared patch (r0542_frozen_view.py's undo_r0586) comes off FIRST, zero fuzz, before R0583's and R0582's, so that (a) compares R0567's own
    #  blocks with B as before.]
    # [R0586's merge of main, 2026-12-13 (R0587 merged first, 65bf8d65): R0586's layer is now the TWENTY-SEVENTH (R0587's, config.txt only, the twenty-sixth); still the first
    #  to come off. R0587 does not touch main.c, so nothing here changes.]
    if [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0586(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0586's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B); AMENDED BY NAME at R0583's Gate 3, 2026-12-08 (found by R0583's development pass over
    #  the verify recipe; NP-10.6 (c) names the frozen-view layer but not this reader, R0581's and R0582's precedent): R0583's edit of src/hal/rpi4/CMakeLists.txt (the option AMINDS_SIMD_NEON, its
    #  refusal, the two .S sources, the definition, the banner token, --expect-simd) is computed from AMINDS_SMP, not under an option this view resolves, so R0583 is the latest layer (the TWENTY-FIFTH):
    #  its pinned declared patch (r0542_frozen_view.py's undo_r0583) comes off FIRST, zero fuzz, before R0582's and R0578's, so that (a) compares this release's own blocks with B as before.]
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0583(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0583's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); L1; AMENDED BY NAME at R0582's Gate 3, 2026-12-07 (releases/R0582_Clean_Core2/
    #  specs/clean_core2.md CC-15.12 row 10): R0582's edits of am_fb_rpi4.c, am_fb_rpi4.h and main.c (the publication's clean removed, the clean stride, fc_start's clean range and boot line, fcl / fcmax,
    #  the WARNING flip-span) are not under an option, so R0582 is the latest layer (the TWENTY-FOURTH): its pinned declared patches (r0542_frozen_view.py's undo_r0582) come off FIRST, zero fuzz,
    #  before R0581's, so that (a) compares R0567's own blocks with B as before.]
    if [ "${f}" = src/hal/rpi4/am_fb_rpi4.c ] || [ "${f}" = src/hal/rpi4/am_fb_rpi4.h ] || [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0582(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0582's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); AMENDED BY NAME at R0581's Gate 3, 2026-12-06 (found by R0581's
    #  development pass over the verify recipe; spec full_height.txt 4 had not listed it, R0575's and R0579's precedent): R0581's edits of am_fb_rpi4.c, am_fb_rpi4.h and main.c (the tall frame, the black at
    #  vpos 311, rung 3, the boot line, the copy and clean ranges) are not under an option, so R0581 is the latest layer (the TWENTY-THIRD): its pinned declared patches (r0542_frozen_view.py's undo_r0581)
    #  come off FIRST, zero fuzz, before R0579's, so that (a) compares R0567's own blocks with B as before.]
    if [ "${f}" = src/hal/rpi4/am_fb_rpi4.c ] || [ "${f}" = src/hal/rpi4/am_fb_rpi4.h ] || [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0581(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0581's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0579's Gate 3, 2026-12-04 (found by R0579's host ctest; spec visible_area.txt 4 had not listed it,
    #  R0575's precedent): R0579's edits of am_fb_rpi4.c, am_fb_rpi4.h and main.c (the composed row, the ladder, the boot line, the copy range) are not under an option, so R0579 is the latest layer (the
    #  TWENTY-FIRST): its pinned declared patches (r0542_frozen_view.py's undo_r0579) come off FIRST, zero fuzz, before R0577's and R0575's, so that (a) compares R0567's own blocks with B as before.]
    # [R0579's merge of main, 2026-12-04: R0578's layer (below, the board CMakeLists) is the twenty-first, so R0579's is now the TWENTY-SECOND; still first, and the two patch disjoint files.]
    if [ "${f}" = src/hal/rpi4/am_fb_rpi4.c ] || [ "${f}" = src/hal/rpi4/am_fb_rpi4.h ] || [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0579(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0579's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0086 A5 (R0575), RATIFIED by Francesco 2026-11-29 ("a: ratifico, due avvii (Recommended)"); spec menu_frame.txt 13.0: R0575's edits of am_fb_rpi4.c and .h (the panel's constants and the frame's draw) are not under an option,
    #  so R0575 is the latest layer (the EIGHTEENTH): its pinned declared patches (r0542_frozen_view.py's R0575_DECLARED) come off FIRST, zero fuzz, so that (a) compares R0567's own blocks with B as before. Found by R0575's verify script steps.]
    if [ "${f}" = src/hal/rpi4/am_fb_rpi4.c ] || [ "${f}" = src/hal/rpi4/am_fb_rpi4.h ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0575(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0575's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    # [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"), D3.4: the board CMakeLists carries
    #  R0570's option block (AMINDS_EXT_DRIVES, OFF) after this release's; R0570's pinned declared patch (tests/r0542_frozen_view.py's
    #  R0570_DECLARED) is reverse-applied first, zero fuzz, so that (a) compares R0567's own blocks with B as before. A missing patch, a
    #  wrong pin or a failed reverse-apply is reported as BAD.]
    # [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 1.1: R0571's edits come off first -
    #  main.c's by its AM_EXT_DRIVES OFF view (tests/r0542_frozen_view.py's off_r0571; spec 1.1 makes it the pre-R0571 text), the board
    #  CMakeLists' by R0571's pinned declared patch (R0571_DECLARED), zero fuzz - so that (a) compares R0567's own blocks with B as before.]
    # [Amended by ADR-0086 A3 and ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); spec 1.1, 13: R0572's edits come off first - the board CMakeLists' by its
    #  pinned declared patch (r0542_frozen_view.py's undo_r0572, the sixteenth layer), am_fb_rpi4.c and .h by their AM_EXT_DRIVES OFF view (off_r0571, the same resolution as main.c's) - so that (a)
    #  compares R0567's own blocks with B as before.]
    # [Amended by R0573 (ADR-0090 A3, ADR-0093), RATIFIED by Francesco 2026-11-29 at R0573 Gate 3 ("a: ratifico tutte (Recommended)", the dated notes, spec section 21; KB-3.1 had said no patch expected): R0573 is the latest layer (the seventeenth), so its pinned declared patch
    #  (r0542_frozen_view.py's undo_r0573, the board CMakeLists) comes off FIRST, before R0572's, and its #ifdef AM_CORES_USB_KBD blocks in main.c are resolved OFF (the #else text stands: the base's), as
    #  R0568's check_usbh_structure.sh (a) does; found by R0573's full verify, which stopped here. Nothing else about the row changes.]
    # [Amended by R0574 (ADR-0090 A4, ADR-0093 A1), RATIFIED by Francesco 2026-11-26; a DATED NOTE of R0574's Gate 3, 2026-11-29 (MJ-11.1 had said no declared patch): R0574 is the latest layer (the eighteenth), so its pinned
    #  declared patch of the board CMakeLists (r0542_frozen_view.py's undo_r0574) comes off FIRST, before R0573's. R0574's C edits are under AM_CORES_USB_PTR, which begins AM_CORES and is OFF in every view the frozen checks make.]
    # [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30; AMENDED BY NAME at R0576's Gate 3, 2026-12-01: R0576 is the latest layer (the nineteenth), so its pinned declared patch of the
    #  board CMakeLists (r0542_frozen_view.py's undo_r0576) comes off FIRST, before R0574's. R0576's C edits are under AM_CORES_USB_PAD, which begins AM_CORES and is OFF in every view the frozen checks make.]
    # [Amended by R0577 (ADR-0090 A6, ADR-0091 A2, ADR-0086 A6), RATIFIED by Francesco 2026-12-01; AMENDED BY NAME at R0577's Gate 3, 2026-12-01 (spec usb_default_switch.md section 7 item 19): R0577 is the latest
    #  layer (the twentieth), so its pinned declared patches of the board CMakeLists and main.c (r0542_frozen_view.py's undo_r0577) come off FIRST, before R0576's. Neither edit is under an option it could resolve
    #  away whole: the CMakeLists' computed defaults are not conditional, and main.c's one call sits next to R0568's own AM_CORES_USB hunk.]
    # [Amended by R0578 (ADR-0090 A7, ADR-0093 A3, ADR-0034 A3), RATIFIED by Francesco 2026-12-03; AMENDED BY NAME at R0578's Gate 3, 2026-12-03 (spec usb_two_players.txt revision 4, TP-3.8 (b)): R0578 is the latest
    #  layer (the twenty-first), so its pinned declared patch of the board CMakeLists (r0542_frozen_view.py's undo_r0578) comes off FIRST, before R0577's. R0578's C edits are under AM_CORES_USB_PAD2, which begins
    #  AM_CORES and is OFF in every view the frozen checks make.]
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0578(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0578's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ] || [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0577(".", sys.argv[2], open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" "${f}" \
            || { echo "BAD ${f}: R0577's declared patch is missing, differs from its pin or does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0576(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0576's declared patch does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0574(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0574's declared patch does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0573(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0573's declared patch does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B - "${X}/cur" <<'PYK' || { echo "BAD ${f}: R0573's KBD OFF view cannot be made"; continue; }
import re, sys
c = open(sys.argv[1], encoding="utf-8").read().split("\n"); o = []; st = []
for l in c:
    m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(.*)$", l)
    if m:
        k, a = m.group(1), m.group(2).strip()
        if k in ("ifdef", "ifndef", "if"): st.append([k == "ifdef" and a.split()[0] == "AM_CORES_USB_KBD" if a else False, False])
        elif k == "else" and st: st[-1][1] = True
        if k == "endif" and st:
            x = st.pop()
            if x[0]: continue
        if k in ("ifdef", "ifndef", "if") and st[-1][0]: continue
        if k == "else" and st and st[-1][0]: continue
    if any(x[0] and not x[1] for x in st): continue
    o.append(l)
open(sys.argv[1], "w", encoding="utf-8").write("\n".join(o))
PYK
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0572(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0572's declared patch does not reverse-apply"; continue; }
    fi
    case "${f}" in src/hal/rpi4/am_fb_rpi4.c|src/hal/rpi4/am_fb_rpi4.h)
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.off_r0571(open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: the AM_EXT_DRIVES OFF view cannot be made"; continue; };; esac
    if [ "${f}" = src/hal/rpi4/main.c ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.off_r0571(open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0571's AM_EXT_DRIVES OFF view cannot be made"; continue; }
    fi
    # [Amended at R0568's integration after R0571 (ADR-0092 D13.3, the order inverted; releases/R0568_USB_Enumeration/docs/gate5/integration_trial.txt):
    #  R0568's block sits after R0571's in the board CMakeLists, so R0568's pinned declared patch (tests/r0542_frozen_view.py's undo_r0568) comes off
    #  FIRST, zero fuzz, before R0571's and R0570's, which need their own text at the end of the file's block. The python below still removes any
    #  R0568 addition it finds, none after this.]
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        python3 -I -B -c 'import sys; sys.path.insert(0, "tests"); import r0542_frozen_view as v; d = v.undo_r0568(".", "src/hal/rpi4/CMakeLists.txt", open(sys.argv[1], "rb").read()); sys.exit(1) if d is None else open(sys.argv[1], "wb").write(d)' "${X}/cur" \
            || { echo "BAD ${f}: R0568's declared patch does not reverse-apply"; continue; }
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        pf71="releases/R0571_External_Drives_Board/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch"
        if [ -f "${pf71}" ] && [ "$(sha256sum "${pf71}" | cut -d' ' -f1)" = "$(grep -A8 '^R0571_DECLARED' tests/r0542_frozen_view.py | sed -n 's/.*"src\/hal\/rpi4\/CMakeLists.txt": "\([0-9a-f]\{64\}\)".*/\1/p' | head -1)" ]; then
            patch -R -F 0 -s -f -o "${X}/cur71" "${X}/cur" "${pf71}" > /dev/null 2>&1 && mv "${X}/cur71" "${X}/cur" || { echo "BAD ${f}: R0571's declared patch does not reverse-apply"; continue; }
        elif grep -q 'R0571-1' "${X}/cur"; then
            echo "BAD ${f}: R0571's declared patch is missing or differs from R0571_DECLARED's pin"; continue
        fi
    fi
    if [ "${f}" = src/hal/rpi4/CMakeLists.txt ]; then
        pf70="releases/R0570_External_Drives_Profile/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch"
        if [ -f "${pf70}" ] && [ "$(sha256sum "${pf70}" | cut -d' ' -f1)" = "$(grep -A8 '^R0570_DECLARED' tests/r0542_frozen_view.py | sed -n 's/.*"src\/hal\/rpi4\/CMakeLists.txt": "\([0-9a-f]\{64\}\)".*/\1/p' | head -1)" ]; then
            patch -R -F 0 -s -f -o "${X}/cur70" "${X}/cur" "${pf70}" > /dev/null 2>&1 && mv "${X}/cur70" "${X}/cur" || { echo "BAD ${f}: R0570's declared patch does not reverse-apply"; continue; }
        elif grep -q 'AMINDS_EXT_DRIVES' "${X}/cur"; then
            echo "BAD ${f}: R0570's declared patch is missing or differs from R0570_DECLARED's pin"; continue
        fi
    fi
    python3 -I -B - "${X}/base" "${X}/cur" "${f}" <<'PY'
import sys, re
b = open(sys.argv[1], encoding="utf-8").read().split("\n"); c = open(sys.argv[2], encoding="utf-8").read().split("\n"); f = sys.argv[3]
# THE OPTION'S BLOCKS TAKEN OUT: what remains must be the base, byte for byte (every added line under the option, none removed)
keep, n_out = [], 0
WIDE = re.compile(r"^\s*#\s*if\s+defined\s*\(\s*AM_USB_PROBE\s*\)\s*\|\|\s*defined\s*\(\s*AM_CORES_USB\s*\)")   # [R0568: the widened directive]
def r0568_comments():   # [R0568] the comment lines above an R0568 addition, up to and including the one that opens "# R0568"
    global n_out
    j = len(keep)
    while j > 0 and keep[j - 1].strip().startswith("#"):
        j -= 1
        if keep[j].strip().startswith("# R0568"):
            n_out += len(keep) - j; del keep[j:]; return
if f.endswith("CMakeLists.txt"):
    i = 0
    while i < len(c):
        s = c[i].strip()
        if re.match(r"if\s*\(\s*AMINDS_USB_HOST\b", s) or s.startswith("option(AMINDS_USB_HOST "):   # [R0568's own additions]
            r0568_comments()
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
        if re.match(r"if\s*\(\s*AMINDS_USB_PROBE\b", s) or s.startswith("option(AMINDS_USB_PROBE "):
            while keep and keep[-1].strip().startswith("#") and any("R0567" in x for x in keep[-6:]) and "R0567" in "".join(keep[-6:]):
                if not keep[-1].strip().startswith("#"): break
                keep.pop(); n_out += 1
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
    i = 0
    while i < len(c):
        if re.match(r"^\s*#\s*ifdef\s+(AM_USB_PROBE|AM_CORES_USB)\b", c[i]) or WIDE.match(c[i]):   # [R0568: the widened directive; R0568's own blocks]
            depth = 0
            while i < len(c):
                m = re.match(r"^\s*#\s*(ifdef|ifndef|if|endif)\b", c[i])
                if m and m.group(1) != "endif": depth += 1
                elif m: depth -= 1
                i += 1; n_out += 1
                if depth == 0: break
            continue
        keep.append(c[i]); i += 1
bad = []
keep = [x for x in keep if x.strip()]; b = [x for x in b if x.strip()]   # blank lines carry no code: compared without them
if keep != b:
    k = next((n for n, (x, y) in enumerate(zip(keep, b)) if x != y), min(len(keep), len(b)))
    bad.append("%s: without its AM_USB_PROBE blocks the file is not the base (first difference at base :%d: %r)" % (f, k + 1, (b[k] if k < len(b) else "<end>")[:60]))
print("%s %d" % (f, n_out))
for x in bad: print("BAD " + x)
PY
done)"
nb="$(printf '%s\n' "${out}" | grep -c '^BAD\|^NOBASE')"
row "(a)" "$([ "${nb}" = 0 ] && echo ok)" "$( [ "${nb}" = 0 ] && echo "the edited existing files' added lines are all under the option, none removed ($(printf '%s\n' "${out}" | grep -v '^BAD' | tr '\n' ';' | sed 's/;$//; s/;/; /g') added lines)" || printf '%s\n' "${out}" | grep '^BAD\|^NOBASE' | head -4 | tr '\n' ' ')"

# strip comments and strings (comment-blind reading)
strip() { python3 -I -B -c '
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
s = re.sub(r"//[^\n]*", "", s)
sys.stdout.write(re.sub(r"\"(\\.|[^\"\\\n])*\"", "\"\"", s))' "$1"; }
P="${ROOT}/src/hal/rpi4"
# (b)
hits=""
for f in pcie_rpi4.c pcie_rpi4.h usb_probe.c usb_probe.h; do
    [ -f "${P}/${f}" ] || { hits="${hits} ${f}:missing"; continue; }
    h="$(strip "${P}/${f}" | grep -nE '\bMMIO32\b|\buart0_|\b__asm__\b|\basm\b|\bmrs\b|\bmsr\b' | cut -c1-60)"
    [ -n "${h}" ] && hits="${hits} ${f}:${h}"
done
row "(b)" "$([ -z "${hits}" ] && echo ok)" "$([ -z "${hits}" ] && echo "pcie_rpi4.{c,h} and usb_probe.{c,h} name no MMIO32, uart0_, asm, mrs or msr" || echo "${hits}" | cut -c1-200)"
# (c)
c_bad=""
for f in pcie_rpi4.c pcie_rpi4.h usb_probe.c usb_probe.h usb_probe_hw.h; do
    [ -f "${P}/${f}" ] || { c_bad="${c_bad} ${f}:missing"; continue; }
    h="$(strip "${P}/${f}" | grep -niE 'daif|\bmsr\b|isr_el1[^)]*,|,\s*isr_el1' | grep -viE 'mrs %0, isr_el1' | cut -c1-60)"
    [ -n "${h}" ] && c_bad="${c_bad} ${f}:${h}"
done
if [ -f "${P}/usb_probe.c" ]; then
    c_bad="${c_bad}$(python3 -I -B - "${P}/usb_probe.c" <<'PY'
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
bad = []
calls = re.findall(r"x_(rmw|wr)\(\s*o \+ USBP_OP_USBCMD\s*,\s*([^,()]+(?:\([^()]*\))?)\s*(?:,\s*([^,()]+))?", s)
if len(calls) != 4: bad.append(" the USBCMD rmw writes are %d, want 4 (S10 halt, S10 HCRST, S11 Run, S13 Stop)" % len(calls))
for kind, a, b in calls:
    val = b.strip() if kind == "rmw" else a.strip()
    if val not in ("0u", "USBP_CMD_RS", "USBP_CMD_HCRST"): bad.append(" USBCMD written with %s" % val)
if not re.search(r"w = \(usbp_hw_rd32\(USBP_XB \+ op \+ USBP_OP_USBCMD\) & ~USBP_CMD_RS\);", s): bad.append(" DISABLE's USBCMD write is not read & ~R/S")
if len(re.findall(r"usbp_hw_wr32\(USBP_XB \+ op \+ USBP_OP_USBCMD, w\)", s)) != 1: bad.append(" DISABLE's USBCMD write not found once")
im = re.findall(r"x_wr\(\s*ir0 \+ USBP_IR_IMAN\s*,\s*([^)]+)\)", s)
if im != ["0u"]: bad.append(" IMAN written %s" % im)
m = re.search(r"#define USBP_CMD_INTE\s+0x00000004u", s)
if not m: bad.append(" USBP_CMD_INTE is not bit 2")
sys.stdout.write("".join(bad))
PY
)"
else c_bad="${c_bad} usb_probe.c is missing"   # [Gate 3 test-authoring fix: a missing file made this row PASS on B]
fi
row "(c)" "$([ -z "${c_bad}" ] && echo ok)" "$([ -z "${c_bad}" ] && echo "no DAIF or ISR_EL1 write, no msr; USBCMD written only 0, R/S or HCRST (INTE and HSEE 0), DISABLE only clears R/S, IMAN written 0" || echo "${c_bad}" | cut -c1-220)"
# (d), (e): the objects with the board's flags
CC="${TCBIN}/aarch64-none-elf-gcc"; OD="${TCBIN}/aarch64-none-elf-objdump"; NM="${TCBIN}/aarch64-none-elf-nm"
EXCL='\b(ldx[rp]|ldxr[bh]|stxr[bh]?|stxp|ldax[rp]|ldaxr[bh]|stlx[rp]|stlxr[bh]|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*)\b'
d_bad=""; e_bad=""; nobj=0
if [ -x "${CC}" ]; then
    for f in pcie_rpi4.c usb_probe.c; do
        [ -f "${P}/${f}" ] || { d_bad="${d_bad} ${f}:missing"; continue; }
        if "${CC}" -std=gnu17 -Wall -Wextra -Werror -ffreestanding -fno-builtin -mgeneral-regs-only -O3 -mcpu=cortex-a72 -mno-outline-atomics \
             -DAM_USB_PROBE=1 -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_FLIP_CUT=1 -I"${ROOT}/include" -I"${P}" -c "${P}/${f}" -o "${X}/${f}.o" 2> "${X}/${f}.err"; then
            nobj=$((nobj+1))
            h="$("${OD}" -d "${X}/${f}.o" | grep -ciE "${EXCL}")"; [ "${h}" != 0 ] && d_bad="${d_bad} ${f}: ${h} exclusive/LSE instruction(s)"
            u="$("${NM}" -u "${X}/${f}.o" | grep -E '\b(memset|memcpy|memmove)\b')"; [ -n "${u}" ] && e_bad="${e_bad} ${f}: ${u}"
        else d_bad="${d_bad} ${f}: does not compile ($(head -1 "${X}/${f}.err"))"; fi
    done
else d_bad=" the cross compiler ${CC} is missing"; fi
if [ -n "${ELF}" ]; then
    "${OD}" -d "${ELF}" | awk '/^[0-9a-f]+ <(usbp_|pcie_rpi4_|usb_probe_run|am_fb_rpi4_probe_property)/ {p=1; next} /^[0-9a-f]+ </ {p=0} p' > "${X}/elf.dis"
    nf="$("${OD}" -d "${ELF}" | grep -cE '^[0-9a-f]+ <(usbp_|pcie_rpi4_|usb_probe_run|am_fb_rpi4_probe_property)')"
    [ "${nf}" -ge 3 ] || d_bad="${d_bad} the ELF holds ${nf} probe function(s)"
    h="$(grep -ciE "${EXCL}" "${X}/elf.dis")"; [ "${h}" != 0 ] && d_bad="${d_bad} ELF: ${h} exclusive/LSE instruction(s)"
    h="$(grep -E '\bbl?\s+[0-9a-f]+ <(memset|memcpy|memmove)' "${X}/elf.dis" | head -2)"; [ -n "${h}" ] && e_bad="${e_bad} ELF: ${h}"
    elfnote=" and the ELF's ${nf} probe functions"
else elfnote=""; fi
row "(d)" "$([ -z "${d_bad}" ] && [ "${nobj}" = 2 ] && echo ok)" "$([ -z "${d_bad}" ] && echo "no exclusive or LSE instruction in the ${nobj} objects${elfnote}" || echo "${d_bad}" | cut -c1-200)"
row "(e)" "$([ -z "${e_bad}" ] && [ "${nobj}" = 2 ] && echo ok)" "$([ -z "${e_bad}" ] && echo "no memset, memcpy or memmove in the ${nobj} objects${elfnote}" || echo "${e_bad}" | cut -c1-200)"
# (f)
f_out="$(python3 -I -B - "${P}" <<'PY'
import os, re, sys
P = sys.argv[1]
def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    return re.sub(r'"(\\.|[^"\\\n])*"', '""', s)
VALS = {0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000, 0xC0000000}
NAMES = ["PCIE_RPI4_RC_BASE", "PCIE_RPI4_RC_SIZE", "PCIE_RPI4_OUT_CPU", "PCIE_RPI4_OUT_PCIE", "PCIE_RPI4_OUT_SIZE", "PCIE_RPI4_IN_SIZE", "PCIE_RPI4_DMA_LIMIT"]
bad = []
defs = {}
for f in sorted(os.listdir(P)):
    if f.endswith((".c", ".h", ".S")):
        t = strip(open(os.path.join(P, f), encoding="utf-8", errors="replace").read())
        for n in NAMES:
            for _ in re.finditer(r"^\s*#\s*define\s+%s\b" % n, t, re.M): defs.setdefault(n, []).append(f)
for n in NAMES:
    if defs.get(n) != ["pcie_rpi4.h"]: bad.append("%s defined in %s" % (n, defs.get(n)))
def lits(t):
    return [(int(m.group(1), 16), m.group(0)) for m in re.finditer(r"\b0[xX]([0-9a-fA-F]+)[uUlL]*\b", t)]
for f in ("usb_probe.c", "usb_probe.h", "pcie_rpi4.c", "usb_probe_hw.h"):
    p = os.path.join(P, f)
    if not os.path.exists(p): bad.append("%s missing" % f); continue
    for v, s in lits(strip(open(p, encoding="utf-8").read())):
        if v in VALS: bad.append("%s spells %s" % (f, s))
def blocks(t):
    out, st, keep = [], [], []
    for l in t.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(\S*)", l)
        if m and m.group(1) in ("ifdef", "ifndef", "if"):   # [R0568: the widened directive is the same block]
            st.append((m.group(1) == "ifdef" and m.group(2) == "AM_USB_PROBE") or bool(re.match(r"^\s*#\s*if\s+defined\s*\(\s*AM_USB_PROBE\s*\)\s*\|\|\s*defined\s*\(\s*AM_CORES_USB\s*\)", l))); continue
        if m and m.group(1) == "endif":
            if st: st.pop()
            continue
        if any(st): out.append(l)
    return "\n".join(out)
nblk = 0
for f in ("mmu.c", "am_fb_rpi4.c"):
    b = blocks(strip(open(os.path.join(P, f), encoding="utf-8").read()))
    nblk += bool(b.strip())
    for v, s in lits(b):
        if v in VALS: bad.append("%s's AM_USB_PROBE block spells %s" % (f, s))
if nblk != 2: bad.append("mmu.c and am_fb_rpi4.c do not both hold an AM_USB_PROBE block")
print("; ".join(bad))
PY
)"
row "(f)" "$([ -z "${f_out}" ] && echo ok)" "$([ -z "${f_out}" ] && echo "the seven PCIE_RPI4_* addresses are #defined once, in pcie_rpi4.h; their values appear in no other probe file and in no AM_USB_PROBE block of mmu.c or am_fb_rpi4.c" || echo "${f_out}" | cut -c1-220)"
# (g)
g="$( [ -f "${P}/usb_probe.c" ] && strip "${P}/usb_probe.c" | grep -c '\bam_fb_rpi4_query_firmware_revision\s*(' )"
row "(g)" "$([ "${g:-x}" = 0 ] && echo ok)" "$([ "${g:-x}" = 0 ] && echo "usb_probe.c calls no am_fb_rpi4_query_firmware_revision" || echo "usb_probe.c calls it ${g:-?} time(s) or is missing")"
[ "${FAIL}" = 0 ] && echo "check_usbp_structure: PASS" || echo "check_usbp_structure: FAIL"
exit "${FAIL}"
