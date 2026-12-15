#!/usr/bin/env python3
"""check_r2_draw.py - R0581 Gate 3 ROUND 2 (Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)": the lightening of core 0's
draw, every pixel identical; docs/gate3/round2_design.txt sections 4 and 6, T-R2-SHAPE). Model in force: Opus 5.5.
Structural rules on src/hal/rpi4/am_fb_rpi4.c, comment-blind (gcc -fpreprocessed -E -P strips comments; whitespace collapsed), against round 1's copy
tests/host/r2/am_fb_rpi4_round1.c.txt (dc27e438's driver byte for byte; run_r2_identity.sh pins its sha256):
  R1  the helpers: fb_head_quads1 and fb_head_quads2 are static inline, each tests 16-byte alignment exactly once (& 15u) before its loop and returns 0u
      there, each returns n & ~3u at its end, and each loop has no `if` and no `?` (no per-pixel predicate);
  R2  the stores: fb_head_quads1's loop makes exactly one volatile unsigned __int128 store, fb_head_quads2's exactly two (row and row2), and neither makes any
      other store through a volatile pointer (no 32- or 64-bit pixel store in the helpers);
  R3  the reads: each helper reads its four pixels as g_xrgb_lut[s[k] & 0x0FFFu] for k = 0, 1, 2, 3, the pairs placed (k=1, k=3) << 32 and the second
      word << 64 - the lower-addressed column in the lower bits;
  R4  the byte order is asserted at compile time: _Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, ...);
  R5  the calls: fb_on_line's woven body is `x = fb_head_quads1(row, line->colour + first, n); for (; x < n; x++) {` and its doubled body
      `x = fb_head_quads2(row, row2, line->colour + first, n); for (; x < n; x++) {`, each once in the file, and the helpers are called nowhere else;
  R6  nothing else differs: the file with the helpers' block (from the _Static_assert, or fb_head_quads1 if it is missing, to fb_head_quads2's end) removed and the two calls folded back to
      round 1's `for (x = 0u; x < n; x++) {` is round 1's file, token for token.
  usage: check_r2_draw.py [FILE]   |   check_r2_draw.py --selftest (the given or tree file passes; one planted break per rule fails that rule alone)
  exit 0 iff every rule holds (or, --selftest, iff every planted break is caught by its own rule alone)
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
TREE = os.path.join(REPO, 'src/hal/rpi4/am_fb_rpi4.c')
R1 = os.path.join(HERE, 'r2', 'am_fb_rpi4_round1.c.txt')

def norm(text):
    with tempfile.NamedTemporaryFile('w', suffix='.c', delete=False) as f:
        f.write(text); n = f.name
    try:
        out = subprocess.run(['gcc', '-fpreprocessed', '-dD', '-E', '-P', '-x', 'c', n], capture_output=True, text=True).stdout
    finally:
        os.unlink(n)
    return re.sub(r'\s+', ' ', out).strip()

def helper(code, name):
    m = re.search(r'static inline uint32_t ' + re.escape(name) + r' ?\(', code)
    if not m: return None
    i = code.find('{', m.end()); depth = 0
    for j in range(i, len(code)):
        if code[j] == '{': depth += 1
        elif code[j] == '}':
            depth -= 1
            if depth == 0: return code[m.start():j + 1]
    return None

def loop_of(h):
    m = re.search(r'while \(s != e\) \{', h)
    if not m: return None
    i = m.end() - 1; depth = 0
    for j in range(i, len(h)):
        if h[j] == '{': depth += 1
        elif h[j] == '}':
            depth -= 1
            if depth == 0: return h[i:j + 1]
    return None

CALL1 = 'x = fb_head_quads1(row, line->colour + first, n); for (; x < n; x++) {'
CALL2 = 'x = fb_head_quads2(row, row2, line->colour + first, n); for (; x < n; x++) {'
R1LOOP = 'for (x = 0u; x < n; x++) {'
ASSERT = '_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,'

def rules(t, r1):
    out = {}
    hs = {k: helper(t, k) for k in ('fb_head_quads1', 'fb_head_quads2')}
    why = []
    for k, h in hs.items():
        if h is None: why.append(k + ' absent'); continue
        lp = loop_of(h); pre = h[:h.find('while (s != e)')] if 'while (s != e)' in h else h
        if lp is None: why.append(k + ' has no while (s != e) loop'); continue
        if h.count('& 15u') != 1 or pre.count('& 15u') != 1: why.append(k + ': the alignment test is not once, before the loop')
        if not re.search(r'& 15u\) != 0u\) \{ return 0u; \}', pre): why.append(k + ': the misaligned case does not return 0u')
        if not h.endswith('return n & ~3u; }'): why.append(k + ': does not end returning n & ~3u')
        if re.search(r'\bif\b|\?', lp): why.append(k + ': a predicate inside the loop')
    out['R1'] = (not why, '; '.join(why) or 'both helpers: one 16-byte test, 0u when misaligned, n & ~3u returned, no predicate in the loop')
    why = []
    for k, want in (('fb_head_quads1', 1), ('fb_head_quads2', 2)):
        h = hs[k]; lp = loop_of(h) if h else None
        if lp is None: why.append(k + ' absent'); continue
        nq = lp.count('*(volatile unsigned __int128 *)'); nv = len(re.findall(r'\*\s*\(volatile', lp))
        if nq != want or nv != want: why.append('%s: %d 128-bit stores of %d volatile stores (want %d)' % (k, nq, nv, want))
    out['R2'] = (not why, '; '.join(why) or 'quads1 one 128-bit store, quads2 two, no other store')
    why = []
    for k in ('fb_head_quads1', 'fb_head_quads2'):
        h = hs[k]; lp = loop_of(h) if h else None
        if lp is None: why.append(k + ' absent'); continue
        a = '(uint64_t)g_xrgb_lut[s[0] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 32)'
        b = '(uint64_t)g_xrgb_lut[s[2] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 32)'
        if lp.count(a) != 1 or lp.count(b) != 1: why.append(k + ': the four reads/placements are not s[0] | s[1] << 32, s[2] | s[3] << 32')
        if lp.count('(unsigned __int128)a | ((unsigned __int128)b << 64)') != 1: why.append(k + ': the quad is not a | b << 64')
        if lp.count('s += 4;') != 1: why.append(k + ': s does not advance by 4')
    out['R3'] = (not why, '; '.join(why) or 'reads s[0..3] through the table with the 0x0FFF bound, lower column in the lower bits')
    out['R4'] = (t.count(ASSERT) == 1, 'the little-endian _Static_assert ' + ('present once' if t.count(ASSERT) == 1 else 'appears %d times' % t.count(ASSERT)))
    c1, c2 = t.count(CALL1), t.count(CALL2)
    n1, n2 = t.count('fb_head_quads1('), t.count('fb_head_quads2(')
    out['R5'] = (c1 == 1 and c2 == 1 and n1 == 2 and n2 == 2,
                 'woven call %d, doubled call %d, fb_head_quads1( %d, fb_head_quads2( %d (want 1, 1, 2, 2: the definition and the call)' % (c1, c2, n1, n2))
    folded = t
    i = folded.find(ASSERT); h2 = hs['fb_head_quads2']
    if i < 0 and hs['fb_head_quads1'] is not None:
        i = folded.find(hs['fb_head_quads1'])   # the block starts at the first helper when the assert is missing (R4 reports that alone)
    if i >= 0 and h2 is not None and folded.find(h2) > i:
        folded = folded[:i] + folded[folded.find(h2) + len(h2):]
    folded = re.sub(r'\s+', ' ', folded.replace(CALL1, R1LOOP).replace(CALL2, R1LOOP)).strip()
    same = folded == r1
    where = ''
    if not same:
        k = next((j for j in range(min(len(folded), len(r1))) if folded[j] != r1[j]), min(len(folded), len(r1)))
        where = ' (first difference at token text %r against round 1 %r)' % (folded[max(0, k - 40):k + 40], r1[max(0, k - 40):k + 40])
    out['R6'] = (same, ('the file, the helpers removed and the calls folded back, is round 1 token for token' if same else 'differs from round 1') + where)
    return out

def check(text, r1n):
    # [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/specs/clean_core2.md
    #  CC-15.12 row 10, the frozen view's twenty-fourth layer): R0582 edits am_fb_rpi4.c outside the draw (the publication's clean removed, its dsb sy, am_fb_rpi4_clean_stride), so R6's
    #  "nothing else differs" is read on the file with R0582's pinned declared patch (tests/r0542_frozen_view.py's undo_r0582) taken off first, zero fuzz; a file it does not reverse-apply
    #  to fails R6. Found by R0582 Gate 3's run of R0581's runners. The rules are otherwise unchanged.]
    sys.path.insert(0, os.path.join(REPO, 'tests'))
    import r0542_frozen_view as fv
    # [AMENDED BY NAME, R0592 (ADR-0097, RATIFIED by Francesco 2026-12-15; found by its verify): the twenty-ninth layer, R0592's declared patch of am_fb_rpi4.c (the stop screen), comes off FIRST, before R0582's.]
    u = fv.undo_r0592(REPO, 'src/hal/rpi4/am_fb_rpi4.c', text.encode('utf-8'))
    u = fv.undo_r0582(REPO, 'src/hal/rpi4/am_fb_rpi4.c', u) if u is not None else None
    if u is None:
        res = rules(norm(text), r1n)
        res['R6'] = (False, "R0582's declared patch of am_fb_rpi4.c is missing, differs from its pin or does not reverse-apply (AMENDED BY NAME, R0582)")
        return res
    return rules(norm(u.decode('utf-8')), r1n)

PLANTS = [
    ('R1', 'the alignment guard dropped', '    if (((uintptr_t)row & 15u) != 0u) {\n        return 0u;\n    }\n', ''),
    ('R1', 'a per-pixel predicate', '        s += 4;\n        d += 16;\n    }\n    return n & ~3u;\n}\n\n/* The LACE', '        if (s == e) { break; }\n        s += 4;\n        d += 16;\n    }\n    return n & ~3u;\n}\n\n/* The LACE'),
    ('R2', 'a 64-bit store added', '        *(volatile unsigned __int128 *)d = q;\n', '        *(volatile unsigned __int128 *)d = q;\n        *(volatile uint64_t *)d2 = a;\n'),
    ('R3', 'the halves swapped', '((unsigned __int128)b << 64);\n        s += 4;', '((unsigned __int128)a << 64) | b;\n        s += 4;'),
    ('R4', 'the byte-order assert removed', '_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "fb_head_quads: column x\'s word must land at byte 4x of the quad");\n', ''),
    ('R5', 'the woven body back to round 1', '        x = fb_head_quads1(row, line->colour + first, n);\n        for (; x < n; x++) {', '        for (x = 0u; x < n; x++) {'),
    ('R6', 'a stray change in fb_on_line (the short line black)', '        for (; x < head && x < fb->width; x++) {\n            *(volatile uint32_t *)(row + (uintptr_t)x * 4u) = 0u;', '        for (; x < head && x < fb->width; x++) {\n            *(volatile uint32_t *)(row + (uintptr_t)x * 4u) = 1u;'),
]

def main():
    args = [a for a in sys.argv[1:] if a != '--selftest']
    path = args[0] if args else TREE
    text = open(path).read(); r1n = norm(open(R1).read())
    if '--selftest' not in sys.argv:
        res = check(text, r1n); bad = 0
        for k in sorted(res):
            ok, why = res[k]; print('  [%s] %s %s' % ('PASS' if ok else 'FAIL', k, why)); bad += not ok
        print('check_r2_draw: ' + ('PASS' if not bad else 'FAIL (%d)' % bad)); return 1 if bad else 0
    res = check(text, r1n); bad = 0
    if not all(ok for ok, _ in res.values()):
        print('  [FAIL] selftest: the base file does not pass: ' + ', '.join(k for k, (ok, _) in res.items() if not ok)); return 1
    for rule, what, a, b in PLANTS:
        if text.count(a) < 1: print('  [FAIL] selftest %s (%s): the anchor is absent' % (rule, what)); bad += 1; continue
        r = check(text.replace(a, b, 1), r1n); failed = sorted(k for k, (ok, _) in r.items() if not ok)
        good = failed == [rule]
        print('  [%s] selftest %s: %s -> fails %s' % ('PASS' if good else 'FAIL', rule, what, failed or 'nothing')); bad += not good
    print('check_r2_draw --selftest: ' + ('PASS' if not bad else 'FAIL (%d)' % bad)); return 1 if bad else 0

sys.exit(main())
