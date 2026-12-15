# r0542_frozen_view.py - R0542 (ADR-0081 D16, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 3.4): THE PRE-R0542 VIEW of a file that a frozen check pins to its base. Imported by the frozen checks that
# compare src/hal/rpi4 files with a base commit (tests/check_smp_release.sh R8; tests/check_smp_barrier.sh B11, B12;
# tests/check_smp_flip.sh F3), as each was amended where it lives: "the pin holds with the option OFF; with it ON the file's diff is exactly
# that branch" (SPEC 3.4). Three mechanisms, each exact:
#   (1) the OFF view of a C, header or assembly file: every conditional whose directive names an AM_CORES* macro is resolved OFF (its ON
#       branch and its directive lines deleted, its #else branch kept without the directives); every other line is kept byte for byte.
#       R0542's src/hal/rpi4 edits are all under AM_CORES, AM_CORES_FRAME_HASH, AM_CORES_FORCE_WAIT or AM_CORES_SWITCH, which no default
#       image defines.
#   (2) R0542's comment annotations: a block that begins with "[Annotated by ADR-0081 (R0542)" and ends at the first line that ends "]"
#       (or "] */") is deleted, every deleted line being comment text (it starts with "/*" or "*"); the annotation of mmu.h's size
#       statement and link.ld's stack comment (ADR-0081 D6.5).
#   (3) a DECLARED PATCH for the two files R0542 edits that are not C or carry no conditionals - src/hal/rpi4/CMakeLists.txt (the options,
#       the refusals, the lift of refusal (11)) and tests/check_smp_release.sh (R4, R8, R13-R15, R18 amended) - in
#       releases/R0542_Denise_Core1_Board/tests/host/declared/, each pinned below by its sha256 and reverse-applied with zero fuzz: a later
#       edit of either file fails the checks that pin it until its patch is re-cut and the pin reviewed here (R0539's F3 discipline).
#
# [Annotated by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), D4 and SPEC 3.1 (S3 = sì): a THIRD LAYER in this module.
# pre_r0542 now takes R0543's declared patch off first, for the one file it edits (src/hal/rpi4/CMakeLists.txt: the computed default of
# AMINDS_SMP_CORES), in releases/R0543_Cores_Default_Flip/tests/host/declared/, pinned below by its sha256 (R0543_DECLARED) and
# reverse-applied with zero fuzz; the file then goes through R0542's declared patch (above) as before. The chain for the file is: current ->
# R0543's patch off -> R0542's patch off -> (the callers' own R0539 steps). No caller changes. The text above is not removed.]
#
# [Annotated by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.2 and SPEC 12.3: a FOURTH LAYER.
# pre_r0542 now takes R0546's declared patch off first, for the one file it edits (src/hal/rpi4/CMakeLists.txt: the three flip-core options, their
# refusals (14)-(20) (and, in Gate 3 part A only, its placeholder), the banner tokens, the definitions, the sources, and the fifteenth deny term of the cores
# default), in releases/R0546_Flip_Core/tests/host/declared/, pinned below by its sha256 (R0546_DECLARED) and reverse-applied with zero fuzz; it
# is cut against 62c53946 and RE-CUT in the freeze commit (D8.5), the previous pin recorded where it moves. The chain for the file is: current ->
# R0546's patch off -> R0543's patch off -> R0542's patch off -> (the callers' own R0539 steps). R0546's C, header and assembly edits are all
# under AM_CORES_FLIP* conditionals, which mechanism (1) already resolves OFF (the AM_CORES\w* pattern; PROTO P3b). No caller changes. The text
# above is not removed.]
#
# [Annotated by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); spec 10.1: a TWELFTH LAYER. pre_r0542
# now takes R0567's declared patch off first for mmu.c, main.c and src/hal/rpi4/CMakeLists.txt (R0567_DECLARED below). It is how the
# comparisons of tests/check_smp_release.sh R8 and tests/check_smp_barrier.sh B12 (mmu.c with the base, through unflip) and of
# check_smp_flip.sh F3 (the board CMakeLists) read the probe-carrying tree; no caller changes. The text above is not removed.]
#
# [Annotated by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"); spec 1.3: a THIRTEENTH LAYER.
# pre_r0542 now takes R0570's declared patch off first for src/hal/rpi4/CMakeLists.txt (R0570_DECLARED below: the AMINDS_EXT_DRIVES option
# and its definition block, ADR-0091 D3.4, the release's only src/hal/ change). It is how check_smp_flip.sh F3 and check_smp_barrier.sh B11
# read the tree that carries it; no caller changes. The text above is not removed.]
#
# [Annotated by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 1.3, 1.2: a FOURTEENTH LAYER.
# pre_r0542 now takes R0571's declared patch off first for src/hal/rpi4/CMakeLists.txt (R0571_DECLARED below: the refusal of
# AMINDS_EXT_DRIVES with AMINDS_DISK_MENU and the parser's source under the option). No caller changes. The text above is not removed.]
# [Annotated by ADR-0086 A3 and ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); spec 1.2: a SIXTEENTH LAYER.
# pre_r0542 now takes R0572's declared patch off first for src/hal/rpi4/CMakeLists.txt (R0572_DECLARED below: the computed default of AMINDS_EXT_DRIVES moved above
# the freeze of `_img_cfg`, its banner token, the lifted refusal R0571-1 and the new refusal R0572-1). Every C and header edit of R0572 in main.c and guest.c is inside
# #ifdef AM_EXT_DRIVES with #else keeping the base's text, which R0571_OFF's view resolves. No caller changes. The text above is not removed.]
# [Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"), with Amendment A1 RATIFIED 2026-11-24; spec
# revision 5, 10.1: a THIRTEENTH LAYER at R0568's Gate 3 base (734a6218: R0567's was the twelfth, none integrated between), a FIFTEENTH at its integration after R0570's and R0571's layers (ADR-0092 D13.3, the order inverted; its patches re-cut against the text that carries theirs). pre_r0542
# now takes R0568's declared patch off first, before R0571's, for mmu.c (the two directive lines R0568 widens - three at the merged text, the
# include of pcie_rpi4.h having its own block), main.c (its four AM_CORES_USB hunks, which sit beside R0567's and would break its zero-fuzz
# reverse), src/hal/rpi4/CMakeLists.txt (the option, its refusals, banner token, definition and sources) and tests/check_smp_release.sh (R13 and
# R15 read smp_usb_worker.S, spec 10.4; the file is pinned through the view by check_smp_barrier.sh's unflip). Its readers: check_smp_release.sh
# R8, check_smp_barrier.sh B11/B12 and check_smp_flip.sh F3. smp_entry.S and guest.c need no layer: their hunks are under AM_CORES_USB, which
# mechanism (1) resolves OFF. The patches are cut by git diff --abbrev=7 against fd3b5fe7 (whose four files are 734a6218's) and RE-CUT in any
# commit that edits the file, the previous pin recorded where it moves. No caller changes. The text above is not removed.]
# [Annotated by ADR-0058 Amendment A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); specs/visible_area.txt 4, VA-10.6: a TWENTY-FIRST LAYER, the very first.
# pre_r0542 now takes R0579's declared patch off first for src/hal/rpi4/am_fb_rpi4.c, am_fb_rpi4.h and main.c (R0579_DECLARED below: the composed row, the three-rung ladder,
# the boot line, the copy range - none under an option). Found by R0579 Gate 3's ctest (r0567_structure, r0568_structure), as R0575 found its own. No caller changes. The text above is not removed.]
# [R0579's merge of main, 2026-12-04 (R0578 frozen and merged first, 992bc2e0): R0578's layer (the board CMakeLists) is the twenty-first; R0579's becomes the TWENTY-SECOND and still comes off
# first. The two patch disjoint files, so the order changes no byte; R0579's patches are unchanged (R0578 does not edit am_fb_rpi4.c, .h or main.c).]
# [Annotated by ADR-0058 Amendment A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); specs/full_height.txt revision 3: a TWENTY-THIRD LAYER,
# the very first. pre_r0542 now takes R0581's declared patch off first for src/hal/rpi4/am_fb_rpi4.c, am_fb_rpi4.h, main.c and config.txt (R0581_DECLARED below: the tall frame, the black at vpos 311,
# the ladder's rung 3, the boot line, the clean range, the config line - none under an option). Found by R0581 Gate 3's development pass over the verify recipe (R0567's and R0568's (a), check_smp_barrier.sh
# B11 and B12); the spec's section 4 did not list it (R0575's and R0579's precedent). No caller changes. The text above is not removed.]
# [Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); L1; releases/R0582_Clean_Core2/specs/clean_core2.md revision 3, CC-15.12 row 10:
# a TWENTY-FOURTH LAYER, the very first. pre_r0542 now takes R0582's declared patch off first for src/hal/rpi4/am_fb_rpi4.c, am_fb_rpi4.h and main.c (R0582_DECLARED below: the publication's clean
# removed, am_fb_rpi4_clean_stride, fc_start's clean-range filling and boot line, fc_status's fcl / fcmax, the WARNING flip-span - none under an option), then R0581's. No caller changes. The text
# above is not removed.]
# [Annotated by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B, "a: assembly, forma B (Recommended)"); Amends row 4 (R-FLIP-DECL fires): a
# TWENTY-FIFTH LAYER, the very first. pre_r0542 now takes R0583's declared patch off first for src/hal/rpi4/CMakeLists.txt ONLY (R0583_DECLARED below: the option AMINDS_SIMD_NEON
# following AMINDS_SMP, its refusal, the two kernels and AM_SIMD_NEON on the image target, the banner token ' simd=neon', --expect-simd on the verify target - none under an option
# a frozen-view reader can turn off), then R0582's. main.c is not edited (N-4). No caller changes. The text above is not removed.]
# [Annotated by ADR-0049 Amendment A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: emendamento di ADR-0049 (Recommended)", "a: ratifico (Recommended)"); specs/spec.md AB-3.1: a
# TWENTY-SIXTH LAYER, the very first. pre_r0542 now takes R0587's declared patch off first for src/hal/rpi4/config.txt ONLY (R0587_DECLARED below: the header sentence and arm_boost=1 with
# its comment - not under an option a frozen-view reader can turn off), then R0583's (which has no config.txt entry), R0581's and the rest. A "fire" of ADR-0078 D7.2 / R-FLIP-DECL although no
# C file is touched. No caller changes. The text above is not removed.]
# [Annotated by ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); ADR-0054 D5 (the compiler's figure, measured at
# each Gate 3): a TWENTY-SIXTH LAYER, the very first. pre_r0542 now takes R0586's declared patch off first for src/hal/rpi4/main.c and src/hal/rpi4/mmu.h
# (R0586_DECLARED below: the OFF size assertion re-stated at the measured 1,486,112 with its history line, mmu.h's annotation - none under an option),
# then R0583's. No caller changes. The text above is not removed.]
# [R0586's merge of main, 2026-12-13 (R0587 frozen and merged first, 65bf8d65): R0587's layer (config.txt) is the twenty-sixth; R0586's becomes the TWENTY-SEVENTH and still comes off
# first. The two patch disjoint files (R0586's main.c and mmu.h, R0587's config.txt), so the order changes no byte; R0586's patches are unchanged (R0587 does not edit main.c or mmu.h).]
# [Annotated by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); specs/unpaced_capacity.md revision 2, AU-1, F6; ADR-0078 D7.2 / R-FLIP-DECL, one more
# layer: a TWENTY-EIGHTH LAYER, the very first. pre_r0542 now takes R0589's declared patch off first for src/hal/rpi4/CMakeLists.txt ONLY (R0589_DECLARED below: the option AMINDS_UNPACED,
# its banner token ' unpaced=on', its one closed-world refusal, AM_CORES_UNPACED and the witness line - an option no frozen-view reader turns off), then R0586's (which has no CMakeLists
# entry), R0587's, R0583's and the rest. main.c's one edit is under #ifdef AM_CORES_UNPACED, resolved OFF by mechanism (1): no main.c layer. No caller changes. The text above is not removed.]
# [Annotated by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); specs/kickstart_from_sd.txt revision 2, KS-5A; ADR-0078 D7.2 / R-FLIP-DECL, one more
# layer: a TWENTY-NINTH LAYER, the very first. pre_r0542 now takes R0592's declared patches off first for the eight files R0592 edits under src/hal/rpi4/ (R0592_DECLARED below:
# CMakeLists.txt, main.c, guest.c, guest.h, am_fb_rpi4.c, am_fb_rpi4.h, am_storage_rpi4.c, am_storage_rpi4.h - the ROM read from the card instead of embedded, the stop screen, the
# whole-file read), then R0589's, R0586's, R0587's, R0583's and the rest. No caller changes. The text above is not removed.]
import hashlib, os, re, subprocess, tempfile

DECLARED = {   # rel path -> sha256 of releases/R0542_Denise_Core1_Board/tests/host/declared/<rel with / as __>.patch
    # R0542 Part B re-cut (the K image: Part A's placeholder refusal of AMINDS_CORES_K removed, AM_CORES_SWITCH defined for it, the K
    # wrapper selected); Part A's pin was dfb697b43524df0afbdf6b2f0d185631f0260b2c6b3bbe79904d6296143dea06
    # R0542 A1 re-cut (ADR-0081 Amendment A1, RATIFIED by Francesco 2026-10-12, D18.2, D21.2: the W image's AM_DEN_DEPTH=32u, its banner
    # token cores-depth=32 and the option's help text); Part B's pin was 670fa842ba90be16c115c65c84fef5d9d0c06386e99533cc583f6cd9a5e76b24
    "src/hal/rpi4/CMakeLists.txt": "567e49c2f8c83373ec4ae922499ffb58bd007a2b1a872367f1339de2562102fb",
    "tests/check_smp_release.sh": "22f6b94e99e6aab9753dfa8ef2bb7ffe85f8adc3c2e4f973ff2279bfa8a6d80d",
}
_COND = re.compile(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$")
_CORES = re.compile(r"(?:^|[^A-Za-z0-9_])AM_CORES\w*")


def off_view(text):
    """(1): AM_CORES* conditionals resolved OFF, their directives deleted; every other line byte for byte."""
    out, st = [], []   # st: [is_cores, keep_this_branch, parent_active]
    for line in text.split("\n"):
        m = _COND.match(line)
        active = all(k for _, k, _ in st)
        if m:
            kw = m.group(1)
            if kw in ("if", "ifdef", "ifndef"):
                cores = bool(_CORES.search(m.group(2)))
                st.append([cores, (kw == "ifndef") if cores else True, active])
                if not cores and active:
                    out.append(line)
                continue
            if kw in ("else", "elif") and st:
                if st[-1][0]:
                    st[-1][1] = not st[-1][1] if kw == "else" else False
                    continue
                if active or st[-1][2]:
                    out.append(line)
                continue
            if kw == "endif" and st:
                cores = st.pop()[0]
                if not cores and all(k for _, k, _ in st):
                    out.append(line)
                continue
        if active:
            out.append(line)
    return "\n".join(out)


def strip_annotations(text):
    """(2): R0542's comment annotations deleted; None if a deleted line is not comment text."""
    lines, out, i = text.split("\n"), [], 0
    while i < len(lines):
        if "[Annotated by ADR-0081 (R0542)" in lines[i]:
            j = i
            while j < len(lines) and not re.search(r"\]\s*(\*/)?\s*$", lines[j]):
                j += 1
            block = lines[i:j + 1]
            if any(not re.match(r"^\s*(/\*|\*)", l) for l in block):
                return None
            i = j + 1
            continue
        out.append(lines[i]); i += 1
    return "\n".join(out)


def undo_declared(root, rel, data):
    """(3): the file before R0542's declared patch, or None (patch missing, pin wrong, or it does not reverse-apply with zero fuzz)."""
    pf = os.path.join(root, "releases/R0542_Denise_Core1_Board/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0542_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0543_DECLARED = {   # R0543 (ADR-0082 D4): rel path -> sha256 of releases/R0543_Cores_Default_Flip/tests/host/declared/<rel with / as __>.patch
    "src/hal/rpi4/CMakeLists.txt": "ac36a0411120348c187aadf7624eb95fec0174694be50dd43f14664d71e786d9",
}


def undo_r0543(root, rel, data):
    """R0543's declared patch (the computed default of AMINDS_SMP_CORES) reverse-applied with zero fuzz, or None (missing, pin wrong, or no fit)."""
    pf = os.path.join(root, "releases/R0543_Cores_Default_Flip/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0543_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0543_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0546_DECLARED = {   # R0546 (ADR-0084 D16.2): rel path -> sha256 of releases/R0546_Flip_Core/tests/host/declared/<rel with / as __>.patch
    # [R0546 Gate 3 part B (B2, the cut): the patch is re-cut against 62c53946 with part A's placeholder refusal removed and AM_CORES_FLIP_CUT
    #  defined; the pin moves with it. Was part A's d23b2751e421082fed4a0b315dbf6791996fbd57ed47aa4923a505bcedee4a7f. The freeze re-cuts it again (D8.5).]
    # [R0546 Gate 4 finding B1-HANG, option A (Francesco, 2026-10-16, "1"): the patch is re-cut against 62c53946 with the diagnostic kernels'
    #  research-only input AMINDS_FLIP_DIAG (the sixteenth deny term, refusals (21), the banner token, two definitions); the pin moves with it.
    #  Was part B's 8f351d3eb06914809ede2bc5f4f2b7ef42df24d8cc1b64250564585bb7a7d510.]
    # [R0546 B1-HANG option A, the second round (2026-10-17, docs/gate4_diag2_kernels.md): re-cut against 62c53946 with D4 and D5 added to
    #  AMINDS_FLIP_DIAG (the values, refusal (21)'s new row, the definitions AM_CORES_FLIP_DIAG_TRACE / _DIRECT); the pin moves with it.
    #  Was 077afb1eddc150a7762f654ea922cbb373e19865be5162364fcc777b9854e552.]
    # [R0546 B1-HANG option A, the last round (Francesco, 2026-10-17: "a"; docs/gate4_diag3_kernels.md): re-cut against 62c53946 with D6 and D7
    #  added to AMINDS_FLIP_DIAG (the values, refusal (21)'s new row, the definitions AM_CORES_FLIP_DIAG_PACE / _WATCH, the two units D6 and D7
    #  compile without LTO); the pin moves with it. Was 71910e4f0f78f0e4f6bcc75a5179649ee018d960ed867a6dda56fedaa2168c1a.]
    # [R0546 B1-HANG option A, the fourth round (Francesco, 2026-10-17: "R0546: D9 e D8"; docs/gate4_diag4_kernels.md): re-cut against 62c53946 with D9
    #  added to AMINDS_FLIP_DIAG (the value, refusal (21)'s new row, the definition AM_CORES_FLIP_DIAG_NOHOOK); D8 is not added (its layout, section 5
    #  of the record); the pin moves with it. Was 3f9e1a26f4d3c0e1671225497847061a47b73f2da9ee5d79d4cc78af883f12a3.]
    # [R0546 B1-HANG option A, the fifth round (Francesco, 2026-10-17: "R0546: D10."; docs/gate4_diag5_kernels.md): re-cut against 62c53946 with the
    #  values DA (kernel D10) and DR (kernel D10r) added to AMINDS_FLIP_DIAG (the values, refusal (21)'s new row, the definitions
    #  AM_CORES_FLIP_DIAG_HOOK / _HOOKALL, flip_diag_watch.c compiled for them, their link's WPA partition target); the pin moves with it.
    #  Was 78b259842a053aaba09afcf7cf8cc481ad3a660f9c4c101c2af70e9f2d3bc8b8.]
    # [R0546 B1-HANG, the layout lottery (Francesco, 2026-10-18: "ok test con più disposizioni"; docs/gate4_lottery.md): re-cut against 62c53946 with
    #  the input AMINDS_FLIP_LOT (U00-U15, X00-X15: the seventeenth deny term, refusals (22), the placement table and the generated link script,
    #  AM_CORES_FLIP_DIAG_NOHOOK for X, the -T line reading the script's path, link.ld's own path for every other image); the pin moves with it.
    #  Was 4df620a12528ca616e3a004bf185b5d83b40ff38d19f4bbde6e51638c4b7dd75.]
    # [R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.2; its note of 2026-10-31: the diagnostic options' removal is a freeze-time step), first
    #  commit: AMINDS_FLIP_DIAG and AMINDS_FLIP_LOT removed with their refusals (21)-(22), terms sixteen and seventeen, definitions, units and
    #  the lottery's link script; re-cut against 62c53946, the patch is part B's again, byte for byte (8f351d3e...); the pin moves with it.
    #  Was 676bfccc392d4c942ad7ebe526100a7707fe30b35c030740b46cbe95be73aaed.]
    # [R0546 Gate 5, the freeze, the default flip (ADR-0084 D8.5: "the fourth layer's patch is re-cut in the freeze commit and its sha256 pin in
    #  tests/r0542_frozen_view.py moves with it, the previous pin recorded"): re-cut against 62c53946 with AMINDS_FLIP_CORE's computed default (ON
    #  iff the cores default is ON, the effective AMINDS_SMP_CORES is ON and AMINDS_FLIP_CAL is OFF) and AMINDS_FLIP_CUT's (ON iff that default is
    #  ON and the core is); the pin moves with it. Was 8f351d3eb06914809ede2bc5f4f2b7ef42df24d8cc1b64250564585bb7a7d510.]
    "src/hal/rpi4/CMakeLists.txt": "e5e3feb6370bbf335f26edba47901107c22ee3e6da5751fe1e2c732c279726d9",
}


def undo_r0546(root, rel, data):
    """R0546's declared patch (the flip-core options, refusals, tokens, definitions, sources, the fifteenth term) reverse-applied with zero fuzz, or None (missing, pin wrong, or no fit)."""
    pf = os.path.join(root, "releases/R0546_Flip_Core/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0546_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0546_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0550_DECLARED = {   # R0550 (ADR-0058 Amendment A3): rel path -> sha256 of releases/R0550_Presented_Area/tests/host/declared/<rel with / as __>.patch
    # [R0550 Gate 3: the patch is cut against da528858 (main at the branch point; main.c unchanged since R0549's freeze) and is the whole of R0550's
    #  edit of src/hal/rpi4/main.c: the two replicas by the shipped sink's helpers, the static asserts, the copy range, the boot line and put_dec32.
    #  Unlike R0542-R0546 these edits are NOT under an AM_CORES conditional (the presented area is every image's), so mechanism (1) cannot undo them.
    #  It must be RE-CUT in any commit that edits main.c, and the pin moves with it.]
    "src/hal/rpi4/main.c": "b3f35d1c8ae1e8f872ba09656adaf47597feb4fd5e20a21a8d2158f6aad254a4",
}


def undo_r0550(root, rel, data):
    """R0550's declared patch (the presented area's edits of main.c) reverse-applied with zero fuzz, or None (missing, pin wrong, or no fit)."""
    pf = os.path.join(root, "releases/R0550_Presented_Area/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0550_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0550_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0555_DECLARED = {   # R0555 (ADR-0085 D8.2): rel path -> sha256 of releases/R0555_Spooky_Real_Time/tests/host/declared/<rel with / as __>.patch
    # [R0555 Gate 3: the patch is cut against f8cd771b (R0555's base: R0556's final code) and is the whole of R0555's edit of
    #  src/hal/rpi4/CMakeLists.txt: the AMINDS_CORES_K_ALLP option, its banner token, its refusal and its define. A CMake file has no
    #  AM_CORES conditional to resolve, so the edit is undone as a declared layer, like R0543's and R0546's.]
    "src/hal/rpi4/CMakeLists.txt": "29b15220f00aca66070ad37c63947120719bc5c3e3fc6c8a7ef2476e1a40d174",
}


def undo_r0555(root, rel, data):
    """R0555's declared patch (the K_ALLP option's edits of src/hal/rpi4/CMakeLists.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0555_Spooky_Real_Time/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0555_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0555_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0558_DECLARED = {   # R0558 (ADR-0085 Amendment A3 S1, RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"): rel path -> sha256 of releases/R0558_Spooky_Core0/tests/host/declared/<rel with / as __>.patch
    # [R0558 Gate 3: the patch is the whole of A3's edit of src/hal/rpi4/CMakeLists.txt (the AMINDS_CORES_K_PROBE option, its banner token, its refusal and its define). It comes
    #  off FIRST, before R0555's: the stacking order is A3's off, then R0555's, then R0550's, R0546's, R0543's, R0542's, zero fuzz at every step (tests/check_r0558_structure.sh pins the order).]
    "src/hal/rpi4/CMakeLists.txt": "cc33c1215dec72bc5c328b48fd23d5a84576368c42ed95d1b9efca5434ee9e1c",
}


def undo_r0558(root, rel, data):
    """R0558's declared patch (A3 S1's edits of src/hal/rpi4/CMakeLists.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0558_Spooky_Core0/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0558_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0558_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0559_DECLARED = {   # R0559 (ADR-0041 Amendment A1 D8 T6, RATIFIED by Francesco 2026-11-15, "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"): rel path -> sha256 of releases/R0559_Lazy_Audio/tests/host/declared/<rel with / as __>.patch
    # [R0559 Gate 3: each patch is the whole of A1's edit of the file, cut against 66f718b9 (R0559's base: main 8259b2d8's code): main.c's OFF size
    #  assertion re-stated at the measured figure (1,486,048, was 1,486,032) with its history paragraph, and mmu.h's size statement annotated.
    #  The OFF assertion is NOT under an AM_CORES conditional, so mechanism (1) cannot undo it: an EIGHTH LAYER, very first - A1's patch comes
    #  off before R0558's, R0555's and R0550's (main.c's own fifth layer), zero fuzz at every step. It must be RE-CUT in any commit that edits
    #  either file, and the pin moves with it.]
    "src/hal/rpi4/main.c": "1caf75de781a4c5452d7d95b5a5a203dc79b5839a746d471e2108d2e2caeae56",
    "src/hal/rpi4/mmu.h": "35733d8effac4f58854c08a7419fce52403b55dd0b32d1cd3e7589b8494f511a",
}


def undo_r0559(root, rel, data):
    """R0559's declared patch (A1's size re-statement in main.c and its annotation in mmu.h) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0559_Lazy_Audio/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0559_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0559_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0562_DECLARED = {   # [ADR-0085 Amendment A4 (R0562), RATIFIED by Francesco 2026-11-15 ("R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"), docs/adr_0085_a4_probe_draft.md] rel path -> sha256 of releases/R0562_Core0_HAL/tests/host/declared/<rel with / as __>.patch
    # [R0562 Gate 3 (revision 2: HAL-only, no src/machine edit): the patch is the whole of the core-0 probe's edit of src/hal/rpi4/CMakeLists.txt (the AMINDS_CORE0_PROBE option, its banner token, its five refusals, its define, its source and its linker wrap).
    #  It comes off FIRST, before R0558's: the stacking order is the probe's off, then A3's, then R0555's, R0550's, R0546's, R0543's, R0542's, zero fuzz at every step.]
    "src/hal/rpi4/CMakeLists.txt": "f6dcb5b3bcd75b890749e8a1823fc25b1056156d2580a95619b3a20e71c6a6c4",
}


def undo_r0562(root, rel, data):
    """R0562's declared patch (the core-0 probe's edits of src/hal/rpi4/CMakeLists.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0562_Core0_HAL/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0562_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0562_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0564_DECLARED = {   # [ADR-0086 and its Amendment A1 (R0564), RATIFIED by Francesco 2026-11-17 and 2026-11-18 ("a: ratifico (Recommended)"), spec revision 3] rel path -> sha256 of releases/R0564_Disk_Menu/tests/host/declared/<rel with / as __>.patch
    # [R0564 Gate 3: each patch is the whole of the Disk Menu's edit of the file, cut against debbe2be (R0564's base, main's code): in main.c the drive
    #  word, the catalogue's boot order and refusal print, ks_disk_swap's outcome, ks_menu_step and its helpers, the gesture block's place, the latches
    #  in ks_cut and gov_present_gated with ks_cut's dated correction, the status tokens, the panel's attach and mark; in the board CMakeLists the
    #  AMINDS_DISK_MENU option, its refusals R0564-1/-2, its banner token, its define and its sources. The edits are not under an AM_CORES
    #  conditional, so mechanism (1) cannot undo them: a NINTH LAYER, the very first - R0564's patch comes off before R0559's and R0562's, zero fuzz
    #  at every step. It must be RE-CUT in any commit that edits either file, and the pin moves with it.]
    "src/hal/rpi4/main.c": "e75eb4455610e56d9852f829c3fd4265321f5d96dc572722f8c2cbbdbb012644",
    "src/hal/rpi4/CMakeLists.txt": "1acb786a73fbd4f6569a980577d29d91159b7a42093864b21d6eb392f8c1ada1",
}


def undo_r0564(root, rel, data):
    """R0564's declared patch (the Disk Menu's edits of main.c and of the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0564_Disk_Menu/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0564_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0564_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0563_DECLARED = {   # R0563 (ADR-0023 Amendment A2, RATIFIED by Francesco 2026-11-18, "ratifico, tutte a (Recommended)"): rel path -> sha256 of releases/R0563_Eon_Interrupt_Sampling/tests/host/declared/<rel with / as __>.patch
    # [R0563 Gate 3: each patch is the whole of A2's edit of the file, cut against main 5d9acd2b's text: main.c's OFF size assertion re-stated at the
    #  measured figure (1,486,096, was 1,486,048) with its history paragraph, and mmu.h's size statement annotated. The OFF assertion is NOT under an
    #  AM_CORES conditional, so mechanism (1) cannot undo it: a NINTH LAYER, very first - A2's patch comes off before R0559's (the eighth), zero fuzz at
    #  every step. It must be RE-CUT in any commit that edits either file, and the pin moves with it.]
    # [R0563 on main after R0564's freeze (2026-11-21, R0563 Gate 3 on ADR-0023 Amendment A3): R0564 merged first, so its layer is the NINTH and
    #  R0563's the TENTH, which comes off first, before R0564's. main.c's patch is RE-CUT against main's text of main.c (R0564's), by the same
    #  method (git diff --abbrev=7, which reproduces 6403374a... from 5d9acd2b to d55e59aa byte for byte); its + and - lines equal the original's
    #  and both hunks move by +1 line. Reverse-applied with zero fuzz it gives main's main.c exactly. mmu.h's patch is unchanged (R0564 does not
    #  edit mmu.h). Was, on R0563's own base: main.c 6403374a... (cut against 5d9acd2b).]
    # [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21): A3 moves the OFF figure again (1,486,096 -> 1,486,080; main.c's
    #  assertion and its history paragraph, mmu.h's annotation), so both patches are RE-CUT against main's text by the same method; each is
    #  still the whole of R0563's edit of the file (A2's and A3's together).]
    "src/hal/rpi4/main.c": "d5f03a67452f3ae53f2c317b6c7550d67d79187129c3a3769a3406aa6daab2fe",   # A3 (was 42dc5073..., re-cut on main after R0564; was 6403374a..., cut against 5d9acd2b)
    "src/hal/rpi4/mmu.h": "a4288cffba4a4d4e6d479cab8233c5193687684c1a437b2671a60b3626895e98",   # A3 (was ce62760c..., A2)
}


def undo_r0563(root, rel, data):
    """R0563's declared patch (A2's size re-statement in main.c and its annotation in mmu.h) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0563_Eon_Interrupt_Sampling/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0563_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0563_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0565_DECLARED = {   # R0565 (ADR-0011 A1, ADR-0087, ADR-0040 A1; RATIFIED by Francesco 2026-11-22, "ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"): rel path -> sha256 of releases/R0565_Games_Corrections/tests/host/declared/<rel with / as __>.patch
    # [R0565 Gate 3: each patch is the whole of R0565's edit of the file, cut against main 09482676's text by git diff --abbrev=7: in main.c the OFF
    #  size assertion re-stated at the measured figure (1,486,096, was 1,486,080) with its history paragraph, and the annotations ADR-0040 A1 asks
    #  for (AM_KS_FIELD_US's derivation, the 50.08 drain sentence, the flip beat); in mmu.h the size statement annotated. The edits are not under an
    #  AM_CORES conditional, so mechanism (1) cannot undo them: an ELEVENTH LAYER, the very first - R0565's patch comes off before R0563's, zero fuzz
    #  at every step. It must be RE-CUT in any commit that edits either file, and the pin moves with it.]
    "src/hal/rpi4/main.c": "4fc0d1725ee1ca948a402395cc1b1210250c43c24dcffe893ff46c2c67c18731",
    "src/hal/rpi4/mmu.h": "7f75ff74b49503c56de6d8c4303ca53eab2e1bbdb0b5e734843b273e6cc08780",
}


def undo_r0565(root, rel, data):
    """R0565's declared patch (the size re-statement and ADR-0040 A1's annotations in main.c, the annotation in mmu.h) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0565_Games_Corrections/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0565_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0565_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0567_DECLARED = {   # [ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); releases/R0567_USB_Board_Probe/specs/usb_probe.md 10.1] rel path -> sha256 of releases/R0567_USB_Board_Probe/tests/host/declared/<rel with / as __>.patch
    # [R0567 Gate 3: each patch is the whole of R0567's edit of the file, cut by git diff --abbrev=7 against B's text (70ea5d12, R0567's AT-1
    #  commit, whose code is main 09a66ad7's, R0566 merged), R0563's method: in mmu.c the probe image's two Device descriptors and their derived
    #  constants, under #ifdef AM_USB_PROBE, with pcie_rpi4.h's include (ADR-0089 D3); in main.c usb_probe.h's include and the one call of
    #  usb_probe_run in kernel_main (D6.4); in the board CMakeLists the AMINDS_USB_PROBE option, its banner token, its refusals R0567-1..5, its
    #  define and its sources (D2). The edits are under AM_USB_PROBE, which mechanism (1) does not resolve (it resolves AM_CORES*): a TWELFTH
    #  LAYER, the very first - R0567's patch comes off before R0565's (main.c), R0564's (main.c, the CMakeLists) and, for mmu.c, before
    #  anything else, zero fuzz at every step. THIS IS WHERE check_smp_release.sh R8 (mmu.c with R0535's base) and check_smp_barrier.sh B12
    #  (mmu.c and mmu.h with the base) read their comparison through, and why their texts are not edited (spec 10.1): R8 reads PASS on the
    #  probe-carrying tree because this layer takes R0567's declared mmu.c hunk off. It must be RE-CUT in any commit that edits one of the
    #  three files, and the pin moves with it.]
    "src/hal/rpi4/mmu.c": "61fc21fd108f2b70eb70eca0835f8d3f65eed4cb16f89f188bf81baae3e5fe46",
    "src/hal/rpi4/main.c": "70c63e3ed15d5bf70c6b4c22d11010110dcb289095aeb7b182c07e8513238b81",
    "src/hal/rpi4/CMakeLists.txt": "4939a439c7e6cf85862a225f4a42b2f4883eed54071fdb313d02bd9a489235db",
}


def undo_r0567(root, rel, data):
    """R0567's declared patch (the USB board probe's edits of mmu.c, main.c and the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0567_USB_Board_Probe/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0567_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0567_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0570_DECLARED = {   # [ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"); releases/R0570_External_Drives_Profile/specs/external_drives_machine.txt 1.3] rel path -> sha256 of releases/R0570_External_Drives_Profile/tests/host/declared/<rel with / as __>.patch
    # [R0570 Gate 3: the patch is the whole of R0570's edit of the file, cut by git diff --abbrev=7 against B's text (74e5a65c, main at
    #  R0570's Gate 3), R0567's method: the option AMINDS_EXT_DRIVES (OFF) and `if(AMINDS_EXT_DRIVES) add_compile_definitions(AM_EXT_DRIVES=1)
    #  endif()` with their comments, after R0567's AM_USB_PROBE block. A THIRTEENTH LAYER, the very first - R0570's patch comes off before
    #  R0567's, zero fuzz. It must be RE-CUT in any commit that edits the file, and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "4f197d2581963b1863d65a488e5f2159d36c7eda8b92dbc155510665724ca672",
}


R0571_DECLARED = {   # [ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); releases/R0571_External_Drives_Board/specs/external_drives_board.txt 1.2-1.3] rel path -> sha256 of releases/R0571_External_Drives_Board/tests/host/declared/<rel with / as __>.patch
    # [R0571 Gate 3: the whole of R0571's edit of the file, cut by git diff --abbrev=7 against B's text (f7e2a83e, main at R0571's Gate 3),
    #  R0570's method: the refusal R0571-1 after R0570's option block and the target_sources of src/hal/am_xd_config.c under the option. A
    #  FOURTEENTH LAYER, the very first - R0571's patch comes off before R0570's, zero fuzz. It must be RE-CUT in any commit that edits the
    #  file, and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "02c63f6ddde4e0cb143c394f273e0b3444df08be07d719f3265a4ea400808b9f",
}


# [ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24; spec 1.1] R0571's C and header edits of src/hal/rpi4 are all inside #ifdef/#ifndef
# AM_EXT_DRIVES with #else keeping the base's text (releases/R0571_External_Drives_Board/tests/host/xd_off_view.py --check proves it file by
# file), and no default image defines the option: the OFF view of these files - every AM_EXT_DRIVES conditional resolved with the option
# undefined, its directives deleted, every other line byte for byte - is their text before R0571. Part of the FOURTEENTH LAYER, first.
# [Annotated by ADR-0086 A3 (R0572), RATIFIED by Francesco 2026-11-25: am_fb_rpi4.c and .h join the set - every R0572 edit of them is inside #ifdef AM_EXT_DRIVES with #else keeping the base text (the panel's span and write colour).]
R0571_OFF = {"src/hal/rpi4/main.c", "src/hal/rpi4/guest.c", "src/hal/rpi4/guest.h", "src/hal/rpi4/am_storage_rpi4.c", "src/hal/rpi4/am_storage_rpi4.h", "src/hal/rpi4/am_fb_rpi4.c", "src/hal/rpi4/am_fb_rpi4.h"}


def off_r0571(data):
    """the AM_EXT_DRIVES OFF view of a C or header text (bytes in, bytes out); None on an #elif inside such a conditional or unbalanced text."""
    out, st, act = [], [], True
    for l in data.decode("utf-8").split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw, rest = m.group(1), re.sub(r"/\*.*?\*/|//.*$", "", m.group(2)).strip()
            if kw in ("ifdef", "ifndef") and rest == "AM_EXT_DRIVES":
                c = (kw == "ifndef"); st.append(["x", act, c]); act = act and c; continue
            if kw in ("if", "ifdef", "ifndef"):
                st.append(["o", act])
                if act: out.append(l)
                continue
            if kw in ("else", "elif") and st and st[-1][0] == "x":
                if kw == "elif": return None
                st[-1][2] = not st[-1][2]; act = st[-1][1] and st[-1][2]; continue
            if kw == "endif" and st:
                f = st.pop()
                if f[0] == "x": act = f[1]; continue
                if f[1]: out.append(l)
                continue
            if act: out.append(l)
            continue
        if act: out.append(l)
    return None if st else "\n".join(out).encode("utf-8")


def undo_r0571(root, rel, data):
    """R0571's declared patch (the menu refusal and the parser's source in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0571_External_Drives_Board/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0571_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0571_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0586_DECLARED = {   # [ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); releases/R0586_CPU_Prefetch_Queue/specs/spec.md] rel path -> sha256 of releases/R0586_CPU_Prefetch_Queue/tests/host/declared/<rel with / as __>.patch
    # [R0586 Gate 3, 2026-12-12: R0586 edits TWO files a frozen-view reader reads, src/hal/rpi4/main.c (the OFF size assertion at 1,486,112, was 1,486,096, and its history
    #  line: am_cpu_t gains the three queue members, 100 -> 112) and src/hal/rpi4/mmu.h (the size annotation). Cut by releases/R0586_CPU_Prefetch_Queue/tests/host/
    #  recut_declared_r0586.sh (git diff --abbrev=7 against 0a8c220d, R0586's base after its merge of origin/main). A TWENTY-SIXTH LAYER, the very first - R0586's patches come
    #  off before R0583's, zero fuzz. They must be RE-CUT in any commit that edits either file (recut_declared_r0586.sh --pin); the pins move with them.]
    # [R0586's merge of main, 2026-12-13 (R0587 merged first, 65bf8d65): now the TWENTY-SEVENTH LAYER (R0587's config.txt layer is the twenty-sixth), still the very first -
    #  R0586's patches come off before R0587's; disjoint files, so no byte moves and the pins are unchanged.]
    "src/hal/rpi4/main.c": "0a9654eb62c8b46b8737da624877bf8fa5282e5d33d8cf348f14e459564809b2",
    "src/hal/rpi4/mmu.h": "15dcea8844b2654f9e61d6c0492a64dc1a8c2b581599c616409d4bb4af80e958",
}


def undo_r0586(root, rel, data):
    """R0586's declared patch (the OFF size assertion re-stated in main.c, its annotation in mmu.h) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0586_CPU_Prefetch_Queue/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0586_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0586_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0587_DECLARED = {   # [ADR-0049 Amendment A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: emendamento di ADR-0049 (Recommended)", "a: ratifico (Recommended)"); releases/R0587_ARM_Boost/specs/spec.md revision 3, AB-3.1] rel path -> sha256 of releases/R0587_ARM_Boost/tests/host/declared/<rel with / as __>.patch
    # [R0587 Gate 3, 2026-12-13: R0587 edits ONE file a frozen-view reader reads, src/hal/rpi4/config.txt (tests/check_smp_barrier.sh B12 reads it through pre_r0542). Cut by
    #  releases/R0587_ARM_Boost/tests/host/recut_declared_r0587.sh (git diff --abbrev=7 against fed1f654, main, R0587's base). A TWENTY-SIXTH LAYER, the very first - R0587's patch comes off
    #  before R0583's, R0582's and R0581's, zero fuzz. It must be RE-CUT in any commit that edits the file again (recut_declared_r0587.sh --pin); the pin moves with it.]
    "src/hal/rpi4/config.txt": "06f93908cae17086f7a0ba1935f7eec064d990298ad237f9d8292c75ff24b9bf",
}


def undo_r0587(root, rel, data):
    """R0587's declared patch (the header sentence and arm_boost=1 with its comment in src/hal/rpi4/config.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0587_ARM_Boost/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0587_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0587_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0592_DECLARED = {   # [ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); releases/R0592_Kickstart_From_SD/specs/kickstart_from_sd.txt revision 2, KS-5A] rel path -> sha256 of releases/R0592_Kickstart_From_SD/tests/host/declared/<rel with / as __>.patch
    # [R0592 Gate 3, 2026-12-15: R0592 edits NINE files a frozen-view reader reads, eight under src/hal/rpi4/ and tests/check_smp_release.sh (ROM plumbing removed). Cut by releases/R0592_Kickstart_From_SD/tests/host/recut_declared_r0592.sh
    #  (git diff --abbrev=7 against dd7689d3, main at R0592's branch point). A TWENTY-NINTH LAYER, the very first - R0592's patches come off before R0589's, zero fuzz. They must be
    #  RE-CUT in any commit that edits any of the nine files (recut_declared_r0592.sh --pin); the pins move with them.]
    "src/hal/rpi4/CMakeLists.txt": "966ad74ef67d507470071a1c8b296bc7537886010d99e359d16b426b452389fd",
    "src/hal/rpi4/main.c": "3e771297d969e977cde5417dd35055e38e0b84d0d0f7ef8da431c729f9418734",
    "src/hal/rpi4/guest.c": "d924b2f6be3a88b2f309d11004806db3283949ec816f0fe76a0f9bf0f7474e25",
    "src/hal/rpi4/guest.h": "f3d833fa5422f0ced2f443110a1e33bf8acde99c4bf26ed274322f1652db261f",
    "src/hal/rpi4/am_fb_rpi4.c": "3bd3cfcaeb3ca6683326e134aec94109c16f27c1497df5779e665435fba53017",
    "src/hal/rpi4/am_fb_rpi4.h": "c5938b56329f8eb42833b7441b5d36134c4e13305c0c4cac1bc6189fbeed30e1",
    "src/hal/rpi4/am_storage_rpi4.c": "cfcdf88c634face56a919241ddb59cadc3a1fd1603d86794aee0a6c152c8e4cf",
    "src/hal/rpi4/am_storage_rpi4.h": "d7b3c58a312d2618d4d07540bcc413a529fb583f5bbf918f3620760e9331f195",
    "tests/check_smp_release.sh": "1a247503f9d0035167fb1910e672fa47c035da0d6c1299dc29723993fbff7de7",   # [R0592 Gate 3: the NINTH file - R8 and R10's reader of the base; the spec's eight named only src/hal/rpi4/, and B12 and F3 found this one]
}


def undo_r0592(root, rel, data):
    """R0592's declared patch (the ROM read from the card: the option, the card stop and the ROM step, the stop screen, the whole-file read) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0592_Kickstart_From_SD/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0592_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0592_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0589_DECLARED = {   # [ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); releases/R0589_Unpaced_Capacity/specs/unpaced_capacity.md revision 2, AU-1, F6] rel path -> sha256 of releases/R0589_Unpaced_Capacity/tests/host/declared/<rel with / as __>.patch
    # [R0589 Gate 3, 2026-12-14: R0589 edits ONE file a frozen-view reader reads, src/hal/rpi4/CMakeLists.txt (main.c's edit is under AM_CORES_UNPACED, resolved OFF). Cut by
    #  releases/R0589_Unpaced_Capacity/tests/host/recut_declared_r0589.sh (git diff --abbrev=7 against 2c89f06c, main at R0589's branch point). A TWENTY-EIGHTH LAYER, the very first - R0589's
    #  patch comes off before R0586's (which has no CMakeLists entry; R0583's is the next to touch the file), zero fuzz. It must be RE-CUT in any commit that edits the file
    #  (recut_declared_r0589.sh --pin); the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "596137cf7b6743e980ab2beffe712d35a41198c46659a77c32e1857e90b560eb",
}


def undo_r0589(root, rel, data):
    """R0589's declared patch (the unpaced image: the option, the banner token, the refusal, the definition and the witness in src/hal/rpi4/CMakeLists.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0589_Unpaced_Capacity/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0589_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0589_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0583_DECLARED = {   # [ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"); releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-5.4-NP-5.7; Amends row 4] rel path -> sha256 of releases/R0583_NEON_Paths/tests/host/declared/<rel with / as __>.patch
    # [R0583 Gate 3, 2026-12-08: R0583 edits ONE file a frozen-view reader reads, src/hal/rpi4/CMakeLists.txt. Cut by releases/R0583_NEON_Paths/tests/host/recut_declared_r0583.sh
    #  (git diff --abbrev=7 against 67965c5d, R0583's base after its merge of origin/main). A TWENTY-FIFTH LAYER, the very first - R0583's patch comes off before R0582's (which has no
    #  CMakeLists entry; R0578's is the next to touch the file), zero fuzz. It must be RE-CUT in any commit that edits the file (recut_declared_r0583.sh --pin); the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "9eab8b36d17015efa00ec97b78a53b6dd0c90ce6f2077f15d1deadb1ea9f59c6",
}


def undo_r0583(root, rel, data):
    """R0583's declared patch (the NEON kernels in the image: the option, the refusal, the sources, the definition, the banner token, --expect-simd in src/hal/rpi4/CMakeLists.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0583_NEON_Paths/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0583_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0583_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0582_DECLARED = {   # [ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); releases/R0582_Clean_Core2/specs/clean_core2.md revision 3, CC-15.12 row 10] rel path -> sha256 of releases/R0582_Clean_Core2/tests/host/declared/<rel with / as __>.patch
    # [R0582 Gate 3, 2026-12-07: R0582 edits THREE files a frozen-view reader reads, none under an option - am_fb_rpi4.c (the publication cleans nothing; its dsb sy; am_fb_rpi4_clean_stride),
    #  am_fb_rpi4.h (the publication's doc; the stride's declaration) and main.c (fc_start's clean range and boot line, fc_status's fcl / fcmax, fc_field's WARNING flip-span). Cut by
    #  releases/R0582_Clean_Core2/tests/host/recut_declared_r0582.sh (git diff --abbrev=7 against B = 7bd62868, R0581's head). A TWENTY-FOURTH LAYER, the very first - R0582's patches come off
    #  before R0581's, zero fuzz, so the file they hand on is B's. smp_flip_cells.h, smp_flip_worker_main.c and core0_probe.h have no patch (no reader fails on them). They must be RE-CUT in
    #  any commit that edits one of the three files (recut_declared_r0582.sh --pin); the pins move with them.]
    "src/hal/rpi4/am_fb_rpi4.c": "c4e8134ee5d43e5f176ed2c8c1325ee8d385555ddb043d9aa093d088f41c4cd1",
    "src/hal/rpi4/am_fb_rpi4.h": "627734f6fbf75f2fde0203b89cafcc666396a11c9ea248c85ca473de9fb6154d",
    "src/hal/rpi4/main.c": "6114f94c978d79882b284df1d6651cf99b519b9ab7514d0a00ab8ed2ecc5a366",
}


def undo_r0582(root, rel, data):
    """R0582's declared patch (the publication's clean removed, the clean stride, fc_start's clean range and boot line, fcl / fcmax, the WARNING flip-span in am_fb_rpi4.c / .h and main.c) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0582_Clean_Core2/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0582_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0582_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0581_DECLARED = {   # [ADR-0058 Amendment A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); releases/R0581_Full_Height/specs/full_height.txt revision 3] rel path -> sha256 of releases/R0581_Full_Height/tests/host/declared/<rel with / as __>.patch
    # [R0581 Gate 3, 2026-12-06 (found by the development pass over the verify recipe: R0567's check_usbp_structure.sh (a), R0568's check_usbh_structure.sh (a), tests/check_smp_barrier.sh B11 and B12; the spec's
    #  section 4 did not list this layer, R0575's and R0579's precedent): R0581 edits FOUR files and none under an option - am_fb_rpi4.c (the tall frame's sinks, the black at vpos 311, rung 3, the boot line,
    #  the clean range), am_fb_rpi4.h (A6's constants and helpers), main.c (efficient_on_line / lut_on_line, the copy range) and config.txt (the header sentence and max_framebuffer_height=1500). Cut by
    #  releases/R0581_Full_Height/tests/host/recut_declared_r0581.sh (git diff --abbrev=7 against B = f6cf921e, the ratified commit). A TWENTY-THIRD LAYER, the very first - R0581's patches come off before
    #  R0579's (am_fb_rpi4.c / .h, main.c) and before R0554's config.txt hunk (check_smp_barrier.sh B12), zero fuzz, so the file they hand on is B's. flip_cal.c (annotation only) has no patch. They must be
    #  RE-CUT in any commit that edits one of the four files (recut_declared_r0581.sh --pin); the pins move with them.]
    "src/hal/rpi4/am_fb_rpi4.c": "5e755548b3930f7f063f42fa1a04cb9c16bf38d585ed3823c7d543f97c6ce1cc",
    "src/hal/rpi4/am_fb_rpi4.h": "0b727d1b2838ce2ff5b823879c333959429f3ac2a8573952a4a71e4286e97df5",
    "src/hal/rpi4/main.c": "863928f15ce47299185e5fc77b153464e226ae048e23993a63708674f141a5de",
    "src/hal/rpi4/config.txt": "83e36219ee2505c63a1db5207731db79b91321a6bc5d3e0f876d8406808b6688",
}


def undo_r0581(root, rel, data):
    """R0581's declared patch (the tall frame, the black at vpos 311, rung 3, the boot line, the clean range and the copy range in am_fb_rpi4.c / .h and main.c; the config line in config.txt) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0581_Full_Height/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0581_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0581_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0579_DECLARED = {   # [ADR-0058 Amendment A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); releases/R0579_Visible_Area/specs/visible_area.txt 4, VA-10.6] rel path -> sha256 of releases/R0579_Visible_Area/tests/host/declared/<rel with / as __>.patch
    # [R0579 Gate 3, 2026-12-04 (found by the host ctest: R0567's check_usbp_structure.sh (a) and R0568's check_usbh_structure.sh (a); the spec's section 4 did not list this layer, R0575's precedent): R0579 edits
    #  THREE files in code and none under an option - am_fb_rpi4.c (fb_on_line's tail and head, the ladder, the boot line), am_fb_rpi4.h (A5's constants and helpers) and main.c (efficient_on_line / lut_on_line, the
    #  copy range). Cut by releases/R0579_Visible_Area/tests/host/recut_declared_r0579.sh (git diff --abbrev=7 against B = d8301e3e). A TWENTY-FIRST LAYER at Gate 3, now the TWENTY-SECOND since R0578's merge (2026-12-04, R0579's merge of main: R0578's layer is the twenty-first; the two patch disjoint files - R0578's the board CMakeLists, R0579's am_fb_rpi4.c, .h and main.c - so their order changes no byte), the very first - R0579's patches come off before R0577's
    #  (main.c) and R0575's (am_fb_rpi4.c / .h), zero fuzz, so the file they hand on is B's. flip_cal.c's one annotation line has no patch (no frozen-view check reads it). They must be RE-CUT in any commit that
    #  edits one of the three files (recut_declared_r0579.sh --pin), and against the new base after R0578's integration; the pins move with them.]
    "src/hal/rpi4/am_fb_rpi4.c": "6b5bc137514623b3a4a954a4b08d403ad2256f9d9864700ae373f9750d10768d",
    "src/hal/rpi4/am_fb_rpi4.h": "40611189b83d5897e6355046a1ec45ff99d35e135867c86f0fbac33786df303b",
    "src/hal/rpi4/main.c": "5c9b1e6cc0449d4c3568901a6fd4a8ec18b5eccc2ff5b66046e611a6d439686c",
}


def undo_r0579(root, rel, data):
    """R0579's declared patch (the composed row, the ladder, the boot line and the copy range in am_fb_rpi4.c / .h and main.c) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0579_Visible_Area/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0579_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0579_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0578_DECLARED = {   # [ADR-0090 Amendment A7, ADR-0093 Amendment A3 and ADR-0034 Amendment A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); releases/R0578_USB_Two_Players/specs/usb_two_players.txt revision 4, TP-3.8 (a)] rel path -> sha256 of releases/R0578_USB_Two_Players/tests/host/declared/<rel with / as __>.patch
    # [R0578 Gate 3, 2026-12-03 (AMENDED BY NAME; the consumers named in TP-3.8 (b): tests/check_cores_default.sh CD1, check_usbh_structure.sh (a), check_usbp_structure.sh (a); tests/check_smp_barrier.sh B11 and
    #  tests/check_smp_flip.sh F3 call pre_r0542 and need no edit): the C and header files need no patch (every R0578 line is under AM_CORES_USB_PAD2, which begins AM_CORES and is resolved OFF), but the board
    #  CMakeLists carries R0578's edit (the option AMINDS_USB_PAD2, its computed default, the refusal R0578-1, the macro on every unit, the banner token: TP-3.1-3.4). Cut by
    #  releases/R0578_USB_Two_Players/tests/host/recut_declared_r0578.sh (git diff --abbrev=7 against B = 16762947, main at Gate 3's start). A TWENTY-FIRST LAYER, the very first - R0578's patch comes off
    #  before R0577's, zero fuzz, so the file it hands on is B's. It must be RE-CUT in any commit that edits the file (recut_declared_r0578.sh --pin), and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "689561edb5c663f982e3e78d402915552fe289b00ef5e018fa527b13c7729e5e",
}


def undo_r0578(root, rel, data):
    """R0578's declared patch (the board CMakeLists' option AMINDS_USB_PAD2, its default, its refusal, its macro and its banner token) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0578_USB_Two_Players/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0578_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0578_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0577_DECLARED = {   # [ADR-0090 Amendment A6, ADR-0091 Amendment A2 and ADR-0086 Amendment A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); releases/R0577_USB_Default_Switch/specs/usb_default_switch.md section 7 items 1-2, DS-3.8, 16.2] rel path -> sha256 of releases/R0577_USB_Default_Switch/tests/host/declared/<rel with / as __>.patch
    # [R0577 Gate 3, 2026-12-01 (AMENDED BY NAME; the consumers named in SPEC 7 items 1, 16-20: tests/check_cores_default.sh CD1, tests/check_smp_barrier.sh B11, tests/check_smp_flip.sh F3, check_usbh_structure.sh (a),
    #  check_usbp_structure.sh (a)): R0577 edits TWO files and neither under an option - the board CMakeLists (the computed defaults of the four USB options, the drives' deny term and R0572-1 gone, R0568-2 and R0568-4
    #  widened, their comments) and main.c (the one call usb0_status_field() in the no-flip branch of the status line, DS-5.9: under AM_CORES_USB, which the OFF view resolves away, but the declared-patch chain is
    #  zero-fuzz and the hunk sits next to R0568's own AM_CORES_USB hunk, SPEC 7 item 2, C-3). Cut by releases/R0577_USB_Default_Switch/tests/host/recut_declared_r0577.sh (git diff --abbrev=7 against B = 68bfb0a5,
    #  main after R0576's merge). A TWENTIETH LAYER, the very first - R0577's patches come off before R0576's (and, for main.c, before R0568's), zero fuzz, so the file they hand on is B's. They must be RE-CUT in any
    #  commit that edits either file (recut_declared_r0577.sh --pin), and the pins move with them.]
    "src/hal/rpi4/CMakeLists.txt": "855d75a6f18f2356d8e92c19e1229df5daca908b93a79b70af3727d1ab6499c4",
    "src/hal/rpi4/main.c": "7cbbe4ddf8252b6ac86d15e53b8581e76eadb229195b002e568da8b4e4725a94",
}


def undo_r0577(root, rel, data):
    """R0577's declared patch (the board CMakeLists' computed USB defaults and widened refusals; main.c's one usb0_status_field() call) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0577_USB_Default_Switch/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0577_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0577_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0576_DECLARED = {   # [ADR-0090 Amendment A5 and ADR-0093 Amendment A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); releases/R0576_USB_Other_Pads/specs/usb_other_pads.md OP-3] rel path -> sha256 of releases/R0576_USB_Other_Pads/tests/host/declared/<rel with / as __>.patch
    # [R0576 Gate 3, 2026-12-01 (AMENDED BY NAME; found by tests/check_cores_default.sh CD1, tests/check_smp_flip.sh F3, tests/check_smp_barrier.sh B11, check_usbh_structure.sh (a) and check_usbp_structure.sh (a), as R0573 and R0574
    #  found): the C files need no patch (every R0576 line is under AM_CORES_USB_PAD, which begins AM_CORES and is resolved OFF), but the board CMakeLists carries R0576's edit (the AMINDS_USB_PAD option, the refusal R0576-1,
    #  the banner token, the compile definition and the selection's source with the walk's flags: OP-3.1-3.6). Cut by releases/R0576_USB_Other_Pads/tests/host/recut_declared_r0576.sh (git diff --abbrev=7 against
    #  B = 365e22b7, main after R0574's merge). A NINETEENTH LAYER, the very first - R0576's patch comes off before R0574's, zero fuzz, so the file it hands on is B's. It must be RE-CUT in any commit that edits the
    #  file (recut_declared_r0576.sh --pin), and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "0629a4a03764b41f780bd7df31e3d76e18a713d217873866f4ce93fe34b310b2",
}


def undo_r0576(root, rel, data):
    """R0576's declared patch (the pad option, refusal, banner token, definition, the selection's source and the walk's flags in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0576_USB_Other_Pads/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0576_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0576_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0574_DECLARED = {   # [ADR-0090 Amendment A4 and ADR-0093 Amendment A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); releases/R0574_USB_Mouse_Joystick/specs/usb_mouse_joystick.md MJ-3, MJ-11.1] rel path -> sha256 of releases/R0574_USB_Mouse_Joystick/tests/host/declared/<rel with / as __>.patch
    # [R0574 Gate 3, 2026-11-29 (a dated note; found by tests/check_cores_default.sh CD1, tests/check_smp_flip.sh F3, tests/check_smp_barrier.sh B11, check_usbh_structure.sh (a) and check_usbp_structure.sh (a)): MJ-11.1 said
    #  "no declared patch" because AM_CORES_USB_PTR begins AM_CORES, and the C files indeed need none; but the board CMakeLists carries R0574's edit (the AMINDS_USB_PTR option, the refusal R0574-1, the banner token,
    #  the compile definition and the pointing sources and flags: MJ-3.2, MJ-3.5, MJ-3.8), exactly as R0573 found for its own (R0573_DECLARED). Cut by releases/R0574_USB_Mouse_Joystick/tests/host/recut_declared_r0574.sh
    #  (git diff --abbrev=7 against B = 770167b9, main after R0573's merge). An EIGHTEENTH LAYER, the very first - R0574's patch comes off before R0573's, zero fuzz, so the file it hands on is B's. It must be RE-CUT in any
    #  commit that edits the file (recut_declared_r0574.sh --pin), and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "58499c54bc3b951f4926d81ff447ea55b9e40fe90d8fa5acac6de76d2bc2a55e",
}


def undo_r0574(root, rel, data):
    """R0574's declared patch (the pointing option, refusal, banner token, definition, sources and flags in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0574_USB_Mouse_Joystick/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0574_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0574_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0573_DECLARED = {   # [ADR-0090 Amendment A3 and ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); releases/R0573_USB_Keyboard/specs/usb_keyboard.md KB-3, KB-12] rel path -> sha256 of releases/R0573_USB_Keyboard/tests/host/declared/<rel with / as __>.patch
    # [R0573 Gate 3 (found by tests/check_cores_default.sh CD1, tests/check_smp_flip.sh F3 and check_usbh_structure.sh (a): the spec expected no patch, KB-3.1, and the C files indeed need none -
    #  AM_CORES_USB_KBD begins AM_CORES - but the board CMakeLists carries R0573's edit: the AMINDS_USB_KBD option, the refusal R0573-1, the lifted R0568-6 condition, the banner token, the
    #  compile definition and the keyboard sources (KB-3.10)). Cut by releases/R0573_USB_Keyboard/tests/host/recut_declared_r0573.sh (git diff --abbrev=7 against B = c9242d33). A
    #  SEVENTEENTH LAYER, the very first - R0573's patch comes off before R0572's, zero fuzz, so the file it hands on is B's. It must be RE-CUT in any commit that edits the file
    #  (recut_declared_r0573.sh --pin), and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "c51de43a6a5394beaf51fd2f6124da552311425b8f231576a2db45cccf7e57ee",
}


def undo_r0573(root, rel, data):
    """R0573's declared patch (the keyboard's option, refusal, banner token, definition and sources in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0573_USB_Keyboard/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0573_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0573_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0575_DECLARED = {   # [ADR-0086 Amendment A5 (R0575), RATIFIED by Francesco 2026-11-29 ("a: ratifico, due avvii (Recommended)"); releases/R0575_Menu_Frame/specs/menu_frame.txt 1.4, 13] rel path -> sha256 of releases/R0575_Menu_Frame/tests/host/declared/<rel with / as __>.patch
    # [R0575 Gate 3 (found by the verify chain's script steps: R0567's check_usbp_structure.sh (a) and R0568's check_usbh_structure.sh (a)): the panel's constants and the frame's draw in am_fb_rpi4.c and .h are NOT under an option,
    #  so those two checks, which compare the files with their own bases (B of R0567, B of R0568), find R0575's text. Cut by releases/R0575_Menu_Frame/tests/host/recut_declared_r0575.sh (git diff --abbrev=7 against B = 770167b9). An
    #  EIGHTEENTH LAYER, the very first - R0575's patches come off before R0573's and R0572's, zero fuzz, so the file they hand on is B's. They must be RE-CUT in any commit that edits either file
    #  (recut_declared_r0575.sh --pin), and the pins move with them.]
    "src/hal/rpi4/am_fb_rpi4.c": "f2e3b8be746a155bf7a26e1fa9808f431ac199b6cef9ecfc2f106bf2a4a71038",
    "src/hal/rpi4/am_fb_rpi4.h": "8c8a482a352a9dec5a08f52b4264d442f6e7f56988ef34ad9f8c094cfdb3eb53",
}


def undo_r0575(root, rel, data):
    """R0575's declared patch (the panel's constants and the frame's draw in am_fb_rpi4.c / .h) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0575_Menu_Frame/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0575_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0575_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


def undo_r0572(root, rel, data):
    """R0572's declared patch (the computed default of AMINDS_EXT_DRIVES, its banner token and its refusals in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0572_External_Drives_Menu/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0572_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0572_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


def undo_r0570(root, rel, data):
    """R0570's declared patch (the AMINDS_EXT_DRIVES option and its definition block in the board CMakeLists) reverse-applied with zero fuzz, or None."""
    pf = os.path.join(root, "releases/R0570_External_Drives_Profile/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0570_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0570_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


R0572_DECLARED = {   # [ADR-0086 Amendment A3 and ADR-0091 Amendment A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); releases/R0572_External_Drives_Menu/specs/external_drives_menu.txt 1.2, 9.1-9.2] rel path -> sha256 of releases/R0572_External_Drives_Menu/tests/host/declared/<rel with / as __>.patch
    # [R0572 Gate 3: the whole of R0572's edit of the board CMakeLists, cut by git diff --abbrev=7 against B's text (f53ce3b4, main at R0572's Gate 3, after R0568's and
    #  R0571's freeze-merges): the computed default and the declaration of AMINDS_EXT_DRIVES above the freeze of `_img_cfg`, the banner token, the lifted refusal R0571-1,
    #  the new refusal R0572-1 and the configure witness. A SIXTEENTH LAYER, the very first - R0572's patch comes off before R0568's, zero fuzz, so the file it hands on is
    #  B's. It must be RE-CUT in any commit that edits the file, and the pin moves with it.]
    "src/hal/rpi4/CMakeLists.txt": "4e66b2495fadcbece5061f68eb338b39d362f383fe963a47c486f0c3f855f7f5",
}


R0568_DECLARED = {   # [ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); releases/R0568_USB_Enumeration/specs/usb_host.md 10.1] rel path -> sha256 of releases/R0568_USB_Enumeration/tests/host/declared/<rel with / as __>.patch
    "src/hal/rpi4/mmu.c": "c7ddad4359b2a1d60aabf165b864719ec1e3c7c4fd55a3f834b3f1f63f3fc754",
    "src/hal/rpi4/main.c": "faed338677ea07a5fe9fdbe60ab10e430d129fd8d6b0d33d97d2a7c0af216cf4",
    "src/hal/rpi4/CMakeLists.txt": "23dd81daa06b78a591ec00064a62c098da83762b160634648ae06833e64fda12",
    "tests/check_smp_release.sh": "b6ee7f77119d0127de49c95675cdced4a95fa9aae24c234c8984a0a8827da88e",
}


def undo_r0568(root, rel, data):
    """R0568's declared patch (the USB host's edits of mmu.c, main.c, the board CMakeLists and check_smp_release.sh) reverse-applied with zero fuzz, or None (missing, pin wrong, or no fit)."""
    pf = os.path.join(root, "releases/R0568_USB_Enumeration/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf) or hashlib.sha256(open(pf, "rb").read()).hexdigest() != R0568_DECLARED[rel]:
        return None
    d = tempfile.mkdtemp(prefix="r0568_undo.")
    try:
        cur = os.path.join(d, "cur"); out = os.path.join(d, "out")
        open(cur, "wb").write(data)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf], capture_output=True)
        return open(out, "rb").read() if r.returncode == 0 else None
    finally:
        subprocess.run(["rm", "-rf", d])


def pre_r0542(root, rel, data):
    """the file's bytes as they were before R0542 (bytes in, bytes or None out); [Annotated by ADR-0082 (R0543)] R0543's declared patch, where it has one, comes off first (the third layer). [Annotated by ADR-0084 (R0546)] R0546's, where it has one, comes off before it (the fourth layer)."""
    if rel in R0592_DECLARED:   # [Annotated by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15] a TWENTY-NINTH LAYER, the very first: R0592's eight src/hal/rpi4 edits come off before R0589's
        data = undo_r0592(root, rel, data)
        if data is None:
            return None
    if rel in R0589_DECLARED:   # [Annotated by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14] a TWENTY-EIGHTH LAYER, the very first: R0589's board CMakeLists edit comes off before R0586's
        data = undo_r0589(root, rel, data)
        if data is None:
            return None
    if rel in R0586_DECLARED:   # [Annotated by ADR-0035 A1 (R0586), RATIFIED by Francesco 2026-12-12] a TWENTY-SEVENTH LAYER (the twenty-sixth at Gate 3; renumbered at R0586's merge of main, 2026-12-13), the very first: R0586's main.c and mmu.h size edits come off before R0587's
        data = undo_r0586(root, rel, data)
        if data is None:
            return None
    if rel in R0587_DECLARED:   # [Annotated by ADR-0049 A1 (R0587), RATIFIED by Francesco 2026-12-13] a TWENTY-SIXTH LAYER, the very first: R0587's config.txt edit (the header sentence, arm_boost=1) comes off before R0583's
        data = undo_r0587(root, rel, data)
        if data is None:
            return None
    if rel in R0583_DECLARED:   # [Annotated by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08] a TWENTY-FIFTH LAYER, the very first: R0583's board CMakeLists edit comes off before R0582's
        data = undo_r0583(root, rel, data)
        if data is None:
            return None
    if rel in R0582_DECLARED:   # [Annotated by ADR-0084 A-4 (R0582), RATIFIED by Francesco 2026-12-07] a TWENTY-FOURTH LAYER, the very first: R0582's am_fb_rpi4.c, .h and main.c edits come off before R0581's
        data = undo_r0582(root, rel, data)
        if data is None:
            return None
    if rel in R0581_DECLARED:   # [Annotated by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06] a TWENTY-THIRD LAYER, the very first: R0581's am_fb_rpi4.c, .h, main.c and config.txt edits come off before R0579's
        data = undo_r0581(root, rel, data)
        if data is None:
            return None
    if rel in R0579_DECLARED:   # [Annotated by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04] a TWENTY-SECOND LAYER (the twenty-first at Gate 3; renumbered at R0579's merge of main, 2026-12-04), the very first: R0579's am_fb_rpi4.c, .h and main.c edits come off before R0577's
        data = undo_r0579(root, rel, data)
        if data is None:
            return None
    if rel in R0578_DECLARED:   # [Annotated by ADR-0090 A7, ADR-0093 A3 and ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03] a TWENTY-FIRST LAYER, the very first: R0578's board CMakeLists edit comes off before R0577's
        data = undo_r0578(root, rel, data)
        if data is None:
            return None
    if rel in R0577_DECLARED:   # [Annotated by ADR-0090 A6, ADR-0091 A2 and ADR-0086 A6 (R0577), RATIFIED by Francesco 2026-12-01] a TWENTIETH LAYER, the very first: R0577's board CMakeLists and main.c edits come off before R0576's
        data = undo_r0577(root, rel, data)
        if data is None:
            return None
    if rel in R0576_DECLARED:   # [Annotated by ADR-0090 A5 and ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30] a NINETEENTH LAYER, the very first: R0576's board CMakeLists edit comes off before R0574's
        data = undo_r0576(root, rel, data)
        if data is None:
            return None
    if rel in R0574_DECLARED:   # [Annotated by ADR-0090 A4 and ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26] an EIGHTEENTH LAYER, the very first: R0574's board CMakeLists edit comes off before R0573's
        data = undo_r0574(root, rel, data)
        if data is None:
            return None
    if rel in R0573_DECLARED:   # [Annotated by ADR-0090 A3 and ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26] a SEVENTEENTH LAYER, the very first: R0573's board CMakeLists edit comes off before R0572's
        data = undo_r0573(root, rel, data)
        if data is None:
            return None
    if rel in R0572_DECLARED:   # [Annotated by ADR-0086 A3 and ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25] a SIXTEENTH LAYER, the very first: R0572's board CMakeLists edit comes off before R0568's
        data = undo_r0572(root, rel, data)
        if data is None:
            return None
    if rel in R0568_DECLARED:   # [Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23] a FIFTEENTH LAYER, the very first (R0568 integrated after R0570 and R0571, ADR-0092 D13.3; its patches re-cut against the text that carries theirs): the USB host's declared patch of mmu.c, main.c, the board CMakeLists and check_smp_release.sh comes off before R0571's
        data = undo_r0568(root, rel, data)
        if data is None:
            return None
    if rel in R0571_OFF:        # [Annotated by ADR-0092 (R0571)] the FOURTEENTH LAYER for R0571's C and header files: their AM_EXT_DRIVES OFF view
        data = off_r0571(data)
        if data is None:
            return None
    if rel in R0571_DECLARED:   # [Annotated by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24] a FOURTEENTH LAYER, the very first: R0571's board CMakeLists edit comes off before R0570's
        data = undo_r0571(root, rel, data)
        if data is None:
            return None
    if rel in R0570_DECLARED:   # [Annotated by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24] a THIRTEENTH LAYER, the very first: the AMINDS_EXT_DRIVES option block comes off before R0567's
        data = undo_r0570(root, rel, data)
        if data is None:
            return None
    if rel in R0567_DECLARED:   # [Annotated by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23] a TWELFTH LAYER, the very first: the USB board probe's declared patch of mmu.c, main.c and the board CMakeLists comes off before R0565's (the layer R8 and B12 read mmu.c through)
        data = undo_r0567(root, rel, data)
        if data is None:
            return None
    if rel in R0565_DECLARED:   # [Annotated by R0565 (ADR-0011 A1, ADR-0087, ADR-0040 A1)] an ELEVENTH LAYER, the very first: R0565's declared patch of main.c and mmu.h comes off before R0563's
        data = undo_r0565(root, rel, data)
        if data is None:
            return None
    if rel in R0563_DECLARED:   # [Annotated by ADR-0023 A2 (R0563)] a NINTH LAYER on its own base, the TENTH on main after R0564's freeze (2026-11-21), the very first: A2's (A3's) declared patch of main.c and mmu.h comes off before R0564's
        data = undo_r0563(root, rel, data)
        if data is None:
            return None
    if rel in R0564_DECLARED:   # [Annotated by ADR-0086 and A1 (R0564), RATIFIED by Francesco 2026-11-17 and 2026-11-18] a NINTH LAYER, the very first: the Disk Menu's declared patch of main.c and the board CMakeLists comes off before R0559's and R0562's
        data = undo_r0564(root, rel, data)
        if data is None:
            return None
    if rel in R0559_DECLARED:   # [Annotated by ADR-0041 A1 (R0559)] an EIGHTH LAYER, very first: A1's declared patch of main.c and mmu.h comes off before anything else
        data = undo_r0559(root, rel, data)
        if data is None:
            return None
    if rel in R0562_DECLARED:   # [Annotated by ADR-0085 A4 (R0562), RATIFIED by Francesco 2026-11-15] an EIGHTH LAYER, the very first: the core-0 probe's declared patch of the board CMakeLists comes off before A3's
        data = undo_r0562(root, rel, data)
        if data is None:
            return None
    if rel in R0558_DECLARED:   # [Annotated by ADR-0085 A3 (R0558)] a SEVENTH LAYER, very first: A3's declared patch of the board CMakeLists comes off before R0555's
        data = undo_r0558(root, rel, data)
        if data is None:
            return None
    if rel in R0555_DECLARED:   # [Annotated by ADR-0085 (R0555)] a SIXTH LAYER, first: R0555's declared patch of the board CMakeLists comes off before anything else
        data = undo_r0555(root, rel, data)
        if data is None:
            return None
    if rel in R0550_DECLARED:   # [Annotated by ADR-0058 A3 (R0550)] a FIFTH LAYER, first: R0550's declared patch of main.c comes off before anything else
        data = undo_r0550(root, rel, data)
        if data is None:
            return None
    if rel in R0546_DECLARED:
        data = undo_r0546(root, rel, data)
        if data is None:
            return None
    if rel in R0543_DECLARED:
        data = undo_r0543(root, rel, data)
        if data is None:
            return None
    if rel in DECLARED:
        return undo_declared(root, rel, data)
    t = data.decode("utf-8", errors="surrogateescape")
    t = strip_annotations(t)
    if t is None:
        return None
    if rel.endswith((".c", ".h", ".S")):
        t = off_view(t)
    return t.encode("utf-8", errors="surrogateescape")
