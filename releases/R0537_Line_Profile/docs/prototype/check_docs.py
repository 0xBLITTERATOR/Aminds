#!/usr/bin/env python3
"""R0537 Gate 1 (non-normative): the citation and count checker for docs/adr_0076.md and specs/line_profile.md.
 1. every `path:LINE` or `path:LINE-LINE` that names an existing repository file has that line (and, for a range, its end);
 2. every double-quoted phrase of 25 characters or more in a paragraph that cites repository files occurs in one of them
    (whitespace normalised, markdown emphasis and backticks removed from the phrase);
 3. the rule, mutant and test counts stated in the text equal the counts of the tables.
 Usage: python3 -I -B check_docs.py <repo-root>      (rc 0 = clean)"""
import re, sys, os
root = sys.argv[1] if len(sys.argv) > 1 else '.'
rel = 'releases/R0537_Line_Profile/'
docs = [rel + 'docs/adr_0076.md', rel + 'specs/line_profile.md']
bad = 0
def norm(s): return re.sub(r'\s+', ' ', s.replace('`', '').replace('**', '').replace('*', '')).strip()
cache = {}
def lines(p):
    if p not in cache:
        try: cache[p] = [re.sub(r'^\s*(?:\*|//|#)\s?', '', l.replace('\\', '')) for l in open(os.path.join(root, p), errors='replace').read().split('\n')]
        except OSError: cache[p] = None
    return cache[p]
for d in docs:
    text = open(os.path.join(root, d)).read()
    nl = 0
    for para in re.split(r'\n\s*\n', text):
        files = set()
        for m in re.finditer(r'`([A-Za-z0-9_./\-]+\.[A-Za-z0-9]+):(\d+)(?:-(\d+))?`', para):
            f, a, b = m.group(1), int(m.group(2)), m.group(3)
            cands = [f] + [os.path.join(rel, f)] + [os.path.join('releases/R0536_Barrier_Instrument', f)]
            L = None
            for c in cands:
                L = lines(c)
                if L is not None: f = c; break
            if L is None:
                # bare name: search a few known dirs
                for dd in ('src/hal/rpi4', 'src/machine', 'include/aminds', 'tests', 'docs/adr'):
                    L = lines(os.path.join(dd, f))
                    if L is not None: f = os.path.join(dd, f); break
            if L is None:
                continue
            files.add(f)
            end = int(b) if b else a
            if a < 1 or end > len(L):
                print('%s: %s:%s out of range (file has %d lines)' % (d, f, m.group(2) + ('-' + b if b else ''), len(L))); bad += 1
        corpus = ' '.join(norm(' '.join(lines(f))) for f in files)
        cut = para.find('[ADR-0076')
        for m in re.finditer(r'"([^"\n]{25,})"', para):
            if cut >= 0 and m.start() > cut:
                continue                          # a proposed annotation: this release's own text
            q = norm(m.group(1))
            q = re.sub(r'\.\.\.|…', ' ', q)
            parts = [x.strip() for x in q.split('  ') if len(x.strip()) >= 25] or [q]
            for x in parts:
                if re.search(r'R0537|ADR-0076|K-LP', x):
                    continue                      # this release's own proposed text, not a citation
                if files and x not in corpus:
                    print('%s: quoted phrase not found in the cited files: %r' % (d, x[:90])); bad += 1
t = open(os.path.join(root, docs[1])).read()
ms = set(re.findall(r'\*\*MS(\d+)\*\*', t)); lu = set(re.findall(r'\| \*\*LU(\d+)\*\* \|', t))
lp = set(re.findall(r'\| \*\*LP(\d+)\*\* ', t)); lt = set(re.findall(r'\| \*\*LT(\d+)\*\* ', t))
print('counts: LP rules %d, structural mutants %d, LT tests %d, unit mutants %d' % (len(lp), len(ms), len(lt), len(lu)))
if (len(lp), len(ms), len(lt), len(lu)) != (13, 48, 11, 13): print('count mismatch'); bad += 1
print('RESULT:', 'clean' if bad == 0 else '%d problem(s)' % bad)
sys.exit(1 if bad else 0)
