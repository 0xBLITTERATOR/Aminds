#!/usr/bin/env python3
"""R0528 Gate 1 (revision 4, 2026-10-06, after blind Gate 2 attempt 3) - the citation, sweep and computation check for docs/adr_0072_draft.md and specs/presentation.md.

Manifest 6.4 (No Fabricated Knowledge) makes a citation to a document that does not carry the claim a blocking
defect (Francesco, 2026-09-06); R0526's and R0527's blind Gate 2 attempts failed on exactly that. This script makes
the mechanical classes findable by anyone, repeatedly (R0527's pattern, extended):

  1. QUOTES      every  "quoted text" (`ref:L` or `ref:L-M`)  - a double-quoted passage immediately followed by a
                 parenthesised, back-ticked file:line citation - is searched character for character (only runs of
                 whitespace are collapsed, as hard line breaks require; in C sources and shell scripts the comment
                 leader at a line start is dropped) in the lines the citation names. A quote not found there FAILS and the
                 script prints where the text does occur. An elision ("..." or the ellipsis character) inside a quote
                 FAILS: it can change meaning (R0526's B3); the documents split a quotation instead.
  2. LINES       every back-ticked `ref:L` or `ref:L-M` or `ref:L, M` must name a file that exists and lines that
                 exist; a bare back-ticked `:L` or `:L-M` inherits the last file named before it in the same paragraph.
  3. MUST_QUOTE  passages the documents must keep (deleting a load-bearing quotation fails).
  4. SWEEPS      SW1-SW13 (SW1b, SW10-SW13 beside SW1-SW9; revision 4: SW12 the lines of docs/adr that name ADR-0072, SW13 Form H's on_frame pins on today's tree): the completeness claims of the ADR are RECOMPUTED from the tree (sink
                 invocations, what the sinks and the drain read, the lace/lof readers, the reset callers, the attach sites, the files
                 that pin sizeof(am_machine_t) or the governor call, class (B)'s one file-scope destination, the callers of
                 am_bus_paula_sync), never enumerated from memory (R0523 S0's discipline).
  4b. RATIFICATIONS (revision 3, Gate 2 attempt 2, B1) every occurrence of 'ratif...' or 'already decided/classifies' in the ADR, the
                 specification and the Release Document is either (a) a LISTED CLAIM, whose cited lines must carry the claimed words and whose
                 ADR must carry a RATIFIED status line, (b) one of the listed self-referential uses (the ratification this ADR asks for), or
                 (c) inside a quotation that item 1 checks. Any other occurrence FAILS: a claim that something is ratified, or already decided,
                 cannot be added without its cited text being opened. FORBIDDEN strings (the repaired overstatements) must not come back.
  5. COMPUTATION figures the documents state are recomputed: the header block of specs/presentation.md section 1.1 is
                 compiled and its sizes compared; sizeof(am_machine_t) before and after the four members are added to
                 a scratch copy of the four headers; the instruments' table of section 3.1; the evidence records
                 (X1 log, X3 timings, X9, X2, X4, X6, the ctest logs; revision 2: X10 the wrap-spanning census, X11 the three wirings'
                 picture chains and their row-by-row comparison, X12 the clock carried in the log) carry the numbers the ADR cites;
                 the R14 header text.

Usage:  python3 releases/R0528_Presentation/docs/check_citations.py        (from the repository root)
Exit 0 iff every check passes. The working-tree files of other releases (R0527's Gate 3) are read as they stand; a
line shift in them (for example ADR-0067's ratification annotations) fails here and is repaired in the documents.
"""
import collections
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True).strip()
REL = "releases/R0528_Presentation"
DOCS = [f"{REL}/docs/adr_0072_draft.md", f"{REL}/specs/presentation.md"]
SCR = f"{REL}/docs/gate0_scratch"
RDOC = f"{REL}/R0528_Presentation.md"
GOEXP = "tools/refexport/refexport.c"

ALIAS = {
    "main.c": "src/hal/rpi4/main.c", "guest.c": "src/hal/rpi4/guest.c", "mmu.h": "src/hal/rpi4/mmu.h",
    "am_fb_rpi4.c": "src/hal/rpi4/am_fb_rpi4.c", "am_audio_rpi4.c": "src/hal/rpi4/am_audio_rpi4.c",
    "am_audio_rpi4.h": "src/hal/rpi4/am_audio_rpi4.h",
    "am_bus.c": "src/machine/am_bus.c", "am_machine.c": "src/machine/am_machine.c", "am_denise.c": "src/machine/am_denise.c",
    "am_cia.c": "src/machine/am_cia.c",
    "am_bus.h": "include/aminds/am_bus.h", "am_machine.h": "include/aminds/am_machine.h", "am_denise.h": "include/aminds/am_denise.h",
    "am_chipset.h": "include/aminds/am_chipset.h", "am_display_sink.h": "include/aminds/am_display_sink.h",
    "am_audio_sink.h": "include/aminds/am_audio_sink.h",
    "refexport.c": "tools/refexport/refexport.c",
    "test_disk_drive.c": "tests/machine/test_disk_drive.c",
    "test_board_method.c": "releases/R0522_Board_Hash/tests/host/test_board_method.c",
    "test_interlace_presentation.c": "releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c",
    "check_input_integration.sh": "tests/check_input_integration.sh",
    "check_component_observation.sh": "tests/check_component_observation.sh",
    "check_bus_discipline.sh": "tests/check_bus_discipline.sh",
    "gate0_research.md": f"{REL}/docs/gate0_research.md",
    "R0523_Independent_Components_Gate0.md": "releases/R0523_Independent_Components_Gate0/R0523_Independent_Components_Gate0.md",
    "INDEPENDENT_COMPONENTS_MILESTONE_STATE.md": "INDEPENDENT_COMPONENTS_MILESTONE_STATE.md",
    "Aminds_Development_Manifest_v2.1.md": "Aminds_Development_Manifest_v2.1.md",
}
_basenames = None


def resolve(ref):
    global _basenames
    p = ALIAS.get(ref, ref)
    cand = p if os.path.isabs(p) else os.path.join(ROOT, p)
    if os.path.exists(cand):
        return cand
    if re.fullmatch(r"\d{4}", ref):
        d = os.path.join(ROOT, "docs/adr")
        for f in sorted(os.listdir(d)):
            if f.startswith(ref + "-"):
                return os.path.join(d, f)
    if ref.startswith(("docs/", "specs/", "tests/host/")):
        rp = os.path.join(ROOT, REL, ref)
        if os.path.exists(rp):
            return rp
    ad = os.path.join(ROOT, "docs/adr", ref)
    if os.path.exists(ad):
        return ad
    if _basenames is None:
        _basenames = collections.defaultdict(list)
        for f in sh("git ls-files").split("\n"):
            _basenames[os.path.basename(f)].append(f)
    c = _basenames.get(os.path.basename(ref), [])
    if len(c) == 1:
        return os.path.join(ROOT, c[0])
    return None


def sh(cmd):
    return subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C")).stdout


_cache = {}


def lines_of(path):
    if path not in _cache:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            _cache[path] = f.read().split("\n")
    return _cache[path]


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


def fail(msg):
    fails.append(msg)


CITE = r"`([^`:\s]+):(\d+)(?:-(\d+))?`"
CITE_LIST = re.compile(r"`([^`:\s]+):(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)+)`")
QUOTE_RE = re.compile(r'"([^"\n]{8,}?)"\s*\(\s*' + CITE)
TOKEN_RE = re.compile(r"`([^`:\s]+):(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)*)`|`:(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)*)`")


def check_doc(doc):
    path = os.path.join(ROOT, doc)
    if not os.path.exists(path):
        fail(f"{doc}: the document does not exist")
        return 0, 0
    text = "\n".join(lines_of(path))
    nq = nc = 0
    for m in QUOTE_RE.finditer(text):
        q, ref, a, b = m.group(1), m.group(2), int(m.group(3)), m.group(4)
        b = int(b) if b else a
        nq += 1
        if "..." in q or "…" in q:
            fail(f"{doc}: a quotation contains an elision (split it): \"{q[:70]}\"")
        p = resolve(ref)
        if p is None:
            fail(f"{doc}: quote cites a file that does not exist or is ambiguous: {ref}")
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
    # citations, paragraph by paragraph so that a bare `:L` inherits the last named file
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
                fail(f"{doc}: cites a file that does not exist or is ambiguous: {ref}:{spec}")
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
    (DOCS[0], '"run beside them from published state" (`Aminds_Development_Manifest_v2.1.md:1972`)'),
    (DOCS[0], '"No cross-core wait inside a line." (`Aminds_Development_Manifest_v2.1.md:1977`)'),
    (DOCS[0], '"A reset from `on_frame`, during row delivery, is admitted ((iv) above)." (`0067-paula-output.md:223-224`)'),
    (DOCS[0], '"a ratified reading, not an audit result" (`0066-denise-process.md:420`)'),
    (DOCS[0], '"a copy is needed when the sink leaves the core, and that is R0528\'s release" (`0066-denise-process.md:368`)'),
    (DOCS[0], '"widest boundary 585 lines, two-wrap steps 1" (`logs/r0522_final_test_board_method.log:43`)'),
    (DOCS[0], '"THE ORDER IS NORMATIVE: the governor runs FIRST AND COMPLETE." (`main.c:2198`)'),
    (DOCS[0], '"just under one field" (`0070-board-hash-against-host-run.md:205`)'),
    (DOCS[0], "Question 5 was **decided at Gate 0 by the orchestrator**"),
    (DOCS[1], '"CHECK(sizeof(am_machine_t) == 1485984u," (`test_disk_drive.c:1405`)'),
    (DOCS[1], '"_Static_assert(sizeof(am_machine_t) == 1485984u," (`main.c:214`)'),
    (DOCS[1], "check_input_integration.sh"),
    # revision 2 (Gate 2 attempt 1)
    (DOCS[0], "**PROPOSED — Revision 4, 2026-10-06**"),
    (DOCS[0], "**Question 7 — the board's picture on a step that spans a wrap"),
    (DOCS[0], "**Form H — HEAD's picture (the Gate 2 reviewer's alternative; recommended, Question 7)"),
    (DOCS[0], "**Form C — one field per presented frame (D8 as drafted)"),
    (DOCS[0], '"any capture with `max_step_cck` above 44 lines × 227 CCK ≈ 10,000 on a laced display" (`0058-display-fidelity-mapping.md:892-893`)'),
    (DOCS[0], '"R0475\'s other two baselines, `mark_cck`/`mark_t` and `next_status`, and the governor\'s `gov_prime`, are unchanged." (`0068-hal-models-at-the-barrier.md:399-400`)'),
    (DOCS[0], "**C-PRES-MIX** (new; revision 2)"),
    (DOCS[0], "**C-PRES-PICT** (new; revision 2)"),
    (DOCS[0], "**R-PRES-INSTR-CORES** (new)"),
    (DOCS[1], "**Revision 4, 2026-10-06**"),
    (DOCS[1], "- **(h) the governor's body names no machine object (C2).**"),
    (DOCS[1], "- **(e) class (B)'s one file-scope destination.**"),
    (RDOC, "attempt 3 PASS WITH CONDITIONS (C1–C6), applied as revision 4; ready for Francesco's ratification with Questions 1, 2, 3, 4, 6, 7 and the §14.2 reading"),
    (RDOC, "**Revision 2, 2026-10-06**"),
    # revision 3 (Gate 2 attempt 2)
    (RDOC, "**Revision 3, 2026-10-06**"),
    (DOCS[0], "**What revision 3 changes (Gate 2 attempt 2: FAIL on B1; conditions C1–C6; notes).**"),
    (DOCS[0], "**What Form H depends on (C5; §16.3):**"),
    (DOCS[0], "**R-IP1, C-IP2** (ADR-0058 A2.D2) | **By form (C1).**"),
    (DOCS[0], "**Form C also removes the laced-parity exposure (R-IP1)**"),
    (DOCS[0], "**ADR-0068 gave the step length no classification:**"),
    (DOCS[0], "**The HAL reads the log's words under §14.2's rule**"),
    (DOCS[0], "this rests on §6.5 alone"),
    (DOCS[1], "**By object, not by member name (C3).**"),
    (DOCS[1], "**Form H's dependency, asserted (C5, §16.3):**"),
    (DOCS[1], "**the top band lags by two fields**"),
    (DOCS[1], "**The one machine read in `ks_field`:**"),
    (RDOC, "**Class (B)**"),
    # revision 4 (Gate 2 attempt 3)
    (RDOC, "**Revision 4, 2026-10-06**"),
    (DOCS[0], "**What revision 4 changes (Gate 2 attempt 3: PASS WITH CONDITIONS C1–C6; notes).**"),
    (DOCS[0], "12. **Four sentences of ADR-0066 A1 and ADR-0067 A1 that name this ADR's number"),
    (DOCS[0], "**The §14.2 reading — may the HAL read the log's documented words"),
    (DOCS[0], "**Owners of the three Platform Output rows (C3).**"),
    (DOCS[0], "**The `on_frame` half is pinned on the shipped path (C1, attempt 3):**"),
    (DOCS[1], "**Form H's `on_frame` pins (C1, attempt 3; §16.3).**"),
    (DOCS[1], "**C2 (attempt 3): the same assertions"),
    (DOCS[1], "| P34 |"), (DOCS[1], "| P35 |"),
    (RDOC, "four named in-clock drivers stay as they are"),
    (RDOC, "**Reference exporter build links `aminds_reference`**"),
    (RDOC, "Question 5 (a presentation digest in the hash image): decided — no, not"),
    (RDOC, "**The §14.2 reading (added by revision 4, C5)"),
]


def check_must_quote():
    for doc, s in MUST_QUOTE:
        if s not in "\n".join(lines_of(os.path.join(ROOT, doc))):
            fail(f"MUST_QUOTE: {doc} no longer contains: {s[:100]}")


# ---------------------------------------------------------------------------------------------- code, comment- and string-blind
def code_text(path):
    s = open(os.path.join(ROOT, path), encoding="utf-8", errors="replace").read()

    def blank(m):
        return re.sub(r"[^\n]", " ", m.group(0))
    s = re.sub(r"/\*.*?\*/", blank, s, flags=re.S)
    s = re.sub(r"//[^\n]*", blank, s)
    s = re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '""', s)
    return s


def body_of(text, name):
    """(signature, body, line) for every definition of `name`: the parameter list is matched with balanced parentheses."""
    out = []
    for m in re.finditer(r"^[A-Za-z_][^;{}()]*?\b" + re.escape(name) + r"\s*\(", text, flags=re.M):
        i, d = m.end(), 1
        while d and i < len(text):
            d += (text[i] == "(") - (text[i] == ")")
            i += 1
        j = i
        while j < len(text) and text[j].isspace():
            j += 1
        if j >= len(text) or text[j] != "{":
            continue
        k, d = j + 1, 1
        while d and k < len(text):
            d += (text[k] == "{") - (text[k] == "}")
            k += 1
        out.append((text[m.start():j], text[j + 1:k - 1], text[:m.start()].count("\n") + 1))
    return out


def enclosing(lines, i):
    name = None
    for k in range(i + 1):
        l = lines[k]
        if re.match(r"^[A-Za-z_][^;]*\(", l) and not l.startswith("#") and not l.rstrip().endswith(";"):
            m = re.search(r"\b([A-Za-z_]\w*)\s*\(", l)
            name = m.group(1) if m else name
    return name


FILES = None


def src_files():
    global FILES
    if FILES is None:
        FILES = [f for f in sh("git ls-files src include tools").split() if re.search(r"\.(c|h)$", f)]
    return FILES


def sweeps():
    # SW1: the sink invocations
    hits = []
    for f in src_files():
        L = code_text(f).split("\n")
        for i, l in enumerate(L):
            if re.search(r"->\s*(on_line|on_frame|on_sample)\s*\(", l):
                hits.append((f, i + 1, enclosing(L, i)))
    want = [("src/machine/am_bus.c", 1383, "am_bus_deliver_rows"), ("src/machine/am_bus.c", 1386, "am_bus_deliver_rows"),
            ("src/machine/am_bus.c", 1485, "am_bus_deliver_samples")]
    if hits != want:
        fail(f"SW1: the sink invocations in src, include and tools are {hits}, the ADR says {want}")
    # SW2: the two sink sources name no machine object (constants of the presented window are named, objects are not)
    for f in ("src/hal/rpi4/am_fb_rpi4.c", "src/hal/rpi4/am_audio_rpi4.c"):
        for i, l in enumerate(code_text(f).split("\n")):
            if l.lstrip().startswith("#"):
                continue
            if re.search(r"\bam_(machine|timing|chipset|bus|denise|paula)\w*|\bg_machine\b", l):
                fail(f"SW2: {f}:{i + 1} names a machine object: {l.strip()[:80]}")
    # SW3: no sink reads a delivered line's code or sprites
    for f in src_files():
        for i, l in enumerate(code_text(f).split("\n")):
            if re.search(r"\b(l|line)\s*->\s*(code|sprites)\b", l):
                fail(f"SW3: {f}:{i + 1} reads a line's code or sprites: {l.strip()[:80]}")
    # SW4: the readers of timing.lace / timing.lof outside src/machine
    rd = []
    for f in src_files():
        if f.startswith("src/machine/"):
            continue
        for i, l in enumerate(code_text(f).split("\n")):
            if re.search(r"timing\s*(\.|->)\s*(lace|lof)\b", l):
                rd.append((f, i + 1))
    if rd != [("src/hal/rpi4/main.c", 1252), ("src/hal/rpi4/main.c", 1253)]:
        fail(f"SW4: readers of timing.lace/lof outside src/machine are {rd}, the ADR says main.c:1252-1253")
    # SW5: the drain reads no machine object (ks_drain and its direct callees defined in src/hal)
    hal = [f for f in sh("git ls-files src/hal").split() if f.endswith(".c")]
    T = {f: code_text(f) for f in hal}
    for fn in ("ks_drain", "audio_drain_cb", "vs_poll", "kbd_input_poll", "uart0_tx_drain", "bh_drain", "bh_wait"):
        found = [(f, b) for f in hal for (_, b, _) in body_of(T[f], fn)]
        if not found:
            fail(f"SW5: {fn} is not defined in src/hal")
        for f, b in found:
            h = set(re.findall(r"\bg_machine\b|\bm\s*->|\bam_(?:machine|chipset|timing|bus|cia|cpu|drive|denise|paula|memory)_\w+", b))
            if h:
                fail(f"SW5: {fn} in {f} names machine objects {sorted(h)}")
    # SW6: the callers of am_machine_reset outside am_machine.c, by enclosing function
    cs = []
    for f in src_files():
        if f == "src/machine/am_machine.c" or not (f.startswith("src/hal") or f.startswith("tools")):
            continue
        L = code_text(f).split("\n")
        for i, l in enumerate(L):
            if re.search(r"\bam_machine_reset\s*\(", l):
                cs.append((f, i + 1, enclosing(L, i)))
    callbacks = {"on_line", "on_frame", "on_sample", "fb_on_line", "fb_on_frame", "audio_on_sample", "nullfill_on_frame", "ks_on_frame"}
    if len(cs) != 14:
        fail(f"SW6: {len(cs)} callers of am_machine_reset in src/hal and tools, the ADR says 14: {cs}")
    for f, i, fn in cs:
        if fn in callbacks:
            fail(f"SW6: am_machine_reset is called from a sink callback: {f}:{i} {fn}")
    # SW7: the files that name an attach call outside src. Revision 2 (C1): the population is split by DIRECTORY, so that the count the ADR states
    # does not move when this release adds its own checker or scratch programs: the frozen files (outside this release's directory), the exporter,
    # and this release's own files (named, not counted).
    pat = re.compile(r"am_machine_attach_(display|audio)_sink|am_bus_(display|audio)_attach")
    out = [f for f in sh("git ls-files tests releases tools").split("\n")
           if re.search(r"\.(c|h|sh|py)$", f) and pat.search(open(os.path.join(ROOT, f), encoding="utf-8", errors="replace").read())]
    own = [f for f in out if f.startswith(REL + "/")]
    frozen = [f for f in out if not f.startswith(REL + "/") and f != GOEXP]
    if GOEXP not in out:
        fail("SW7: the exporter no longer names an attach call")
    if len(frozen) != 25:
        fail(f"SW7: {len(frozen)} tracked files under tests, releases and tools outside this release's directory name an attach call besides the exporter, the ADR says 25")
    for must in ("releases/R0525_Disk_Image_IO/tests/host/ref/refexport_head.c", "releases/R0527_Paula_Output/tests/host/test_paula_flag.c"):
        if must not in frozen:
            fail(f"SW7: {must} is not among the frozen files the ADR names")
    if f"{REL}/docs/gate0_scratch/pict.c" not in own:
        fail("SW7: this release's own pict.c is not among its own files that name an attach call")
    if "**25 lie outside this release's directory**" not in "\n".join(lines_of(os.path.join(ROOT, DOCS[0]))):
        fail("SW7: the ADR does not state the 25")
    # SW1b (revision 2, Gate 2 note on R16 (a)): no sink is called through a struct held by value or a bare pointer in src, include or tools
    for f in src_files():
        for i, l in enumerate(code_text(f).split("\n")):
            if re.search(r"\.\s*(on_line|on_frame|on_sample)\s*\(", l):
                fail(f"SW1b: {f}:{i + 1} calls a sink through a struct held by value: {l.strip()[:80]}")
    # SW10 (revision 2, C3): class (B)'s one file-scope destination, g_ks_key_line
    g = code_text("src/hal/rpi4/guest.c").split("\n")
    asg = [i + 1 for i, l in enumerate(g) if re.search(r"\bg_ks_key_line\s*=[^=]", l)]
    rds = [(i + 1, l.strip()) for i, l in enumerate(g) if re.search(r"\bg_ks_key_line\b", l) and not re.search(r"\bg_ks_key_line\s*=[^=]", l) and not re.match(r"\s*static\b", l)]
    if asg != [950] or "m->timing.vpos" not in g[949]:
        fail(f"SW10: g_ks_key_line is assigned at {asg}, the ADR says guest.c:950 from m->timing.vpos")
    if [r[0] for r in rds] != [787, 951] or "bh_boundary_key(" not in g[950] or "*line =" not in g[786]:
        fail(f"SW10: g_ks_key_line is read at {rds}, the ADR says guest.c:787 (guest_boundary_key) and :951 (bh_boundary_key)")
    callers = [(f, i + 1) for f in src_files() for i, l in enumerate(code_text(f).split("\n")) if re.search(r"\bguest_boundary_key\s*\(", l) and f not in ("src/hal/rpi4/guest.c", "src/hal/rpi4/guest.h")]
    if callers != [("src/hal/rpi4/kbd_input.c", 151)]:
        fail(f"SW10: guest_boundary_key is called from {callers}, the ADR says kbd_input.c:151 only")
    # the file-scope words assigned from an m-> expression inside guest_run_kickstart (R18 (e)): exactly g_ks_key_line
    fb = body_of(code_text("src/hal/rpi4/guest.c"), "guest_run_kickstart")
    if len(fb) == 1:
        fs = [l.strip() for l in fb[0][1].split("\n") if re.search(r"\bg_\w+\s*=[^=].*\bm\s*->", l)]
        if fs != ["g_ks_key_line = m->timing.vpos;"]:
            fail(f"SW10: file-scope words assigned from m-> in guest_run_kickstart: {fs}, the specification (R18 (e)) says only g_ks_key_line = m->timing.vpos;")
    # SW11 (revision 2, D5): no code outside src/machine calls am_bus_paula_sync
    cs = [(f, i + 1) for f in src_files() if not f.startswith("src/machine/") for i, l in enumerate(code_text(f).split("\n")) if re.search(r"\bam_bus_paula_sync\s*\(", l)
          and not (f == "include/aminds/am_bus.h")]
    if cs:
        fail(f"SW11: am_bus_paula_sync is called outside src/machine: {cs}")
    # SW12 (revision 4, C4): every line of docs/adr that names ADR-0072 is one of the four sentences Amend 12 annotates
    hits12 = sorted((l.split(":")[0], int(l.split(":")[1])) for l in sh("git grep -n 'ADR-0072' -- docs/adr").split("\n") if l.strip())
    want12 = [("docs/adr/0066-denise-process.md", 371), ("docs/adr/0066-denise-process.md", 419), ("docs/adr/0067-paula-output.md", 755), ("docs/adr/0067-paula-output.md", 795)]
    if hits12 != want12:
        fail(f"SW12: the lines of docs/adr that name ADR-0072 are {hits12}, Amend 12 annotates {want12}")
    adr_text = open(os.path.join(ROOT, DOCS[0]), encoding="utf-8").read()
    for f, n in want12:
        if f"`{os.path.basename(f)}:{n}`" not in adr_text:
            fail(f"SW12: ADR-0072's Amend 12 does not cite {os.path.basename(f)}:{n}")
    # SW13 (revision 4, C1): Form H's on_frame pins hold on today's tree (so that Gate 3 starts from a true premise)
    fbc = code_text("src/hal/rpi4/am_fb_rpi4.c")
    sk = body_of(fbc, "am_fb_rpi4_sink")
    if len(sk) != 1 or [m.group(0) for m in re.finditer(r"\bon_frame\s*=[^;]*;", sk[0][1])] != ["on_frame = fb_on_frame;"]:
        fail("SW13: am_fb_rpi4_sink's body does not contain exactly the one assignment 's.on_frame = fb_on_frame;'")
    if len(body_of(fbc, "fb_on_frame")) != 1:
        fail("SW13: fb_on_frame is not defined exactly once in am_fb_rpi4.c")
    mc = code_text("src/hal/rpi4/main.c").split("\n")
    asg = [(re.match(r"\s*(\w+)\s*\.\s*on_frame", l).group(1), i + 1) for i, l in enumerate(mc) if re.match(r"\s*\w+\s*\.\s*on_frame\s*=[^=]", l)]
    if asg != [("null_sink", 3559), ("eff_sink", 3581), ("lut_sink", 3608)]:
        fail(f"SW13: the .on_frame assignments in main.c are {asg}, the specification (R16 (g)) says null_sink 3559, eff_sink 3581, lut_sink 3608")
    gfs = [l.strip() for l in mc if re.search(r"\bg_fb_sink\s*=[^=]", l)]
    if gfs != ["g_fb_sink = am_fb_rpi4_sink(&g_fb);"] * 4:
        fail(f"SW13: the assignments to g_fb_sink in main.c are {gfs}, the specification says four, each 'g_fb_sink = am_fb_rpi4_sink(&g_fb);'")
    if any(re.search(r"\bg_fb_sink\s*\.", l) for l in mc):
        fail("SW13: main.c names a member of g_fb_sink")
    gk = [i + 1 for i, l in enumerate(mc) if re.search(r"\bguest_run_kickstart\s*\(", l)]
    if gk != [3511] or "&g_fb_sink" not in mc[3510]:
        fail(f"SW13: guest_run_kickstart is called at {gk} in main.c, the specification says once, at :3511 with &g_fb_sink")
    # SW8: the attach sites outside src/machine, by function
    sites = collections.Counter()
    for f in src_files():
        if f.startswith("src/machine/"):
            continue
        L = code_text(f).split("\n")
        for i, l in enumerate(L):
            if re.search(r"\b(am_machine_attach_(display|audio)_sink|am_bus_(display|audio)_attach)\s*\(", l) and not re.match(r"^\s*(am_status_t|static)", l):
                sites[enclosing(L, i)] += 1
    want = {"guest_run_kickstart": 2, "rx_run": 2, "guest_measure_busy": 2, "guest_measure_pacing": 2, "guest_play_image": 1, "kernel_main": 2}
    if dict(sites) != want:
        fail(f"SW8: the sink attach sites outside src/machine are {dict(sites)}, the specification says {want}")
    # SW9: who pins sizeof(am_machine_t) and the governor call
    p = sh(r"grep -rlE '1485984|1,485,984' src tests tools releases --include=*.c --include=*.h --include=*.sh --include=*.txt --include=CMakeLists.txt | grep -v '^releases/R05[0-3][0-9]_.*docs/'").split()
    if sorted(p) != ["src/hal/rpi4/main.c", "src/hal/rpi4/mmu.h", "tests/machine/test_disk_drive.c"]:
        fail(f"SW9: files stating the machine's size: {sorted(p)}, the specification says main.c, mmu.h, test_disk_drive.c")
    g = sh("grep -rl 'gov_field_paced' tests releases/*/tests tools --include=*.sh --include=*.c --include=*.h --include=*.py").split()
    if g != ["tests/check_input_integration.sh"]:
        fail(f"SW9: files naming gov_field_paced under tests, releases/*/tests and tools: {g}, the specification says check_input_integration.sh only")
    k = sorted(sh("grep -rl 'ks_field' tests --include=*.sh").split())
    wantk = ["tests/check_board_hash.sh", "tests/check_component_observation.sh", "tests/check_input_boundary.sh", "tests/check_input_integration.sh",
             "tests/check_kbd_reset.sh", "tests/check_pointing_integration.sh", "tests/check_uart_overrun.sh"]
    if k != wantk:
        fail(f"SW9: the scripts naming ks_field are {k}, expected {wantk} (each was read at Gate 1; only check_input_integration.sh pins the governor call)")


# ---------------------------------------------------------------------------------------------- the instruments' table (R18 (a))
EXPECT_INSTR = {"chipset.bplcon0": 1, "chipset.cia_a": 2, "chipset.dmacon": 1, "chipset.dsk_active": 1, "chipset.dsk_len": 1,
                "chipset.dsk_overflows": 2, "chipset.dsk_underruns": 2, "cpu.pc": 3, "denise.colour[0]": 1, "drive.chng": 1,
                "drive.cyl": 1, "drive.medium": 1, "drive.medium->generation": 1, "drive.motor": 1, "drive.side": 1,
                "drive.trk_dirty": 1, "memory": 1, "timing.cck": 13, "timing.frame": 4, "timing.vpos": 1}


def instruments():
    t = code_text("src/hal/rpi4/guest.c")
    found = body_of(t, "guest_run_kickstart")
    if len(found) != 1:
        fail("INSTR: guest_run_kickstart not found exactly once")
        return
    sig, body, line0 = found[0]
    c = collections.Counter()
    for m in re.finditer(r"\bm\s*->\s*((?:\w+)(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*)", body):
        c[re.sub(r"\s+", "", m.group(1))] += 1
    if dict(c) != EXPECT_INSTR:
        fail(f"INSTR: the paths read through m-> in guest_run_kickstart are {dict(c)}, the specification (3.1) says {EXPECT_INSTR}")
    if sum(c.values()) != 40 or len(c) != 20:
        fail(f"INSTR: {sum(c.values())} sites over {len(c)} paths, the specification says 40 over 20")
    # revision 2 (C3), revision 3 (B1): the classes. (B) = the driver's own step bookkeeping: the clock reads that set, rewind or compare against the loop's two
    # baselines (mark_cck, next_status) and timing.vpos; (I) = the UART-only instruments, including the STEP LENGTH (cck0, the max_step_cck compare and its
    # assignment: ADR-0068 :417-422 left it to this audit and classifies it nowhere); the one non-read site is &m->memory. The lines are recomputed from the tree
    # and compared with the ones the specification names.
    abs0 = line0 + sig.count("\n")
    blines = body.split("\n")
    B_CCK = [897, 1013, 1014, 1036, 1060, 1062, 1156]
    I_CCK = [912, 973, 1055]
    I_STEP = [901, 923, 924]
    # the step length's claim ("only ever printed") is recomputed: max_step_cck and cck0 occur nowhere else in the function's code
    full = code_text("src/hal/rpi4/guest.c").split("\n")
    msc = [i + 1 for i, l in enumerate(full) if re.search(r"\bmax_step_cck\b", l)]
    c0 = [i + 1 for i, l in enumerate(full) if re.search(r"\bcck0\b", l)]
    if msc != [820, 923, 924, 1086, 1151] or c0 != [901, 923, 924]:
        fail(f"INSTR: max_step_cck occurs at {msc} and cck0 at {c0}; the ADR (D9) says max_step_cck: declaration 820, compare 923, assignment 924, print 1086, reset 1151, and cck0 only at 901, 923, 924")
    elif "put_dec_width(max_step_cck" not in full[1085] or "max_step_cck = 0" not in full[1150] or "uint64_t max_step_cck = 0" not in full[819]:
        fail("INSTR: guest.c:820, 1086, 1151 are no longer the declaration, the print and the reset of max_step_cck")
    cls = collections.Counter()
    cck_lines = []
    for m in re.finditer(r"\bm\s*->\s*((?:\w+)(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*)", body):
        path = re.sub(r"\s+", "", m.group(1))
        n = body[:m.start()].count("\n")
        ln, text = abs0 + n, blines[n]
        if path == "timing.cck":
            cck_lines.append(ln)
            if ln in I_CCK and "put_dec_width(m->timing.cck" in text:
                cls["I"] += 1
            elif ln in I_STEP and re.search(r"\bcck0\b|\bmax_step_cck\b", text):
                cls["I"] += 1
            elif ln in B_CCK:
                cls["B"] += 1
            else:
                cls["?"] += 1
        elif path == "timing.vpos":
            cls["B"] += 1 if "g_ks_key_line = m->timing.vpos;" in text else 0
            cls["?"] += 0 if "g_ks_key_line = m->timing.vpos;" in text else 1
        elif path == "memory":
            cls["load"] += 1
        else:
            cls["I"] += 1
    if sorted(cck_lines) != sorted(B_CCK + I_CCK + I_STEP):
        fail(f"INSTR: the lines of the timing.cck sites are {sorted(cck_lines)}, the specification (3.1) names {sorted(B_CCK + I_CCK + I_STEP)}")
    if {k: v for k, v in cls.items() if v} != {"I": 31, "B": 8, "load": 1}:
        fail(f"INSTR: the classes are {dict(cls)}, the ADR (D9) and the specification (3.1) say I 31, B 8 and one ROM load")
    specs = "\n".join(lines_of(os.path.join(ROOT, DOCS[1])))
    adrs = "\n".join(lines_of(os.path.join(ROOT, DOCS[0])))
    for t in ("`guest.c:912, 973, 1055`", "`guest.c:901, 923, 924`", "`guest.c:897, 1013, 1014, 1036, 1060, 1062, 1156`", "**31 class (I)**", "**8 class (B)**"):
        if t not in specs:
            fail(f"INSTR: the specification no longer states {t}")
    for t in ("**(I) Instruments, 31 sites:**", "**(B) The driver's own step bookkeeping, 8 sites", "31 + 8 + 1 = 40", "(`guest.c:901, 923, 924`)"):
        if t not in adrs:
            fail(f"INSTR: the ADR no longer states {t}")
    # the ks_field and governor claims of R16 (g) and (h) (revision 3, notes): ks_field names no `timing` today; AM_TIMING_CCK_HZ_PAL is in gov_deadline
    mc = code_text("src/hal/rpi4/main.c")
    kf = body_of(mc, "ks_field")
    if len(kf) != 1 or re.search(r"\btiming\b", kf[0][1]):
        fail("R16 (g): ks_field does not exist exactly once or names `timing` today (the specification says it names none)")
    gd = body_of(mc, "gov_deadline")
    if len(gd) != 1 or not re.search(r"AM_TIMING_CCK_HZ_PAL", gd[0][1]) or re.search(r"(\.|->)\s*timing\b", gd[0][1]):
        fail("R16 (h): gov_deadline's body does not use AM_TIMING_CCK_HZ_PAL, or has a .timing member read (the specification says `AM_TIMING_CCK_HZ_PAL`, main.c:1224, is not a hit)")
    elif "AM_TIMING_CCK_HZ_PAL" not in lines_of(os.path.join(ROOT, "src/hal/rpi4/main.c"))[1223]:
        fail("R16 (h): main.c:1224 no longer carries AM_TIMING_CCK_HZ_PAL")
    # the callees that receive the machine bare, or the address of a member (R18 (b)); arguments split at top-level commas
    bare, addr = set(), set()
    for m in re.finditer(r"\b(\w+)\s*\(", body):
        i, d, args, cur = m.end(), 1, [], ""
        while d and i < len(body):
            c = body[i]
            if c in "([":
                d += 1
            elif c in ")]":
                d -= 1
            if d == 1 and c == ",":
                args.append(cur.strip())
                cur = ""
            elif d:
                cur += c
            i += 1
        args.append(cur.strip())
        if "m" in args:
            bare.add(m.group(1))
        if any(re.match(r"&\s*m\s*->", x) for x in args):
            addr.add(m.group(1))
    want_bare = {"am_machine_init", "am_machine_shutdown", "am_line_attach", "am_machine_reset", "am_machine_attach_display_sink",
                 "am_machine_attach_audio_sink", "am_machine_step", "am_line_watch_init", "am_line_watch_step", "am_line_watch_rebase",
                 "am_machine_line_barriers"}
    if bare != want_bare:
        fail(f"INSTR: callees of guest_run_kickstart that receive m bare are {sorted(bare)}, the specification (2.4 (b)) says {sorted(want_bare)} (plus am_machine_present_start after Gate 3)")
    if addr != {"am_cia_port_a_pin", "am_memory_load_rom"}:
        fail(f"INSTR: callees that receive &m-> are {sorted(addr)}, the specification says am_cia_port_a_pin and am_memory_load_rom")
    # no assignment, increment or decrement through m-> (the target is the whole path, so a comparison is not one)
    for m in re.finditer(r"(\+\+|--)?\s*\bm\s*->\s*((?:\w+)(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*)\s*(\+\+|--|[-+*/|&^]?=(?!=)|<<=|>>=)?", body):
        if m.group(1) or (m.group(3) and m.group(3) not in ("==",)):
            fail(f"INSTR: an assignment, increment or decrement through m-> in guest_run_kickstart: {m.group(0).strip()[:60]}")
    ks = body_of(code_text("src/hal/rpi4/main.c"), "ks_on_status")
    if len(ks) != 1 or re.search(r"\bg_machine\b|\bm\s*->", ks[0][1]):
        fail("INSTR: ks_on_status names a machine object")
    if len(ks) == 1 and ks[0][1].count("->refused") != 1:
        fail("INSTR: ks_on_status does not read ->refused exactly once")


# ---------------------------------------------------------------------------------------------- ratification claims (revision 3, Gate 2 attempt 2, B1)
# Attempt 2 found a claim of ratification that the cited text did not carry (D9's class (B): "already ratified", ADR-0068 :399-400, which says only that two
# baselines "are unchanged"). Manifest 6.4 makes such a citation blocking, and attempt 1's C3 had introduced it through a disposition. So: every occurrence of
# "ratif..." or "already decided / already classifies" in the ADR, the specification and the Release Document must be (a) a LISTED CLAIM below - its cited
# lines carry the claimed words, and the ADR it names is a RATIFIED one - (b) a listed self-referential use (the ratification this ADR asks for, or the
# history of this revision's own repair), or (c) inside a quotation that QUOTES checks. Anything else fails, so that a new claim cannot be added unopened.
RATIFY_RE = re.compile(r"ratif\w*|already (?:decided|classif\w*)|left (?:its |their )?classification to|named (?:the first |them |it )?(?:an? )?exception(?! (?:E-PRES-FULL|this pin))|named \"exceptions\"|decided at gate 0", re.I)   # revision 4 (attempt 3, note 1): three more phrases of the kind the reviewer listed
ADR_UNDER = {"0044": "0044", "0046": "0046", "0058": "0058", "0066": "0066", "0067": "0067", "0068": "0068", "0069": "0069", "0070": "0070"}
WD = "withdraws a ratified admission"
CL_WD = ([("0067-paula-output.md", 223, 224, ["a reset from `on_frame`", "is admitted"])], ["0067"])
CL_FLD = ([("0069-complete-hash-and-exporter-record.md", 440, 441, ["so the board skips one field's presentation and pacing"]),
           ("0068-hal-models-at-the-barrier.md", 424, 425, ["c-0069-fld", "skips that field"])], ["0069", "0068"])
CL_STAMPS = ([("0066-denise-process.md", 286, 288, ["two single-writer counters", "written only by the replay"])], ["0066"])
CL_B = ([("0068-hal-models-at-the-barrier.md", 399, 400, ["mark_cck", "next_status", "are unchanged"]),
         ("0070-board-hash-against-host-run.md", 66, 67, ["captures the boundary's key", "timing.vpos"])], ["0068", "0070"])
CL_BASE = ([("0068-hal-models-at-the-barrier.md", 399, 400, ["mark_cck", "next_status", "are unchanged"])], ["0068"])
CL_DEN = ([("0066-denise-process.md", 420, 420, ["a ratified reading, not an audit result", "denise"]),
           ("0067-paula-output.md", 795, 795, ["as a ratified reading and not an audit result", "paula's back-edges"])], ["0066", "0067"])
CL_CLAUDE = ([("CLAUDE.md", 193, 194, ["amending an older release's assertions because a ratified rule changed", "is the one thing that still belongs where the assertion lives"])], [])
CL_R26 = ([("0066-denise-process.md", 371, 371, ["the text implements clauses already ratified"]),
           ("0067-paula-output.md", 723, 723, ["the amendment restates, lists and pins"])], ["0066", "0067"])
CL_STATE = ([("0067-paula-output.md", 637, 637, ["ratified by francesco 2026-10-06"])], ["0067"])
CL_0070 = ([("0070-board-hash-against-host-run.md", 237, 237, ["this ADR's reading of §14.2"])], ["0070"])
CL_A2EXC = ([("0068-hal-models-at-the-barrier.md", 1135, 1135, ["a named exception in the check, row (15)", "Trigger: R0528's classification of the status line"]),
             ("0068-hal-models-at-the-barrier.md", 1030, 1030, ["owner R0528, who classifies the status line, the LED and the drain"])], ["0068"])
CL_CHECKEXC = ([("0068-hal-models-at-the-barrier.md", 1135, 1135, ["a named exception in the check, row (15)", "Trigger: R0528's classification of the status line"]),
                ("check_component_observation.sh", 1558, 1558, ["owner R0528, A-0068-AUDIT"]),
                ("check_component_observation.sh", 39, 39, ["the named exception E-REFUSED"]),
                ("check_component_observation.sh", 64, 64, ["the named exception E-STATUS-GEN"])], ["0068"])
CL_CHECKHDR = ([("check_component_observation.sh", 39, 39, ["the named exception E-REFUSED"]),
                ("check_component_observation.sh", 64, 64, ["the named exception E-STATUS-GEN"])], [])
CLAIMS = [
    # the ADR
    (0, WD, CL_WD), (0, "R0526's ratified single-writer ring words", CL_STAMPS),
    (0, "R0526's amendment says of itself", CL_R26),
    (0, "as ADR-0069 ratified", CL_FLD), (0, "The ratified text of the same convention says it for the whole hook", CL_FLD),
    (0, "under Form H it stands as ratified", CL_FLD),
    (0, "What is ratified there is narrower than a class", CL_B), (0, "those two ratified texts leave as they are", CL_B),
    (0, "You ratified the same kind of reading for Denise", CL_DEN),
    (0, "because a ratified rule changed it, as CLAUDE.md's one permitted case", CL_CLAUDE),
    (0, "ADR-0067's ratification annotations are read as they stand", CL_STATE),
    # revision 4 (Gate 2 attempt 3): the new phrases of RATIFY_RE, each opened
    (0, "ADR-0068 A2 named the first an exception (`0068-hal-models-at-the-barrier.md:1135`) and left its classification to this milestone", CL_A2EXC),
    (0, "you ratified the same kind of reading in ADR-0070", CL_0070),
    (0, 'named exceptions of the check with R0528 as owner — E-STATUS-GEN, "a named exception in the check, row (15)"', CL_CHECKEXC),
    (2, "named exceptions of the check with R0528 as owner", CL_CHECKEXC),
    # the specification
    (1, 'E-STATUS-GEN, E-REFUSED named "exceptions"', CL_CHECKHDR),
    (1, "each because a **ratified rule changed** (ADR-0072; CLAUDE.md's one permitted case)", CL_CLAUDE),
    # the Release Document
    (2, "withdraws a ratified admission", CL_WD), (2, "a withdrawn ratified admission", CL_WD),
    (2, "under Form H it stands as ratified", CL_FLD),
    (2, "You ratified the same *kind* of reading for Denise's and Paula's back-edges (\"a ratified reading, not an audit result\", `0066:420`; \"as a ratified reading and not an audit result\", `0067:795`)", CL_DEN),
]
SELF_REF = [
    # revision 4: the ratification this ADR asks for, and this release's own Gate 0 decisions (recorded in the Release Document; MUST_QUOTE holds them there)
    (0, "**ready for Francesco's ratification**"), (2, "ready for Francesco's ratification with Questions 1, 2, 3, 4, 6, 7 and the §14.2 reading"),
    (0, "the ratification scan reads three more phrases of the kind attempt 3 listed (`RATIFY_RE` in the check)"),
    (0, "**Decided at Gate 0: not now**"), (0, "Question 5 was **decided at Gate 0 by the orchestrator**"), (0, "the model for each Gate (decided at Gate 0)"),
    (2, "(5 was decided at Gate 0;"), (2, "Question 5 decided at Gate 0"),
    # the ratification this ADR asks for (Francesco's, still to come)
    (0, "**Ratification is Francesco's.**"), (0, "annotated inline in the ratification commit"),
    (0, "## Amends — clauses of ratified texts this ADR changes (ratified with it)"),
    (1, "takes effect only if Francesco ratifies it"),
    (2, "each is a proposal until Gate 2 and his ratification"), (2, "five carried to ADR-0072's ratification"),
    # the history of this revision's own repair
    (0, "claimed a ratification that ADR-0068 did not give for the step length"),
    (0, "every other \"ratified\" or \"already\" claim in this ADR"),
    (0, "revision 2 called all of that bookkeeping \"already ratified\""),
    (0, "revision 2's statement that the clock reads were \"already ratified\""),
    (2, "had claimed a ratification that ADR-0068 did not give for the step length"),
    (2, "every other \"ratified\" claim in the three documents"),
    (2, "now checks every ratification claim's cited line"),
    (2, "also checks each ratification claim"),
]
FORBIDDEN = [
    (0, "already ratified as the driver's"), (0, "28 sites"), (0, "11 sites"), (0, "28 + 11 + 1"),
    (0, "§28.3 makes a change of the picture"), (0, "release under §28.3"), (0, "release opened under §28.3"),
    (1, "ratified as unchanged by `0068-hal-models-at-the-barrier.md:399-400`"), (1, "**28 class (I)**"), (1, "**11 class (B)**"),
    (1, "R17 is by member name"), (1, "gives the per-flip proof"), (1, "under §28.3"),
    (2, "§28.3 makes a change of picture"), (2, "already ratified by ADR-0068 and ADR-0070"), (2, "ratified with ADR-0068 and ADR-0070"),
    (2, "under §28.3"), (2, "release opened under §28.3"), (2, "(28 sites"), (2, "11 sites"),
]


def ratifications():
    docs = [DOCS[0], DOCS[1], RDOC]
    texts = [open(os.path.join(ROOT, d), encoding="utf-8").read() for d in docs]
    cover = [[] for _ in docs]            # character spans that justify an occurrence of RATIFY_RE
    for i, t in enumerate(texts):
        for m in QUOTE_RE.finditer(t):    # (c) a quotation QUOTES checks (RDOC's are not cited by file:line, so only the ADR and the specification)
            if i < 2:
                cover[i].append((m.start(1), m.end(1)))
    for i, snip in SELF_REF:
        k = texts[i].count(snip)
        if k == 0:
            fail(f"RATIFY: {docs[i]} no longer contains the self-referential use: {snip[:70]}")
        for m in re.finditer(re.escape(snip), texts[i]):
            cover[i].append((m.start(), m.end()))
    for i, snip, (cites, adrs) in CLAIMS:
        if snip not in texts[i]:
            fail(f"RATIFY: {docs[i]} no longer contains the listed claim: {snip[:70]}")
            continue
        for m in re.finditer(re.escape(snip), texts[i]):
            cover[i].append((m.start(), m.end()))                # exactly the snippet: a stray 'ratified' beside it is not covered
        for ref, a, b, words in cites:
            p = resolve(ref)
            if p is None:
                fail(f"RATIFY: the claim '{snip[:50]}' cites {ref}, which does not exist")
                continue
            w = window_text(p, lines_of(p), a, b).lower()
            for word in words:
                if norm(word).lower() not in w:
                    fail(f"RATIFY: the claim '{snip[:60]}' ({docs[i]}) cites {ref}:{a}-{b}, which does not carry '{word}'")
        for n in adrs:
            head = "\n".join(lines_of(resolve(n))[:12])
            if "RATIFIED by Francesco" not in head:
                fail(f"RATIFY: ADR-{n} (cited for '{snip[:50]}') carries no RATIFIED status line")
    for i, t in enumerate(texts):
        for m in RATIFY_RE.finditer(t):
            if not any(a <= m.start() < b for a, b in cover[i]):
                ln = t.count("\n", 0, m.start()) + 1
                fail(f"RATIFY: {docs[i]}:{ln}: an unlisted ratification claim - open the cited text, then list it in CLAIMS: ...{t[max(0, m.start() - 60):m.end() + 60]!r}")
    for i, s in FORBIDDEN:
        if s in texts[i]:
            fail(f"RATIFY: {docs[i]} again contains a repaired overstatement: {s}")


def gate0_corrections():
    """Revision 3: the in-place corrections of docs/gate0_research.md are present, and the texts they quote are the ones they say."""
    g0 = open(os.path.join(ROOT, REL, "docs", "gate0_research.md"), encoding="utf-8").read()
    for s in ("**[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2; the sweep of every ratification claim)",
              "**[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2): \"already classifies\" overstates it.",
              "**[ADDED in revision 3, 2026-10-06: the citation for Paula's is `0067:795`",
              "**[CORRECTED in revision 3, 2026-10-06 (Gate 2 attempt 2): §28.3",
              "**[ADDED in revision 3, 2026-10-06 (Gate 2 attempt 2, C1)"):
        if s not in g0:
            fail(f"GATE0: gate0_research.md no longer carries the marked correction: {s[:80]}")
    for ref, a, b, text in (("check_component_observation.sh", 122, 123, "ring_w is assigned by the replay and init only, ring_r by am_denise_ring_release and init only"),
                            ("0066-denise-process.md", 286, 286, "The row ring: two single-writer counters, a lent slot, a named release point."),
                            ("0068-hal-models-at-the-barrier.md", 1030, 1030, "owner R0528, who classifies the status line, the LED and the drain"),
                            ("0068-hal-models-at-the-barrier.md", 958, 958, "diagnostics, never inputs"),
                            ("0067-paula-output.md", 795, 795, "as a ratified reading and not an audit result"),
                            ("Aminds_Development_Manifest_v2.1.md", 2720, 2741, "A new release must be created when at least one of the following conditions applies")):
        p = resolve(ref)
        if p is None or norm(text) not in window_text(p, lines_of(p), a, b):
            fail(f"GATE0: {ref}:{a}-{b} does not carry the text gate0_research.md's correction quotes: {text[:60]}")


def census():
    """Revision 3, C2: the Gate 2 attempt 2 reviewer's census of the 1,029 differing flips is recorded; its inputs that are kept are re-read here."""
    d = os.path.join(ROOT, REL, "docs", "gate2_attempt2_measurements")
    hm = [l for l in open(os.path.join(d, "hm.err"), encoding="utf-8").read().split("\n") if l.startswith("M ")]
    rows = [int(l.split()[2]) for l in hm]
    if len(hm) != 1074 or sum(rows) != 37928 or max(rows) != 128:
        fail(f"CENSUS: hm.err has {len(hm)} wrap-spanning steps, {sum(rows)} rows, max {max(rows) if rows else None}; the ADR says 1,074 / 37,928 / 128")
    out = open(os.path.join(d, "hm.out"), encoding="utf-8").read()
    if "chain=4be2baf2c4716c47 mixed_flips=1074 mixed_rows=37928 mixed_rows_max=128" not in out:
        fail("CENSUS: hm.out does not carry HEAD's chain and the 1,074 / 37,928 / 128 census")
    for f, want in (("sota_D8.out", "chain=6eae654487e52c53"), ("sota_H.out", "chain=4be2baf2c4716c47"), ("sota_AF.out", "chain=4be2baf2c4716c47"),
                    ("cap_H.out", "chain=864df0cdceb7dd1d"), ("cap_AF.out", "chain=864df0cdceb7dd1d")):
        if want not in open(os.path.join(d, f), encoding="utf-8").read():
            fail(f"CENSUS: {f} does not carry {want}")
    x = open(os.path.join(d, "census_crosstab.txt"), encoding="utf-8").read()
    for s in ("wrap_spanning_steps=1074", "differing_flips=1029", "step_flip_differs=18", "next_flip_differs=1011", "differing_flips_elsewhere=0"):
        if s not in x:
            fail(f"CENSUS: census_crosstab.txt lacks {s}")
    if 18 + 1011 != 1029:
        fail("CENSUS: 18 + 1,011 is not 1,029")
    rev = open(os.path.join(ROOT, REL, "docs", "gate2_blind_review_2.md"), encoding="utf-8").read()
    if "differs in **18** cases" not in rev or "**1,011** cases" not in rev:
        fail("CENSUS: the reviewer's own statement of the 18 / 1,011 split is not in docs/gate2_blind_review_2.md")
    r3 = open(os.path.join(ROOT, REL, "docs", "gate2_blind_review_3.md"), encoding="utf-8").read()
    if "*(applied in ADR-0072 revision 4; see below)*" in r3 or "## Dispositions" not in r3:
        fail("CENSUS: docs/gate2_blind_review_3.md still carries its Dispositions placeholder, or has no Dispositions section")
    adr = open(os.path.join(ROOT, DOCS[0]), encoding="utf-8").read()
    sp = open(os.path.join(ROOT, DOCS[1]), encoding="utf-8").read()
    for s, t, n in (("differs between HEAD and Form C in **18** cases", adr, "ADR"), ("the 1,011 are the next frame", adr, "ADR"),
                    ("the top band lags by two fields", sp, "specification")):
        if s not in t:
            fail(f"CENSUS: the {n} no longer states: {s}")


# ---------------------------------------------------------------------------------------------- computations
def compile_run(prog, incs, tmp, name):
    src = os.path.join(tmp, name + ".c")
    exe = os.path.join(tmp, name)
    open(src, "w").write(prog)
    cmd = ["gcc", "-std=c11", "-Wall", "-Werror", "-o", exe, src] + sum([["-I", i] for i in incs], [])
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        fail(f"COMPUTE: gcc failed for {name}: {r.stderr[:300]}")
        return None
    return subprocess.run([exe], capture_output=True, text=True).stdout


def computations():
    if shutil.which("gcc") is None:
        fail("COMPUTE: gcc is required")
        return
    spec = "\n".join(lines_of(os.path.join(ROOT, DOCS[1])))
    adr = "\n".join(lines_of(os.path.join(ROOT, DOCS[0])))
    m = re.search(r"<!-- PRESENT_H_BEGIN -->\s*```c\n(.*?)```\s*<!-- PRESENT_H_END -->", spec, flags=re.S)
    if not m:
        fail("COMPUTE: the header block of specs/presentation.md section 1.1 is missing")
        return
    tmp = tempfile.mkdtemp(prefix="r0528chk")
    try:
        prog = m.group(1) + '\n#include <stdio.h>\nint main(void){printf("%zu %zu\\n", sizeof(am_pres_row_t), sizeof(am_present_log_t));return 0;}\n'
        o = compile_run(prog, [], tmp, "hdr")
        if o:
            row, log = [int(x) for x in o.split()]
            if row != 1848:
                fail(f"COMPUTE: sizeof(am_pres_row_t) is {row}, the ADR says 1,848")
            if f"{log:,}" not in spec:
                fail(f"COMPUTE: sizeof(am_present_log_t) is {log:,} and the specification does not state it")
            if log != 962608:
                fail(f"COMPUTE: sizeof(am_present_log_t) with Form C's clock word is {log:,}, the documents say 962,608")
            blk = m.group(1)
            stripped = "\n".join(l for l in blk.split("\n") if "uint64_t clock;" not in l)
            if stripped == blk:
                fail("COMPUTE: the header block no longer has the clock member")
            o2 = compile_run(stripped + '\n#include <stdio.h>\nint main(void){printf("%zu\\n", sizeof(am_present_log_t));return 0;}\n', [], tmp, "hdr2")
            if o2 and int(o2) != 962600:
                fail(f"COMPUTE: sizeof(am_present_log_t) without the clock word is {int(o2):,}, the documents say 962,600")
            if "962,600" not in spec or "962,600 → 962,608" not in adr:
                fail("COMPUTE: the documents no longer state both log sizes (962,600 without the clock word, 962,608 with it)")
            if "1,848 bytes" not in adr:
                fail("COMPUTE: the ADR no longer states the row size")
        # the machine's size before and after the four members
        os.makedirs(os.path.join(tmp, "aminds"))
        for h, edits in (("am_chipset.h", [("    uint64_t        serial;  /* R0518 (ADR-0066 D3): the record's line serial */\n} am_display_line_t;",
                                            "    uint64_t        serial;  /* R0518 (ADR-0066 D3): the record's line serial */\n    uint8_t         flags;\n} am_display_line_t;")]),
                         ("am_denise.h", [("    uint64_t serial;\n    uint16_t colour[AM_DEN_PERIODS];", "    uint64_t serial;\n    uint8_t  flags;\n    uint16_t colour[AM_DEN_PERIODS];"),
                                          ("    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;\n} am_denise_t;", "    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;\n    uint8_t  reset_instr_seen;\n} am_denise_t;")]),
                         ("am_bus.h", [("    uint64_t fields_closed;\n} am_bus_t;", "    uint64_t fields_closed;\n    struct am_present_log *pres;\n} am_bus_t;")])):
            t = open(os.path.join(ROOT, "include/aminds", h), encoding="utf-8").read()
            for a, b in edits:
                if t.count(a) != 1:
                    fail(f"COMPUTE: the anchor for the scratch edit of {h} is not found exactly once: {a[:50]}")
                    return
                t = t.replace(a, b)
            open(os.path.join(tmp, "aminds", h), "w", encoding="utf-8").write(t)
        prog = ('#include <stdio.h>\n#include "aminds/am_machine.h"\nint main(void){printf("%zu %zu %zu %zu %zu\\n", sizeof(am_machine_t), sizeof(am_bus_t), sizeof(am_denise_t), sizeof(am_den_row_t), sizeof(am_display_line_t));return 0;}\n')
        before = compile_run(prog, [os.path.join(ROOT, "include")], tmp, "szA")
        after = compile_run(prog, [tmp, os.path.join(ROOT, "include")], tmp, "szB")
        if before and after:
            b, a = [int(x) for x in before.split()], [int(x) for x in after.split()]
            if b != [1485984, 192, 15704, 3664, 40]:
                fail(f"COMPUTE: the tree's sizes are {b}, the documents start from [1485984, 192, 15704, 3664, 40]")
            if a != [1486008, 200, 15720, 3672, 48]:
                fail(f"COMPUTE: the scratch sizes with the four members are {a}, the documents say [1486008, 200, 15720, 3672, 48]")
            for s in ("1,485,984 → 1,486,008 (+24)",):
                if s not in adr:
                    fail(f"COMPUTE: the ADR no longer states {s}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def records():
    def rd(name):
        return open(os.path.join(ROOT, SCR, name), encoding="utf-8", errors="replace").read()
    # X1: the histogram log
    x1 = rd("r0528_run_p1.log")
    m = re.findall(r"PRES rows_pushed=(\d+) rows_pending_over1=(\d+) row_peak=(\d+) samples_pushed=(\d+) smp_peak=(\d+) overflow=(\d+)", x1)
    if [tuple(map(int, r)) for r in m] != [(1872000, 0, 1, 6639750, 7, 0), (3744735, 0, 1, 13282107, 6, 0), (3993600, 1067885, 229, 14164800, 814, 0)]:
        fail(f"X1: r0528_run_p1.log carries {m}")
    if round(1067885 / 3993600 * 100, 1) != 26.7:
        fail("X1: 1,067,885 / 3,993,600 is not 26.7 %")
    spr = 14164800 / 3993600
    if round(spr, 2) != 3.55 or not (1100 <= 4096 / spr <= 1200):
        fail(f"X1: samples per row {spr:.3f}, 4096 / that = {4096 / spr:.0f}")
    if 512 != 1 << (2 * 229 - 1).bit_length():
        pass
    p2 = 1
    while p2 < 2 * 229:
        p2 *= 2
    if p2 != 512:
        fail(f"D5: the next power of two at or above twice 229 is {p2}, not 512")
    # D5 (revision 2): samples per delivered row on all three titles (X1's counts)
    for rows_n, smp_n, t in ((1872000, 6639750, "Workbench"), (3744735, 13282107, "Capricorn One"), (3993600, 14164800, "State of the Art")):
        if round(smp_n / rows_n, 3) != 3.547:
            fail(f"D5: samples per row on {t} is {smp_n / rows_n:.4f}, the ADR says 3.547 on all three")
    adrt = "\n".join(lines_of(os.path.join(ROOT, DOCS[0])))
    for t in ("(13,282,107 over 3,744,735)", "(6,639,750 over 1,872,000)", "(14,164,800 over 3,993,600)"):
        if t not in adrt:
            fail(f"D5: the ADR does not state {t}")
    # X9
    x9 = rd("x9_inline_full.txt")
    if "workbench_13 0, capricorn_one 0, state_of_the_art 11856" not in x9 or "all SAME on the three titles" not in x9:
        fail("X9: x9_inline_full.txt does not carry the inline-drain counts and the SAME verdict")
    # X1 identity (x1_identity.txt): twelve SAME lines and the three sha256 lines with equal pairs
    x1i = rd("x1_identity.txt").split("\n")
    same = [l for l in x1i if "P1(drain after each advance)=SAME  P1+per-step drain=SAME" in l]
    if len(same) != 12:
        fail(f"X2: x1_identity.txt has {len(same)} SAME lines, the ADR says byte-identical on 4 files x 3 titles = 12")
    for l in x1i:
        m = re.match(r"(\w+) sha256: base (\w+) p1 (\w+) \| audio base (\w+) p1 (\w+) \| bar base (\w+) p1 (\w+)", l)
        if m and (m.group(2) != m.group(3) or m.group(4) != m.group(5) or m.group(6) != m.group(7)):
            fail(f"X2: a sha256 pair differs in x1_identity.txt: {l}")
    if sum(1 for l in x1i if "sha256:" in l) != 3:
        fail("X2: x1_identity.txt does not carry three sha256 lines")
    # X2 against golden
    x2 = rd("x2_f_lines_vs_golden.txt")
    for t, n in (("state_of_the_art", 12800), ("capricorn_one", 12000), ("workbench_13", 6000)):
        if f"{t}: {n} lines against {n} lines: SAME" not in x2:
            fail(f"X2: x2_f_lines_vs_golden.txt lacks {t} {n} SAME")
    # the golden manifests have the line counts the record states
    for t, n in (("state_of_the_art", 12800), ("capricorn_one", 12000), ("workbench_13", 6000)):
        pth = os.path.join(ROOT, "golden", t, "manifest.txt")
        if os.path.exists(pth):
            c = sum(1 for l in open(pth) if l.startswith("F "))
            if c != n:
                fail(f"X2: golden/{t}/manifest.txt has {c} F lines, the record says {n}")
        else:
            fail(f"X2: golden/{t}/manifest.txt not found")
    # X3: the timings
    d = collections.defaultdict(list)
    for l in rd("x3_timing_host.log").split("\n"):
        p = l.split()
        if len(p) == 3:
            d[(p[0], p[1])].append(float(p[2]))
    pct = {}
    for t in ("capricorn_one", "state_of_the_art"):
        base = sum(d[(t, "base")]) / len(d[(t, "base")])
        spread = (max(d[(t, "base")]) - min(d[(t, "base")])) / base * 100
        for k in ("p1", "rew", "steprew"):
            pct[(t, k)] = (sum(d[(t, k)]) / len(d[(t, k)]) / base - 1) * 100
        pct[(t, "spread")] = spread
    if round(pct[("capricorn_one", "steprew")], 2) != 0.53 or round(pct[("state_of_the_art", "steprew")], 2) != 0.89:
        fail(f"X3: drain-at-every-step-end costs {pct[('capricorn_one', 'steprew')]:.2f} % / {pct[('state_of_the_art', 'steprew')]:.2f} %, the ADR says +0.53 / +0.89")
    if round(pct[("capricorn_one", "spread")], 1) != 3.8 or round(pct[("state_of_the_art", "spread")], 1) != 0.8:
        fail("X3: the baseline spreads are not 3.8 % and 0.8 %")
    if not all(-0.7 <= v <= 0.9 for k, v in pct.items() if k[1] != "spread"):
        fail("X3: a configuration is outside -0.7..+0.9 %")
    # X4
    x4 = rd("x4_pict_full.log")
    for t, fl, ch in (("state_of_the_art", 12800, "4be2baf2c4716c47"), ("capricorn_one", 11265, "864df0cdceb7dd1d"), ("workbench_13", 6000, "94c8e9d2640d11e7")):
        if not re.search(rf"{t} full: H \[fields=\d+ flips={fl} chain={ch}\] N \[fields=\d+ flips={fl} chain={ch}\]", x4):
            fail(f"X4: x4_pict_full.log lacks {t} with {fl} flips and chain {ch} in both wirings")
    # X10 (revision 2, B1): the wrap-spanning census on HEAD, three titles
    x10 = rd("x10_wrapspan_head.txt")
    want10 = {"state_of_the_art": (12800, 12800, 0, 1074, 37928, 128, 0), "capricorn_one": (12000, 12000, 0, 0, 0, 0, 0), "workbench_13": (6000, 6000, 0, 0, 0, 0, 0)}
    for t, (fr, ws, tw, sw, rw, mx, mm) in want10.items():
        mt = re.search(rf"^{t}: frames=(\d+) steps=\d+ wrap_steps=(\d+) two_wrap_steps=(\d+) steps_with_window_rows_after_wrap=(\d+) rows=(\d+) max_rows_in_one_step=(\d+) parity_at_wrap_vs_step_end_mismatch=(\d+)$", x10, flags=re.M)
        if not mt or tuple(int(g) for g in mt.groups()) != (fr, ws, tw, sw, rw, mx, mm):
            fail(f"X10: x10_wrapspan_head.txt does not carry {t}: {want10[t]} (found {mt.groups() if mt else None})")
    if sum(v[1] for v in want10.values()) != 30800:
        fail("X10: the three titles' wraps do not sum to 30,800")
    if round(1074 / 12800 * 100, 1) != 8.4 or round(37928 / 1074, 1) != 35.3:
        fail("X10: 1,074 of 12,800 is not 8.4 % or 37,928 / 1,074 is not 35.3")
    # X11 / X12: the three wirings
    x11 = rd("x11_pict_forms.txt")
    chains = {"state_of_the_art": ("4be2baf2c4716c47", 12800), "capricorn_one": ("864df0cdceb7dd1d", 11265), "workbench_13": ("94c8e9d2640d11e7", 6000)}
    for t, (ch, fl) in chains.items():
        for mode in ("H", "A", "AF"):
            if not re.search(rf"^{t} {mode}: fields=\d+ flips={fl} chain={ch}", x11, flags=re.M):
                fail(f"X11: {t} {mode} does not carry {fl} flips and chain {ch}")
        want_d8 = "6eae654487e52c53" if t == "state_of_the_art" else ch
        if not re.search(rf"^{t} D8: fields=\d+ flips={fl} chain={want_d8}", x11, flags=re.M):
            fail(f"X11: {t} D8 does not carry chain {want_d8}")
    if not re.search(r"^state_of_the_art H: .* mixed_flips=1074 mixed_rows=37928 mixed_rows_max=128", x11, flags=re.M):
        fail("X11: H's own census on State of the Art is not 1,074 / 37,928 / 128")
    cmp_sota = re.search(r"^state_of_the_art H-vs-D8: flips A=12800 B=12800 compared=12800 differing_flips=1029 first_differing_flip=250 differing_rows_total=72104 differing_rows_max_in_one_flip=256 mean_rows_per_differing_flip=70\.1 row_index_range=0\.\.255 ", x11, flags=re.M)
    if not cmp_sota:
        fail("X11: the State of the Art H-vs-D8 comparison is not 1,029 flips / first 250 / 72,104 rows / max 256 / mean 70.1 / rows 0..255")
    if round(72104 / 1029, 1) != 70.1 or round(1029 / 12800 * 50, 1) != 4.0:
        fail("X11: 72,104 / 1,029 is not 70.1 or 1,029 / 12,800 at 50 Hz is not about 4 a second")
    for t in chains:
        for mode in ("A", "AF"):
            if not re.search(rf"^{t} H-vs-{mode}: .* differing_flips=0 first_differing_flip=None differing_rows_total=0 ", x11, flags=re.M):
                fail(f"X11: {t} H-vs-{mode} is not 0 differing flips")
        if t != "state_of_the_art" and not re.search(rf"^{t} H-vs-D8: .* differing_flips=0 ", x11, flags=re.M):
            fail(f"X11: {t} H-vs-D8 is not 0 differing flips")
    if not re.search(r"^state_of_the_art H-vs-D8: differing_flips=1029 all_differing_rows_stale_two_flips_earlier=1011 new_field_rows_over_old=18$", x11, flags=re.M) or \
       1011 + 18 != 1029:
        fail("X11: the kinds of difference on State of the Art are not 1,011 stale + 18 new-over-old = 1,029")
    for t in ("capricorn_one", "workbench_13"):
        if not re.search(rf"^{t} H-vs-D8: differing_flips=0 all_differing_rows_stale_two_flips_earlier=0 new_field_rows_over_old=0$", x11, flags=re.M):
            fail(f"X11: {t} classification is not empty")
    if 12800 + 11265 + 6000 != 30065:
        fail("X11: the flips do not sum to 30,065")
    for t, ch in (("state_of_the_art", "6ac446f388c7d3e6"), ("capricorn_one", "64e031eaf9228b0c"), ("workbench_13", "61f459bd632c0171")):
        n = {"state_of_the_art": 12800, "capricorn_one": 12000, "workbench_13": 6000}[t]
        if not re.search(rf"^{t} HC: clocks={n} clockchain={ch} clock_mismatch_in_on_frame=0$", x11, flags=re.M) or \
           not re.search(rf"^{t} D8C: clocks={n} clockchain={ch} clock_mismatch_in_on_frame=0 ", x11, flags=re.M):
            fail(f"X12: {t} does not carry {n} clocks, chain {ch}, 0 mismatches in both HC and D8C")
        for doc in (DOCS[1],):
            if ch not in "\n".join(lines_of(os.path.join(ROOT, doc))):
                fail(f"X12: the specification does not state the clock chain {ch}")
    x13 = rd("x13_input_integration_sim.txt")
    if x13.count("[PASS] the other three run calls still pass gov_field_paced untouched") != 2 or x13.count("[FAIL] ks_field's order is wrong or incomplete") != 2 or "== Form H ==" not in x13 or "== Form C ==" not in x13:
        fail("X13: x13_input_integration_sim.txt does not show clause (3) passing and clause (2) failing for both forms")
    patch = rd("x12_clock_in_log.patch")
    if patch.count("\n+") < 2 or "uint64_t clock;" not in patch or "p->clock = bus->timing->cck;" not in patch:
        fail("X12: x12_clock_in_log.patch does not carry the one-word prototype")
    for t in ("1,074", "37,928", "1,029", "72,104", "6eae654487e52c53", "30,800", "30,065", "8.4 %", "1,011", "18 carry the new field's rows over the old"):
        if t not in adrt:
            fail(f"B1: the ADR no longer states {t}")
    # X6
    x6 = rd("x6_case_a_results.txt")
    for s in ("ref against p1: all F lines identical", "frame hash differs on 1200 of 1200 fields; audio hash, sample count or line count differing: 0",
              "ref END fields 1200 total b04800c6d3c5923e", "p1 END fields 1200 total b04800c6d3c5923e",
              "ref END fields 1200 total 12fd7d7beb549135", "p1 END fields 1200 total 12fd7d7beb549135",
              "nops=1: INLINE_DRAINS=0 CASE_A=25 fields_closed=1200", "nops=12: INLINE_DRAINS=0 CASE_A=40 fields_closed=1200"):
        if s not in x6:
            fail(f"X6: x6_case_a_results.txt lacks: {s}")
    if x6.count("ref against p1: all F lines identical") != 2:
        fail("X6: both ROMs must show the Reference and the prototype identical")
    # ctest logs
    c1 = rd("r0528_ctest_proto.log")
    if "97% tests passed, 6 tests failed out of 214" not in c1:
        fail("S3.10: the first ctest log does not read 97% / 6 failed / 214")
    for n in ("disk_drive", "disk_io_diff", "swap_diff", "refexport_m2", "complete_hash", "board_method"):
        if n not in c1.split("The following tests FAILED:")[-1]:
            fail(f"S3.10: {n} is not among the six failures of the first log")
    if "100% tests passed, 0 tests failed out of 1" not in rd("r0528_ctest_m2.log"):
        fail("S3.11: the refexport_m2 re-run did not pass")
    ci = rd("r0528_ctest_proto_inl.log")
    if not re.search(r"Test #141: board_method \.+\s+Passed", ci):
        fail("S3.11: board_method did not pass with the inline policy")
    # the 585-line step in R0522's own log
    p = os.path.join(ROOT, "logs/r0522_final_test_board_method.log")
    if not os.path.exists(p) or "widest boundary 585 lines, two-wrap steps 1" not in lines_of(p)[42]:
        fail("S3.9: logs/r0522_final_test_board_method.log:43 does not carry the 585-line step")
    # R14's header text (the committed check, comment leaders removed)
    head = sh("git show HEAD:tests/check_component_observation.sh")
    flat = norm(" ".join(re.sub(r"^#+\s?", "", l) for l in head.split("\n")))
    if "am_bus_deliver_rows calls peek, on_line, release, on_frame once each, in that source order" not in flat:
        fail("R14: the check's header no longer says what section 2.1 quotes")
    # the exporter's step-error path and the board's
    if "am_machine_line_advance(&s->m, &s->line) != AM_OK" not in lines_of(os.path.join(ROOT, "tools/refexport/refexport.c"))[500]:
        fail("refexport.c:501 is not the new-machine step-error halt")


RATIFIED = os.environ.get("R0528_RATIFIED_ADR")   # set by run_check_citations.sh: the ratified ADR, checked beside the reviewed draft


def check_ratified():
    """The RATIFIED ADR (docs/adr/0072-presentation-detached.md): its quotations and citations are opened at the base tree like the draft's
    (the reviewed text, revision 4, is DOCS[0] at the base commit; the ratified text differs from it by the removal of the Gate 2 history, the
    decisions recorded as decided and Form C moved to Alternatives 13). Added at ratification (2026-10-06): the status line, the absence of the
    history from the body, and the inline annotations in the ADRs it amends."""
    if not RATIFIED:
        return 0, 0
    q, c = check_doc(RATIFIED)
    text = "\n".join(lines_of(os.path.join(ROOT, RATIFIED)))
    head = "\n".join(text.split("\n")[:8])
    body = "\n".join(text.split("\n")[8:])
    if '**RATIFIED by Francesco 2026-10-06** ("ratifico ADR-0072, 1–7 sì"' not in head:
        fail("RATIFIED ADR: the status line does not carry the ratification and his words")
    for pat in (r"\battempt \d", r"\brevision [1-4]\b", r"\bB1\b", r"\bC[1-7]\b", r"PROPOSED", r"\bQuestion \d", r"\bready for Francesco"):
        m = re.search(pat, body)
        if m:
            fail(f"RATIFIED ADR: the body carries Gate 2 history or an open question (/{pat}/ at '{body[max(0, m.start() - 40):m.end() + 30]}')")
    for need in ("**D8 — The board's field work: one shared body, called after the drain, once per step, with the last marker's parity (HEAD's picture; Q7).**",
                 "13. **Form C — one field per presented frame", "## Decisions", "**Q7 chose Form H**"):
        if need not in text:
            fail(f"RATIFIED ADR: missing '{need[:70]}'")
    if "ks_on_frame" in body.split("## Alternatives considered")[0].split("## Decision")[1]:
        fail("RATIFIED ADR: Form C's ks_on_frame is named in the Decision (it belongs to Alternatives 13)")
    ad = os.environ.get("R0528_ANNOT_DIR")
    n_ann = 0
    if ad and os.path.isdir(ad):
        for f in sorted(os.listdir(ad)):
            n_ann += len(re.findall(r"\[Amended by ADR-0072 \(R0528\), RATIFIED by Francesco 2026-10-06\.\]", open(os.path.join(ad, f), encoding="utf-8").read()))
    if n_ann != 22:
        fail(f"RATIFIED ADR: {n_ann} inline annotations in the seven annotated ADRs, want 22 (Amends 1-7, 9, 10 with their register rows, 12; Amends 8 and 11 are code and guard text)")
    # the CURRENT specification and Release Document (the ones the ratification edited; the check above reads the REVIEWED ones at the base commit)
    cd = os.environ.get("R0528_CURRENT_DIR")
    if cd:
        spec = open(os.path.join(cd, "presentation.md"), encoding="utf-8").read()
        rd = open(os.path.join(cd, "R0528_Presentation.md"), encoding="utf-8").read()
        if "RATIFIED 2026-10-06, Form H" not in spec.split("\n")[0]:
            fail("CURRENT specification: the title does not say RATIFIED 2026-10-06, Form H")
        if "| 2 | **RATIFIED by Francesco 2026-10-06**" not in rd or "| 3 | **running**" not in rd:
            fail("CURRENT Release Document: Gates row 2 is not RATIFIED or row 3 is not running")
    return q, c


def main():
    tq = tc = 0
    for d in DOCS:
        q, c = check_doc(d)
        tq += q
        tc += c
    q, c = check_ratified()
    tq += q
    tc += c
    check_must_quote()
    sweeps()
    instruments()
    computations()
    records()
    ratifications()
    gate0_corrections()
    census()
    print(f"check_citations: {tq} quotations and {tc} citations checked; sweeps SW1-SW13 (SW1b, SW10, SW11, SW12 and SW13 included), the instruments' table, "
          f"every ratification claim's cited line, the computations and the evidence records recomputed")
    if fails:
        for f in fails:
            print("FAIL:", f)
        print(f"check_citations: {len(fails)} failure(s)")
        sys.exit(1)
    print("check_citations: OK")


if __name__ == "__main__":
    main()
