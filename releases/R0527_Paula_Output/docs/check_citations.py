#!/usr/bin/env python3
"""R0527 Gate 1 - the citation and sweep check for docs/adr_0067_a1.md and specs/paula_output.md.

Manifest 6.4 (No Fabricated Knowledge) makes a citation to a document that does not carry the claim a blocking
defect (Francesco, 2026-09-06). R0526's attempt-1 blind Gate 2 FAILED on three citations, found by hand. This script
makes the three mechanical classes of defect findable by anyone, repeatedly:

  1. QUOTES   every  "quoted text" (`ref:L` or `ref:L-M`)  in the documents - a double-quoted passage immediately
              followed by a parenthesised, back-ticked file:line citation - is searched, character for character
              (only runs of whitespace are collapsed, as the documents' hard line breaks require), in the lines the
              citation names. A quote that is not found there is a FAILURE, and the script prints where the text
              does occur, if anywhere. An elision ("...") inside a quote is itself reported: it can change meaning
              (R0526's B3), so the documents split a quotation instead.
  2. LINES    every back-ticked `ref:L` or `ref:L-M` anywhere in the documents must name a file that exists and
              lines that exist.
  4. COMPUTATION  (revision 2, after the blind Gate 2's B1) a claim that rests on a computation or on a recorded run is recomputed
              or compared, not cited: the golden audio hashes of workbench_13 are FNV-1a-64 over all-zero samples; the re-run control file
              records 0 of 6000; X2's exact-total hashes equal the host's whole-stream hashes of x2_results.txt; the head-poison control
              and the 64-record-pool run carry the lines the documents quote them for; the mutant table has the rows the text counts.
              And the quotations revision 2 added are REQUIRED: deleting one fails (MUST_QUOTE).
  3. SWEEP    the read set of Paula's words (ADR-0067 A1, Decision A1.D1) is RECOMPUTED from the tree and compared with
              the list the amendment states; the callers of the unit's functions and the record's Paula members
              likewise (R15's pins). A change of the tree that makes a sentence of the amendment false fails here.

Usage:  python3 releases/R0527_Paula_Output/docs/check_citations.py            (from the repository root)
        python3 .../check_citations.py --table                                  (also prints the generated read-set table)
Exit 0 iff every check passes.
"""
import os
import re
import subprocess
import sys

ROOT = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True).strip()
REL = "releases/R0527_Paula_Output"
DOCS = [f"{REL}/docs/adr_0067_a1.md", f"{REL}/specs/paula_output.md"]

MUST_QUOTE = [   # (document, a substring that must occur in it): the passages revision 2 added for the blind Gate 2's C1, C3, B1, note 5
    (DOCS[0], '"Paula\'s output publishes nothing back." (`Aminds_Development_Manifest_v2.1.md:1976`)'),
    (DOCS[0], '"Denise publishes only her collision deltas" (`0066:302`)'),
    (DOCS[0], '"a reading rather than a deviation needing an erratum" (`0067:150-152`)'),
    (DOCS[0], '"excludes the A500 from Hard Reset outright (F-KB10)" (`am_kbd_model.c:420-421`)'),
    (DOCS[0], '"the release\'s own record rebutted the carve-out ground and this comment now agrees with it" (`am_kbd_model.c:412-413`)'),
    (DOCS[0], '"workbench_13: audio hash differs from golden in  of 6000 fields (control)" (`releases/R0527_Paula_Output/docs/gate0_scratch/x4_control.txt:3`)'),
    (DOCS[0], '"the DMA sample stream compared **exactly**" (`Aminds_Development_Manifest_v2.1.md:2058`)'),
    (DOCS[0], '"§17.8\'s exact comparison is applied to the Reference\'s mixed output stream, not to the four channels\' DMA streams" (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md:109`)'),
]

ALIAS = {
    "am_bus.c": "src/machine/am_bus.c",
    "am_machine.c": "src/machine/am_machine.c",
    "am_paula.c": "src/machine/am_paula.c",
    "am_denise.c": "src/machine/am_denise.c",
    "am_paula.h": "include/aminds/am_paula.h",
    "am_machine.h": "include/aminds/am_machine.h",
    "am_bus.h": "include/aminds/am_bus.h",
    "am_denise.h": "include/aminds/am_denise.h",
    "am_audio_sink.h": "include/aminds/am_audio_sink.h",
    "check_component_observation.sh": "tests/check_component_observation.sh",
    "check_bus_discipline.sh": "tests/check_bus_discipline.sh",
    "0036": "docs/adr/0036-blitter.md",
    "0063": "docs/adr/0063-scanline-barrier-and-merge.md",
    "0066": "docs/adr/0066-denise-process.md",
    "0067": "docs/adr/0067-paula-output.md",
    "0068": "docs/adr/0068-hal-models-at-the-barrier.md",
    "0069": "docs/adr/0069-complete-hash-and-exporter-record.md",
    "node0179": os.path.expanduser("~/ahrm_adcd21/txt/node0179.txt"),
    "node0179.txt": os.path.expanduser("~/ahrm_adcd21/txt/node0179.txt"),
    "node0178.txt": os.path.expanduser("~/ahrm_adcd21/txt/node0178.txt"),
    "R0523_Independent_Components_Gate0.md": "releases/R0523_Independent_Components_Gate0/R0523_Independent_Components_Gate0.md",
    "am_kbd_model.c": "src/machine/am_kbd_model.c",
    "gate0_research.md": "releases/R0527_Paula_Output/docs/gate0_research.md",
    "R0527_Paula_Output.md": "releases/R0527_Paula_Output/R0527_Paula_Output.md",
    "guest.c": "src/hal/rpi4/guest.c",
    "main.c": "src/hal/rpi4/main.c",
    "run_guest_perf.c": "tools/research/run_guest_perf.c",
    "run_guest_host.c": "tools/research/run_guest_host.c",
    "run_guest_hash.c": "tools/research/run_guest_hash.c",
    "test_paula_output.c": "releases/R0519_Paula_Output/tests/host/test_paula_output.c",
    "test_hal_boundary.c": "releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c",
    "test_audio_sink.c": "tests/machine/test_audio_sink.c",
    "refexport.c": "tools/refexport/refexport.c",
    "am_input_port.c": "src/hal/am_input_port.c",
}


def resolve(ref):
    p = ALIAS.get(ref, ref)
    if not os.path.isabs(p):
        p = os.path.join(ROOT, p)
    if os.path.exists(p):
        return p
    # an ADR given by number prefix only
    if re.fullmatch(r"\d{4}", ref):
        d = os.path.join(ROOT, "docs/adr")
        for f in sorted(os.listdir(d)):
            if f.startswith(ref + "-"):
                return os.path.join(d, f)
    return None


_cache = {}


def lines_of(path):
    if path not in _cache:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            _cache[path] = f.read().split("\n")
    return _cache[path]


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def window_text(path, src, a, b):
    """The cited lines joined; in C sources the comment leader ` * ` at the start of a line is dropped, as a hard line break is."""
    ls = src[a - 1:b]
    if path.endswith((".c", ".h")):
        ls = [re.sub(r"^\s*(?:/\*+|\*+/?|//)\s?", "", x) if i else x for i, x in enumerate(ls)]
    return norm(" ".join(ls))


fails = []
notes = []


def fail(msg):
    fails.append(msg)


CITE = r"`([^`:]+):(\d+)(?:-(\d+))?`"
CITE_LIST = re.compile(r"`([^`:\s]+):(\d+(?:-\d+)?(?:,\s*\d+(?:-\d+)?)+)`")
QUOTE_RE = re.compile(r'"([^"\n]{8,}?)"\s*\(\s*' + CITE)
CITE_RE = re.compile(CITE)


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
            fail(f"{doc}: quote cites a file that does not exist: {ref}")
            continue
        src = lines_of(p)
        if b > len(src) or a < 1:
            fail(f"{doc}: quote cites {ref}:{a}-{b} but the file has {len(src)} lines")
            continue
        window = window_text(p, src, a, b)
        if norm(q) not in window:
            whole = norm(" ".join(src))
            where = ""
            if norm(q) in whole:
                # locate the line range of the (first) occurrence
                for i in range(len(src)):
                    for j in range(i, min(i + 12, len(src))):
                        if norm(q) in norm(" ".join(src[i:j + 1])):
                            where = f" - the text occurs at {ref}:{i + 1}-{j + 1}"
                            break
                    if where:
                        break
            else:
                where = " - the text does not occur in that file at all"
            fail(f"{doc}: QUOTE NOT FOUND at {ref}:{a}-{b}: \"{q[:90]}\"{where}")
    for m in CITE_RE.finditer(text):
        ref, a, b = m.group(1), int(m.group(2)), m.group(3)
        b = int(b) if b else a
        if not re.search(r"[./]", ref) and ref not in ALIAS and not re.fullmatch(r"\d{4}", ref):
            continue
        nc += 1
        p = resolve(ref)
        if p is None:
            fail(f"{doc}: cites a file that does not exist: {ref}:{a}")
            continue
        n = len(lines_of(p))
        if a < 1 or b > n or b < a:
            fail(f"{doc}: cites {ref}:{a}-{b} but the file has {n} lines")
    for m in CITE_LIST.finditer(text):
        ref = m.group(1)
        p = resolve(ref)
        if p is None:
            fail(f"{doc}: a citation list names a file that does not exist: {ref}")
            continue
        n = len(lines_of(p))
        for part in re.split(r",\s*", m.group(2)):
            nc += 1
            a, _, b = part.partition("-")
            a = int(a); b = int(b) if b else a
            if a < 1 or b > n or b < a:
                fail(f"{doc}: cites {ref}:{part} but the file has {n} lines")
    return nq, nc


# ---------------------------------------------------------------------------------------------- the sweep (SWEEP)
def sh(cmd):
    return subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C")).stdout


def enclosing_function(path, lineno):
    src = lines_of(os.path.join(ROOT, path))
    name = None
    for i in range(0, lineno):
        ln = src[i]
        if re.match(r"^[A-Za-z_].*\(", ln) and not ln.rstrip().endswith(";") and not ln.startswith("#"):
            m = re.search(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", ln)
            name = m.group(1) if m else name
    return name


def strip_comment(ln):
    return re.sub(r"/\*.*?\*/", "", ln).split("//")[0]


def code_lines(path):
    """The file's lines with every comment (block comments across lines, and line comments) blanked, line numbers kept."""
    src = "\n".join(lines_of(os.path.join(ROOT, path)))

    def blank(m):
        return re.sub(r"[^\n]", " ", m.group(0))
    src = re.sub(r"/\*.*?\*/", blank, src, flags=re.S)
    src = re.sub(r"//[^\n]*", blank, src)
    return src.split("\n")


# Paula's members (include/aminds/am_paula.h, am_paula_t) and the identifiers whose occurrence outside the unit is a read
MEMBERS = ["aud_flt_bq", "aud_flt_op", "ring", "samples_produced", "cursor", "ring_w", "ring_cap", "ring_overflow", "initialized"]

EXPECT_READS = [   # (file, line, member) - the complete read set outside am_paula.c, by member name, receiver-agnostic
    ("src/machine/am_bus.c", 296, "ring_overflow"), ("src/machine/am_bus.c", 910, "ring_overflow"),
    ("src/machine/am_bus.c", 1317, "ring_overflow"), ("src/machine/am_machine.c", 259, "ring_overflow"),
    ("src/machine/am_machine.c", 329, "ring_overflow"), ("src/machine/am_machine.c", 1287, "ring_overflow"),
    ("src/machine/am_bus.c", 1226, "cursor"), ("src/machine/am_bus.c", 1297, "cursor"),
    ("src/machine/am_bus.c", 1450, "cursor"), ("src/machine/am_bus.c", 1451, "cursor"),
    ("src/machine/am_bus.c", 1463, "cursor"), ("src/machine/am_machine.c", 281, "cursor"),
    ("src/machine/am_machine.c", 282, "cursor"), ("src/machine/am_machine.c", 283, "samples_produced"),
    ("src/machine/am_bus.c", 1415, "initialized"),
]
EXPECT_ACCESSOR_CALLS = [("src/machine/am_bus.c", 1461, "am_paula_ring_free"), ("src/machine/am_bus.c", 1482, "am_paula_sample_at"),
                         ("src/machine/am_bus.c", 1461, "am_paula_process")]


def sweep(want_table):
    found = []
    files = sh("git ls-files src include tools | grep -E '\\.(c|h)$' | grep -v '^src/machine/am_paula.c$'").split()
    denise_own = ("src/machine/am_denise.c", "include/aminds/am_denise.h")
    for f in files:
        if f in denise_own or f == "include/aminds/am_paula.h":
            continue
        for i, code in enumerate(code_lines(f), 1):
            for m in MEMBERS:
                if m in ("ring", "initialized", "cursor"):
                    pat = r"(?:->|\.)\s*" + m + r"\b"
                else:
                    pat = r"\b" + m + r"\b"
                if re.search(pat, code):
                    found.append((f, i, m, code.strip()))
    # am_denise.c and am_denise.h are Denise's: they must name nothing of Paula's unit in code (so they read none of her words)
    for f in denise_own:
        for i, code in enumerate(code_lines(f), 1):
            if re.search(r"paula", code, re.I) and not code.lstrip().startswith("#"):
                fail("SWEEP: %s:%d names Paula in code: %s" % (f, i, code.strip()))
    paula_hits = []
    for f, i, m, code in found:
        recv = re.findall(r"\b(\w+)\s*(?:->|\.)\s*" + m + r"\b", code)
        if m == "ring_overflow" and recv and all(r == "denise" for r in recv):
            continue          # Denise's flag, read at bus_den_process: ADR-0066 Amendment A1.D4 (3), pinned by R13 (h)
        if m in ("ring", "initialized", "cursor") and not (re.search(r"paula", code) or any(r in ("p", "paula") for r in recv)):
            continue          # another unit's member of the same name
        paula_hits.append((f, i, m))
    got = sorted(set(paula_hits))
    want = sorted(set(EXPECT_READS))
    if got != want:
        fail("SWEEP: the read set of Paula's words outside am_paula.c is not the amendment's.\n  extra: %s\n  missing: %s" %
             (sorted(set(got) - set(want)), sorted(set(want) - set(got))))
    # the unit's functions called from outside it
    calls = []
    for f in files:
        for i, code in enumerate(code_lines(f), 1):
            for fn in ("am_paula_ring_free", "am_paula_sample_at", "am_paula_process"):
                if re.search(r"\b" + fn + r"\s*\(", code) and not code.lstrip().startswith(("unsigned am_paula", "int am_paula", "am_status_t am_paula")):
                    calls.append((f, i, fn))
    if sorted(set(calls)) != sorted(set(EXPECT_ACCESSOR_CALLS)):
        fail("SWEEP: calls of am_paula_process / am_paula_ring_free / am_paula_sample_at outside the unit are not the amendment's: %s" % sorted(set(calls)))
    # the record's Paula members named outside the unit
    rec = []
    for f in files:
        for i, code in enumerate(code_lines(f), 1):
            if re.search(r"(?:->|\.)\s*pa(?:_n|_digest)?\b", code):
                rec.append((f, i))
    want_rec = [("src/machine/am_bus.c", 1180), ("src/machine/am_bus.c", 1461), ("src/machine/am_denise.c", 1956), ("src/machine/am_machine.c", 282)]
    if sorted(rec) != sorted(want_rec):
        fail("SWEEP: the record's pa / pa_n / pa_digest named outside am_paula.c are not the amendment's: %s" % sorted(rec))
    # callers of bus_pa_through and am_bus_paula_sync
    cb = []
    for f in ("src/machine/am_bus.c", "src/machine/am_machine.c"):
        for i, code in enumerate(code_lines(f), 1):
            for fn in ("bus_pa_through", "am_bus_paula_sync", "am_bus_deliver_samples"):
                if re.search(r"\b" + fn + r"\s*\(", code) and not re.match(r"^(static )?void " + fn, code):
                    cb.append((fn, enclosing_function(f, i), f.split("/")[-1], i))
    want_cb = [("bus_pa_through", "bus_den_hand_over", "am_bus.c", 1257), ("bus_pa_through", "am_bus_den_wait", "am_bus.c", 1316),
               ("bus_pa_through", "am_bus_paula_sync", "am_bus.c", 1470),
               ("am_bus_paula_sync", "bus_audio_change", "am_bus.c", 909), ("am_bus_paula_sync", "am_machine_reset", "am_machine.c", 258),
               ("am_bus_paula_sync", "am_machine_step", "am_machine.c", 327), ("am_bus_paula_sync", "am_machine_line_advance", "am_machine.c", 1286),
               ("am_bus_deliver_samples", "enter_one_cck", "am_bus.c", 204), ("am_bus_deliver_samples", "bus_pa_through", "am_bus.c", 1462),
               ("am_bus_deliver_samples", "am_bus_paula_sync", "am_bus.c", 1471)]
    if sorted(cb) != sorted(want_cb):
        fail("SWEEP: callers of bus_pa_through / am_bus_paula_sync / am_bus_deliver_samples are not the amendment's.\n  got: %s" % sorted(cb))
    resets = []
    for f in sh("git ls-files src tools | grep -E '\\.c$'").split():
        if f == "src/machine/am_machine.c":
            continue
        for i, code in enumerate(code_lines(f), 1):
            if re.search(r"\bam_machine_reset\s*\(", code):
                resets.append((f, i))
    want_resets = [("src/hal/am_input_port.c", 367), ("src/hal/rpi4/guest.c", 156), ("src/hal/rpi4/guest.c", 381), ("src/hal/rpi4/guest.c", 496),
                   ("src/hal/rpi4/guest.c", 616), ("src/hal/rpi4/guest.c", 852), ("src/hal/rpi4/main.c", 2785), ("src/hal/rpi4/main.c", 3017),
                   ("src/hal/rpi4/main.c", 3169), ("tools/refexport/refexport.c", 419), ("tools/refexport/refexport.c", 468),
                   ("tools/research/run_guest_hash.c", 55), ("tools/research/run_guest_host.c", 65), ("tools/research/run_guest_perf.c", 60)]
    if sorted(resets) != sorted(want_resets):
        fail("SWEEP: the callers of am_machine_reset in src/ and tools/ are not the amendment's: %s" % sorted(resets))
    if want_table:
        print("| member | site | enclosing function | the line |")
        print("|---|---|---|---|")
        for f, i, m in got:
            src = lines_of(os.path.join(ROOT, f))
            print("| `%s` | `%s:%d` | `%s` | `%s` |" % (m, f.split("/")[-1], i, enclosing_function(f, i), norm(src[i - 1]).replace("|", "\\|")))
    return len(got), len(calls), len(rec), len(cb)


# ---------------------------------------------------------------------------------------------- COMPUTATION (revision 2)
FNV_INIT = 1469598103934665603           # tools/refexport/refexport.h:74, RX_FNV_INIT
FNV_PRIME = 0x100000001b3
M64 = (1 << 64) - 1


def fnv_zero(nsamples):
    h = FNV_INIT
    for _ in range(nsamples * 4):         # an audio sample is (left, right), two s16: four bytes, all zero
        h = ((h ^ 0) * FNV_PRIME) & M64
    return h


def computation():
    g = os.path.join(ROOT, "golden/workbench_13/manifest.txt")
    pairs = {}
    for ln in lines_of(g):
        p = ln.split()
        if len(p) == 7 and p[0] == "F":
            pairs[(p[3], int(p[4]))] = pairs.get((p[3], int(p[4])), 0) + 1
    if len(pairs) != 3 or sorted(n for (_, n) in pairs) != [1106, 1107, 1108] or sum(pairs.values()) != 6000:
        fail("COMPUTATION: golden/workbench_13/manifest.txt does not have the three audio-hash values of 1106/1107/1108 samples over 6000 fields: %s" % pairs)
    for (h, n) in pairs:
        if "%016x" % fnv_zero(n) != h:
            fail("COMPUTATION: workbench_13's audio hash %s (%d samples) is not FNV-1a-64 over %d all-zero samples" % (h, n, n))
    rr = "\n".join(lines_of(os.path.join(ROOT, REL, "docs/gate0_scratch/x4_workbench_control_rerun.txt")))
    if "workbench_13: audio hash differs from golden in 0 of 6000 fields (control)" not in rr or "golden audio silent in every field: YES" not in rr:
        fail("COMPUTATION: x4_workbench_control_rerun.txt does not record 0 of 6000 and a silent golden")
    if "barrier_chain=4a1b0497da8984ee n=1872000" not in rr:
        fail("COMPUTATION: x4_workbench_control_rerun.txt does not name the blind build's barrier chain")
    s = os.path.join(ROOT, REL, "docs/gate0_scratch")
    host = {}
    for ln in lines_of(os.path.join(s, "x2_results.txt")):
        m = re.match(r"(\w+): host total samples=(\d+) stamped_stream_hash=([0-9a-f]{16})", ln)
        if m:
            host[m.group(1)] = (int(m.group(2)), m.group(3))
    ex = {}
    for ln in lines_of(os.path.join(s, "x2_exact_total_results.txt")):
        m = re.match(r"\s+(\w+)\s*: R0527-X2-EXACT samples=(\d+)\s+stamped_stream_hash=([0-9a-f]{16})", ln)
        if m:
            ex[m.group(1)] = (int(m.group(2)), m.group(3))
    if sorted(host) != sorted(ex) or len(host) != 3 or any(host[k] != ex[k] for k in host):
        fail("COMPUTATION: x2_exact_total_results.txt does not equal x2_results.txt's host totals and hashes: host %s exact %s" % (host, ex))
    hp = "\n".join(lines_of(os.path.join(s, "x6_head_poison_control.txt")))
    if "ERROR machine line failed at field 0" not in hp:
        fail("COMPUTATION: x6_head_poison_control.txt lacks the control's line")
    p64 = "\n".join(lines_of(os.path.join(s, "x2_pool64_state_of_the_art.txt")))
    if "ERROR machine line failed at field 66" not in p64:
        fail("COMPUTATION: x2_pool64_state_of_the_art.txt lacks 'failed at field 66'")
    r26 = lines_of(os.path.join(ROOT, "logs/r0526_gate0_measurements.log"))
    if "state_of_the_art : records=3993601 max_lines_closed_in_one_step=229" not in norm(r26[4]).replace("  ", " "):
        fail("COMPUTATION: logs/r0526_gate0_measurements.log:5 does not carry max_lines_closed_in_one_step=229 for state_of_the_art")
    # the deferred Workbench run's excess is more lines, not more samples per line
    d = "\n".join(lines_of(os.path.join(ROOT, "logs/r0527_x2b_def_workbench_13.log")))
    h = "\n".join(lines_of(os.path.join(ROOT, "logs/r0527_x2b_host_workbench_13.log")))
    sd = int(re.search(r"R0527-X2 samples=(\d+)", d).group(1)); cd = int(re.search(r"closes=(\d+)", d).group(1))
    sh_ = int(re.search(r"R0527-X2 samples=(\d+)", h).group(1)); ch = int(re.search(r"closes=(\d+)", h).group(1))
    if (sd, cd, sh_, ch) != (7452012, 2101009, 6639750, 1872001) or abs(sd / cd - sh_ / ch) > 1e-5 or abs(sd / sh_ - cd / ch) > 1e-6:
        fail("COMPUTATION: the deferred/host totals and closes of workbench_13 are not as the amendment states: %s" % ((sd, cd, sh_, ch),))
    # the mutant table: rows P01..P32, as the text counts
    spec = "\n".join(lines_of(os.path.join(ROOT, DOCS[1])))
    rows = re.findall(r"^\| (P\d\d) \|", spec, flags=re.M)
    if rows != ["P%02d" % i for i in range(1, 33)]:
        fail("COMPUTATION: the mutant table of the specification is not P01..P32: %s" % rows)
    # R15 (a): the unit's call surface outside am_paula.c is closed-world: every am_pa_*( / am_paula_*( token is a listed row
    fam = []
    for f in sh("git ls-files src tools | grep -E '\\.c$' | grep -v '^src/machine/am_paula.c$'").split():
        for i, code in enumerate(code_lines(f), 1):
            for m in re.finditer(r"\b(am_pa(?:ula)?_\w+)\s*\(", code):
                fam.append((m.group(1), enclosing_function(f, i), f.split("/")[-1]))
    want_fam = [("am_pa_record_append", "enter_one_cck", "am_bus.c"), ("am_pa_record_append", "bus_pa_append_reset", "am_bus.c"),
                ("am_pa_record_close", "bus_rec_close", "am_bus.c"), ("am_paula_init", "am_machine_init_with_profile", "am_machine.c"),
                ("am_paula_process", "bus_pa_through", "am_bus.c"), ("am_paula_ring_free", "bus_pa_through", "am_bus.c"),
                ("am_paula_sample_at", "am_bus_deliver_samples", "am_bus.c")]
    if sorted(fam) != sorted(want_fam):
        fail("COMPUTATION: the call surface of the Paula unit outside am_paula.c is not the specification's closed-world table: %s" % sorted(fam))


def must_quote():
    for doc, s in MUST_QUOTE:
        text = "\n".join(lines_of(os.path.join(ROOT, doc)))
        if norm(s) not in norm(text):
            fail("MUST_QUOTE: %s no longer contains the passage added at revision 2: %s" % (doc, s[:100]))


def main():
    want_table = "--table" in sys.argv
    tot_q = tot_c = 0
    for d in DOCS:
        q, c = check_doc(d)
        tot_q += q
        tot_c += c
        print(f"{d}: {q} quotations, {c} file:line citations checked")
    sw = sweep(want_table)
    computation()
    must_quote()
    print("sweep: %d read-set hits, %d accessor calls, %d record-member hits, %d protocol callers recomputed" % sw)
    if fails:
        print("\nFAILURES (%d):" % len(fails))
        for f in fails:
            print("  - " + f)
        sys.exit(1)
    print("computation: golden/workbench_13's three audio hashes are FNV-1a-64 over zero samples; re-run control 0 of 6000; X2 exact-total hashes equal the host's; closed-world call surface; 32 mutant rows; %d required quotations present" % len(MUST_QUOTE))
    print("OK: %d quotations and %d citations found where the documents say; the sweeps equal the amendment's lists" % (tot_q, tot_c))


if __name__ == "__main__":
    main()
