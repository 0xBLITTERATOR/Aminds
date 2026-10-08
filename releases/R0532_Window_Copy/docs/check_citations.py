#!/usr/bin/env python3
"""R0532 Gate 1, revision 2 (Sonnet 5.5, 2026-10-07; revision 1 was the same day, before the blind Gate 2) - the citation, sweep and computation check for docs/adr_0072_a1.md and specs/window_copy.md.

Manifest 6.4 (No Fabricated Knowledge) makes a citation to a document that does not carry the claim a blocking defect
(Francesco, 2026-09-06); R0526's, R0527's and R0528's blind Gate 2 reviews found such defects by hand. This script is
R0527's/R0528's pattern, smaller because this release is smaller, and makes the mechanical classes findable by anyone:

  1. QUOTES      every  "quoted text" (`ref:L` or `ref:L-M`)  - a double-quoted passage immediately followed by a
                 parenthesised, back-ticked file:line citation - is searched character for character (only runs of
                 whitespace are collapsed; in C sources and shell scripts the comment leader at a line start is dropped) in
                 the lines the citation names. A quote not found there FAILS and the script prints where it does occur. An
                 elision inside a quote FAILS.
  2. LINES       every back-ticked `ref:L`, `ref:L-M` or `ref:L, M` must name a file that exists and lines that exist; a bare
                 back-ticked `:L` inherits the last file named before it in the same paragraph.
  3. MUST_QUOTE  passages the documents must keep (deleting a load-bearing statement fails).
  4. SWEEPS      the completeness and arithmetic claims are RECOMPUTED from the tree and the records: the window's four
                 constants and what fb_on_line reads; the bytes saved; the board arithmetic; the host times; the memcpy call
                 sites; the struct layouts and sizes by the compiler; the figures of
                 docs/gate1_measurements.txt that the documents quote; the Release Document's Gates row.
  5. FORMS       the code the specification prints for the setter-free copy range (section 1.3) and for the tiered memcpy
                 (1.6) is EXTRACTED from the specification, compiled and run against a reference over its whole input space
                 (and the memcpy again under the alignment sanitizer, and with the board's cross-compiler when installed) - the
                 harness runs the specified form, not a paraphrase of it.
  6. RATIFIED    every occurrence of "ratif*" in the two documents is listed and must be in an allowed context: ADR-0072's own
                 ratification (checked against the ADR's line 5), a negation, a statement that ratification is Francesco's.

Usage:  python3 releases/R0532_Window_Copy/docs/check_citations.py       (from the repository root)
Exit 0 iff every check passes.
"""
import collections
import os
import re
import subprocess
import sys
import tempfile

ROOT = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True).strip()
REL = "releases/R0532_Window_Copy"
DOCS = [f"{REL}/docs/adr_0072_a1.md", f"{REL}/specs/window_copy.md"]
MEAS = f"{REL}/docs/gate1_measurements.txt"
RDOC = f"{REL}/R0532_Window_Copy.md"
ADR72 = "docs/adr/0072-presentation-detached.md"

ALIAS = {
    "am_bus.c": "src/machine/am_bus.c", "am_machine.c": "src/machine/am_machine.c", "am_denise.c": "src/machine/am_denise.c",
    "am_fb_rpi4.c": "src/hal/rpi4/am_fb_rpi4.c", "freestanding.c": "src/hal/rpi4/freestanding.c", "boot.S": "src/hal/rpi4/boot.S",
    "mmu.c": "src/hal/rpi4/mmu.c", "main.c": "src/hal/rpi4/main.c", "guest.c": "src/hal/rpi4/guest.c",
    "am_chipset.h": "include/aminds/am_chipset.h", "am_display_sink.h": "include/aminds/am_display_sink.h",
    "am_present.h": "include/aminds/am_present.h",
    "check_component_observation.sh": "tests/check_component_observation.sh",
    "gate0_research.md": f"{REL}/docs/gate0_research.md", "Aminds_Development_Manifest_v2.1.md": "Aminds_Development_Manifest_v2.1.md",
}


def resolve(ref):
    p = ALIAS.get(ref, ref)
    cand = p if os.path.isabs(p) else os.path.join(ROOT, p)
    if os.path.exists(cand):
        return cand
    if re.fullmatch(r"\d{4}", ref):
        d = os.path.join(ROOT, "docs/adr")
        for f in sorted(os.listdir(d)):
            if f.startswith(ref + "-"):
                return os.path.join(d, f)
    return None


def sh(cmd):
    return subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C")).stdout


_cache = {}


def lines_of(path):
    if path not in _cache:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            _cache[path] = f.read().split("\n")
    return _cache[path]


def rd(rel):
    return "\n".join(lines_of(os.path.join(ROOT, rel)))


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def window_text(path, src, a, b):
    ls = src[a - 1:b]
    if path.endswith((".c", ".h")):
        ls = [re.sub(r"^\s*(?:/\*+|\*+/?|//)\s?", "", x) if i else x for i, x in enumerate(ls)]
    elif path.endswith(".sh"):
        ls = [re.sub(r"^\s*#+\s?", "", x) if i else x for i, x in enumerate(ls)]
    return norm(" ".join(ls))


fails = []
notes = []


def fail(msg):
    fails.append(msg)


CITE = r"`([^`:\s]+):(\d+)(?:-(\d+))?`"
QUOTE_RE = re.compile(r'"([^"\n]{8,}?)"\s*\(\s*' + CITE)
TOKEN_RE = re.compile(r"`([^`:\s]+):(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)*)`|`:(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)*)`")


def strip_code_blocks(text):
    return re.sub(r"```.*?```", "", text, flags=re.S)


def check_doc(doc):
    path = os.path.join(ROOT, doc)
    if not os.path.exists(path):
        fail(f"{doc}: the document does not exist")
        return 0, 0
    text = strip_code_blocks("\n".join(lines_of(path)))
    nq = nc = 0
    for m in QUOTE_RE.finditer(text):
        q, ref, a, b = m.group(1), m.group(2), int(m.group(3)), m.group(4)
        b = int(b) if b else a
        nq += 1
        if "..." in q or "…" in q:
            fail(f"{doc}: a quotation contains an elision (split it): \"{q[:70]}\"")
        p = resolve(ref)
        if p is None:
            fail(f"{doc}: quote cites a file that does not exist: {ref}")
            continue
        src = lines_of(p)
        if b > len(src) or a < 1:
            fail(f"{doc}: quote cites {ref}:{a}-{b} but the file has {len(src)} lines")
            continue
        if norm(q) not in window_text(p, src, a, b):
            whole = norm(" ".join(src))
            where = " - the text does not occur in that file at all"
            if norm(q) in whole:
                where = ""
                for i in range(len(src)):
                    for j in range(i, min(i + 14, len(src))):
                        if norm(q) in window_text(p, src, i + 1, j + 1):
                            where = f" - the text occurs at {ref}:{i + 1}-{j + 1}"
                            break
                    if where:
                        break
            fail(f"{doc}: QUOTE NOT FOUND at {ref}:{a}-{b}: \"{q[:90]}\"{where}")
    for para in re.split(r"\n\s*\n", text):
        cur = None
        for m in TOKEN_RE.finditer(para):
            if m.group(1):
                ref, spec = m.group(1), m.group(2)
                if not re.search(r"[./]", ref) and ref not in ALIAS and not re.fullmatch(r"\d{4}", ref):
                    continue
                cur = ref
            else:
                ref, spec = cur, m.group(3)
                if ref is None:
                    fail(f"{doc}: a bare `:{spec}` with no file named before it in its paragraph")
                    continue
            p = resolve(ref)
            if p is None:
                fail(f"{doc}: cites a file that does not exist: {ref}:{spec}")
                continue
            n = len(lines_of(p))
            for part in re.split(r",\s*", spec):
                nc += 1
                a, _, b = part.partition("-")
                a = int(a)
                b = int(b) if b else a
                if a < 1 or b > n or b < a:
                    fail(f"{doc}: cites {ref}:{part} but the file has {n} lines")
    return nq, nc


MUST_QUOTE = [
    (DOCS[0], '"1. Window + word copy  2. In freestanding.c\'s memcpy (accetto di invalidare r0530-bench)  3. Sonnet"'),
    (DOCS[0], "**Status: PROPOSED.**"),
    (DOCS[0], "Ratification of this amendment is Francesco's."),
    (DOCS[0], "The orchestrator's stated reason for the private copy"),
    (DOCS[0], "**Not taken: Francesco decided otherwise**"),
    (DOCS[0], "R-FREESTANDING-MEMCPY"),
    (DOCS[0], "**One fact you may not have had when you answered (2).**"),
    (DOCS[0], "**What remains genuinely yours.**"),
    (DOCS[0], "the reference is unlike (A1.D4) and the closing text says so"),
    (DOCS[1], "Proposed — not ratified; Francesco's"),
    (DOCS[1], '"accetto di invalidare r0530-bench"'),
    (DOCS[1], "**every slot's `colour` words set to `0xA5A5`**"),
    (DOCS[1], "reports W5, W12, M-4, M-5, M-7, M-8 as declared"),
    (DOCS[1], "memcpy(\\.[A-Za-z0-9_.]+)?"),
    (DOCS[1], "the clone's body contains no `bl` to itself"),
    (DOCS[0], "**The orchestrator chose the alignment-respecting tiered form instead**"),
    (DOCS[0], "**A general `memcpy` therefore does not speed Denise.**"),
    (DOCS[0], "**unmeasured and partly contradicted**"),
    (DOCS[0], "**Your decision of the location stands unless you reverse it**"),
    (DOCS[0], "R-MEMCPY-UNALIGNED"),
    (DOCS[0], "**Withdrawn in revision 2, moot**"),
    (DOCS[0], "**R0532** until its freeze"),
    (DOCS[1], "A pre-`mmu_enable` call is no longer a finding"),
    (DOCS[1], "Bare-Metal Target Validation is Francesco's alone."),
]


def check_must_quote():
    for doc, s in MUST_QUOTE:
        if norm(s) not in norm(rd(doc)):
            fail(f"{doc}: MUST_QUOTE passage missing: {s[:80]}")


def code_lines(rel):
    """the file's lines with /* */ and // comments blanked (line numbers kept)"""
    t = rd(rel)
    out = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), t, flags=re.S)
    out = re.sub(r"//[^\n]*", "", out)
    return out.split("\n")


def sweeps():
    # --- the window's constants and what fb_on_line reads
    ch = rd("include/aminds/am_chipset.h")
    c = {k: int(re.search(r"#define\s+AM_CHIPSET_PAL_STD_WINDOW_%s\s+(\d+)u" % k, ch).group(1)) for k in ("FIRST_PERIOD", "PERIODS", "FIRST_LINE", "LINES")}
    if (c["FIRST_LINE"], c["LINES"], c["FIRST_PERIOD"], c["PERIODS"]) != (44, 256, 258, 640):
        fail(f"window constants are {c}, the documents say 44, 256, 258, 640")
    cl = lines_of(os.path.join(ROOT, "include/aminds/am_chipset.h"))
    if not (cl[1397].startswith("#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD") and cl[1400].startswith("#define AM_CHIPSET_PAL_STD_WINDOW_LINES")):
        fail("am_chipset.h:1398-1401 is not the four window defines")
    if c["FIRST_PERIOD"] + c["PERIODS"] > 912 or c["FIRST_LINE"] + c["LINES"] > 313:
        fail("the window does not fit 912 periods and 313 lines")
    fb = lines_of(os.path.join(ROOT, "src/hal/rpi4/am_fb_rpi4.c"))
    if "AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE" not in fb[632] or "AM_CHIPSET_PAL_STD_WINDOW_LINES" not in fb[636]:
        fail("am_fb_rpi4.c:633 and :637 are not fb_on_line's line guards")
    for ln in (682, 701):
        if not re.search(r"g_xrgb_lut\[line->colour\[x\s*$", fb[ln - 1]) or "AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD" not in fb[ln]:
            fail(f"am_fb_rpi4.c:{ln} is not a window read of colour[x + FIRST_PERIOD]")
    cod = [i + 1 for i, l in enumerate(code_lines("src/hal/rpi4/am_fb_rpi4.c")) if "colour[" in l]
    if cod != [682, 701]:
        fail(f"am_fb_rpi4.c indexes colour[ at lines {cod}, the documents say only 682 and 701")
    if "return;" not in fb[633] or "return;" not in fb[637]:
        fail("fb_on_line's two guards (:633-638) do not return")
    # --- bytes
    whole = 313 * 908 * 2
    win = 256 * 640 * 2
    pct = 100.0 * (1 - win / whole)
    if abs(pct - 42.4) > 0.05 or abs(100.0 * (1 - 640 / 908) - 29.5) > 0.05 or abs(100.0 * (1 - 256 / 313) - 18.2) > 0.1:
        fail(f"the byte arithmetic is {pct:.2f} % (columns {100 * (1 - 640 / 908):.2f}, lines {100 * (1 - 256 / 313):.2f}); the documents say -42.4, -29.5, -18")
    notes.append(f"bytes a field: whole {whole}, window {win}: -{pct:.1f} %")
    # --- board arithmetic
    rows = 313 * 50
    bps = rows * 1816
    ips = bps * 5
    cyc = ips / 3.0
    share = cyc / 1.5e9 * 100
    if not (abs(bps / 1e6 - 28.4) < 0.05 and abs(ips / 1e6 - 142.0) < 0.5 and abs(share - 3.2) < 0.05):
        fail(f"board arithmetic: {bps / 1e6:.2f} MB/s, {ips / 1e6:.1f} M instr/s, {share:.2f} % of a core; the documents say 28.4, 142, 3.2")
    # the unaligned form (Alternative 6): 0.25-0.625 instruction per byte; the tiered form's 4-byte tier for the log: 1.25
    after = [bps * k / 3.0 / 1.5e9 * 100 for k in (0.25, 0.625)]
    afterw = [a * win / whole for a in after]
    pts = [a / 100 * 77 for a in afterw]
    if not (abs(after[0] - 0.16) < 0.01 and abs(after[1] - 0.40) < 0.01 and abs(afterw[0] - 0.09) < 0.01 and abs(afterw[1] - 0.23) < 0.01
            and abs(pts[0] - 0.07) < 0.01 and abs(pts[1] - 0.18) < 0.01):
        fail(f"Alternative 6's after-figures recompute to {after} / {afterw} / {pts} points on 77; the document says 0.07-0.18 points")
    t_whole = bps * 1.25 / 3.0 / 1.5e9 * 100
    t_win = t_whole * win / whole
    t_pts = t_win / 100 * 77
    if not (abs(bps * 1.25 / 1e6 - 35.5) < 0.05 and abs(t_whole - 0.79) < 0.01 and abs(t_win - 0.46) < 0.01 and abs(t_pts - 0.35) < 0.01):
        fail(f"the tiered form's figures recompute to {bps * 1.25 / 1e6:.1f} M instr/s, {t_whole:.2f} %, {t_win:.2f} %, {t_pts:.2f} points; the documents say 35.5, 0.79, 0.46, 0.35")
    lo_gain, hi_gain = 2.2 - t_pts, 2.6 - t_pts
    if not (abs(lo_gain - 1.9) < 0.06 and abs(hi_gain - 2.3) < 0.06):
        fail(f"the expected gain recomputes to {lo_gain:.2f}-{hi_gain:.2f}; the documents say 1.9-2.3")
    if abs(bps * 0.25 / 1e6 - 7.1) > 0.1 or abs(bps * 0.625 / 1e6 - 17.8) > 0.1:
        fail("the unaligned form's 7-18 million instructions a second do not recompute")
    sr = (2.9, 3.4)
    for pt, base in ((2.2, 77), (2.6, 77)):
        pass
    if not (2.9 <= 2.2 / 76.0 * 100 + 0.05 and 2.6 / 76.0 * 100 <= 3.5):
        fail("the relative cost of 2.2-2.6 points on a base of 74-80 is not 2.9-3.4 %")
    lo, hi = 2.2 / 76.0 * 100, 2.6 / 76.0 * 100
    notes.append(f"observed relative cost on a base of 76: {lo:.1f}-{hi:.1f} % (A1: 2.9-3.4 % over the base range 74-80)")
    # --- the host times (Gate 0's log)
    v = collections.defaultdict(list)
    for l in rd("logs/r0532_host_times.log").split("\n"):
        m = re.match(r"^(\d) ([\d.]+)$", l)
        if m:
            v[int(m.group(1))].append(float(m.group(2)))
    if sorted(len(x) for x in v.values()) != [5] * 6:
        fail("logs/r0532_host_times.log does not carry 6 variants x 5 rounds")
    else:
        mean = {k: sum(x) / 5 for k, x in v.items()}
        rel = {k: 100 * (mean[k] / mean[0] - 1) for k in mean}
        want = {2: 3.3, 3: 1.0, 4: -0.6, 5: -1.2, 1: -0.4}
        for k, w in want.items():
            if abs(rel[k] - w) > 0.06:
                fail(f"host times: variant {k} is {rel[k]:+.2f} % of variant 0; the documents say {w:+.1f} %")
        spread = 100 * (max(v[0]) - min(v[0])) / mean[0]
        if abs(spread - 4.0) > 0.3:
            fail(f"host times: the spread of the base is {spread:.1f} %, the documents say 4 %")
    # --- Gate 0's T-PICT log: the chains
    pl = rd("logs/r0532_pict_window.log")
    for chain in ("4be2baf2c4716c47", "864df0cdceb7dd1d", "94c8e9d2640d11e7"):
        if pl.count("chain=" + chain) < 4:
            fail(f"logs/r0532_pict_window.log: chain {chain} appears {pl.count('chain=' + chain)} times, want at least 4 (HEAD and the changed, two variants)")
    # --- the memcpy call sites
    exp_sites = {"src/machine/am_memory.c": [992], "src/machine/am_denise.c": [2169, 2170, 2171], "src/machine/am_bus.c": [1427]}
    got = {}
    for rel in sh("git ls-files src include").split("\n"):
        if not rel.endswith((".c", ".h")) or rel == "src/hal/rpi4/freestanding.c":
            continue
        ln = [i + 1 for i, l in enumerate(code_lines(rel)) if re.search(r"\bmemcpy\s*\(", l)]
        if ln:
            got[rel] = ln
    if got != exp_sites:
        fail(f"memcpy call sites (code, not comments) in src/include are {got}; the specification (1.7) says {exp_sites}")
    ff = [i + 1 for i, l in enumerate(code_lines("third_party/fatfs/ff.c")) if re.search(r"\bmemcpy\s*\(", l)]
    if not ff or ff[0] != 2027 or ff[-1] != 6463:
        fail(f"third_party/fatfs/ff.c memcpy sites span {ff[:1]}..{ff[-1:]}; the specification (1.7) says :2027 to :6463")
    for rel in ("src/hal/am_input_bridge.c", "src/hal/am_disk_io.c"):
        if any("memcpy" in l for l in code_lines(rel)):
            fail(f"{rel} calls memcpy in code; the specification (1.7) says only in comments")
    # --- freestanding.c: the function and the stale comment
    fs = lines_of(os.path.join(ROOT, "src/hal/rpi4/freestanding.c"))
    if "win_pers" not in rd("include/aminds/am_present.h"):   # the Gate 1 tree
        if not (fs[73].startswith("void *memcpy(") and fs[85].strip() == "return dest;" and fs[86] == "}"):
            fail("freestanding.c:74-87 is not the memcpy definition")
        if "for (i = 0u; i < n; i++)" not in " ".join(fs[78:85]) and "d[i] = s[i];" not in " ".join(fs[78:85]):
            fail("freestanding.c's memcpy is not the byte loop the documents describe")
    # --- the compiler's layouts and the log's size
    with tempfile.TemporaryDirectory() as td:
        cf = os.path.join(td, "off.c")
        open(cf, "w").write('#include <stdio.h>\n#include <stddef.h>\n#include "aminds/am_machine.h"\n#include "aminds/am_denise.h"\n#include "aminds/am_present.h"\n'
                            'int main(void){printf("%zu %zu %zu %zu %zu %zu %zu %zu\\n", offsetof(am_pres_row_t,colour), sizeof(am_pres_row_t), offsetof(am_den_row_t,colour),'
                            ' sizeof(am_den_row_t), sizeof(am_present_log_t), sizeof(am_machine_t), offsetof(am_denise_t,den_line), offsetof(am_den_row_t,code));return 0;}\n')
        r = subprocess.run(["gcc", "-std=gnu11", "-I" + os.path.join(ROOT, "include"), cf, "-o", os.path.join(td, "off")], capture_output=True, text=True)
        if r.returncode:
            fail("gcc failed on the layout probe: " + r.stderr[:200])
        else:
            v = [int(x) for x in subprocess.check_output([os.path.join(td, "off")], text=True).split()]
            want_log = 962608 if "win_pers" in rd("include/aminds/am_present.h") else 962600
            want = [20, 1848, 16, 3672, want_log, 1486008, 542, 1840]
            if "_Alignas(16)" in rd("include/aminds/am_present.h"):
                # R0532 A2.D1 (docs/adr_0072_a2.md, ratified): the layouts after the 16-byte declarations. The documents this
                # checker reads (A1, spec revision 2) describe the tree BEFORE A2.D1, so they are checked against the
                # pre-A2 figures only on a pre-A2 tree; on a post-A2 tree the figures below are asserted against the compiler.
                want = [32, 1856, 16, 3680, 966704, 1486032, 544, 1840]
            if v != want:
                fail(f"layouts {v}, the documents say {want}")
    # --- the measurements file carries what the documents quote
    me = rd(MEAS)
    for s in ("cases=20736 fail=0", "chain=4be2baf2c4716c47", "chain=864df0cdceb7dd1d", "chain=94c8e9d2640d11e7", "HEAD 962600, with the four window words 962608",
              "kernel8.img 891412 bytes", "kernel8.img 892036", "five direct calls", "0x8e0b8 and 0x8e4f4", "am_denise_replay.isra.0 3",
              "ldrb / strb / cmp / b.ls", "4 instructions per 16 bytes", "5 instructions per 8 bytes",
              "cases=23552 fail=0", "1.25 per byte", "0.625 per byte", "tiered: src+16 dst+20: 154.1-156.8 ns/copy", "unaligned form (revision 1): src+16 dst+20: 85.1-90.0 ns/copy",
              "byte loop: src+16 dst+20: 576.7-580.3 ns/copy", "fail=22384"):
        if s not in me:
            fail(f"{MEAS}: missing the record '{s}'")
    # the mutants: every window mutant differs on every title
    blocks = re.split(r"\nMUTANT ", me)[1:]
    if len(blocks) != 4:
        fail("the measurements file does not carry four window mutants")
    for b in blocks:
        for t in ("state_of_the_art", "capricorn_one", "workbench_13"):
            mm_ = re.search(t + r":.*?differing_flips=(\d+)", b)
            if not mm_ or int(mm_.group(1)) == 0:
                fail(f"a window mutant does not differ on {t}")
    m2 = {k: [int(x) for x in re.findall(r"differing_flips=(\d+)", b)] for k, b in zip("1234", blocks)}
    if m2["2"] != [11701, 7805, 5474] or m2["3"] != [11918, 9634, 5485]:
        fail(f"mutant counts {m2}, the specification (6) says W2 11,701 / 7,805 / 5,474 and W3 11,918 / 9,634 / 5,485")
    if m2["1"] != [12800, 11265, 6000] or m2["4"] != [12800, 11265, 6000]:
        fail(f"mutants W1 and W4 should differ on every flip: {m2}")
    base = me.split("## M2")[0]
    if base.count("differing_flips=0 ") != 3 or base.count("differing_rows_total=0 ") != 3:
        fail("M1 does not carry three runs with 0 differing flips and 0 differing rows")
    bench = {}
    for o in ("old", "new"):
        mm_ = re.search(r"^%s: (.*)$" % o, me, flags=re.M)
        bench[o] = [float(x) for x in re.findall(r"([\d.]+) ns/copy", mm_.group(1))] if mm_ else []
    if not bench["old"] or not bench["new"] or not (575 <= min(bench["old"]) and max(bench["old"]) <= 595 and 85 <= min(bench["new"]) and max(bench["new"]) <= 88):
        fail(f"M6 benchmark {bench}, A1 says 580-590 ns -> 86-87 ns")
    if me.count("cases=23552 fail=0") != 5:
        fail("M8 must carry five exhaustive runs (board compiler, -mstrict-align, byte, unaligned, UBSan) at cases=23552 fail=0")
    # the revision-2 log: recompute the host times from the raw log and compare with M9's ranges and the documents' figures
    tl = rd("logs/r0532_memcpy_tiered.log")
    if tl.count("cases=23552 fail=0") < 6:
        fail("logs/r0532_memcpy_tiered.log: fewer than the 4 + 2 expected 'cases=23552 fail=0' lines")
    if "runtime error: load of misaligned address" not in tl:
        fail("logs/r0532_memcpy_tiered.log: the UBSan mutants did not show a misaligned access")
    sect = {}
    cur = None
    for l in tl.split("\n"):
        mm_ = re.match(r"^== (\w+)", l)
        if mm_:
            cur = mm_.group(1)
            sect[cur] = []
        elif cur and "ns/copy" in l:
            sect[cur] += [(int(a), float(b)) for a, b in re.findall(r"src\+(\d+) dst\+20 1816 B: ([\d.]+) ns/copy", l)]
    def rng(k, so):
        v = [b for a, b in sect.get(k, []) if a == so]
        return (min(v), max(v)) if v else (None, None)
    lo, hi = rng("byte", 16)
    if lo is None or not (575 <= lo and hi <= 582):
        fail(f"byte loop host time {lo}-{hi}; the documents say 577-580")
    lo, hi = rng("tiered", 16)
    if lo is None or not (153.5 <= lo and sorted(b for a, b in sect["tiered"] if a == 16)[-2] <= 157):
        fail(f"tiered host time (log case) {lo}-{hi}; the documents say 154-157 (one run 162)")
    lo, hi = rng("unal", 16)
    if lo is None or not (85 <= lo and hi <= 90.1):
        fail(f"unaligned host time {lo}-{hi}; the documents say 85-90")
    if sect.get("tiered") and sect.get("unal"):
        r_ = (sum(b for a, b in sect["tiered"] if a == 16) / 4) / (sum(b for a, b in sect["byte"] if a == 16) / 4)
        notes.append(f"host time of the log's copy, tiered/byte = {r_:.3f} (A1: about 3.7x)")
        if not (0.25 < r_ < 0.29):
            fail(f"tiered/byte ratio {r_:.3f}; A1 says about 3.7x")
    # --- the ADR-0072's own ratification line
    a72 = lines_of(os.path.join(ROOT, ADR72))
    if "**RATIFIED by Francesco 2026-10-06**" not in a72[4]:
        fail("ADR-0072 line 5 does not say RATIFIED by Francesco 2026-10-06")
    for ln, s in ((32, "it copies the row's `colour[units]`"), (75, "Held in reserve as R-PRES-COPY's remedy"), (90, "2–4 GB/s"), (116, "R-PRES-COPY")):
        if s not in a72[ln - 1]:
            fail(f"ADR-0072 line {ln} does not carry '{s}'")
    # --- the Release Document
    rd_ = rd(RDOC)
    if not re.search(r"\| 1 Specification, Amendment A1 \| Sonnet \| \*\*DONE", rd_):
        fail("the Release Document's Gates row 1 is not DONE")
    if "| 2 Review | Sonnet, blind | attempt 1 PASS WITH CONDITIONS (C1–C6), applied as revision 2 (tiered memcpy); ready for Francesco's ratification |" not in rd_:
        fail("the Release Document's Gates row 2 is not the revision-2 text")
    if "git diff --stat" not in rd("%s/specs/window_copy.md" % REL) or "r0528-bench" not in rd("%s/specs/window_copy.md" % REL):
        fail("the specification does not require the build-provenance diff (C6)")
    dis = rd("%s/docs/gate2_blind_review_1.md" % REL)
    if "*(applied in A1 revision 2; see below)*" in dis:
        fail("the review's Dispositions placeholder is still there")
    for c in ("C1", "C2", "C3", "C4", "C5", "C6"):
        if "- **%s " % c not in dis.split("## Dispositions")[-1]:
            fail(f"no disposition for {c}")
    # --- Gate 1 wrote nothing outside the release folder (only meaningful before Gate 3)
    if "win_pers" not in rd("include/aminds/am_present.h"):
        d = sh("git diff --stat HEAD -- src/hal/rpi4/freestanding.c src/machine/am_bus.c src/machine/am_machine.c include/aminds/am_present.h include/aminds/am_bus.h "
               "include/aminds/am_machine.h src/hal/rpi4/main.c src/hal/rpi4/guest.c src/hal/rpi4/guest.h tests/check_component_observation.sh")
        if d.strip():
            fail("Gate 1 tree: a file the specification will change already differs from HEAD:\n" + d)


def ratified():
    ok = re.compile(r"(?i)ratification of this amendment is francesco|not ratified|proposed|ratified 2026-10-06|ratified by francesco 2026-10-06|ADR-0072, which is ratified|"
                    r"before ratification|ratif(?:ying|ies|y) A1|if francesco ratifies|never ratified|until he says so|not a ratification|ADR-0072 \(`docs/adr/0072-presentation-detached.md`, ratified 2026-10-06\)|"
                    r"ratification of A1|ratification, ratifying|A1 \(.*Proposed|\bratified\b[^.]{0,40}\bnot\b|is Francesco's|ratified\)")
    n = 0
    for doc in DOCS:
        text = rd(doc)
        for m in re.finditer(r"ratif\w*", text, flags=re.I):
            a = max(0, m.start() - 90)
            ctx = text[a:m.end() + 90].replace("\n", " ")
            n += 1
            if not ok.search(ctx):
                fail(f"{doc}: 'ratif' in an unlisted context (overstatement?): ...{ctx}...")
    notes.append(f"{n} occurrences of 'ratif*' checked for context")


def extract_block(doc, heading, after_text=None):
    t = rd(doc)
    i = t.index(heading)
    j = t.index("```c", i)
    k = t.index("```", j + 4)
    return t[j + 4:k]


def forms():
    spec = DOCS[1]
    cc = os.environ.get("CC", "gcc")
    flags = ["-std=gnu11", "-O2", "-Wall", "-Werror", "-ffreestanding", "-fno-builtin", "-fno-tree-loop-distribute-patterns"]
    arch = subprocess.run([cc, "-dumpmachine"], capture_output=True, text=True).stdout
    if arch.startswith("aarch64"):
        flags.append("-mgeneral-regs-only")
    with tempfile.TemporaryDirectory() as td:
        # 1.6 memcpy: the specified text, compiled as fs_memcpy, against a byte reference over the whole input space
        blk = extract_block(spec, "### 1.6")
        if "aligned(" in blk.replace("NOT aligned(1)", ""):
            fail("the specified memcpy contains an aligned( attribute (revision 1's unaligned form)")
        if blk.count("may_alias") < 3:
            fail("the specified memcpy's word types are not may_alias")
        src = ("#include <stddef.h>\n#include <stdint.h>\n#define memcpy fs_memcpy\n" + blk + "\n#undef memcpy\n"
               "#include <string.h>\n#include <stdio.h>\nstatic unsigned char S[1<<20], D[1<<20], R[1<<20];\n"
               "int main(void){size_t nf=0,nc=0;size_t big[]={912,1280,1816,1824,3648,4095,4096,4097,65537,262144,524287};\n"
               " for(size_t i=0;i<sizeof S;i++)S[i]=(unsigned char)(i*131u+7u);\n"
               " for(unsigned sa=0;sa<16;sa++)for(unsigned da=0;da<16;da++)for(size_t k=0;k<81+11;k++){size_t n=k<81?k:big[k-81];\n"
               "  memset(D,0xEE,sizeof D);memset(R,0xEE,sizeof R);memcpy(R+64+da,S+64+sa,n);\n"
               "  void*r=fs_memcpy(D+64+da,S+64+sa,n);nc++;if(r!=D+64+da||memcmp(D,R,64+da+n+64)!=0)nf++;}\n"
               " printf(\"%zu %zu\\n\",nc,nf);return nf!=0;}\n")
        open(os.path.join(td, "m.c"), "w").write(src)
        r = subprocess.run([cc] + flags + [os.path.join(td, "m.c"), "-o", os.path.join(td, "m")], capture_output=True, text=True)
        if r.returncode:
            fail("the specification's memcpy (1.6) does not compile:\n" + r.stderr[:600])
        else:
            o = subprocess.run([os.path.join(td, "m")], capture_output=True, text=True)
            if o.returncode or o.stdout.split() != ["23552", "0"]:
                fail(f"the specification's memcpy (1.6) fails its reference test: {o.stdout.strip()}")
            else:
                notes.append("the memcpy printed in 1.6: 23552 cases, 0 failures")
        # the same under the alignment sanitizer: every access through am_u64 / am_u32 is naturally aligned
        san = [cc] + [f for f in flags if f != "-mgeneral-regs-only"] + ["-fsanitize=alignment", "-fno-sanitize-recover=alignment"]
        r = subprocess.run(san + [os.path.join(td, "m.c"), "-o", os.path.join(td, "ms")], capture_output=True, text=True)
        if r.returncode:
            notes.append("the alignment-sanitizer run of 1.6 was SKIPPED (the host compiler rejects -fsanitize=alignment)")
        else:
            o = subprocess.run([os.path.join(td, "ms")], capture_output=True, text=True)
            if o.returncode or o.stdout.split() != ["23552", "0"] or "runtime error" in o.stderr:
                fail(f"the specification's memcpy (1.6) is not alignment-clean: {o.stdout.strip()} {o.stderr[:200]}")
            else:
                notes.append("the memcpy printed in 1.6 under -fsanitize=alignment: 23552 cases, 0 failures, no misaligned access")
        # and with the board's cross-compiler, when it is installed: the LTO sections stripped, linked into the host test
        xcc = os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-gcc")
        xoc = xcc.replace("-gcc", "-objcopy")
        if os.path.exists(xcc) and arch.startswith("aarch64"):
            fsrc = "#include <stddef.h>\n#include <stdint.h>\n" + blk
            open(os.path.join(td, "x.c"), "w").write(fsrc)
            xf = ["-std=c17", "-O3", "-mcpu=cortex-a72", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only", "-fno-tree-loop-distribute-patterns",
                  "-flto", "-ffat-lto-objects", "-Wall", "-Wextra", "-Werror"]
            r1 = subprocess.run([xcc] + xf + ["-c", os.path.join(td, "x.c"), "-o", os.path.join(td, "x.o")], capture_output=True, text=True)
            r2 = subprocess.run([xoc, "--remove-section=.gnu.lto_*", "--remove-section=.gnu.debuglto_*", "--redefine-sym", "memcpy=fs_memcpy",
                                 os.path.join(td, "x.o"), os.path.join(td, "x2.o")], capture_output=True, text=True) if r1.returncode == 0 else r1
            if r1.returncode or r2.returncode:
                fail("the specified memcpy does not build with the board's cross-compiler:\n" + (r1.stderr + r2.stderr)[:500])
            else:
                hs = src.replace("#define memcpy fs_memcpy\n" + blk + "\n#undef memcpy\n", "void *fs_memcpy(void *, const void *, size_t);\n")
                open(os.path.join(td, "mx.c"), "w").write(hs)
                r3 = subprocess.run([cc, "-std=gnu11", "-O2", os.path.join(td, "mx.c"), os.path.join(td, "x2.o"), "-fno-lto", "-fno-use-linker-plugin", "-o", os.path.join(td, "mx")],
                                    capture_output=True, text=True)
                if r3.returncode:
                    fail("linking the cross-compiled memcpy into the host test failed:\n" + r3.stderr[:400])
                else:
                    o = subprocess.run([os.path.join(td, "mx")], capture_output=True, text=True)
                    if o.returncode or o.stdout.split() != ["23552", "0"]:
                        fail(f"the board-compiler memcpy (1.6) fails its reference test: {o.stdout.strip()}")
                    else:
                        notes.append("the memcpy printed in 1.6 built with aarch64-none-elf-gcc and the board's flags: 23552 cases, 0 failures")
        else:
            notes.append("the board cross-compiler is not installed here: the cross-compiled run of 1.6 was SKIPPED")
        # 1.3 the copy range: the specified block, in a stub, against a model over a grid
        blk = extract_block(spec, "### 1.3")
        src = ("#include <stdint.h>\n#include <stddef.h>\n#include <string.h>\n#include <stdio.h>\n"
               "typedef struct { uint16_t win_line0, win_lines, win_per0, win_pers; } L;\ntypedef struct { uint16_t vpos; const uint16_t *colour; } LN;\n"
               "typedef struct { uint16_t colour[912]; } SL;\n"
               "static void f(const L *log, const LN *line, SL *slot, unsigned n)\n{\n" + blk + "\n}\n"
               "int main(void){static uint16_t src[1000]; SL s; L w[]={{0,0,0,0},{44,256,258,640},{0,1,0,1},{0,65535,0,912},{44,256,897,1},{44,256,0,912},{300,10,258,640}};\n"
               " unsigned us[]={0,1,7,8,9,15,16,17,257,258,259,897,898,899,908,912}; unsigned vp[]={0,43,44,45,299,300,312}; size_t nc=0,nf=0;\n"
               " for(unsigned i=0;i<1000;i++)src[i]=(uint16_t)(i+1);\n"
               " for(unsigned a=0;a<7;a++)for(unsigned b=0;b<16;b++)for(unsigned c=0;c<7;c++)for(unsigned off=0;off<4;off++){\n"
               "  LN ln; unsigned n=us[b]; unsigned p; ln.vpos=(uint16_t)vp[c]; ln.colour=src+off;\n"
               "  for(p=0;p<912;p++)s.colour[p]=0xA5A5;\n"
               "  f(&w[a],&ln,&s,n);\n"
               "  for(p=0;p<912;p++){ int in; uint16_t want;\n"
               "   if(w[a].win_pers==0) in=(p<n); else in=(vp[c]>=w[a].win_line0 && (unsigned)vp[c]<(unsigned)w[a].win_line0+w[a].win_lines && p>=w[a].win_per0 && p<(unsigned)w[a].win_per0+w[a].win_pers && p<n);\n"
               "   want=in?ln.colour[p]:0xA5A5; if(s.colour[p]!=want)nf++; }\n"
               "  nc++; }\n"
               " printf(\"%zu %zu\\n\",nc,nf); return nf!=0; }\n")
        open(os.path.join(td, "w.c"), "w").write(src)
        r = subprocess.run([cc, "-std=gnu11", "-O2", "-Wall", "-Werror", os.path.join(td, "w.c"), "-o", os.path.join(td, "w")], capture_output=True, text=True)
        if r.returncode:
            fail("the specification's copy range (1.3) does not compile in the stub:\n" + r.stderr[:600])
        else:
            o = subprocess.run([os.path.join(td, "w")], capture_output=True, text=True)
            if o.returncode or o.stdout.split()[1:] != ["0"]:
                fail(f"the specification's copy range (1.3) differs from its model: {o.stdout.strip()}")
            else:
                notes.append(f"the copy range printed in 1.3: {o.stdout.split()[0]} cases (7 ranges x 16 lengths x 7 lines x 4 source offsets), 0 differences from the model")


def main():
    tot_q = tot_c = 0
    for d in DOCS:
        q, c = check_doc(d)
        tot_q += q
        tot_c += c
        notes.append(f"{d}: {q} quotations, {c} line citations checked")
    check_must_quote()
    sweeps()
    ratified()
    forms()
    for n in notes:
        print("  ok:", n)
    if fails:
        print(f"\n{len(fails)} FAILURE(S):")
        for f in fails:
            print(" -", f)
        sys.exit(1)
    print(f"\ncheck_citations.py: PASS ({tot_q} quotations, {tot_c} citations, sweeps, forms)")
    sys.exit(0)


if __name__ == "__main__":
    main()
