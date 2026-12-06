#!/usr/bin/env python3
"""check_presented_area.py - R0550 Gate 3 (ADR-0058 A3; specs/presented_area.md 2, P1-P11). Model in force: Sonnet 5.5.
Structural checks that pin what a test cannot. Comment-blind (gcc -fpreprocessed -dD -E -P keeps directives and string literals, strips comments).
  usage: check_presented_area.py [ROOT]            run P1-P11 on the tree at ROOT (default: this repository); exit 0 only if all pass
         check_presented_area.py --selftest        run P1-P11 on the real tree (must pass) and on one scratch mutant per check (each must FAIL its own check)
R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4).
Older assertions amended IN PLACE because a ratified rule changed; no new check. A3's rectangle is A5's MID rung: P1's six constants are re-read as
the MID_* names (AM_FB_RPI4_PRES_BORDER_LORES is retired; the PRES_* names are A5's WIDE rectangle, pinned by R0579's check_visible_area.py) and P2
exempts their definition lines too; P3: a sink composes the row from its head and its tail (A5.D2), so it names am_fb_rpi4_pres_first,
am_fb_rpi4_head_cols and am_fb_rpi4_tail_cols and indexes colour[ as `x + first` (the head) and `x` (the tail) only; P5: the prefix is [R0579] and
the fragments are VA-6.2's; P7, P9, P11: the request is g_req_rung (2 WIDE, 1 MID, 0 STD), set to 2 at the top of init; the mutants' anchors re-pointed
to the moved text.
"""
import os, re, subprocess, sys, shutil, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
FB_H, FB_C, MAIN = 'src/hal/rpi4/am_fb_rpi4.h', 'src/hal/rpi4/am_fb_rpi4.c', 'src/hal/rpi4/main.c'

def strip(root, rel):
    p = os.path.join(root, rel)
    out = subprocess.run(['gcc', '-fpreprocessed', '-dD', '-E', '-P', '-x', 'c', p], capture_output=True, text=True)
    return out.stdout

def func(code, name):
    """text of the function `name` (from its definition line to the first column-0 closing brace)"""
    m = re.search(r'^[A-Za-z_][^\n;{]*\b' + re.escape(name) + r'\s*\([^;{]*\)\s*\n?\{', code, re.M)
    if not m: return None
    i = m.start(); j = code.find('\n}\n', m.end())
    return code[i:j + 3] if j >= 0 else code[i:]

def checks(root):
    res = []
    def P(n, ok, msg): res.append((n, bool(ok), msg))
    h, c, mn = strip(root, FB_H), strip(root, FB_C), strip(root, MAIN)
    hraw = open(os.path.join(root, FB_H), encoding='utf-8').read()
    # P1 the constants are #defined once each, in the header, and the block carries node006F
    # R0579: A5 replaced this rule - A3's six constants re-read as the MID rung's (PRES_BORDER_LORES retired)
    names = ['AM_FB_RPI4_MID_BORDER_LORES', 'AM_FB_RPI4_MID_MARGIN_PERIODS', 'AM_FB_RPI4_MID_FIRST_PERIOD', 'AM_FB_RPI4_MID_PERIODS', 'AM_FB_RPI4_REQ_WIDTH_MID', 'AM_FB_RPI4_REQ_WIDTH_STD']
    cnt = {}
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            if f.endswith(('.c', '.h', '.S')):
                t = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
                for n in names:
                    k = len(re.findall(r'^[ \t]*#[ \t]*define[ \t]+' + n + r'\b', t, re.M))
                    if k: cnt.setdefault(n, []).append((os.path.relpath(os.path.join(dp, f), root), k))
    ok1 = all(cnt.get(n) == [(FB_H, 1)] for n in names) and 'node006F' in hraw
    P('P1', ok1, 'the six rectangle constants are #defined once each in %s and the block carries node006F (%s)' % (FB_H, {n: cnt.get(n) for n in names if cnt.get(n) != [(FB_H, 1)]} or 'ok'))
    # P2 no bare literal 242 672 913 914 666 in src and include (the constants' own definition lines excluded by name)
    bad = []
    for sub in ('src', 'include'):
        for dp, _, fs in os.walk(os.path.join(root, sub)):
            for f in fs:
                if f.endswith(('.c', '.h')):
                    rel = os.path.relpath(os.path.join(dp, f), root)
                    for i, line in enumerate(strip(root, rel).splitlines(), 1):
                        if re.match(r'\s*#\s*define\s+AM_FB_RPI4_(PRES_|MID_|REQ_WIDTH)', line): continue   # R0579: A5 replaced this rule (the MID_* definitions)
                        if re.search(r'(^|[^0-9A-Za-z_.])(242|672|913|914|666)[uUlL]*([^0-9A-Za-z_]|$)', line): bad.append('%s:%d' % (rel, i))
    P('P2', not bad, 'no bare literal 242 672 913 914 666 in src and include (%s)' % (bad[:5] or 'none'))
    # P3 the three sinks name the helpers; colour[ only as x + first
    ok3 = True; why = []
    for code, fn in ((c, 'fb_on_line'), (mn, 'efficient_on_line'), (mn, 'lut_on_line')):
        b = func(code, fn)
        if b is None: ok3 = False; why.append(fn + ' not found'); continue
        # R0579: A5 replaced this rule - the head (colour[x + first]) and the tail (colour[x], the next row's periods 0..tail-1)
        if any(hn not in b for hn in ('am_fb_rpi4_pres_first', 'am_fb_rpi4_head_cols', 'am_fb_rpi4_tail_cols')): ok3 = False; why.append(fn + ' lacks a helper')
        idx = re.findall(r'\bcolour\s*\[\s*([^\]]*?)\s*\]', b)
        kinds = set('head' if re.fullmatch(r'x\s*\+\s*first', i) else 'tail' if i == 'x' else 'other' for i in idx)
        if kinds != {'head', 'tail'}: ok3 = False; why.append(fn + ' indexes colour[%s]' % idx)
    P('P3', ok3, 'fb_on_line, efficient_on_line, lut_on_line name am_fb_rpi4_pres_first/_head_cols/_tail_cols and index colour[x + first] and colour[x] only (%s)' % (why or 'ok'))
    # P4 the copy call
    m = re.search(r'guest_set_present_window\s*\(([^;]*)\)\s*;', mn, re.S)
    P('P4', m and 'am_fb_rpi4_copy_first' in m.group(1) and 'am_fb_rpi4_copy_periods' in m.group(1), 'the copy call names am_fb_rpi4_copy_first and am_fb_rpi4_copy_periods')
    # P5 the boot line's literals exist once each, in geom_print only; main.c holds none and calls the function once
    gp = ''.join(filter(None, [func(c, f) for f in ('gp_head', 'gp_std_head', 'am_fb_rpi4_geom_print')]))
    # R0579: A5 replaced this rule - the [R0579] prefix and VA-6.2's fragments
    # R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-6.1, specs/full_height.txt section 4) - the prefix is [R0581]; the
    # other fragments are unchanged (each still one literal). Was: '[R0579] presented area: ' and the [R0579] counts below.
    frags = ['[R0581] presented area: ', ' the standard window centred; machine data to period ', ', the standard window only): ', 'the firmware granted virt_h=', ' request was refused',
             ' requested again', 'the firmware granted width=', '-row request was also refused, ', ' rows requested', '; in force: virt_h=', ' buffers']
    nonce = [f for f in frags if c.count('"' + f) + c.count(f + '"') + c.count(f) != 0 and len(re.findall(re.escape(f), c)) != 1]
    # ' buffers' appears in two literals ('buffers; ' and ' buffers'): count the exact literals instead
    lits = re.findall(r'"((?:[^"\\]|\\.)*)"', c)
    multi = [f for f in frags if f != ' buffers' and sum(1 for l in lits if f in l) != 1]
    ok5 = not multi and gp and len(re.findall(r'\[R0581\]', c)) == 1 and '[R0581]' not in mn and len(re.findall(r'\bam_fb_rpi4_geom_print\s*\(', mn)) == 1   # R0579: A5 replaced this rule; R0581: A6 replaced this rule
    P('P5', ok5, 'the boot line literals exist once each, in am_fb_rpi4.c; main.c holds none and calls am_fb_rpi4_geom_print once (%s)' % (multi or 'ok'))
    # P6 margin_periods read only in the three helpers; written only in init
    ctext = {rel: strip(root, rel) for rel in [FB_C, MAIN]}
    others = 0
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            rel = os.path.relpath(os.path.join(dp, f), root)
            if f.endswith(('.c', '.h')) and rel not in (FB_H, FB_C):
                others += len(re.findall(r'\bmargin_periods\b', strip(root, rel)))
    hm = re.findall(r'\bmargin_periods\b', h)
    fmargin = func(h, 'am_fb_rpi4_margin') or ''
    cuses = re.findall(r'[^;\n]*\bmargin_periods\b[^;\n]*', c)
    writes_ok = len(cuses) == 2 and all(re.search(r'->margin_periods\s*=[^=]', u) for u in cuses)
    ok6 = others == 0 and len(hm) == 1 + len(re.findall(r'\bmargin_periods\b', fmargin)) and writes_ok
    P('P6', ok6, 'margin_periods is read only in the three helpers and written only in am_fb_rpi4_init (clear + margin_for_width): other files %d, header %d, driver %d' % (others, len(hm), len(cuses)))
    # P7 the margin is assigned from the granted width, once; g_req_wide is not an argument of it
    calls = re.findall(r'am_fb_rpi4_margin_for_width\s*\(([^)]*)\)', c)
    defs = len(re.findall(r'^unsigned am_fb_rpi4_margin_for_width', c, re.M))
    ok7 = calls == ['fb->width'] or (len(calls) == 2 and 'fb->width' in calls and defs == 1 and calls.count('fb->width') == 1)
    P('P7', ok7 and not any('g_req_' in a for a in calls), 'the margin is assigned from am_fb_rpi4_margin_for_width(fb->width) exactly once and the request (g_req_rung; R0579: A5 replaced this rule) is not its argument (%s)' % calls)
    # P8 UNDERGRANT jump after fc_nbuf is set, before the boot clear; geom_wide_virt_h assigned before the jump
    init = func(c, 'am_fb_rpi4_init') or ''
    gotos = [m.start() for m in re.finditer(r'goto fc_request\s*;', init)]
    i_nbuf = init.find('fb->fc_nbuf = (n >= AM_FB_RPI4_FC_NMIN)'); i_clear = init.find('zero_len'); i_wv = init.find('fb->geom_wide_virt_h = fb->fc_virt_h')
    P('P8', len(gotos) == 2 and 0 <= i_nbuf < gotos[1] < i_clear and 0 <= i_wv < gotos[1], 'the UNDERGRANT jump follows the statement that sets fc_nbuf, precedes the boot clear, and geom_wide_virt_h is assigned before it (gotos %d)' % len(gotos))
    # P9 g_req_rung = 2 (R0579: A5 replaced this rule - A3's g_req_wide = 1) and g_fc_virt_req = WIDE_ROWS before the label fc_request:
    # R0581: A6 replaced this rule (FH-5.1, FH-5.2) - the first rung is FB_FIRST_RUNG (3, the tall request, in a flip image; 2 otherwise) and the first
    # request's rows follow it (TALL_ROWS at rung 3, WIDE_ROWS otherwise). Was: g_req_rung = 2u and g_fc_virt_req = AM_FB_RPI4_WIDE_ROWS.
    lab = init.find('fc_request:')
    a = init.find('g_req_rung = FB_FIRST_RUNG'); b = init.find('g_fc_virt_req = (g_req_rung == 3u) ? AM_FB_RPI4_TALL_ROWS : AM_FB_RPI4_WIDE_ROWS')
    P('P9', lab > 0 and 0 <= a < lab and 0 <= b < lab, 'g_req_rung = FB_FIRST_RUNG and g_fc_virt_req = (rung 3 ? TALL_ROWS : WIDE_ROWS) are assigned at the top of init, before fc_request: (R0581: A6 replaced this rule)')
    # P10 every geom_fallback assignment outside the top clear is guarded by == 0u
    ok10 = True; n10 = 0
    for m in re.finditer(r'fb->geom_fallback\s*=\s*([^;=][^;]*);', init):
        if m.group(1).strip() == '0u': continue
        n10 += 1
        pre = init[max(0, m.start() - 60):m.start()]
        if not re.search(r'if\s*\(\s*fb->geom_fallback\s*==\s*0u\s*\)\s*\{\s*$', pre): ok10 = False
    P('P10', ok10 and n10 == 2, 'every assignment of geom_fallback outside the top clear (%d) is guarded by geom_fallback == 0u' % n10)
    # P11 the zero-readback default of fb->width names am_fb_rpi4_req_width( and not AM_FB_RPI4_REQ_WIDTH
    m = re.search(r'fb->width\s*=\s*\(granted_w\s*!=\s*0u\)\s*\?\s*granted_w\s*:\s*([^;]*);', init)
    P('P11', m and 'am_fb_rpi4_req_width(' in m.group(1) and 'AM_FB_RPI4_REQ_WIDTH' not in m.group(1), 'the zero-readback default for fb->width is am_fb_rpi4_req_width(...), not AM_FB_RPI4_REQ_WIDTH')
    return res

def report(res, quiet=False):
    for n, ok, msg in res:
        if not quiet: print('  [%s] %s: %s' % ('PASS' if ok else 'FAIL', n, msg))
    return all(ok for _, ok, _ in res)

# one single-edit mutant per check: (check, file, old, new). R0579: A5 replaced this rule - the anchors of P1, P2, P5-P11 re-pointed to the moved text.
MUT = [
 ('P1', FB_H, '#define AM_FB_RPI4_MID_MARGIN_PERIODS (AM_FB_RPI4_MID_BORDER_LORES * 2u)', '#define AM_FB_RPI4_MID_MARGIN_PERIODS (AM_FB_RPI4_MID_BORDER_LORES * 2u)\n#define AM_FB_RPI4_MID_MARGIN_PERIODS 16u'),
 ('P2', FB_C, 'uint32_t first;\n    uint32_t head;', 'uint32_t first = 242u;\n    uint32_t head;'),
 ('P3', MAIN, 'uint32_t c = (uint32_t)line->colour[x + first];', 'uint32_t c = (uint32_t)line->colour[x + 0u];'),
 ('P4', MAIN, 'am_fb_rpi4_copy_first(&g_fb), am_fb_rpi4_copy_periods(&g_fb)', 'am_fb_rpi4_copy_first(&g_fb), AM_CHIPSET_PAL_STD_WINDOW_PERIODS'),
 # R0581: A6 replaced this rule - P5's planted literal is the new prefix; P6's anchor follows A6's four geom_tall* clears; P9's the first rung's new text
 ('P5', MAIN, 'am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32);', 'am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32); uart0_puts("[R0581] x");'),
 ('P6', FB_C, 'fb->geom_tall_h = 0u;\n    g_req_rung', 'fb->geom_tall_h = 0u; fb->margin_periods = 16u;\n    g_req_rung'),
 ('P7', FB_C, 'am_fb_rpi4_margin_for_width(fb->width);  ', 'am_fb_rpi4_margin_for_width(g_req_rung);  '),
 ('P8', FB_C, '            fb->pitch_split = 0u;\n            goto fc_request;\n        }\n    }\n#endif', '            fb->pitch_split = 0u;\n        }\n    }\n#endif'),
 ('P9', FB_C, '    g_req_rung = FB_FIRST_RUNG;   /*', '    /*'),
 ('P10', FB_C, 'if (fb->geom_fallback == 0u) {\n                    fb->geom_fallback = 2u;', 'if (1) {\n                    fb->geom_fallback = 2u;'),
 ('P11', FB_C, ': am_fb_rpi4_req_width(g_req_rung);   /* R0550 (Gate 2 C3)', ': AM_FB_RPI4_REQ_WIDTH;   /* R0550 (Gate 2 C3)'),
]

def selftest():
    ok_all = True
    res = checks(REPO)
    base_ok = report(res)
    print('  real tree: %s' % ('all of P1-P11 pass' if base_ok else 'a check FAILS on the real tree'))
    ok_all &= base_ok
    for chk, rel, old, new in MUT:
        d = tempfile.mkdtemp(prefix='r0550_pchk.', dir=os.environ.get('TMPDIR'))
        try:
            for sub in ('src', 'include'): shutil.copytree(os.path.join(REPO, sub), os.path.join(d, sub))
            p = os.path.join(d, rel); t = open(p, encoding='utf-8').read()
            if t.count(old) != 1:
                print('  [ERROR] mutant of %s: anchor found %d times' % (chk, t.count(old))); ok_all = False; continue
            open(p, 'w', encoding='utf-8').write(t.replace(old, new))
            r = {n: ok for n, ok, _ in checks(d)}
            killed = not r[chk]
            print('  [%s] mutant of %s %s' % ('KILLED' if killed else 'SURVIVED', chk, 'fails its check' if killed else 'still passes'))
            ok_all &= killed
        finally:
            shutil.rmtree(d, ignore_errors=True)
    return ok_all

if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == '--selftest':
        ok = selftest(); print('check_presented_area --selftest: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
    root = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else REPO
    ok = report(checks(root)); print('check_presented_area: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
