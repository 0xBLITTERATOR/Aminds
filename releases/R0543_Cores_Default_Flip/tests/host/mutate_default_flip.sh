#!/usr/bin/env bash
#
# R0543 (ADR-0082 D11, RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."; specs/cores_default_flip.md 7.3) - THE MUTANTS of R0543's
# own tests, in the form of R0539's mutate_flip.sh: a scratch copy of the tree, one change, the checks run, and a mutant counts as KILLED only by the rule it TARGETS
# (the NAMED column; a kill by another rule alone is NOT-TARGETED and fails the run). The unmutated copy must pass first, every part. An edit whose anchor is not found is an
# ERROR of the runner (exit 2), never a pass. The copy carries tests/r0542_frozen_view.py and the declared directories of R0539, R0542 and R0543 (without them the pre-R0542
# view cannot be built).
#   CD1  the fourteen terms of the computed default dropped one at a time (CD1 kills each; CD2 as well for eleven; the three drops of NOT AMINDS_SUBSTRATE_PROBE,
#        NOT AMINDS_ENGINE_PROFILE and NOT AMINDS_CORES_FORCE_WAIT leave the 32-configuration matrix identical row for row - their configurations are refused earlier or already OFF -
#        and are EQUIVALENT MUTANTS UNDER CD2, kept as defence in depth in CD1's text pin: this runner asserts both facts and does not try to kill them in CD2); a term negated; the
#        initial value ON; a plain option(... ON); the if weakened to AMINDS_SMP alone; the placeholder left
#   CD2  the default ON for a hash configuration; a refusal message edited
#   CD3  the banner token removed; the option's definition (AM_CORES) not applied        CD4  either constant changed        CD5  the registration deleted
#   CD6  the boot-image check's .bss rule: the old rule restored (C fails); the growth term dropped; the symbol lookup dropped
#   CD7  a new option (FAIL); the same name in the exemption list (a NEGATIVE case: PASS); an exempt name gone from the file (FAIL); a term deleted from the condition while its
#        option stays (FAIL); a name defaulted by if(NOT ...) set(...) (FAIL)
#   the declared chain: R0543's patch altered by one byte, missing, the pin changed in the module only (F3 and CD1); a CMake line added outside the declared hunk (B11); the declared hunk
#        edited in the file but not re-cut (B11, F3); B12: the observation check edited by one byte, and the pin left at R0542's value; F6: a required string deleted from the boot-image check
#   ID   the identity script: the baseline ks hash altered; -DAMINDS_SMP_CORES=OFF dropped from ks-off; and R0541's script with the flag removed (7 of 8)
#   R    the sitting rule's mutants (8.5): the one-sided clause made two-sided; eff 99 -> 100, 98; blocks of 7, 9, cut at run boundaries only, removed; the worst block replaced by the best
#        or the first; Hc dropped; H with <= 100; mean for median; tau dropped; 10 and 20 swapped; favourable treated as tier 3; alignment by index; warm-up skipped; V7 reading seven
#        fields (one dropped, per field: eight mutants); V8 reversed; wk bound 1,000 -> 0 or 100,000; roles read from the file name; the cut-tail rule off; the picocom strip off
# Usage: bash mutate_default_flip.sh [repo-root] [id ...]     (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export MD_ROOT="${ROOT}"
export MD_ONLY="$*"
exec python3 -I - <<'PYEOF2'
import os, re, shutil, subprocess, sys, tempfile, atexit

ROOT = os.environ["MD_ROOT"]
ONLY = set(os.environ.get("MD_ONLY", "").split())
W = tempfile.mkdtemp(prefix="r0543_mut.", dir=os.environ.get("MD_TMP") or None)
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
T = os.path.join(W, "t")
H43 = "releases/R0543_Cores_Default_Flip/tests/host"
CMK = "src/hal/rpi4/CMakeLists.txt"
CHK = "tools/check_rpi4_boot_image.sh"
MOD = "tests/r0542_frozen_view.py"
RULE = H43 + "/default_flip_rule.py"
CDS = "tests/check_cores_default.sh"
ROM = os.environ.get("AMINDS_KICKSTART_ROM", "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom")
TERMS = ["AMINDS_SMP", "AMINDS_KICKSTART_ROM", 'AMINDS_LAYOUT STREQUAL "default"', "NOT AMINDS_SMP_BARRIER", "NOT AMINDS_SMP_FAULT_TEST", "NOT AMINDS_SUBSTRATE_PROBE",
         "NOT AMINDS_ENGINE_PROFILE", "NOT AMINDS_VSYNC_ALIGN", "NOT AMINDS_BOARD_HASH", "NOT AMINDS_CORES_K", "NOT AMINDS_CORES_FORCE_WAIT", "NOT AMINDS_NO_MUSIC",
         "NOT AMINDS_BRINGUP_STAGES", "NOT AMINDS_VSYNC_PROBE"]
# term dropped -> the CD2 rows in which the drop shows (None: the drop leaves the matrix identical, an equivalent mutant under CD2)
CD2ROWS = {"AMINDS_SMP": "off-ks", "AMINDS_KICKSTART_ROM": "plain", 'AMINDS_LAYOUT STREQUAL "default"': "layout-pin", "NOT AMINDS_SMP_BARRIER": "k-bar",
           "NOT AMINDS_SMP_FAULT_TEST": "k-fault", "NOT AMINDS_SUBSTRATE_PROBE": None, "NOT AMINDS_ENGINE_PROFILE": None, "NOT AMINDS_VSYNC_ALIGN": "vsync-align",
           "NOT AMINDS_BOARD_HASH": "hash-default", "NOT AMINDS_CORES_K": "K-nocores-flag", "NOT AMINDS_CORES_FORCE_WAIT": None, "NOT AMINDS_NO_MUSIC": "nomusic",
           "NOT AMINDS_BRINGUP_STAGES": "bringup", "NOT AMINDS_VSYNC_PROBE": "vsyncprobe-on"}
PRE = os.path.join(W, "prebuilt")


def sh(cmd, env=None, timeout=3600, cwd=None):
    e = dict(os.environ); e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout, cwd=cwd)
    return r.returncode, r.stdout + r.stderr


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools", "firmware", "reference"):
        if os.path.isdir(os.path.join(ROOT, d)):
            shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    for f in ("check_cores_default.sh", "check_smp_flip.sh", "check_smp_release.sh", "check_smp_barrier.sh", "check_component_observation.sh", "check_pmu_confinement.sh",
              "r0542_frozen_view.py", "check_cores_log_grammar.sh"):
        shutil.copy(os.path.join(ROOT, "tests", f), os.path.join(T, "tests", f))
    shutil.copy(os.path.join(ROOT, "CMakeLists.txt"), os.path.join(T, "CMakeLists.txt"))
    shutil.copytree(os.path.join(ROOT, "tests/execution/frozen"), os.path.join(T, "tests/execution/frozen"))   # the boot-image check compares the embedded guest image with the frozen binary and its record
    # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.2: the fourth layer - R0546's declared
    # directory is copied too (tests/r0542_frozen_view.py takes R0546's patch off CMakeLists.txt first; without it the pre-R0542 view is None). Nothing else changes.]
    # [Amended by ADR-0058 Amendment A4 (R0554), RATIFIED by Francesco 2026-11-08 ("0554 A4: ratifico; R3 a."), A4.5 item 2: R0554's declared directory is copied too
    # (check_smp_barrier.sh B12 reverse-applies R0554's pinned config.txt hunk; without it the unmutated copy fails B12). Nothing else changes.]
    for d in (H43, "releases/R0539_SMP_Flip/tests/host", "releases/R0535_Secondary_Release/tests/host", "releases/R0536_Barrier_Instrument/tests/host",
              "releases/R0542_Denise_Core1_Board/tests/host/declared", "releases/R0546_Flip_Core/tests/host/declared", "releases/R0550_Presented_Area/tests/host/declared",
              "releases/R0554_Sharp_Presentation/tests/host/declared",
              # [Amended by ADR-0085 (R0555), RATIFIED by Francesco 2026-11-09: R0555's declared directory is copied too (CD1 and the pre-R0542
              #  view take R0555's patch off the board CMakeLists.txt first; without it the unmutated copy fails CD1). Nothing else changes.]
              "releases/R0555_Spooky_Real_Time/tests/host/declared",
              # [Amended by ADR-0085 A3 (R0558), RATIFIED by Francesco 2026-11-14: R0558's declared directory is copied too (the seventh layer: CD1 and the pre-R0542 view take A3's patch off first). Nothing else changes.]
              "releases/R0558_Spooky_Core0/tests/host/declared",
              # [Amended by ADR-0041 A1 (R0559), RATIFIED by Francesco 2026-11-15: R0559's declared directory is copied too (the eighth layer: the pre-R0542 view takes A1's patch of main.c and mmu.h off first; without it the unmutated copy fails B11 and B12). Nothing else changes.]
              "releases/R0559_Lazy_Audio/tests/host/declared",
              # [Amended by ADR-0085 A4 (R0562), PROPOSED - authorised only by his ratification of A4 (A4.4 item 4): R0562's declared directory is copied too (the eighth layer: CD1 and the pre-R0542 view take A4's patch off first). Nothing else changes.]
              "releases/R0562_Core0_HAL/tests/host/declared",
              # [Amended by ADR-0086 and A1 (R0564), RATIFIED by Francesco 2026-11-17 and 2026-11-18: R0564's declared directory is copied too (the ninth layer: the pre-R0542 view takes the Disk Menu's patch of main.c and the board CMakeLists off first; without it the unmutated copy fails B11). Nothing else changes.]
              "releases/R0564_Disk_Menu/tests/host/declared",
              # [Amended by ADR-0023 A2 (R0563), RATIFIED by Francesco 2026-11-18: R0563's declared directory is copied too (written on its own base as the ninth layer; on main after R0564's freeze, 2026-11-21, the TENTH: the pre-R0542 view takes A2's (A3's) patch of main.c and mmu.h off first, before R0564's). Nothing else changes.]
              "releases/R0563_Eon_Interrupt_Sampling/tests/host/declared",
              # [Amended by R0565 (ADR-0011 A1, ADR-0087, ADR-0040 A1), RATIFIED by Francesco 2026-11-22: R0565's declared directory is copied too (the eleventh layer: the pre-R0542 view takes R0565's patch of main.c and mmu.h off first). Nothing else changes.]
              "releases/R0565_Games_Corrections/tests/host/declared",
              # [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"): R0567's declared directory is copied
              #  too (the twelfth layer of the pre-R0542 view, and CD1, take R0567's patches of mmu.c, main.c and the board CMakeLists off first).
              #  Found by R0567 Gate 3's first full verify (the unmutated copy failed CD1). Nothing else changes.]
              "releases/R0567_USB_Board_Probe/tests/host/declared",
              # [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): R0570's declared directory is
              #  copied too (the thirteenth layer of the pre-R0542 view, and CD1's eleventh, take R0570's patch of the board CMakeLists off
              #  first). Found by R0570 Gate 3's pre-scan of verify (the unmutated copy failed CD1), as R0567's was. Nothing else changes.]
              "releases/R0570_External_Drives_Profile/tests/host/declared",
              # [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24: R0571's declared directory is copied too (the fourteenth layer of the
              #  pre-R0542 view and CD1's twelfth take R0571's board CMakeLists patch off first). Nothing else changes.]
              "releases/R0571_External_Drives_Board/tests/host/declared",
              # [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"): R0568's declared directory is copied
              #  too (the thirteenth layer of the pre-R0542 view, and CD1, take R0568's patches of mmu.c, main.c, the board CMakeLists and
              #  check_smp_release.sh off first). Nothing else changes.]
              "releases/R0568_USB_Enumeration/tests/host/declared",
              # [Amended by ADR-0086 A3 and ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25: R0572's declared directory is copied too (the
              #  sixteenth layer of the pre-R0542 view and CD1's first take R0572's board CMakeLists patch off first). Found by R0572 Gate 3's verify
              #  (the unmutated copy failed CD1). Nothing else changes.]
              "releases/R0572_External_Drives_Menu/tests/host/declared",
              # [Amended by ADR-0093 and ADR-0090 A3 (R0573), RATIFIED by Francesco 2026-11-29 at R0573 Gate 3 ("a: ratifico tutte (Recommended)", the dated notes, spec section 21): R0573's declared directory is copied too (the seventeenth layer: CD1 and the pre-R0542 view take R0573's
              #  board CMakeLists patch off first). Found by R0573 Gate 3's verify (attempt 4). Nothing else changes.]
              "releases/R0573_USB_Keyboard/tests/host/declared",
              # [Amended by R0574 (ADR-0090 A4, ADR-0093 A1), RATIFIED by Francesco 2026-11-26; a dated note of R0574 Gate 3, 2026-11-29: the eighteenth layer's declared directory is copied too (the frozen view and CD1 take R0574's board CMakeLists patch off first). Nothing else changes.]
              "releases/R0574_USB_Mouse_Joystick/tests/host/declared",
              # [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); a dated note of R0576 Gate 3, 2026-12-01: the nineteenth layer's declared directory is copied too (the frozen view and CD1 take R0576's board CMakeLists patch off first). Found by R0576 Gate 3's verify (attempt 1: the unmutated copy failed CD1). Nothing else changes.]
              "releases/R0576_USB_Other_Pads/tests/host/declared",
              # [Amended by R0577 (ADR-0090 A6, ADR-0091 A2, ADR-0086 A6), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); a dated note of R0577 Gate 3, 2026-12-02: the twentieth layer's declared directory is copied too (the frozen view and CD1 take R0577's board CMakeLists and main.c patches off first; R0576's verify attempt 1 found the same for its own). Nothing else changes.]
              "releases/R0577_USB_Default_Switch/tests/host/declared",
              # [Amended by R0578 (ADR-0090 A7, ADR-0093 A3, ADR-0034 A3), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); a dated note of R0578 Gate 3, 2026-12-03: the twenty-first layer's declared directory is copied too (the frozen view and CD1 take R0578's board CMakeLists patch off first). Found by R0578 Gate 3's sweep (the unmutated copy failed CD1). Nothing else changes.]
              "releases/R0578_USB_Two_Players/tests/host/declared",
              # [Amended by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0579 Gate 3, 2026-12-04: the twenty-second layer's declared directory is copied too
              #  (the frozen view takes R0579's main.c, am_fb_rpi4.c and am_fb_rpi4.h patches off first; without it the unmutated copy fails check_smp_barrier.sh B11). Found by R0579 Gate 3's verify
              #  (attempt 1, b74962b5: R0543's runner stopped on the unmutated copy). Nothing else changes.]
              "releases/R0579_Visible_Area/tests/host/declared",
              # [Amended by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); AMENDED BY NAME at R0581 Gate 3, 2026-12-06: the
              #  twenty-third layer's declared directory is copied too (the frozen view takes R0581's am_fb_rpi4.c, am_fb_rpi4.h, main.c and config.txt patches off first; without it the unmutated
              #  copy fails check_smp_barrier.sh B11 and B12). Found by R0581 Gate 3's development verify pass ([518]). Nothing else changes.]
              "releases/R0581_Full_Height/tests/host/declared",
              # [Amended by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0582 Gate 3, 2026-12-07 (specs/clean_core2.md
              #  CC-15.12 row 10): the twenty-fourth layer's declared directory is copied too (the frozen view takes R0582's am_fb_rpi4.c, am_fb_rpi4.h and main.c patches off first). Nothing else changes.]
              "releases/R0582_Clean_Core2/tests/host/declared",
              # [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B); AMENDED BY NAME at R0583 Gate 3, 2026-12-08: the twenty-fifth layer's
              #  declared directory is copied too (the frozen view and CD1 take R0583's board CMakeLists patch off first; without it the unmutated copy fails CD1). Found by R0583 Gate 3's
              #  development pass over the verify recipe (R0543's runner stopped on the unmutated copy). Nothing else changes.]
              "releases/R0583_NEON_Paths/tests/host/declared",
              # [Amended by ADR-0049 Amendment A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0587 Gate 3, 2026-12-13 (specs/spec.md AB-3.1, Gate 2 finding 1): the
              #  twenty-sixth layer's declared directory is copied too (the frozen view takes R0587's config.txt patch off first; without it the unmutated copy fails check_smp_barrier.sh B12 and the
              #  runner stops). Nothing else changes.]
              "releases/R0587_ARM_Boost/tests/host/declared",
              # [R0586's merge of main, 2026-12-13 (R0587 frozen and merged first, 65bf8d65): R0587's layer (config.txt) is the twenty-sixth; R0586's below becomes the
              #  TWENTY-SEVENTH. Both directories are copied; the two patch disjoint files, so their order changes no byte. Nothing else changes.]
              # [Amended by ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0586 Gate 3, 2026-12-12 (CC-51): the
              #  twenty-sixth layer's declared directory is copied too (the frozen view takes R0586's main.c and mmu.h patches off first; without it the unmutated copy fails
              #  check_smp_barrier.sh B11 and B12). Found by R0586 Gate 3's full host ctest (R0543's runner stopped on the unmutated copy). Nothing else changes.]
              "releases/R0586_CPU_Prefetch_Queue/tests/host/declared",
              # [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0589 Gate 3, 2026-12-14: the twenty-eighth layer's declared
              #  directory is copied too (the frozen view and CD1 take R0589's board CMakeLists patch off first; without it the unmutated copy fails CD1). R0583's precedent. Nothing else changes.]
              "releases/R0589_Unpaced_Capacity/tests/host/declared"):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d))
    os.makedirs(os.path.join(T, "releases/R0542_Denise_Core1_Board/tests/host"), exist_ok=True)
    shutil.copy(os.path.join(ROOT, "releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py"), os.path.join(T, "releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py"))
    os.makedirs(os.path.join(T, "releases/R0534_Substrate_Probe/tests/host"))
    shutil.copy(os.path.join(ROOT, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp"), os.path.join(T, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp"))
    os.makedirs(os.path.join(T, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs"))
    shutil.copy(os.path.join(ROOT, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md"), os.path.join(T, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md"))


def edit(path, old, new, count=1):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, path, old)); sys.exit(2)
    open(p, "w", encoding="utf-8").write(s.replace(old, new))


def resub(path, rx, repl, flags=re.S):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    s2, n = re.subn(rx, repl, s, count=1, flags=flags)
    if n != 1:
        print("ERROR (runner, not a pass): pattern not found in %s: %s" % (path, rx)); sys.exit(2)
    open(p, "w", encoding="utf-8").write(s2)


def append(path, text):
    with open(os.path.join(T, path), "a", encoding="utf-8") as f:
        f.write(text)


def condition():
    s = open(os.path.join(T, CMK), encoding="utf-8").read()
    m = re.search(r"^set\(_aminds_cores_default OFF\)\nif\((.*?)\)\n    set\(_aminds_cores_default ON\)", s, re.S | re.M)
    return s, m


def drop_term(term):
    s, m = condition()
    ts = [x for x in re.split(r"\s+AND\s+", m.group(1).strip())]
    assert term in ts
    ts.remove(term)
    open(os.path.join(T, CMK), "w", encoding="utf-8").write(s[:m.start(1)] + " AND ".join(ts) + s[m.end(1):])


# ---- running the checks (each returns the set of failed rule ids)
def r_cd(rules, extra=None):
    env = {"CD_ROOT": T, "CD_RULES": rules, "CD_TMP": W}
    env.update(extra or {})
    rc, out = sh(["bash", os.path.join(T, CDS)], env)
    return rc, set(re.findall(r"\[FAIL\] (CD\d)", out)), out


def r_flip():
    rc, out = sh(["bash", os.path.join(T, "tests/check_smp_flip.sh")], {"FLIP_ROOT": T, "FLIP_GIT": ROOT, "FLIP_SKIP_RUN": "F1fire,F8,F6run,F9run", "FLIP_BUILD_DIR": ""})
    f = set(re.findall(r"\[FAIL\] (F\d+)", out))
    return rc, f or ({"check-error"} if rc else set()), out


def r_bar():
    rc, out = sh(["bash", os.path.join(T, "tests/check_smp_barrier.sh")], {"BAR_ROOT": T, "BAR_GIT": ROOT, "BAR_SKIP_RUN": "B8run,B13fire", "SMP_BUILD_DIR": "", "BAR_KSMP_BUILD_DIR": ""})
    f = set(re.findall(r"\[FAIL\] (B\d+)", out))
    return rc, f or ({"check-error"} if rc else set()), out


def r_rule():
    rc, out = sh([sys.executable, "-I", "-B", os.path.join(T, RULE), "--selftest"], {"DFR_FAILFAST": "1"})
    return rc, ({"selftest"} if rc else set()), out


M = []


def mk(i, named, fn, desc="", **kw):
    """named: [(runner key, id)] - each must be among the failures; kw: cd (the rules to run), cd2 (CD2_ONLY), pre (use the prebuilt images), neg (a negative case: the rule must PASS)"""
    M.append((i, named, fn, desc, kw))


# ---------------------------------------------------------------- CD1 .. CD7
for _t in TERMS:
    _id = "CD1-drop-" + re.sub(r"[^A-Za-z0-9]+", "_", _t).strip("_")
    mk(_id, [("cd", "CD1")], (lambda t=_t: drop_term(t)), "term dropped: " + _t, cd="CD1", cd2rows=CD2ROWS[_t])
# [Amended by R0572 (ADR-0091 A1.2), RATIFIED by Francesco 2026-11-25: the anchor is the cores default's own line (the newline after "default" is only there); the computed default of
#  AMINDS_EXT_DRIVES, a second block with the same terms, no longer leaves "AND NOT AMINDS_SMP_BARRIER" unique. The mutant is the same edit.]
mk("CD1-negate", [("cd", "CD1")], lambda: edit(CMK, '"default"\n   AND NOT AMINDS_SMP_BARRIER', '"default"\n   AND AMINDS_SMP_BARRIER'), "a term negated", cd="CD1")
mk("CD1-init-ON", [("cd", "CD1")], lambda: edit(CMK, "set(_aminds_cores_default OFF)\n", "set(_aminds_cores_default ON)\n"), "the initial value ON", cd="CD1")
mk("CD1-option-ON", [("cd", "CD1")], lambda: edit(CMK, '(needs AMINDS_SMP and AMINDS_KICKSTART_ROM; -DAMINDS_SMP_CORES=OFF = the pre-R0543 image, byte for byte)" ${_aminds_cores_default})',
                                              '(needs AMINDS_SMP and AMINDS_KICKSTART_ROM; -DAMINDS_SMP_CORES=OFF = the pre-R0543 image, byte for byte)" ON)'), "a plain option(... ON)", cd="CD1")


def _weak():
    s, m = condition()
    open(os.path.join(T, CMK), "w", encoding="utf-8").write(s[:m.start(1)] + "AMINDS_SMP" + s[m.end(1):])


mk("CD1-weak-if", [("cd", "CD1")], _weak, "the if weakened to AMINDS_SMP alone", cd="CD1")
mk("CD1-placeholder", [("cd", "CD1")], lambda: edit(CMK, "RATIFIED by Francesco 2026-10-13 (", "RATIFIED by Francesco <date> ("), "the placeholder left", cd="CD1")
mk("CD2-default-ON-hash", [("cd", "CD2")], lambda: (_weak(), edit(CMK, "if(AMINDS_SMP)\n    set(_aminds_cores_default ON)", "if(AMINDS_KICKSTART_ROM)\n    set(_aminds_cores_default ON)")),
   "the default ON for hash-SMPOFF (the condition is only the ROM)", cd="CD2", cd2="hash-SMPOFF off-ks plain")
mk("CD2-refusal-text", [("cd", "CD2")], lambda: edit(CMK, "R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=ON", "R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=YES"), "a refusal message edited", cd="CD2", cd2="K-nocores-flag")
mk("CD3-token", [("cd", "CD3")], lambda: edit(CMK, 'string(APPEND _img_cfg " smp-cores=on")', 'string(APPEND _img_cfg "")'), "the banner token removed from the CMake string", cd="CD3")
mk("CD3-AM_CORES", [("cd", "CD3")], lambda: edit(CMK, "    add_compile_definitions(AM_CORES=1)\n", "    # MUTANT add_compile_definitions(AM_CORES=1)\n"), "the option's definition (AM_CORES) not applied", cd="CD3")
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24; spec 9.1: the bound gains its XD term (0 for every default image), so the two anchors
#  below read the restated line; each mutant still changes what it changed. Found by R0571 Gate 3's pre-scan (the runner stopped at the anchor).]
# [R0586 (ADR-0035 A1, RATIFIED 2026-12-12): the OFF constant moved 1486096 -> 1486112 (am_cpu_t 100 -> 112); the CD4-script and CD6-growth-dropped
#  anchors read the restated line (R0586: was 1486096 and 1486097); each mutant still changes what it changed.]
mk("CD4-script", [("cd", "CD4")], lambda: edit(CHK, "BSS_MAX=$(( 8388608 + GM_SIZE - 1486112 + XD_SIZE ))", "BSS_MAX=$(( 8388608 + GM_SIZE - 1486113 + XD_SIZE ))"), "the script's constant 1486080 changed (R0563 A3: was 1486096; R0563 A2: was 1486048; R0559: was 1486032)", cd="CD4")
mk("CD4-main", [("cd", "CD4")], lambda: edit("src/hal/rpi4/main.c", "sizeof(am_machine_t) == 5060736u", "sizeof(am_machine_t) == 5060737u"), "main.c's 5060736u changed", cd="CD4")
mk("CD5-registration", [("cd", "CD5")], lambda: edit("CMakeLists.txt", "add_test(NAME cores_default_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_cores_default.sh)\n", ""), "the registration deleted", cd="CD5")
mk("CD6-old-rule", [("cd", "CD6")], lambda: edit(CHK, 'if [ "${BSS_SIZE}" -ge "${BSS_MIN}" ] && [ "${BSS_SIZE}" -lt "${BSS_MAX}" ]; then', 'if [ "${BSS_SIZE}" -ge 1400000 ] && [ "${BSS_SIZE}" -lt 8388608 ]; then'),
   "the old fixed rule restored (C fails)", cd="CD6", pre=True)
mk("CD6-growth-dropped", [("cd", "CD6")], lambda: edit(CHK, "BSS_MAX=$(( 8388608 + GM_SIZE - 1486112 + XD_SIZE ))", "BSS_MAX=$(( 8388608 + XD_SIZE ))"), "the bound's growth term dropped", cd="CD6", pre=True)
mk("CD6-lookup-dropped", [("cd", "CD6")], lambda: edit(CHK, "GM_SIZE=$(\"${NM}\" -S \"${ELF}\" 2>/dev/null | awk '$4 ~ /^g_machine(\\.|$)/ { print $2; exit }')", "GM_SIZE=5f0000"),
   "the symbol lookup dropped (g_machine's size fixed)", cd="CD6", pre=True)
NEWOPT = '\noption(AMINDS_NEWTHING "a new configuration input nobody classified" OFF)\n'
mk("CD7-new-option", [("cd", "CD7")], lambda: append(CMK, NEWOPT), "a new option(AMINDS_NEWTHING ...) in the file", cd="CD7")
mk("CD7-exempt-list", [], lambda: (append(CMK, NEWOPT), edit(CDS, '    "AMINDS_SMP_CORES": "the option itself', '    "AMINDS_NEWTHING": "a reviewed new input",\n    "AMINDS_SMP_CORES": "the option itself')),
   "the same name added to the exemption list (a NEGATIVE case: the list is the reviewed place)", cd="CD7", neg="CD7")
def _subst(path, old, new):
    p = os.path.join(T, path)
    t = open(p, encoding="utf-8").read()
    if old not in t:
        print("ERROR (runner, not a pass): %r not in %s" % (old, path)); sys.exit(2)
    open(p, "w", encoding="utf-8").write(t.replace(old, new))


mk("CD7-stale-exemption", [("cd", "CD7")], lambda: _subst(CMK, "AMINDS_VSYNC_LEAD_US", "AMINDS_VSYNC_LEAD_XX"), "an exempt name gone from the file", cd="CD7", must="stale")
mk("CD7-term-deleted", [("cd", "CD7")], lambda: drop_term("NOT AMINDS_BRINGUP_STAGES"), "a term deleted from the condition while its option stays", cd="CD7", must="neither a term")
mk("CD7-if-not-set", [("cd", "CD7")], lambda: append(CMK, '\nif(NOT AMINDS_NEWDEFAULT)\n    set(AMINDS_NEWDEFAULT "x")\nendif()\n'), "an AMINDS_* name defaulted by if(NOT ...) set(...)", cd="CD7")
# ---------------------------------------------------------------- the declared chain
PATCH = "releases/R0543_Cores_Default_Flip/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch"


def _patch_byte():
    p = os.path.join(T, PATCH)
    b = bytearray(open(p, "rb").read())
    i = b.index(b"+set(_aminds_cores_default OFF)") + 1
    b[i] = ord("S") if b[i] != ord("S") else ord("T")
    open(p, "wb").write(bytes(b))


mk("DC1-patch-byte", [("flip", "F3"), ("cd", "CD1")], _patch_byte, "R0543's patch altered by one byte", cd="CD1")
mk("DC2-patch-missing", [("flip", "F3"), ("cd", "CD1")], lambda: os.remove(os.path.join(T, PATCH)), "R0543's patch missing", cd="CD1")
mk("DC3-pin-module", [("flip", "F3"), ("cd", "CD1")], lambda: resub(MOD, r'("src/hal/rpi4/CMakeLists.txt": ")ac36a041', r"\g<1>bc36a041"), "the pin changed in the module only", cd="CD1")
mk("DC4-B11-outside", [("bar", "B11")], lambda: append(CMK, "\nset(R0543_MUT 1)\n"), "a CMake line added outside the declared hunk and the barrier blocks")
mk("DC5-hunk-not-recut", [("bar", "B11"), ("flip", "F3")], lambda: edit(CMK, "THE DEFAULT IS COMPUTED, ONCE", "THE DEFAULT IS COMPUTEX, ONCE"), "the declared hunk edited in the file but not re-cut")
mk("DC6-B12-byte", [("bar", "B12")], lambda: append("tests/check_component_observation.sh", "\n# edited\n"), "the observation check edited by one byte")
mk("DC7-B12-old-pin", [("bar", "B12")], lambda: resub("tests/check_smp_barrier.sh", r'(R0541_CCO_PIN = ")[0-9a-f]{64}', r"\g<1>0a7f852124c469a80ea223f3cf59444669a2c7080b74e98b1c4000e3beb2b0eb"), "the pin left at R0542's value")
mk("DC8-F6-string", [("flip", "F6")], lambda: edit(CHK, "the FP/SIMD scan is broken", "the scan is fine", count=4), "a string F6 requires deleted from the boot-image check")
# ---------------------------------------------------------------- the identity script (builds: DI_ROWS restricts them)
def _id_baseline():
    s = open(os.path.join(ROOT, "releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt")).read()
    s = re.sub(r"^(ks kernel8.img )[0-9a-f]{64}", lambda m: m.group(1) + "0" * 64, s, flags=re.M)
    open(os.path.join(W, "bad_baseline.txt"), "w").write(s)


mk("ID1-baseline-ks", [("id", "ks-off")], _id_baseline, "the baseline ks hash altered in a scratch copy of the file", id="ks-off")
mk("ID2-flag-dropped", [("id", "ks-off")], lambda: edit(H43 + "/default_identity.sh", "        ks-off)         echo \"-DAMINDS_SMP_CORES=OFF -DAMINDS_KICKSTART_ROM=${ROM}\" ;;", "        ks-off)         echo \"-DAMINDS_KICKSTART_ROM=${ROM}\" ;;"),
   "-DAMINDS_SMP_CORES=OFF dropped from ks-off (it then equals ks-default)", id="ks-off", own=True)
mk("ID3-R0541-flag", [("id41", "ks")], lambda: (os.makedirs(os.path.join(T, "releases/R0541_Denise_Core1/tests/host"), exist_ok=True),
   shutil.copy(os.path.join(ROOT, "releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh"), os.path.join(T, "releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh")),
   shutil.copy(os.path.join(ROOT, "releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt"), os.path.join(T, "releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt")),
   shutil.copy(os.path.join(ROOT, "releases/R0541_Denise_Core1/tests/host/base_commit.txt"), os.path.join(T, "releases/R0541_Denise_Core1/tests/host/base_commit.txt")),
   edit("releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh", 'echo "-DAMINDS_SMP_CORES=OFF -DAMINDS_KICKSTART_ROM=${ROM}"', 'echo "-DAMINDS_KICKSTART_ROM=${ROM}"')),
   "R0541's script with the flag removed (the script fails on ks: 7 of 8)", id41=True)
# ---------------------------------------------------------------- the rule script
def rule_edit(old, new, count=1):
    return lambda: edit(RULE, old, new, count)


R = [
    ("R-two-sided", "the one-sided clause made two-sided", rule_edit('adverse = s["dR"] < -1 or (s["nHc"] > 0 and s["dC"] > 2)', 'adverse = abs(s["dR"]) > 1 or (s["nHc"] > 0 and abs(s["dC"]) > 2)')),
    ("R-eff100", "eff threshold 99 -> 100", rule_edit("EFF_MIN = 99 ", "EFF_MIN = 100 ")),
    ("R-eff98", "eff threshold 99 -> 98", rule_edit("EFF_MIN = 99 ", "EFF_MIN = 98 ")),
    ("R-block7", "blocks of 7 windows", rule_edit("MINRUN, BLOCK = 3, 5", "MINRUN, BLOCK = 3, 7")),
    ("R-block9", "blocks of 9 windows", rule_edit("MINRUN, BLOCK = 3, 5", "MINRUN, BLOCK = 3, 9")),
    ("R-block-runs", "blocks cut at run boundaries only", rule_edit("            out.extend(r[i:i + block] for i in range(len(r) - block + 1))", "            out.append(r)")),
    ("R-block-off", "blocks removed", rule_edit("def judge_title(S, F, minn=5, blocks_on=True,", "def judge_title(S, F, minn=5, blocks_on=False,")),
    ("R-worst-best", "the worst block replaced by the best", rule_edit('worst_of="max"', 'worst_of="min"')),
    ("R-worst-first", "the worst block replaced by the first", rule_edit('worst_of="max"', 'worst_of="first"')),
    ("R-Hc-dropped", "Hc dropped (cycle statistics over all windows)", rule_edit('hc = [t for t in ts if F[t]["ratio"] < 100]', "hc = list(ts)")),
    ("R-H-le100", "H defined with <= 100", rule_edit('S[t]["ratio"] < 100]', 'S[t]["ratio"] <= 100]')),
    ("R-mean", "mean for median", rule_edit("    return xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2", "    return sum(xs) / n")),
    ("R-tau", "the tau term dropped", rule_edit("s[\"tau\"] = Fraction(5, 1000) * median", "s[\"tau\"] = Fraction(0) * median")),
    ("R-10-20", "the 10 and 20 swapped", rule_edit("band = (10 * dm - tau <= dcyc <= 20 * dm + tau) if dm >= 0 else (20 * dm - tau <= dcyc <= 10 * dm + tau)",
                                                 "band = (20 * dm - tau <= dcyc <= 10 * dm + tau) if dm >= 0 else (10 * dm - tau <= dcyc <= 20 * dm + tau)")),
    ("R-fav-tier3", "favourable treated as tier 3", rule_edit('    adverse = s["dR"] < -1 or', '    if s["dR"] > 1:\n        return 3, False, False\n    adverse = s["dR"] < -1 or')),
    ("R-align-index", "alignment by index", rule_edit('    common = sorted(t for t in S if t in F)\n    H = ', '    _fs = sorted(F)\n    F = {t: F[u] for t, u in zip(sorted(S), _fs)}\n    common = sorted(t for t in S if t in F)\n    H = ')),
    ("R-warm0", "the 30 s warm-up skipped", rule_edit("WARM = 30", "WARM = 0")),
    ("R-V8-reversed", "V8 reversed", rule_edit("if a is not None and b is not None and b > a:", "if a is not None and b is not None and b < a:")),
    ("R-wk0", "wk bound 1,000 -> 0", rule_edit("WK_STEP = 1000 ", "WK_STEP = 0 ")),
    ("R-wk100000", "wk bound 1,000 -> 100,000", rule_edit("WK_STEP = 1000 ", "WK_STEP = 100000 ")),
    ("R-role-from-name", "roles read from the file name", rule_edit('c["role"] = "S" if c["name"] == "r0543-bench-s" else ("F" if c["name"] == "r0543-bench-f" else None)',
                                                                  'c["role"] = "S" if "c0" in c["path"] or "c3" in c["path"] or "c4" in c["path"] else "F"')),
    ("R-cut-tail-off", "the cut-tail rule off", rule_edit("    body, tail, pnotes = _r42.split_tail3(path)\n", "    body, tail, pnotes = _r42.split_tail3(path)\n    body, tail = body + tail, ''\n")),
    ("R-picocom-off", "the picocom strip off", rule_edit("    body, tail, pnotes = _r42.split_tail3(path)\n", "    body, tail, pnotes = _r42.split_tail3(path, pico=False)\n")),
]
for _i, (_id, _d, _fn) in enumerate(R):
    mk(_id, [("rule", "selftest")], _fn, _d)
for _f in ("frame", "pc", "dmacon", "bplcon0", "color00", "dsk", "chng", "gen"):
    mk("R-V7-drop-" + _f, [("rule", "selftest")], (lambda f=_f: edit(RULE, 'V7F = ("frame", "pc", "dmacon", "bplcon0", "color00", "dsk", "chng", "gen")',
                                                                  'V7F = (%s)' % ", ".join('"%s"' % x for x in ("frame", "pc", "dmacon", "bplcon0", "color00", "dsk", "chng", "gen") if x != f))), "V7 reads seven fields (%s dropped)" % _f)


def build_prebuilt():
    os.makedirs(PRE, exist_ok=True)
    tcf = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
    env = {"PATH": os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin") + ":" + os.environ["PATH"]}
    for v, a in (("on", []), ("off", ["-DAMINDS_SMP_CORES=OFF"])):
        d = os.path.join(PRE, "b-" + v)
        rc, out = sh(["cmake", "-B", d, "-S", os.path.join(ROOT, "src/hal/rpi4"), "-DCMAKE_TOOLCHAIN_FILE=" + tcf, "-DAMINDS_IMAGE_NAME=r0543-cd", "-DAMINDS_KICKSTART_ROM=" + ROM] + a, env)
        open(d + ".cfg", "w").write(out)
        if rc: print("ERROR: prebuilt configure failed\n" + out[-800:]); sys.exit(2)
        rc, out = sh(["cmake", "--build", d, "-j4"], env)
        if rc: print("ERROR: prebuilt build failed\n" + out[-800:]); sys.exit(2)


def main():
    print("=== R0543 mutation runner: %d mutants (scratch %s) ===" % (len(M), W))
    fresh()
    build_prebuilt()
    rc, f, out = r_cd("CD1 CD2 CD3 CD4 CD5 CD6 CD7")
    if rc: print("ERROR: the unmutated copy fails check_cores_default.sh: %s\n%s" % (sorted(f), out[-2500:])); sys.exit(2)
    rc, f, out = r_flip()
    if rc: print("ERROR: the unmutated copy fails check_smp_flip.sh: %s\n%s" % (sorted(f), out[-2500:])); sys.exit(2)
    rc, f, out = r_bar()
    if rc: print("ERROR: the unmutated copy fails check_smp_barrier.sh: %s\n%s" % (sorted(f), out[-2500:])); sys.exit(2)
    rc, f, out = r_rule()
    if rc: print("ERROR: the unmutated copy fails the rule script's self-test\n" + out[-2500:]); sys.exit(2)
    print("  unmutated copy: check_cores_default.sh CD1-CD7 rc 0, check_smp_flip.sh F1-F10 rc 0 (F1fire, F8, F6run, F9run skipped: the old runners' FAST set), check_smp_barrier.sh B1-B19 rc 0, "
          "the rule script's self-test rc 0")
    killed = survived = 0
    for mid, named, fn, desc, kw in M:
        if ONLY and mid not in ONLY:
            continue
        fresh()
        fn()
        failed = {}
        notes = ""
        keys = {k for k, _ in named}
        if "cd" in keys or kw.get("neg"):
            env = {"CD_SKIP_RUN": "build"} if kw.get("cd") not in ("CD3", "CD6") else {}
            if kw.get("cd") == "CD6": env["CD_PREBUILT"] = PRE
            if kw.get("cd2"): env["CD2_ONLY"] = kw["cd2"]
            rc, f, out = r_cd(kw.get("cd", "CD1"), env)
            failed["cd"] = f
            if kw.get("must") and kw["must"] not in " ".join(out.split()):
                notes += " [message lacks %r]" % kw["must"]; failed["cd"] = set()
            if kw.get("neg"):
                failed["neg"] = {kw["neg"]} if rc else set()
        if "flip" in keys:
            failed["flip"] = r_flip()[1]
        if "bar" in keys:
            failed["bar"] = r_bar()[1]
        if "rule" in keys:
            failed["rule"] = r_rule()[1]
        if "id" in keys:
            env = {"DI_ROWS": kw["id"], "DI_REPO": ROOT, "DI_TMP": W, "DI_NO_BASE_CMP": "1"}
            if kw.get("own"):
                shutil.copy(os.path.join(ROOT, H43, "base_commit.txt"), os.path.join(T, H43, "base_commit.txt"))
            else:
                env["DI_BASELINE"] = os.path.join(W, "bad_baseline.txt")
            rc, out = sh(["bash", os.path.join(T, H43, "default_identity.sh") if kw.get("own") else os.path.join(ROOT, H43, "default_identity.sh"), "check"], env)
            failed["id"] = {"ks-off"} if (rc and re.search(r"\[FAIL\] ks-off", out)) else set()
        if "id41" in keys:
            rc, out = sh(["bash", os.path.join(T, "releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh"), "check", ROOT], {"TMPDIR": W})
            failed["id41"] = {"ks"} if (rc and re.search(r"\[FAIL\] .*", out) and "IDENTITY FAILED" in out) else set()
        if kw.get("neg"):
            ok = rc == 0 and not named
            tag = "[PASS-NEG] " if ok else "[FAIL-NEG] "
            print("  %s%-24s %s: the rule stays PASS%s" % (tag, mid, desc, "" if ok else " - IT FAILED"))
            killed += 1 if ok else 0
            survived += 0 if ok else 1
            sys.stdout.flush()
            continue
        hit = all(i in failed.get(k, set()) for k, i in named)
        anyfail = any(failed.get(k) for k in failed)
        if hit:
            killed += 1
            extra = ""
            if "cd2rows" in kw:
                rows = kw["cd2rows"]
                if rows is None:
                    rc2, f2, o2 = r_cd("CD2", {"CD2_ONLY": "probe-SMPOFF engprof W-nocores-flag"})
                    extra = "   CD2: equivalent mutant, the matrix is identical row for row (%s) - stated, not killed there" % ("PASS" if rc2 == 0 else "unexpectedly FAILS")
                    if rc2 != 0:
                        survived += 1; killed -= 1; print("  [UNEXPECTED] %-24s %s: CD2 kills a drop declared equivalent" % (mid, desc)); continue
                else:
                    rc2, f2, o2 = r_cd("CD2", {"CD2_ONLY": rows})
                    extra = "   CD2 also kills (row %s)" % rows if (rc2 != 0 and "CD2" in f2) else "   CD2 does NOT kill (row %s)" % rows
                    if not (rc2 != 0 and "CD2" in f2):
                        survived += 1; killed -= 1; print("  [SURVIVED-CD2] %-24s %s: eleven of the fourteen drops must be killed by CD2 as well" % (mid, desc)); continue
            print("  [KILLED]   %-24s %s: failed %s%s%s" % (mid, desc, {k: sorted(v) for k, v in failed.items() if v}, extra, notes))
        else:
            survived += 1
            print("  [%s] %-24s %s: named %s, failed %s%s" % ("NOT-TARGETED" if anyfail else "SURVIVED", mid, desc, named, {k: sorted(v) for k, v in failed.items() if v}, notes))
        sys.stdout.flush()
    print("%d mutant(s): %d killed, %d survived" % (killed + survived, killed, survived))
    sys.exit(1 if survived else 0)


main()
PYEOF2
