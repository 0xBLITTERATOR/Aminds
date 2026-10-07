#!/usr/bin/env python3
"""R0531 Gate 1 (revision 2, 2026-10-08) - the citation, sweep and computation check for docs/adr_0061_a2.md and specs/lost_sector.md.
Revision 2 adds, for the blind Gate 2 attempt 1 (C1-C7): the board-log session facts, the predicate-independent census logs, the
two-run determinism logs, the board sitting's scratch diskette (rebuilt and compared by sha256), the Manifest/Roadmap/AHRM/RKRM quotations,
and removes revision 1's check that could not fail (an always-true condition).

Manifest 6.4 (No Fabricated Knowledge): a citation to a document that does not carry the claim is a blocking defect
(R0526's, R0527's and R0528's blind Gate 2 attempts failed on exactly that). This script makes the mechanical classes
findable by anyone, repeatedly (the pattern of R0527's and R0528's check_citations.py, shortened to what these two
documents use):

  1. QUOTES      every double-quoted passage of 25 or more characters in the two documents must be followed, within
                 220 characters and before the next double quote, by a back-ticked `file:L` / `file:L-M` citation, and the
                 passage must occur CHARACTER FOR CHARACTER (runs of whitespace collapsed; in C sources and shell scripts the
                 comment leader at a line start is dropped) in the lines the citation names. An elision inside a quote fails.
  2. LINES       every back-ticked `file:L`, `file:L-M` or `file:L, M` must name a file that resolves and lines that exist; a
                 bare back-ticked `:L-M` inherits the last file named before it in the same paragraph.
  3. CLAIMS      the load-bearing cited lines must carry the words the documents rely on (a table below).
  4. SWEEPS      completeness claims recomputed from the tree: the writers of wspan_len, the callers of span_inside_run, the
                 two trees' function text, the commit that introduced the clause, the patches' application, R0530's patch's files,
                 every logged write run being 6,815 words.
  5. COMPUTATION the truth table of the specification and the mutants' kill claims are recomputed from the formulas; the
                 logs and gate1_evidence files carry the numbers the documents state (the Gate 0 sweep, the thirty makedirs,
                 the board counters, the fixed sweep, the goldens, the no-write runs, the reproduction phases, the card walks).
  6. RATIFICATION every occurrence of 'ratif...' in the documents is either a listed claim (whose cited text must carry the
                 words) or a listed self-referential use; any other occurrence FAILS; forbidden overstatements must not appear.
  7. REGISTER    every row of a Register table has a non-empty owner and a non-empty trigger.

Every tree citation is read from commit BASE (default e8325fe2, HEAD when the documents were written) through `git show`, so
the check stays valid after Gate 3 edits the files; the documents themselves, logs/ (untracked) and the release's files are
read from the working tree. Files outside the repository (the ADFs under ~/Amiga_Floppy) are used when present, and a
check that needs them says SKIP when they are not.

Usage:  python3 releases/R0531_Lost_Sector/docs/check_citations.py        (from anywhere inside the repository)
Exit 0 iff every check passes.
"""
import glob
import sys
sys.dont_write_bytecode = True
import hashlib
import os
import re
import subprocess
import sys
import tempfile

ROOT = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True).strip()
BASE = os.environ.get("R0531_BASE", "e8325fe2")
NAMED = "8aa205e5"
REL = "releases/R0531_Lost_Sector"
ADR = f"{REL}/docs/adr_0061_a2.md"
SPEC = f"{REL}/specs/lost_sector.md"
RDOC = f"{REL}/R0531_Lost_Sector.md"
DOCS = [ADR, SPEC]
FLOPPY = os.path.expanduser("~/Amiga_Floppy")

fails = []
notes = []
nchecks = 0


def ok(cond, msg):
    global nchecks
    nchecks += 1
    if not cond:
        fails.append(msg)
    return cond


def sh(cmd, **kw):
    return subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True,
                          env=dict(os.environ, LC_ALL="C"), **kw)


_gitcache = {}


def git_show(path):
    if path not in _gitcache:
        r = subprocess.run(["git", "show", f"{BASE}:{path}"], cwd=ROOT, capture_output=True)
        _gitcache[path] = r.stdout.decode("utf-8", "replace") if r.returncode == 0 else None
    return _gitcache[path]


_tree = None
_names = None


def resolve(ref):
    """a file reference -> (kind, key): ('git', path) | ('wt', abspath) | None"""
    global _tree, _names
    ref = ref.lstrip("…")
    if _tree is None:
        _tree = sh(f"git ls-tree -r --name-only {BASE}").stdout.split("\n")
        _names = {}
        for f in _tree:
            _names.setdefault(os.path.basename(f), []).append(f)
    if ref in _tree:
        return ("git", ref)
    wt = os.path.join(ROOT, ref)
    if os.path.exists(wt):
        return ("wt", wt)
    rel = os.path.join(ROOT, REL, ref)
    if os.path.exists(rel):
        return ("wt", rel)
    if "/" not in ref and ref.startswith(("0023", "0061")):
        pass
    c = _names.get(os.path.basename(ref), [])
    if len(c) == 1 and ("/" not in ref or c[0].endswith(ref)):
        return ("git", c[0])
    # a ref spelled with a leading ellipsis and a tail path
    c = [f for f in _tree if f.endswith("/" + ref)]
    if len(c) == 1:
        return ("git", c[0])
    return None


def lines_of(res):
    kind, key = res
    if kind == "git":
        t = git_show(key)
        return None if t is None else t.split("\n")
    with open(key, "r", encoding="utf-8", errors="replace") as f:
        return f.read().split("\n")


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def clean_leader(line):
    # C comment leaders, shell/py comment leaders at a line start
    return re.sub(r"^\s*(/\*+|\*+/?|//+|#+)\s?", "", line)


def read_doc(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


# ---------------------------------------------------------------------------------------------------------------------
REF_RE = re.compile(r"`((?:[\w.…/\-]+)?):(\d+)(?:-(\d+))?((?:, ?\d+)*)`")


def refs_in(text):
    """yield (start, end, file, [(a, b), ...]) for every back-ticked citation, resolving bare ':L' to the last file"""
    out = []
    last = None
    para_start = 0
    for m in REF_RE.finditer(text):
        # a blank line between the last file named and this one resets the inheritance
        if last is not None and "\n\n" in text[para_start:m.start()]:
            last = None
        f = m.group(1)
        if f:
            last = f
        else:
            f = last
        spans = [(int(m.group(2)), int(m.group(3) or m.group(2)))]
        for x in re.findall(r"\d+", m.group(4) or ""):
            spans.append((int(x), int(x)))
        out.append((m.start(), m.end(), f, spans))
        para_start = m.end()
    return out


def check_quotes_and_lines(path):
    text = read_doc(path)
    refs = refs_in(text)
    nq = nl = 0
    # LINES
    for (s, e, f, spans) in refs:
        if not ok(f is not None, f"{path}: a bare line citation with no file before it: {text[s:e]}"):
            continue
        res = resolve(f)
        if not ok(res is not None, f"{path}: citation names a file that does not resolve: {f}"):
            continue
        ls = lines_of(res)
        if ls is None:
            ok(False, f"{path}: cannot read {f} at {BASE}")
            continue
        for (a, b) in spans:
            nl += 1
            ok(1 <= a <= b <= len(ls), f"{path}: {f}:{a}-{b} is outside the file ({len(ls)} lines)")
    # QUOTES: pair the double quotes of each line in order (1st with 2nd, 3rd with 4th)
    quotes = []
    off = 0
    for ln in text.split("\n"):
        pos = [i for i, c in enumerate(ln) if c == '"']
        for k in range(0, len(pos) - 1, 2):
            if pos[k + 1] - pos[k] - 1 >= 25:
                quotes.append((off + pos[k], off + pos[k + 1], ln[pos[k] + 1:pos[k + 1]]))
        off += len(ln) + 1
    for (qs, qe, q) in quotes:
        # the citation that follows: before the next double quote and within 220 characters
        tail = text[qe + 1:qe + 1 + 220]
        stop = tail.find('"')
        window = tail if stop < 0 else tail[:stop]
        cm = None
        for (s, e, f, spans) in refs:
            if qe + 1 <= s <= qe + 1 + len(window) and f is not None:
                cm = (f, spans)
                break
        if not ok(cm is not None, f"{path}: a quotation with no citation after it: \"{q[:70]}\""):
            continue
        nq += 1
        f, spans = cm
        res = resolve(f)
        if res is None:
            continue
        ls = lines_of(res) or []
        want = norm(q)
        if "..." in q or "…" in q:
            ok(False, f"{path}: an elision inside a quotation: \"{q[:70]}\"")
            continue
        found = False
        for (a, b) in spans:
            seg = ls[a - 1:b]
            for variant in (seg, [clean_leader(x) for x in seg]):
                if want in norm(" ".join(variant)):
                    found = True
        if not found:
            where = [i + 1 for i, l in enumerate(ls) if want[:30] in norm(l)]
            ok(False, f"{path}: the quotation \"{q[:70]}\" is not in {f}:{spans} (its start occurs at {where[:3]})")
    return nq, nl


# ---------------------------------------------------------------------------------------------------------------------
CLAIMS = [
    # (file, first, last, regex that must occur in the lines, why)
    ("src/machine/am_drive.c", 306, 306, r"wspan_first", "the linear offset is measured from wspan_first"),
    ("src/machine/am_drive.c", 309, 311, r"offset \+ count\) > \(uint32_t\)drive->wspan_len", "the first clause"),
    ("src/machine/am_drive.c", 312, 315, r"seam", "the second clause"),
    ("src/machine/am_drive.c", 544, 545, r"wspan_len < drive->trk_len", "the saturation of wspan_len"),
    ("src/machine/am_drive.c", 438, 438, r"wspan_len == 0u", "decode_run returns for an empty run"),
    ("src/machine/am_drive.c", 451, 452, r"span_inside_run", "the only call"),
    ("src/machine/am_drive.c", 154, 156, r"first-ever-write", "the drive's numbering of the sectors-until-end byte"),
    ("src/machine/am_drive.c", 294, 295, r"saturated", "the header comment says a saturated run covers the track"),
    ("src/machine/am_machine.c", 1246, 1246, r"wspan_first.*wspan_len.*wspan_last", "the drive state folded into the hash"),
    ("tests/machine/test_disk_drive.c", 195, 195, r"wspan_len = m->drive\.trk_len", "hand-injected saturated run"),
    ("tests/machine/test_disk_drive.c", 488, 488, r"wspan_len = m->drive\.trk_len", "hand-injected saturated run"),
    ("tests/machine/test_disk_drive.c", 1205, 1205, r"AM_DRIVE_TRACK_WORDS_PAL \+ 600u", "the seam test's length"),
    ("tests/machine/test_disk_drive.c", 1216, 1222, r"SATURATES.*seam sits exactly", "the seam test's assertions"),
    ("tests/check_reference_frozen.sh", 42, 42, r"for p in \$patches", "the guard loops over every patch"),
    ("tests/check_reference_frozen.sh", 62, 62, r"for p in \$patches", "the guard applies every patch"),
    ("docs/adr/0061-drive-and-medium.md", 17, 18, r"H-DM1's second clause is falsified", "the ADR's own annotation"),
    ("docs/adr/0061-drive-and-medium.md", 87, 87, r"\*\*H-DM1\*\*", "H-DM1's row"),
    ("docs/adr/0061-drive-and-medium.md", 808, 808, r"H-DM1 \| hypothesis", "H-DM1's Register row"),
    ("docs/adr/0061-drive-and-medium.md", 827, 827, r"saturated run's seam", "the seam's Register row"),
    ("docs/adr/0061-drive-and-medium.md", 564, 570, r"wholly inside the closed", "D5.3's Scope bullet"),
    ("docs/adr/0061-drive-and-medium.md", 528, 531, r"saturates at the track length", "D5.1's saturation"),
    ("docs/adr/0061-drive-and-medium.md", 925, 925, r"Amendment A1 \(R0467\)", "the only existing amendment of the ADR is A1"),
    ("releases/R0462_Drive_And_Medium/docs/sources/rkrm_devices_disk_format_and_trackdisk.txt", 105, 107, r"sector0.*sector offset values.*11", "the first-ever write layout and offset values"),
    ("Aminds_Development_Manifest_v2.1.md", 2736, 2736, r"a validated machine behavior changes", "28.3's creation criterion"),
    ("docs/adr/0023-interrupt-backbone.md", 487, 487, r"A1\.D5", "the precedent's decision"),
    # revision 2
    ("docs/adr/0061-drive-and-medium.md", 20, 21, r"eight times at Gate 4 with no\s+bad sector", "Amends 5: the annotation that could not see a refusal"),
    ("docs/adr/0061-drive-and-medium.md", 585, 585, r"quiet = 1 therefore means every decodable guest write is in", "Amends 6: the writes-quiet gloss"),
    ("docs/adr/0061-drive-and-medium.md", 702, 703, r"C-DM8's\s+counter at 0", "Amends 7: the D7.3 claim"),
    ("src/machine/am_drive.c", 477, 485, r"decode_run\(drive\)", "end_run decodes (the cycle-level place of the rule)"),
    ("src/machine/am_machine.c", 961, 970, r"line_drive_tap.*0xD5u", "the per-line stream hash folds every applied sector"),
    ("src/machine/am_machine.c", 1247, 1247, r"LH\(d->bad_sectors\)", "bad_sectors is hashed"),
    ("Aminds_Development_Manifest_v2.1.md", 436, 436, r"never edited except through a Reference-correcting release under v1\.3's own cycle-level rules \(§28\.5, §31\.4\)", "2.3.2"),
    ("Aminds_Development_Manifest_v2.1.md", 2771, 2771, r"for a release correcting the Frozen Reference, v1\.3's cycle-level requirements", "28.5"),
    ("Aminds_Development_Manifest_v2.1.md", 3092, 3092, r"for a release correcting the Frozen Reference, v1\.3's cycle-level requirements", "31.4"),
    ("Aminds_Strategic_Roadmap_v2.1.md", 278, 278, r"The Reference changes thereafter only through a release correcting a behaviour proved wrong against ground truth\.", "the Roadmap's sentence"),
    ("releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt", 556, 557, r"causes a selected drive to start writing data \(provided\s+by DKWDB-\) onto the disk", "DKWEB-, the positive sentence"),
    ("releases/R0462_Drive_And_Medium/docs/sources/rkrm_devices_disk_format_and_trackdisk.txt", 110, 116, r"sample read.*<junk>\|sector9\|sector10\|<gap>.*result of track re-aligning:.*<GAP>\|sector9\|sector10\|sector0", "RKRM node015B's sample read"),
]


def check_claims():
    for (f, a, b, rx, why) in CLAIMS:
        res = resolve(f)
        if not ok(res is not None, f"CLAIMS: {f} does not resolve"):
            continue
        seg = " ".join((lines_of(res) or [])[a - 1:b])
        ok(re.search(rx, seg) is not None, f"CLAIMS: {f}:{a}-{b} does not carry '{rx}' ({why})")
    # the existing amendments of ADR-0061: exactly one numbered amendment, A1 (so this one is A2)
    t = git_show("docs/adr/0061-drive-and-medium.md")
    heads = re.findall(r"^## Amendment (A\d+)", t, re.M)
    ok(heads == ["A1"], f"ADR-0061 has numbered amendments {heads}, expected ['A1'] (this one is A2)")
    # the Gate 0 imprecision this document corrects must really be in the Gate 0 record
    g0 = read_doc(f"{REL}/docs/gate0_research.md")
    ok("phases 2016, 2880 and 3456 lose **track 144 sector 0" in norm(g0).lower().replace("**", "**") or
       "Phases 2016, 2880 and 3456 lose **track 144 sector 0" in norm(g0), "Gate 0 S4 no longer says what the ADR says it says")
    # revision 2: the Gate 0 record carries its corrections in place, marked (C1, C2)
    gn = norm(g0)
    ok("[CORRECTED 2026-10-08, A2 revision 2, condition C1" in gn and "an uncaptured later reboot wrote the card file again" in gn
       and "wt_failures` = 0" in gn, "Gate 0 S1 does not carry the marked C1 correction")
    ok("**the allocation does not**" in gn and "phase 3456 loses 1584 and 1585" in gn, "Gate 0 S4 does not carry the marked C2 / phase-3456 correction")
    ok("[Corrected, revision 2 (C1):" in gn, "Gate 0 S6 does not carry the marked C1 correction")


# ---------------------------------------------------------------------------------------------------------------------
def span_model(L, first, wlen, last, start, count=542, variant="new"):
    off = (start + L - first) % L
    if variant == "old":
        c1 = off + count > wlen
    elif variant == "new":
        c1 = wlen < L and off + count > wlen
    elif variant == "ML1":
        c1 = wlen <= L and off + count > wlen
    elif variant == "ML2":
        c1 = wlen + 1 < L and off + count > wlen
    elif variant == "ML3":
        c1 = False
    elif variant == "ML5":
        c1 = wlen < 6334 and off + count > wlen
    else:
        c1 = wlen < L and off + count > wlen
    if c1:
        return 0
    if variant != "ML4":
        seam = (last + L - start) % L
        k = 0 if variant == "ML8" else 1
        if seam + k < count:
            return 0
    return 1


def check_truth_table():
    spec = read_doc(SPEC)
    rows = {}
    for m in re.finditer(r"^\| (P\d+) \| (.*?) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| ([01]) \| ([01]) \|$", spec, re.M):
        pid, _, L, first, wlen, last, start, o, n = m.groups()
        rows[pid] = tuple(map(int, (L, first, wlen, last, start)))
        a = span_model(int(L), int(first), int(wlen), int(last), int(start), variant="old")
        b = span_model(int(L), int(first), int(wlen), int(last), int(start), variant="new")
        ok(a == int(o) and b == int(n), f"truth table {pid}: the document says old={o} new={n}, the formulas give old={a} new={b}")
    ok(len(rows) == 13, f"truth table: {len(rows)} rows parsed, expected 13")
    # every row's consistency: first/wlen/last agree with some stream (wlen = min(N, L); last = first + N - 1 mod L) - checked for the saturated ones
    for pid, (L, first, wlen, last, start) in rows.items():
        ok(wlen <= L, f"truth table {pid}: wlen > len")
    # the mutants' kill claims in section 4: each named P-id must differ from `new`, and ML0 equals new everywhere
    mut = {}
    for m in re.finditer(r"^\| (ML\d) \| (.*?) \| (.*?) \|$", spec, re.M):
        mut[m.group(1)] = (m.group(2), m.group(3))
    for mid in ("ML1", "ML2", "ML3", "ML4", "ML5", "ML8"):
        if not ok(mid in mut, f"mutants: {mid} missing"):
            continue
        ids = re.findall(r"\bP\d+\b", mut[mid][1])
        ok(len(ids) > 0, f"mutants: {mid} names no P-id")
        for pid in ids:
            L, first, wlen, last, start = rows[pid]
            a = span_model(L, first, wlen, last, start, variant="new")
            b = span_model(L, first, wlen, last, start, variant=mid)
            ok(a != b, f"mutant {mid} is NOT killed by {pid} (same result {a}) - the document claims it is")
    # a mutant is killed by the table at all?
    for mid in ("ML1", "ML2", "ML3", "ML4", "ML5", "ML8"):
        killed = [p for p, (L, f, w, l, s) in rows.items() if span_model(L, f, w, l, s, variant="new") != span_model(L, f, w, l, s, variant=mid)]
        ok(len(killed) > 0, f"mutant {mid} survives the whole truth table")
    # the claim 'the second clause is vacuous for an unsaturated run that starts inside' is not made; the claim that the fix is a no-op
    # for every unsaturated row:
    for pid, (L, f, w, l, s) in rows.items():
        if w < L:
            ok(span_model(L, f, w, l, s, variant="old") == span_model(L, f, w, l, s, variant="new"), f"{pid}: unsaturated but old != new")
    # exhaustive claim: over a grid, new differs from old ONLY for a saturated run, and then only for a span that crosses offset L-1 -> 0
    # without containing the seam edge (ADR Context 3). Recomputed by brute force over L = 6334 and a few N.
    L = 6334
    for N in (6334, 6335, 6500, 6815, 12668, 13000):
        first = 1000
        wlen = min(N, L)
        last = (first + N - 1) % L
        diff = []
        for start in range(L):
            o = span_model(L, first, wlen, last, start, variant="old")
            n = span_model(L, first, wlen, last, start, variant="new")
            if o != n:
                diff.append(start)
                off = (start + L - first) % L
                ok(n == 1 and o == 0 and wlen == L and off + 542 > L, f"brute force N={N}: unexpected difference at start {start}")
        # every span in `diff` must be contiguous in stream order: the ring position p holds stream index
        # p_off + L*floor((N-1-p_off)/L) (the newest word at that position)
        def idx(p):
            po = (p + L - first) % L
            return po + L * ((N - 1 - po) // L)
        for start in diff:
            seq = [idx((start + k) % L) for k in range(542)]
            ok(all(seq[k + 1] == seq[k] + 1 for k in range(541)), f"brute force N={N}: the span at {start} newly accepted is NOT contiguous in stream order")
        # and any span accepted by 'new' is contiguous in stream order (the claim 'accepting it is correct')
        for start in range(0, L, 7):
            if span_model(L, first, wlen, last, start, variant="new"):
                seq = [idx((start + k) % L) for k in range(542)]
                ok(all(seq[k + 1] == seq[k] + 1 for k in range(541)), f"brute force N={N}: an accepted span at {start} is not contiguous in stream order")


# ---------------------------------------------------------------------------------------------------------------------
def read_text(path):
    with open(os.path.join(ROOT, path), encoding="utf-8", errors="replace") as f:
        return f.read()


def end_line(path):
    t = read_text(path)
    m = [l for l in t.split("\n") if l.startswith("END ")]
    return m[-1] if m else ""


def num(line, key):
    m = re.search(rf"\b{key}=(\d+)", line)
    return int(m.group(1)) if m else None


def check_logs():
    E = f"{REL}/docs/gate1_evidence"
    # the 22-phase sweep, unfixed (Gate 0): phase 0 is r0531_new_min2.log, the others r0531_sweep_new_w<phase>.log
    phases = list(range(0, 6049, 288))
    ok(len(phases) == 22, "22 phases")
    runs = losses = sessions = pairs = root = other = 0
    for p in phases:
        f = "logs/r0531_new_min2.log" if p == 0 else f"logs/r0531_sweep_new_w{p}.log"
        if not ok(os.path.exists(os.path.join(ROOT, f)), f"missing {f}"):
            continue
        t = read_text(f)
        e = end_line(f)
        r = num(e, "runs")
        l = num(e, "LOSSES")
        runs += r
        losses += l
        sessions += 1 if l > 0 else 0
        pairs += 1 if l == 2 else 0
        for ln in t.split("\n"):
            if "<<< LOSS" in ln:
                m = re.search(r"sec=\s*(\d+).*trk=\s*(\d+)", ln)
                if m and m.group(1) == "0" and m.group(2) == "80":
                    root += 1
                else:
                    other += 1
    ok((runs, losses, sessions, pairs, root, other) == (154, 18, 14, 4, 9, 9),
       f"Gate 0 sweep census differs from 154/18/14/4 (root 9, others 9): {(runs, losses, sessions, pairs, root, other)}")
    # every run in every logged r0531 log is 6,815 words
    allN = set()
    for f in glob.glob(os.path.join(ROOT, "logs/r0531_*.log")):
        for ln in open(f, encoding="utf-8", errors="replace"):
            if ln.startswith("RUN "):
                m = re.search(r"\bN=(\d+)", ln)
                if m:
                    allN.add(int(m.group(1)))
    ok(allN == {6815}, f"the logged write runs are not all 6,815 words: {sorted(allN)[:10]}")
    # the seven runs of the two-makedir session on both machines, each refusing one valid sector whose content was unchanged (phase 0)
    for f in ("logs/r0531_new_min2.log", "logs/r0531_ref_min2.log"):
        t = read_text(f)
        ok(t.count("REFUSED-VALID") == 7 and t.count("\nRUN ") + (1 if t.startswith("RUN ") else 0) == 7 and num(end_line(f), "runs") == 7,
           f"{f}: not seven runs with seven refused valid sectors")
        ok(t.count("off= 6272") == 7, f"{f}: the refused sector is not at stream offset 6272 in every run")
    ok(read_text("logs/r0531_new_min2.log").split("END")[0] == read_text("logs/r0531_ref_min2.log").split("END")[0],
       "the two machines' phase-0 run logs differ")
    # the thirty makedirs, unfixed and fixed
    e = end_line("logs/r0531_new_min30_6500.log")
    t = read_text("logs/r0531_new_min30_6500.log")
    nlos = t.count("<<< LOSS")
    rootl = sum(1 for ln in t.split("\n") if "<<< LOSS" in ln and re.search(r"sec=\s*0.*trk=\s*80", ln))
    ok((num(e, "runs"), nlos, rootl, num(e, "gen")) == (71, 11, 4, 60), f"thirty makedirs, unfixed: {(num(e, 'runs'), nlos, rootl, num(e, 'gen'))} != (71, 11, 4, 60)")
    for f in ("logs/r0531_fix_new_min30_6500.log", "logs/r0531_fix_ref_min30_6500.log"):
        e = end_line(f)
        ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (71, 0, 71), f"{f}: {(num(e, 'runs'), num(e, 'LOSSES'), num(e, 'gen'))} != (71, 0, 71)")
    # phases 2016 and 2880 lose exactly track 144 sector 0; 3456 loses sectors 0 and 1 of track 144
    for p, want in ((2016, [(144, 0)]), (2880, [(144, 0)]), (3456, [(144, 0), (144, 1)])):
        t = read_text(f"logs/r0531_sweep_new_w{p}.log")
        got = []
        for ln in t.split("\n"):
            if "<<< LOSS" in ln:
                m = re.search(r"sec=\s*(\d+).*trk=\s*(\d+)", ln)
                got.append((int(m.group(2)), int(m.group(1))))
        ok(got == want, f"phase {p}: lost sectors {got}, the document says {want}")
    # the board's counters
    bl = open(os.path.join(ROOT, "logs/r0528_P1.log"), "rb").read().decode("latin1").split("\n")
    for i in (99, 100, 101):
        ln = bl[i]
        ok("gen=10" in ln and "wt_commits=9" in ln and "wt_sectors=10" in ln and "wt_failures=0" in ln, f"logs/r0528_P1.log:{i + 1} does not carry gen=10 wt_commits=9 wt_sectors=10 wt_failures=0")
    ok(re.search(r"t=135s", bl[99]) and re.search(r"t=145s", bl[101]), "the board log lines 100-102 are not t=135s..145s")
    ok("gen=10" not in "\n".join(bl[:99]), "gen=10 occurs before line 100 of the board log")

    # gate1_evidence: the fixed sweep
    t = read_text(f"{E}/sweep_fixed.txt").strip().split("\n")
    ok(len(t) == 22, "sweep_fixed.txt has not 22 lines")
    for ln in t:
        ok("new_fix: runs=7 LOSSES=0 gen=8 bad_sectors=0" in ln and "ref_fix: runs=7 LOSSES=0 gen=8 bad_sectors=0" in ln
           and "identical" in ln and "dirs=25 errors=0" in ln, f"sweep_fixed.txt line does not say what the ADR says: {ln[:90]}")
    ok([int(re.match(r"phase (\d+)", l).group(1)) for l in t] == phases, "sweep_fixed.txt phases differ from the 22")
    # no-write runs
    for k, n in (("soa", 12800), ("cap", 12000), ("wb", 6000)):
        e = end_line(f"{E}/nowrite_{k}.log")
        ok(num(e, "f") == n and num(e, "runs") == 0 and num(e, "gen") == 0 and num(e, "bad_sectors") == 0 and num(e, "recording") == 0,
           f"nowrite_{k}.log: {e}")
    # goldens
    g = read_text(f"{E}/goldens_corrected.log")
    ok(g.count("[PASS]") == 16 and "[FAIL]" not in g and "T-GOLD/T-BAR: PASS" in g, "goldens_corrected.log: not 16 PASS lines / has a FAIL")
    for s in ("12800 F lines", "12000 F lines", "6000 F lines", "barriers 3993600", "barriers 3744735", "barriers 1872000", "exact 12800", "exact 12000", "exact 6000"):
        ok(s in g, f"goldens_corrected.log lacks '{s}'")
    # reproduction phases
    r = read_text(f"{E}/repro_phases.txt")
    spec = read_text(SPEC)
    exp = {
        2016: "unfixed gen=7 changed_blocks=[880, 885, 1585, 1586] walker_errors=4",
        2880: "unfixed gen=7 changed_blocks=[880, 885, 1585, 1586] walker_errors=4",
        3456: "unfixed gen=6 changed_blocks=[880, 885, 1586]",
    }
    for p, s in exp.items():
        ok(f"phase {p}: {s}" in r, f"repro_phases.txt: phase {p} differs from the specification")
        ok("fixed gen=8 changed_blocks=[880, 885, 1584, 1585, 1586] walker_errors=0 new==ref:True" in r.split(f"phase {p}:")[1].split("\n")[0], f"repro_phases.txt: phase {p} fixed form")
    ok("generation` 7, blocks changed against the original exactly 880, 885, 1585, 1586" in spec and "`generation` 8, blocks changed exactly 880, 885, 1584, 1585, 1586" in spec,
       "the specification's T-REPRO expectations differ from the record")
    # candidates: applied strictly and the function texts compared
    check_patches()


def fn_text(src):
    m = re.search(r"static int span_inside_run\(.*?\n\}\n", src, re.S)
    return m.group(0) if m else None


def check_patches():
    E = os.path.join(ROOT, REL, "docs/gate1_evidence")
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "base")
        os.makedirs(base)
        p = subprocess.run(f"git archive {BASE} src/machine/am_drive.c | tar -x -C {base}", shell=True, cwd=ROOT)
        ok(p.returncode == 0, "cannot extract src/machine/am_drive.c at BASE")
        r1 = subprocess.run(["git", "apply", "--check", os.path.join(E, "candidate_src.patch")], cwd=base, capture_output=True,
                            env=dict(os.environ, GIT_DIR="/nonexistent"))
        ok(r1.returncode == 0, f"candidate_src.patch does not apply strictly to src/machine/am_drive.c at {BASE}: {r1.stderr.decode()[:120]}")
        subprocess.run(["git", "apply", os.path.join(E, "candidate_src.patch")], cwd=base, env=dict(os.environ, GIT_DIR="/nonexistent"))
        fixed_src = open(os.path.join(base, "src/machine/am_drive.c")).read()
        # the Reference: the named commit plus R0530's patch, then the candidate
        ref = os.path.join(tmp, "ref")
        os.makedirs(ref)
        p = subprocess.run(f"git archive {NAMED} src/machine include/aminds | tar -x -C {ref}", shell=True, cwd=ROOT)
        ok(p.returncode == 0, f"cannot extract {NAMED}")
        patch30 = git_show("reference/corrections/R0530_level_latch.patch")
        pf = os.path.join(tmp, "r0530.patch")
        open(pf, "w").write(patch30)
        env = dict(os.environ, GIT_DIR="/nonexistent")
        ok(subprocess.run(["git", "apply", "--check", pf], cwd=ref, capture_output=True, env=env).returncode == 0, "R0530's patch does not apply to the named commit")
        subprocess.run(["git", "apply", pf], cwd=ref, env=env)
        names = subprocess.run(["git", "apply", "--numstat", pf], cwd=ROOT, capture_output=True, text=True).stdout
        files = sorted(l.split("\t")[2] for l in names.strip().split("\n"))
        ok(files == ["include/aminds/am_chipset.h", "src/machine/am_chipset.c"], f"R0530's patch touches {files}, the ADR says the chipset only")
        cp = os.path.join(E, "candidate_reference.patch")
        ok(subprocess.run(["git", "apply", "--check", cp], cwd=ref, capture_output=True, env=env).returncode == 0,
           "candidate_reference.patch does not apply strictly to the named commit plus R0530's patch")
        subprocess.run(["git", "apply", cp], cwd=ref, env=env)
        fixed_ref = open(os.path.join(ref, "src/machine/am_drive.c")).read()
        ok(fn_text(fixed_src) is not None and fn_text(fixed_src) == fn_text(fixed_ref), "the corrected span_inside_run differs between the two trees")
        # the unfixed Reference's drive file equals the tree's reference file and the named commit's
        named_drive = subprocess.run(["git", "show", f"{NAMED}:src/machine/am_drive.c"], cwd=ROOT, capture_output=True, text=True).stdout
        ok(named_drive == git_show("reference/src/machine/am_drive.c"), "reference/src/machine/am_drive.c differs from the named commit's")
        ok(fn_text(git_show("src/machine/am_drive.c")) == fn_text(git_show("reference/src/machine/am_drive.c")), "span_inside_run differs between the two trees at BASE")
        # the corrected function carries exactly the condition the specification prints
        ok("if ((uint32_t)drive->wspan_len < len && (offset + count) > (uint32_t)drive->wspan_len) {" in fixed_src, "the corrected condition is not what the specification prints")
        # the patch is a single hunk in a single file
        for pth in ("candidate_src.patch", "candidate_reference.patch"):
            t = open(os.path.join(E, pth)).read()
            ok(t.count("\n@@ ") == 1 and t.count("\n--- ") + (1 if t.startswith("--- ") else 0) == 1, f"{pth}: not a one-file one-hunk patch")


def check_sweeps():
    # who writes wspan_len, in both trees (tests excluded)
    out = sh(f"git grep -n 'wspan_len *=[^=]\\|wspan_len++' {BASE} -- src reference/src include reference/include").stdout.strip().split("\n")
    lines = sorted(re.sub(r"^[0-9a-f]+:", "", l) for l in out if l)
    want_forms = ["wspan_len = 1u;", "wspan_len++;", "wspan_len = 0u;"]
    files = {l.split(":")[0] for l in lines}
    ok(files == {"src/machine/am_drive.c", "reference/src/machine/am_drive.c"}, f"wspan_len is written outside the two drive sources: {files}")
    for l in lines:
        ok(any(w in l for w in want_forms), f"an unexpected writer of wspan_len: {l[:100]}")
    ok(len(lines) == 8, f"wspan_len writers: {len(lines)} != 8 (four per tree)")
    # the guarded increment keeps wspan_len <= trk_len: the increment line is in an 'else if (wspan_len < trk_len)'
    ok("else if (drive->wspan_len < drive->trk_len)" in (git_show("src/machine/am_drive.c") or ""), "the saturating increment is not guarded as the ADR says")
    # span_inside_run: one definition, one call, per tree
    for f in ("src/machine/am_drive.c", "reference/src/machine/am_drive.c"):
        t = git_show(f)
        ok(len(re.findall(r"\bspan_inside_run\(", t)) == 2, f"{f}: span_inside_run is not one definition and one call")
    g = sh(f"git grep -n 'span_inside_run' {BASE} -- src reference include tests tools").stdout
    ok(set(re.sub(r"^[0-9a-f]+:", "", l).split(":")[0] for l in g.strip().split("\n")) == {"src/machine/am_drive.c", "reference/src/machine/am_drive.c"},
       "span_inside_run occurs outside the two drive sources")
    # the commit that introduced the clause
    lg = sh("git log --format='%h %ad' --date=short -S'(offset + count) > (uint32_t)drive->wspan_len' -- src/machine/am_drive.c").stdout.strip().split("\n")
    ok(lg == ["076e999a 2026-09-16"], f"the clause's introducing commits: {lg}")
    # precedent files exist
    for f in ("tests/machine/test_cpu_dispatch_index.c", "tests/bench/bench_dispatch_cost.c"):
        t = git_show(f) or ""
        ok(re.search(r'#include "[^"]*src/machine/[a-z_]*\.c"', t) is not None, f"{f} does not include a machine source file")
    ok(git_show("releases/R0517_Line_Loop/tests/host/acceptance.sh") is not None, "acceptance.sh is not at releases/R0517_Line_Loop/tests/host")
    ok(git_show("releases/R0530_Workbench_Hang/tests/host/run_goldens.sh") is not None, "run_goldens.sh missing")
    # reference/README procedure and the guard
    ok(git_show("reference/corrections/R0530_level_latch.patch") is not None, "R0530's patch missing")


def check_adf_facts():
    f = lambda n: os.path.join(FLOPPY, n)
    need = ["Wb13_1.adf", "card_wbtest_p1.adf", "card_wbtest_hang.adf", "card_wbtest.adf", "card_wbtest_r0529.adf", "card_swapb_r0529.adf",
            "card_MonkIsla.adf", "MonkIsla_orig.adf"]
    if not all(os.path.exists(f(n)) for n in need):
        notes.append("SKIP: the ADF facts (hashes, changed blocks, card walks) - the diskettes are not under ~/Amiga_Floppy")
        return
    sha = lambda n: hashlib.sha256(open(f(n), "rb").read()).hexdigest()
    for n, pre in (("Wb13_1.adf", "921ccb7e"), ("card_wbtest_p1.adf", "d433aa93"), ("card_wbtest_hang.adf", "cd013e91")):
        ok(sha(n).startswith(pre), f"{n}: sha256 {sha(n)[:8]} != {pre}")
    a = open(f("Wb13_1.adf"), "rb").read()
    b = open(f("card_wbtest_p1.adf"), "rb").read()
    h = open(f("card_wbtest_hang.adf"), "rb").read()
    blk = lambda d, n: d[n * 512:(n + 1) * 512]
    ch = [n for n in range(1760) if blk(a, n) != blk(b, n)]
    ok(ch == [880, 885, 886, 1295, 1298, 1299, 1573, 1585, 1586], f"card_wbtest_p1 changed blocks {ch}")
    ok(blk(a, 1584) == blk(b, 1584), "block 1584 changed on the card copy")
    ok(int.from_bytes(blk(b, 880)[0x18 + 4 * 6:0x18 + 4 * 6 + 4], "big") == 1584, "root hash slot 6 does not point at 1584")
    ok(all(blk(a, n) != blk(h, n) for n in (1584, 1585, 1586)), "the hang card does not have 1584-1586 all changed")
    # the card walks recorded in gate1_evidence
    sys.path.insert(0, os.path.join(ROOT, REL, "docs/gate0_scratch"))
    import importlib
    ofs = importlib.import_module("ofs")

    def nerr(n):
        D = ofs.Disk(f(n))
        used, mu, errs, bmf, pages = ofs.walk(D, lambda s: None)
        return len(errs)
    rec = {}
    for ln in read_text(f"{REL}/docs/gate1_evidence/card_walks.txt").split("\n"):
        m = re.match(r"(card_\w+)\s+([0-9a-f]{8})\s+(\d+)$", ln)
        if m:
            rec[m.group(1)] = (m.group(2), int(m.group(3)))
    ok(len(rec) == 6, "card_walks.txt: not six diskettes")
    for name, (pre, n) in rec.items():
        ok(sha(name + ".adf").startswith(pre), f"card_walks.txt: {name} hash prefix differs")
        got = nerr(name + ".adf")
        ok(got == n, f"card_walks.txt: {name} walker findings {got} != {n}")
    # the MonkIsla claim: exactly two blocks differ from the original and they are header-typed now
    mo = open(f("MonkIsla_orig.adf"), "rb").read()
    mc = open(f("card_MonkIsla.adf"), "rb").read()
    d = [n for n in range(1760) if blk(mo, n) != blk(mc, n)]
    ok(d == [1195, 1196], f"card_MonkIsla differs from the original in {d}")
    ok(all(int.from_bytes(blk(mc, n)[0:4], "big") == 2 for n in d) and all(int.from_bytes(blk(mo, n)[0:4], "big") == 8 for n in d),
       "the MonkIsla blocks are not header-typed now / data-typed before")
    # c/DiskDoctor on Wb13_1
    D = ofs.Disk(f("Wb13_1.adf"))
    seen = []
    ofs.walk(D, lambda s: seen.append(s))
    ok(any(s.startswith("FILE /c/DiskDoctor ") for s in seen), "c/DiskDoctor is not on Wb13_1.adf")
    # the 23 directories + A and B = 25 (the fixed sweep)
    ok(sum(1 for s in seen if s.startswith("DIR ")) == 23, "Wb13_1.adf does not have 23 directories")


# ---------------------------------------------------------------------------------------------------------------------
RATIF_OK = [
    # (substring that must be on the line, why)
    "Ratification is Francesco's",
    "PROPOSED",
    "if ratified",
    "at ratification",
    "if it is ratified",
    "Nothing in it is ratified",
    "ADR-0061 D5.3",  # placeholder to keep the list non-empty
    "Ratify A2",
    "RATIFIED by Francesco <date>",
    "ADR-0061 is core drive architecture",
    "binds only if it is ratified",
    "binds only if",
    "the ratified wording of D5.3",
    "ratified text is not otherwise edited",
    "A2.D3 is ratified",
    "to ratify",
    "overstated ratification",
    "ratified rule",
    "The ratified wording of D5.3",
    "ratified (as the ADR's own practice)",
    "against ratified text",
    "RATIFIED",
    "ready for Francesco's ratification",
]
RATIF_CLAIMS = {
    # claims that something IS ratified, with the file:lines that must carry it
    "`docs/adr/0061-drive-and-medium.md` RATIFIED": ("docs/adr/0061-drive-and-medium.md", 3, 3, r"RATIFIED by Francesco, 2026-09-16"),
    "ADR-0023 Amendment A1 (R0530) ratified": ("docs/adr/0023-interrupt-backbone.md", 25, 25, r"RATIFIED by Francesco 2026-10-06"),
}
FORBIDDEN = [
    "Francesco has decided", "Francesco decided", "Francesco approved", "already ratified", "has been ratified", "was ratified",
    "is ratified by Francesco", "was approved", "he approved", "he has approved", "Opus is required", "Gate 2 passed",
]


def check_ratification():
    for path in DOCS + [RDOC]:
        text = read_doc(path)
        for s in FORBIDDEN:
            ok(s not in text, f"{path}: forbidden overstatement '{s}'")
        for i, ln in enumerate(text.split("\n")):
            if re.search(r"ratif", ln, re.I):
                good = any(w.lower() in ln.lower() for w in RATIF_OK if w != "RATIFIED" and w != "ADR-0061 D5.3")
                # 'RATIFIED' alone is acceptable only inside the documents' references to other ratified artefacts, which must
                # name the artefact and be a listed claim
                if not good and "RATIFIED" in ln:
                    good = any(k in ln for k in ("ADR-0061 (RATIFIED", "ratified by Francesco 2026-09-16",
                                                 "Amendment A1 to ADR-0023", "ADR-0023 Amendment A1", "ADR-0023 A1", "ADR-0023 Amendment A1.D5"))
                if not good and re.search(r"ratif", ln, re.I):
                    # the annotation text proposed for the ADR (marked, with a date placeholder)
                    good = "Amendment A2 (R0531), RATIFIED by Francesco <date>" in ln
                ok(good, f"{path}:{i + 1}: an unlisted use of 'ratif...': {ln.strip()[:110]}")
    # the listed claims: the cited lines carry them
    for k, (f, a, b, rx) in RATIF_CLAIMS.items():
        seg = " ".join((lines_of(resolve(f)) or [])[a - 1:b])
        ok(re.search(rx, seg) is not None, f"ratification claim '{k}': {f}:{a}-{b} does not carry '{rx}'")
    # the ADR says PROPOSED at its status line and is not marked ratified anywhere as a status
    adr = read_doc(ADR)
    ok("**PROPOSED, revision 2.**" in adr, "the ADR's status line is not PROPOSED, revision 2")
    ok("Gate 2 attempt 1 (blind, Opus): **PASS WITH CONDITIONS (C1–C7)**" in adr and "Revision 2, 2026-10-08" in adr.split("\n")[0],
       "the ADR does not say Revision 2 and the Gate 2 attempt 1 verdict")


def check_registers():
    for path in DOCS:
        text = read_doc(path)
        n = 0
        in_reg = False
        for ln in text.split("\n"):
            if re.match(r"^#{1,4} .*Register", ln):
                in_reg = True
                continue
            if in_reg and re.match(r"^#{1,4} ", ln):
                in_reg = False
            if in_reg and ln.startswith("|") and not re.match(r"^\|[- |]+\|$", ln):
                cells = [c.strip() for c in ln.strip().strip("|").split("|")]
                if cells[0] in ("row", "item"):
                    continue
                n += 1
                ok(len(cells) >= 3 and all(cells), f"{path}: a Register row with an empty cell: {ln[:90]}")
                if len(cells) >= 4:
                    ok(len(cells[-2]) > 0 and len(cells[-1]) > 3, f"{path}: a Register row without owner/trigger: {ln[:90]}")
                else:
                    ok(len(cells) == 3 and len(cells[1]) > 0 and len(cells[2]) > 3, f"{path}: a Register row without owner/trigger: {ln[:90]}")
        ok(n >= 5, f"{path}: only {n} Register rows found")


def check_misc():
    adr = read_doc(ADR)
    spec = read_doc(SPEC)
    rd = read_doc(RDOC)
    # the model statement is at the top of each document
    for path, t in ((ADR, adr), (SPEC, spec)):
        ok("**Model in force for this step: Sonnet**" in "\n".join(t.split("\n")[:6]), f"{path}: the model is not stated at the top")
    # the release document: Gates row 1 DONE and the Gate 2 recommendation
    ok(re.search(r"^\| 1 \| \*\*DONE 2026-10-07\*\*", rd, re.M) is not None, "the release document's Gates row 1 is not DONE")
    ok(re.search(r"Gate 2 \(the blind review\) on Opus", rd) is not None, "the release document does not carry the Gate 2 model recommendation")
    # Francesco's questions are put as questions: Q1 is not answered anywhere
    ok("(FRANCESCO'S DECISION" in adr and "not made; asked below" in adr, "A2.D3 does not say the decision is not made")
    # the five questions exist
    for q in ("Q1", "Q2", "Q3", "Q4", "Q5"):
        ok(f"**{q} " in adr or f"**{q} —" in adr, f"the ADR lacks {q}")
    # no ADF content bytes: no long hex runs other than the listed hashes; no 'bytes:' dumps
    for path, t in ((ADR, adr), (SPEC, spec)):
        for m in re.finditer(r"\b[0-9a-f]{32,}\b", t):
            ok(False, f"{path}: a long hex string (a hash must be abbreviated here): {m.group(0)[:20]}")


ADR_MUST = [
    "22 \u00d7 7 = 154 runs, **18 losses (11.7 %); 14 of the 22 sessions lose at least one sector, four of them two**",
    "71 runs, **11 losses**, the root block four times; `generation` 60 against 71",
    "`gen=10`, `wt_commits=9`, `wt_sectors=10`, `wt_failures=0` (`logs/r0528_P1.log:100-102`)",
    "**Nine blocks changed** against the original: 880, 885, 886, 1295, 1298, 1299, 1573, 1585, 1586",
    "`generation` 8 at every phase and 7 runs at every phase",
    "**25 directories and 0 errors at every phase**",
    "*State of the Art* 12,800 fields, *Capricorn One* 12,000, *Workbench 1.3* 6,000",
    "(3,993,600 / 3,744,735 / 1,872,000 barriers)",
    "`921ccb7e\u2026`", "`d433aa93\u2026`", "`cd013e91\u2026`",
    "1.076 revolutions of the 6,334-word PAL track", "stream offset 6,272", "`6,272 + 542 = 6,814 > 6,334`",
    "Phases **2016 and 2880** lose exactly block 1584",
    "Phase 3456 loses 1584 and 1585",
    "`076e999a`, R0462's Gate 3 of 2026-09-16",
    "6,934 words of `$AAAA` (one revolution plus 600;",
    "(C1, the run covers the span)", "(C2, the seam, unchanged)",
    "**The walker signature reproduces exactly; the allocation does not**",
    "**Unfixed code, both trees: 154 runs, 18 losses, 14 of the 22 sessions losing at least one sector, four of them two; thirty makedirs: 71 runs, 11 losses, `generation` 60. Fixed code, both trees: 0 and 0**",
    "an uncaptured later reboot wrote the card's file again",
    "`gen` = `wt_sectors` and `wt_failures` = 0",
    "**Withdrawn:**",
    "sha256 of the medium `310d244e\u2026` both times, of the log `c04b8b53\u2026`",
    "`Aminds_Strategic_Roadmap_v2.1.md:278`",
    "(`Aminds_Development_Manifest_v2.1.md:2771`, `:3092`;",
    "\"Here is a sample read of this track:\"",
    "5. **ADR-0061 lines 17-21", "6. **ADR-0061 line 585", "7. **ADR-0061 lines 702-703",
    "**R-0061-SEAM**",
]
SPEC_MUST = [
    "`generation` 7, blocks changed against the original exactly 880, 885, 1585, 1586",
    "`generation` 8, blocks changed exactly 880, 885, 1584, 1585, 1586, **0 walker findings**, 25 directories",
    "**7 runs, `generation` 8, `bad_sectors` 0, 0 walker findings, 25 directories, the two media byte-identical, at every phase**",
    "154 runs, 18 losses, 14 of 22 sessions losing at least one sector",
    "**0 losses, `generation` 71, 30 new directories",
    "11 losses over 71 runs (the root four times), `generation` 60",
    "(3,993,600 / 3,744,735 / 1,872,000 barriers)",
    "*State of the Art* (12,800 fields), *Capricorn One* (12,000), *Workbench 1.3* (6,000)",
    "`921ccb7e\u2026`",
    "ten makedirs",
    "**578 bytes**", "`a450c571\u2026`", "`0c85ab96\u2026`", "35 directories", "`generation` is **26**",
    "**never calls or replicates `span_inside_run`**",
    "**unfixed code: 154 runs, 18 losses, 14 of 22 sessions losing at least one sector, four of them two; thirty makedirs: 71 runs, 11 losses, `generation` 60; fixed code: 0 and 0",
    "**T-DET",
    "if not exists df0:T10",
]


def check_figures():
    ok(round(100 * 18 / 154, 1) == 11.7, "18/154 is not 11.7 %")
    ok(round(6815 / 6334, 3) == 1.076 and 6815 - 6334 == 481, "6,815 words is not 1.076 revolutions / 481 over")
    ok(6334 + 600 == 6934 and 6272 + 542 == 6814 and 6814 > 6334, "the seam test / last-sector arithmetic")
    ok(830 + 10 * 544 + 2 == 6272, "stream offset of the last sector = 830 + 10*544 + 2")
    adr = norm(read_doc(ADR))
    spec = norm(read_doc(SPEC))
    for s in ADR_MUST:
        ok(norm(s) in adr, f"the ADR no longer carries the verified figure/phrase: {s[:80]}")
    for s in SPEC_MUST:
        ok(norm(s) in spec, f"the specification no longer carries the verified figure/phrase: {s[:80]}")


def census_stats(tree, mach):
    """sum the predicate-independent census (docs/gate2_scratch/census.c) over the 22 phases for one build"""
    runs = losses = sessions = pairs = 0
    gens = set()
    per = {}
    for p in range(0, 6049, 288):
        f = f"logs/r0531_census_{tree}_{mach}_w{p}.log"
        if not ok(os.path.exists(os.path.join(ROOT, f)), f"missing {f}"):
            continue
        e = end_line(f)
        r, l = num(e, "runs"), num(e, "LOSSES")
        runs += r
        losses += l
        sessions += 1 if l > 0 else 0
        pairs += 1 if l == 2 else 0
        gens.add(num(e, "gen"))
        per[p] = l
        ok(num(e, "bad_sectors") == 0, f"{f}: bad_sectors != 0")
    return runs, losses, sessions, pairs, gens, per


def check_rev2():
    """revision 2 (blind Gate 2 attempt 1, C1-C7)"""
    # C1: the board log's sessions: the captured session loads the fresh copy, a second boot loads another file and writes nothing
    bl = open(os.path.join(ROOT, "logs/r0528_P1.log"), "rb").read().decode("latin1").split("\n")
    ok("loaded wbtest.adf" in bl[61] and "sha256=921ccb7e" in bl[61], "logs/r0528_P1.log:62 is not the fresh copy's load (921ccb7e)")
    ok("loaded wbtest.adf" in bl[137] and "sha256=1d62d09e" in bl[137], "logs/r0528_P1.log:138 is not the second boot's load (1d62d09e)")
    gens_after = set(re.findall(r"\bgen=(\d+)", "\n".join(bl[138:])))
    ok(gens_after == {"0"}, f"the second session of the board log is not gen=0 throughout: {gens_after}")
    # the root block (880) changes in runs 1, 3, 5, 7 of the two-makedir session; the board-faithful variant ends at generation 8
    t = read_text("logs/r0531_new_min2.log")
    chg = [re.findall(r"\b(\d+)\b", ln.split("changed:")[1].split("(")[0]) for ln in t.split("\n") if "medium changed:" in ln]
    ok([k for k, c in enumerate(chg, 1) if "880" in c] == [1, 3, 5, 7], "block 880 does not change in exactly runs 1, 3, 5, 7 of the two-makedir session")
    ok(num(end_line("logs/r0531_new_full2.log"), "gen") == 8, "the board-faithful two-makedir variant does not end at generation 8")
    # C3: the predicate-independent census; unfixed reads Gate 0's numbers phase by phase, fixed reads 0, both trees
    g0 = {}
    for p in range(0, 6049, 288):
        f = "logs/r0531_new_min2.log" if p == 0 else f"logs/r0531_sweep_new_w{p}.log"
        g0[p] = num(end_line(f), "LOSSES")
    for mach in ("new", "ref"):
        runs, losses, sessions, pairs, gens, per = census_stats("unf", mach)
        ok((runs, losses, sessions, pairs) == (154, 18, 14, 4), f"census, unfixed {mach}: {(runs, losses, sessions, pairs)} != (154, 18, 14, 4)")
        ok(per == g0, f"census, unfixed {mach}: differs from Gate 0's logs phase by phase")
        ok(gens <= {6, 7, 8}, f"census, unfixed {mach}: generations {gens}")
        runs, losses, sessions, pairs, gens, per = census_stats("fix", mach)
        ok((runs, losses, sessions, pairs, gens) == (154, 0, 0, 0, {8}), f"census, fixed {mach}: {(runs, losses, sessions, pairs, gens)}")
        e = end_line(f"logs/r0531_census_unf_{mach}_min30.log")
        ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (71, 11, 60), f"census, unfixed {mach}, thirty makedirs: {e[:80]}")
        e = end_line(f"logs/r0531_census_fix_{mach}_min30.log")
        ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (71, 0, 71), f"census, fixed {mach}, thirty makedirs: {e[:80]}")
    # the census harness must not use the predicate (C3): no call and no replica
    cs = read_text(f"{REL}/docs/gate2_scratch/census.c")
    code = re.sub(r"/\*.*?\*/", "", cs, flags=re.S)
    ok("span_inside" not in code and "wspan_len" not in code and "wspan_first" not in code.replace("m.drive.wspan_first", ""),
       "census.c uses the inside-test fields or the predicate")
    # C4: the corrected Reference twice on a writing workload
    a = read_text("logs/r0531_census_det_ref_run1.log")
    b = read_text("logs/r0531_census_det_ref_run2.log")
    ok(a == b and num(end_line("logs/r0531_census_det_ref_run1.log"), "runs") == 7 and num(end_line("logs/r0531_census_det_ref_run1.log"), "LOSSES") == 0,
       "the two determinism runs differ, or are not seven runs with 0 losses")
    ok(hashlib.sha256(open(os.path.join(ROOT, "logs/r0531_census_det_ref_run1.log"), "rb").read()).hexdigest().startswith("c04b8b53"), "the determinism log's sha256 is not the one the ADR states")
    # C6: the board sitting's host runs
    e = end_line("logs/r0531_census_board_fix_new.log")
    ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (26, 0, 26), f"board disk, fixed: {e[:80]}")
    e = end_line("logs/r0531_census_board_unf_new.log")
    ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (26, 1, 25), f"board disk, unfixed: {e[:80]}")
    e = end_line("logs/r0531_census_board_fix_reboot.log")
    ok((num(e, "runs"), num(e, "gen"), num(e, "LOSSES")) == (0, 0, 0), f"board disk, reboot of the written diskette: {e[:80]}")
    for w in (1440, 2880, 4320):
        e = end_line(f"logs/r0531_census_board_fix_new_w{w}.log")
        ok((num(e, "runs"), num(e, "LOSSES"), num(e, "gen")) == (26, 0, 26), f"board disk, fixed, phase {w}: {e[:80]}")
    t = read_text("logs/r0531_census_board_fix_new.log")
    ok(re.search(r"RUN 24 f=3883 ", t) is not None and re.search(r"RUN 25 f=5061 ", t) is not None and re.search(r"RUN 26 f=5191 ", t) is not None,
       "the board disk's host run does not have its 24th write at field 3883 and the Workbench's at 5061 and 5191")
    # the scratch diskette: rebuilt from the original and compared with the recorded sha256 (needs the ADF)
    orig = os.path.join(FLOPPY, "Wb13_1.adf")
    rec = {}
    for ln in read_text(f"{REL}/docs/gate2_scratch/board_disk.sha256").split("\n"):
        m = re.match(r"([0-9a-f]{64})  (.*)$", ln)
        if m:
            rec[m.group(2).split(" ")[0]] = m.group(1)
    ok(set(rec) == {"board", "script"}, "board_disk.sha256 does not carry the diskette and the script")
    if os.path.exists(orig):
        with tempfile.TemporaryDirectory() as tmp:
            out = os.path.join(tmp, "b.adf")
            sc = os.path.join(tmp, "s.txt")
            r = subprocess.run([sys.executable, "-B", os.path.join(ROOT, REL, "docs/gate2_scratch/mk_board_disk.py"), orig, out, sc], capture_output=True, text=True)
            ok(r.returncode == 0 and "script 578 bytes (limit 806)" in r.stdout, f"mk_board_disk.py: {r.stdout[:80]} {r.stderr[-120:]}")
            if r.returncode == 0:
                ok(hashlib.sha256(open(out, "rb").read()).hexdigest() == rec.get("board"), "the rebuilt board diskette's sha256 is not the recorded one")
                ok(hashlib.sha256(open(sc, "rb").read()).hexdigest() == rec.get("script"), "the rebuilt script's sha256 is not the recorded one")
                s = open(sc, "rb").read().decode("latin1").lower().split("\n")
                ok(any(x.startswith("loadwb") for x in s) and [x for x in s if x.strip()][-1].startswith("endcli") and len(s) and len(open(sc, "rb").read()) <= 806,
                   "the scratch script lost LoadWB or endcli, or exceeds 806 bytes")
        ok(rec.get("board", "")[:8] == "a450c571" and rec.get("script", "")[:8] == "0c85ab96", "the recorded sha256 are not the ones the documents state")
        ok(hashlib.sha256(open(orig, "rb").read()).hexdigest().startswith("921ccb7e"), "Wb13_1.adf was changed")
    else:
        notes.append("SKIP: the board disk's rebuild (Wb13_1.adf is not under ~/Amiga_Floppy)")
    # C7: the AHRM corpus copy of node01AA carries DKWEB-'s positive sentence (outside the repository: SKIP when absent)
    corpus = "/home/francesco/ahrm_adcd21/txt/node01AA.txt"
    if os.path.exists(corpus):
        ok("This signal causes a selected drive to start writing data (provided by DKWDB-) onto the disk." in norm(open(corpus, encoding="utf-8", errors="replace").read()),
           "the AHRM corpus node01AA does not carry the DKWEB- sentence")
        ok(norm("DKWEB- (Pin #16) This signal causes") in norm(open(corpus, encoding="utf-8", errors="replace").read()), "node01AA: the sentence is not under DKWEB-")
    else:
        notes.append("SKIP: the AHRM corpus node01AA (/home/francesco/ahrm_adcd21 is not present)")
    # the dispositions are filled and name every condition
    rv = read_doc(f"{REL}/docs/gate2_blind_review_1.md")
    ok("*(applied in A2 revision 2; see below)*" not in rv, "the review's Dispositions placeholder is still there")
    disp = rv.split("## Dispositions")[1]
    for c in ("C1", "C2", "C3", "C4", "C5", "C6", "C7"):
        ok(c in disp, f"the Dispositions do not name {c}")
    # the release document's Gates row 2
    rd = read_doc(RDOC)
    ok("| 2 | attempt 1 PASS WITH CONDITIONS (C1–C7, Opus), applied as revision 2; ready for Francesco's ratification |" in rd, "the release document's Gates row 2 is not as specified")
    ok("Revision 2, 2026-10-08" in rd, "the release document is not marked Revision 2, 2026-10-08")


def main():
    nq = nl = 0
    for d in DOCS:
        a, b = check_quotes_and_lines(d)
        nq += a
        nl += b
    check_claims()
    check_truth_table()
    check_logs()
    check_sweeps()
    check_adf_facts()
    check_ratification()
    check_registers()
    check_misc()
    check_figures()
    check_rev2()
    print(f"check_citations: {nchecks} checks, {nq} quotations, {nl} line citations")
    for n in notes:
        print("  " + n)
    if fails:
        print(f"FAIL: {len(fails)} problem(s)")
        for f in fails:
            print("  - " + f)
        return 1
    print("check_citations: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
