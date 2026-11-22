#!/usr/bin/env python3
"""
R0565 mutate_games.py - the mutants of spec sections A-G, each applied to BOTH trees (the new machine and the corrected Frozen
Reference: the rules are twin texts, spec J item 7), built, and run against the section's tests in both trees. A mutant is KILLED
when at least one of the tests the spec names fails in each tree; the killing assertions ("*** T-..." lines that FAIL) are
recorded. M0 (no mutation) must pass everything. (R0556/R0563 precedent: tests/host/mutate_*.sh; written in Python here because
several mutants move blocks of text.)

Usage: mutate_games.py <worktree> <scratch-dir> [mutant-id ...]
  <worktree>    the repository checkout (read only: it is copied)
  <scratch-dir> a directory under /home/francesco/aminds-build/ for the copy and its build; created if absent
The copy is made once (rsync of the tree without .git); each mutant restores the pristine files it touched before the next.
Builds run under nice -n 19 with -j3. Gate 3 run; not in ctest.
"""
import os, re, shutil, subprocess, sys

WT, SC = sys.argv[1], sys.argv[2]
ONLY = sys.argv[3:]
SRC = os.path.join(SC, "src")
BLD = os.path.join(SC, "build")
H = "releases/R0565_Games_Corrections/tests/host"
REC = os.path.join(SRC, H, "e_premise_base.txt")

def sh(cmd, **kw):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)

def trees(rel):
    return [rel, "reference/" + rel]

# id, files (relative to a tree root), [(old, new)], tests, killers the spec names
CIA = "src/machine/am_cia.c"; CIAH = "include/aminds/am_cia.h"; CH = "src/machine/am_chipset.c"; MEM = "src/machine/am_memory.c"
CPU = "src/machine/am_cpu.c"; MAC = "src/machine/am_machine.c"; TIM = "src/machine/am_timing.c"
TRACE_CLAUSE_START = "    if (machine->cpu.trace_pending) {\n        status = am_cpu_take_trace"
MUTANTS = [
    ("A-M1", CH, [("                chipset->dsk_synced = 0u;   /* R0565 (ADR-0031 A3, CC-42): the starting write closes the WORDSYNC gate */\n", "")],
     "a_wordsync", "T-A1 T-A2 T-A3"),
    ("B-M1", CIAH, [("#define AM_CIA_SDR_OUT_UNDERFLOWS 16u", "#define AM_CIA_SDR_OUT_UNDERFLOWS 15u")], "b_cia_output", "T-B1"),
    ("B-M2", CIA, [("                cia->sdr_out_pending = 0u;\n                cia->sdr_out_left = AM_CIA_SDR_OUT_UNDERFLOWS;\n",
                    "                cia->sdr_out_pending = 0u;\n")], "b_cia_output", "T-B2"),
    ("B-M3", CIA, [("            cia->sdr_out_left = 0u;\n            cia->sdr_out_pending = 0u;\n        }\n        if ((value & AM_CIA_CR_LOAD) != 0u) {",
                    "        }\n        if ((value & AM_CIA_CR_LOAD) != 0u) {")], "b_cia_output", "T-B5"),
    ("B-M4", CIA, [("            cia->sdr_out_left = 0u;\n            cia->sdr_out_pending = 0u;\n        }\n        if ((value & AM_CIA_CR_LOAD) != 0u) {",
                    "            cia->sdr_out_left = 0u;\n            cia->sdr_out_pending = 0u;\n            cia->icr_data = (uint8_t)(cia->icr_data & ~AM_CIA_ICR_SP);\n        }\n        if ((value & AM_CIA_CR_LOAD) != 0u) {")],
     "b_cia_output", "T-B12"),
    ("C-M1", MEM, [("{ 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP,", "{ 0x000000u, 0x0FFFFFu, AM_MEMORY_REGION_CHIP,")], "c_chip_repeat", "T-C1"),
    ("C-M2", MEM, [("                r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);\n", "                (void)0;\n")], "c_chip_repeat", "T-C1"),
    ("C-M3", MEM, [("{ 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },",
                    "{ 0x000000u, 0x07FFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED }, { 0x080000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_UNCONDITIONED },")],
     "c_chip_repeat", "T-C2"),
    ("C-M4", MEM, None, "c_chip_repeat", "T-C3"),   # the overlay repeated: built below (resolve_timed_cycle's test)
    # [R0565 Gate 4, ADR-0026 A3 addendum D-A3.1 (A3.2), RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)": the new machine writes
    #  D's clause in an equivalent form and the Reference keeps the spec's, so D-M1..D-M3 carry one anchor per tree ("new" / "ref"), each the
    #  same mutation of the same rule in that tree's text (the pairs shown equal over all 2,097,152 inputs, docs/gate4/t7c_record.txt).
    #  Was: one anchor, the spec's text, applied to both trees.]
    ("D-M1", CH, {"ref": [("if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {",
                           "if (hires) { (void)clamped_stop;")],
                  "new": [("if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {",
                           "if (hires) { (void)clamped_stop;")]}, "d_hires_d8", "T-D ($38/$D4)"),
    ("D-M2", CH, {"ref": [("if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {",
                           "if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) { (void)clamped_stop;")],
                  "new": [("if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {",
                           "if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) { (void)clamped_stop;")]}, "d_hires_d8", "T-D ($30/$D8)"),
    ("D-M3", CH, {"ref": [("|| clamped_stop == AM_CHIPSET_DDF_MAX)) {", "|| clamped_stop >= 0x00D4u)) {")],
                  "new": [("(uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {", "(uint16_t)((clamped_stop >= 0x00D4u) * w.unit))) {")]},
     "d_hires_d8", "T-D ($38/$D4)"),
    ("E-M1", CPU, [("    pushed_pc = (is_instruction != 0u) ? cpu->pc : cpu->pc + ae_consumed_bytes(cpu->cur_opcode, is_write);",
                    "    pushed_pc = cpu->pc; (void)ae_consumed_bytes;")], "e_ae_pc", "T-E1"),
    ("E-M2", CPU, [("        if (is_write == 0u) {\n            return 2u + src;\n        }", "        (void)is_write;")], "e_ae_pc", "T-E7"),
    ("E-M3", CPU, [("        return 2u + ((ss == 2u) ? 4u : 2u)", "        return 2u + 2u")], "e_ae_pc", "T-E16"),
    ("E-M4", CPU, [("    cpu->cur_opcode = opcode;\n    status = entry->handler(cpu, memory, opcode);",
                    "    status = entry->handler(cpu, memory, opcode);\n    cpu->cur_opcode = opcode;")], "e_ae_pc", "T-E1"),
    ("F-M1", MAC, None, "f_trace", "T-F6"),           # the clause after the poll: built below
    ("F-M2", CPU, [("    if (vector_number == 4u || vector_number == 8u || vector_number == 10u || vector_number == 11u) {\n        cpu->trace_pending = 0u;",
                    "    if (vector_number == 4u || vector_number == 8u || vector_number == 10u || vector_number == 11u\n            || vector_number == 5u || vector_number == 6u || vector_number == 7u || vector_number == 32u) {\n        cpu->trace_pending = 0u;")],
     "f_trace", "T-F4 T-F12 T-F14 T-F15"),
    ("F-M3", CPU, [("    if (status == AM_OK && (cpu->pc & 1u) != 0u) {\n        cpu->trace_pending = 0u;\n    }", "")], "f_trace", "T-F8"),
    ("F-M4", CPU, [("    cpu->trace_pending = (uint8_t)((cpu->sr & AM_CPU_SR_TRACE) != 0u);\n\n    if ((cpu->pc & 1u) != 0u) {",
                    "    if ((cpu->pc & 1u) != 0u) {"),
                   ("    status = entry->handler(cpu, memory, opcode);\n    /* R0326/ADR-0014 Decision 3",
                    "    status = entry->handler(cpu, memory, opcode);\n    cpu->trace_pending = (uint8_t)((cpu->sr & AM_CPU_SR_TRACE) != 0u);\n    /* R0326/ADR-0014 Decision 3")],
     "f_trace", "T-F2 T-F3"),
    ("F-M5", CPU, [("    cpu->stopped = 0;    /* D6: a traced STOP resumes", "    (void)0;    /* D6: a traced STOP resumes")], "f_trace", "T-F7"),
    ("F-M6", CPU, [("    if (status != AM_OK) {\n        cpu->trace_pending = 0u;\n    }\n    return status;\n}", "    return status;\n}"),
                   ("        cpu->trace_pending = 0u;   /* R0565 (ADR-0087 D1): as it was before this call - the sample is undone */\n", "")],
     "f_trace", "T-F13"),
    ("G-M1", TIM, [("            if (timing->lace) {\n                timing->lof = (uint8_t)(timing->lof ^ 1u);   /* C-IL2; C-IL3 re-decided: kept */\n            }",
                    "            timing->lof = (uint8_t)(timing->lace ? (timing->lof ^ 1u) : 0u);")], "g_vposw", "T-G2"),
    ("G-M2", TIM, [("        if (timing->vpos >= frame_line_count(timing)) {", "        if (timing->vpos == frame_line_count(timing)) {")], "g_vposw", "T-G4"),
    ("G-M3", TIM, [("    timing->lof = (uint8_t)((is_long != 0) ? 1u : 0u);\n    return AM_OK;",
                    "    g_r0565_m3_pending = (is_long != 0) ? 1 : 0;\n    return AM_OK;"),
                   ("            timing->vpos = 0u;\n            timing->frame += 1u;\n",
                    "            timing->vpos = 0u;\n            timing->frame += 1u;\n            if (g_r0565_m3_pending >= 0) { timing->lof = (uint8_t)g_r0565_m3_pending; g_r0565_m3_pending = -1; }\n"),
                   ("static uint16_t frame_line_count(const am_timing_t *timing)\n", "static int g_r0565_m3_pending = -1;\nstatic uint16_t frame_line_count(const am_timing_t *timing)\n")],
     "g_vposw", "T-G1"),
    ("G-M4", MEM, None, "g_vposw", "T-G8"),           # the byte path claims it: built below
]

def special(mid, text, rel):
    """The mutants that move code or need two edits in different shapes."""
    if mid == "C-M4" and rel.endswith("am_memory.c"):
        old = "memory->overlay && masked < 0x00040000u"
        if text.count(old) < 1:
            raise SystemExit("C-M4: overlay test not found")
        text = text.replace(old, "memory->overlay && masked < 0x200000u && (masked & 0x7FFFFu) < 0x00040000u", 1)
        o2 = "        r.kind = AM_MEMORY_REGION_ROM;\n        r.offset = masked;\n"
        if text.count(o2) != 1:
            raise SystemExit("C-M4: the overlay offset not found")
        return text.replace(o2, "        r.kind = AM_MEMORY_REGION_ROM;\n        r.offset = masked & 0x3FFFFu;\n")
    if mid == "F-M1" and rel.endswith("am_machine.c"):
        a = text.index(TRACE_CLAUSE_START)
        b = text.index("        return status;\n    }\n", a) + len("        return status;\n    }\n")
        clause = text[a:b]
        t = text[:a] + text[b:]
        anchor = "    if (machine->cpu.stopped) {\n        /*\n         * (4) CLAUSE (i)"
        i = t.index(anchor)
        return t[:i] + clause + t[i:]
    if mid == "G-M4" and rel.endswith("am_memory.c"):
        # timed_byte_write: a byte write to $DFF02A also writes the flop (from the byte's bit 7)
        m = re.search(r"static void timed_byte_write\(am_memory_t \*memory, uint32_t address, uint8_t value\)\n\{\n", text)
        if not m:
            raise SystemExit("G-M4: timed_byte_write not found")
        inj = ("    if ((address & 0x00FFFFFFu) == 0x00DFF02Au && memory->bus != NULL) {\n"
               "        (void)am_bus_field_flop_write(memory->bus, (int)((value >> 7) & 1u));\n        return;\n    }\n")
        return text[:m.end()] + inj + text[m.end():]
    raise SystemExit(f"{mid}: no special rule for {rel}")

def prepare():
    os.makedirs(SC, exist_ok=True)
    if not os.path.isdir(SRC):
        r = sh(f"mkdir -p {SRC} && tar -C {WT} --exclude=./.git --exclude='./build*' -cf - . | tar -x -C {SRC}")
        if r.returncode != 0:
            raise SystemExit("rsync failed: " + r.stderr)
    if not os.path.isdir(BLD):
        r = sh(f"cmake -S {SRC} -B {BLD} -DCMAKE_BUILD_TYPE=Release", env=dict(os.environ))
        if r.returncode != 0:
            raise SystemExit("configure failed: " + r.stderr[-2000:])

TARGETS = " ".join(f"test_games_{t} test_games_{t}_ref" for t in
                   ["a_wordsync", "b_cia_output", "c_chip_repeat", "d_hires_d8", "e_ae_pc", "f_trace", "g_vposw"])

def build():
    r = sh(f"nice -n 19 cmake --build {BLD} -j3 --target {TARGETS}")
    return r.returncode == 0, (r.stdout + r.stderr)[-3000:]

def run_tests(t):
    out = {}
    for v in ("", "_ref"):
        exe = os.path.join(BLD, f"test_games_{t}{v}")
        args = [exe] + ([REC] if t == "e_ae_pc" else [])
        r = subprocess.run(args, capture_output=True, text=True, timeout=1800)
        fails = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith("[FAIL]")]
        out[v or "new"] = (r.returncode, fails)
    return out

def apply(mid, rel, edits):
    touched = []
    for tr in trees(rel):
        p = os.path.join(SRC, tr)
        if not os.path.exists(p):
            continue
        text = open(p).read()
        orig = text
        if edits is None:
            text = special(mid, text, tr)
        else:
            per_tree = edits[("ref" if tr.startswith("reference/") else "new")] if isinstance(edits, dict) else edits
            for old, new in per_tree:
                if text.count(old) != 1:
                    raise SystemExit(f"{mid}: anchor found {text.count(old)} times in {tr}: {old[:80]!r}")
                text = text.replace(old, new)
        open(p, "w").write(text)
        touched.append((p, orig))
    return touched

def main():
    prepare()
    results = []
    todo = [m for m in MUTANTS if not ONLY or m[0] in ONLY]
    if not ONLY or "M0" in ONLY:
        ok, log = build()
        res = {t: run_tests(t) for t in ["a_wordsync", "b_cia_output", "c_chip_repeat", "d_hires_d8", "e_ae_pc", "f_trace", "g_vposw"]}
        clean = ok and all(rc == 0 for r in res.values() for rc, _ in r.values())
        print(f"M0 (no mutation): {'PASS - every test passes in both trees' if clean else 'FAIL'}", flush=True)
        if not clean:
            print(log)
            for t, r in res.items():
                print(t, r)
            sys.exit(1)
    for mid, rel, edits, t, named in todo:
        touched = apply(mid, rel, edits)
        ok, log = build()
        if not ok:
            print(f"{mid}: BUILD FAILED\n{log}", flush=True)
            results.append((mid, "BUILD FAILED"))
        else:
            res = run_tests(t)
            killed = all(rc != 0 for rc, _ in res.values())
            ids = sorted({re.sub(r"^\[FAIL\] \*\*\* (T-[A-Z0-9a-z-]+).*$", r"\1", f) for _, fs in res.values() for f in fs if f.startswith("[FAIL] ***")})
            verdict = "KILLED" if killed else "SURVIVED"
            print(f"{mid}: {verdict} in both trees by {' '.join(ids) or '(no *** line)'} (spec names: {named})", flush=True)
            for v, (rc, fs) in res.items():
                print(f"    {v}: rc {rc}, {len(fs)} failing checks; first: {fs[0][:150] if fs else '-'}", flush=True)
            results.append((mid, verdict))
        for p, orig in touched:
            open(p, "w").write(orig)
    print("R0565 MUTANTS: " + ("PASS" if all(v == "KILLED" for _, v in results) else "FAIL") +
          f" ({sum(v == 'KILLED' for _, v in results)} of {len(results)} killed)")

main()
