#!/usr/bin/env python3
"""check_full_height.py - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
specs/full_height.txt revision 3, section 3.1: "The structural checks of R0579's check_visible_area.sh are carried to a new tests/host/check_full_height.sh").
Model in force: Opus 5.5. Structural checks that pin what a test cannot. Comment-blind (gcc -fpreprocessed -dD -E -P keeps directives and string literals,
strips comments). R0579's check_visible_area.py shape (its functions reused by copy here; R0579's file is amended in place only where A6 replaced a rule).
  Q1  the tall constants are #defined once each, in am_fb_rpi4.h, VB_STOP_LINE with node0085 and FIELD_LINES_LONG with node004D;
  Q2  the sinks name the helpers: fb_on_line / efficient_on_line / lut_on_line: am_fb_rpi4_first_line, am_fb_rpi4_lines, am_fb_rpi4_tall;
      fb_on_line_panel: first_line, lines, panel_top; main.c's copy call: copy_first_line, copy_lines;
  Q3  the field `tall` is read only in am_fb_rpi4_tall() and written only in am_fb_rpi4_init (the top clear and the grant): nowhere else in src;
  Q4  the vertical mode is assigned from the GRANTED height exactly once: fb->tall = am_fb_rpi4_tall_for_height(fb->height), after fb->height's assignment;
  Q5  g_req_rung = FB_FIRST_RUNG and g_fc_virt_req from it at the top of init, before fc_request:; FB_FIRST_RUNG is 3u under AM_CORES_FLIP and not
      AM_CORES_FLIP_CAL, else 2u (FH-10.1: the calibration image keeps 512);
  Q6  every assignment of geom_tall outside the top clear is guarded by == 0u; geom_tall_* are assigned before the jump (goto fc_request);
  Q7  fb_on_line's first statement after its declarations is the hash tap, before every return (R0579's P12, unchanged);
  Q8  no sink writes a column at or above head + tail (every store loop bounded by n, head, nu, nt or nh; nt from tail, nh from head) or a row at or above
      2 x lines: in each of the three sinks `if (win_row >= nl)` returns before the black block and the head, and the black block is entered only at
      vpos FIELD_LINES_LONG - 2 on the tall frame;
  Q9  geom_print's grant numbers are read from fb-> fields: gp_grant prints fb->width, fb->height, fb->pitch; gp_tall_cause prints geom_tall_h,
      geom_tall_virt_h, geom_tall_nbuf; in force fc_virt_h / fc_nbuf;
  Q10 the per-field clean's length is am_fb_rpi4_clean_rows(fb) x pitch at its three sites (am_fb_rpi4_flip, both arms of publish_closing), never
      height x pitch; am_fb_rpi4_clean_rows is the tall frame's 2 x TALL_LINES (FH-3.5);
      [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/
      specs/clean_core2.md CC-15.12 row 6): the publication cleans nothing now - the two sites are am_fb_rpi4_flip's in am_fb_rpi4.c and main.c's fc_start
      filling of ctl.clean_len ((uint64_t)am_fb_rpi4_clean_rows(&g_fb) * g_fb.pitch, which core 2 cleans), never height x pitch; one mutant added:
      the filling's clean_len = height x pitch]
  Q11 the boot line's prefix "[R0581] presented area: " is one literal of am_fb_rpi4.c; no "[R0579] presented area" literal in src;
  Q12 the panel: fb_on_line_panel's source row and the latch's word through am_fb_rpi4_panel_top(fb); AM_FB_PANEL_TOP not named in am_fb_rpi4.c.
  usage: check_full_height.py [ROOT]   |   check_full_height.py --selftest (the real tree passes; one scratch mutant per check fails its own check)
"""
import os, re, subprocess, sys, shutil, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
FB_H, FB_C, MAIN = 'src/hal/rpi4/am_fb_rpi4.h', 'src/hal/rpi4/am_fb_rpi4.c', 'src/hal/rpi4/main.c'

def strip(root, rel):
    return subprocess.run(['gcc', '-fpreprocessed', '-dD', '-E', '-P', '-x', 'c', os.path.join(root, rel)], capture_output=True, text=True).stdout

def func(code, name):
    m = re.search(r'^[A-Za-z_][^\n;{]*\b' + re.escape(name) + r'\s*\([^;{]*\)\s*\n?\{', code, re.M)
    if not m: return None
    i = m.start(); j = code.find('\n}\n', m.end())
    return code[i:j + 3] if j >= 0 else code[i:]

NAMES = ['AM_FB_RPI4_VB_STOP_LINE', 'AM_FB_RPI4_FIELD_LINES_LONG', 'AM_FB_RPI4_TALL_FIRST_LINE', 'AM_FB_RPI4_TALL_LINES', 'AM_FB_RPI4_TALL_HEIGHT',
         'AM_FB_RPI4_TALL_BLACK_LINES', 'AM_FB_RPI4_TALL_ROWS', 'AM_FB_PANEL_TOP_TALL']

def checks(root):
    res = []
    def P(n, ok, msg): res.append((n, bool(ok), msg))
    h, c, mn = strip(root, FB_H), strip(root, FB_C), strip(root, MAIN)
    hraw = open(os.path.join(root, FB_H), encoding='utf-8').read()
    # Q1
    cnt = {}
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            if f.endswith(('.c', '.h', '.S')):
                t = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
                for n in NAMES:
                    k = len(re.findall(r'^[ \t]*#[ \t]*define[ \t]+' + n + r'\b', t, re.M))
                    if k: cnt.setdefault(n, []).append((os.path.relpath(os.path.join(dp, f), root), k))
    vb = re.search(r'^#define AM_FB_RPI4_VB_STOP_LINE\b.*$', hraw, re.M); fl = re.search(r'^#define AM_FB_RPI4_FIELD_LINES_LONG\b.*$', hraw, re.M)
    ok1 = all(cnt.get(n) == [(FB_H, 1)] for n in NAMES) and vb and 'node0085' in vb.group(0) and fl and 'node004D' in fl.group(0)
    P('Q1', ok1, 'the %d tall constants are #defined once each in %s; node0085 / node004D at their definitions (%s)' % (len(NAMES), FB_H, {n: cnt.get(n) for n in NAMES if cnt.get(n) != [(FB_H, 1)]} or 'ok'))
    # Q2
    ok2, why2 = True, []
    for code, fn, hs in ((c, 'fb_on_line', ('am_fb_rpi4_first_line(', 'am_fb_rpi4_lines(', 'am_fb_rpi4_tall(')),
                         (mn, 'efficient_on_line', ('am_fb_rpi4_first_line(', 'am_fb_rpi4_lines(', 'am_fb_rpi4_tall(')),
                         (mn, 'lut_on_line', ('am_fb_rpi4_first_line(', 'am_fb_rpi4_lines(', 'am_fb_rpi4_tall(')),
                         (c, 'fb_on_line_panel', ('am_fb_rpi4_first_line(', 'am_fb_rpi4_lines(', 'am_fb_rpi4_panel_top('))):
        b = func(code, fn)
        if b is None: ok2 = False; why2.append(fn + ' not found'); continue
        for x in hs:
            if x not in b: ok2 = False; why2.append('%s lacks %s' % (fn, x))
    m = re.search(r'guest_set_present_window\s*\(([^;]*)\)\s*;', mn, re.S)
    if not (m and 'am_fb_rpi4_copy_first_line(&g_fb)' in m.group(1) and 'am_fb_rpi4_copy_lines(&g_fb)' in m.group(1)): ok2 = False; why2.append('copy call')
    P('Q2', ok2, 'the sinks name first_line / lines / tall (the panel: panel_top); the copy call copy_first_line / copy_lines (%s)' % (why2 or 'ok'))
    # Q3
    others = 0
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            rel = os.path.relpath(os.path.join(dp, f), root)
            if f.endswith(('.c', '.h')) and rel not in (FB_H, FB_C):
                others += len(re.findall(r'(->|\.)tall\b', strip(root, rel)))
    ht = func(h, 'am_fb_rpi4_tall') or ''
    hn = len(re.findall(r'(->|\.)tall\b', h)); hin = len(re.findall(r'(->|\.)tall\b', ht))
    cuses = re.findall(r'[^;\n]*(?:->|\.)tall\b[^;\n]*', c)
    init = func(c, 'am_fb_rpi4_init') or ''
    w_ok = len(cuses) == 2 and all(re.search(r'fb->tall\s*=[^=]', u) for u in cuses) and len(re.findall(r'fb->tall\b', init)) == 2
    P('Q3', others == 0 and hn == hin == 1 and w_ok, 'tall is read only in am_fb_rpi4_tall (header %d, in it %d), written only in init (driver %d uses), elsewhere %d' % (hn, hin, len(cuses), others))
    # Q4
    asg = re.findall(r'fb->tall\s*=\s*([^;]*);', init)
    i_h = init.find('fb->height = (granted_h != 0u)'); i_t = init.find('fb->tall = am_fb_rpi4_tall_for_height(fb->height)')
    P('Q4', asg.count('am_fb_rpi4_tall_for_height(fb->height)') == 1 and sorted(asg) == sorted(['0u', 'am_fb_rpi4_tall_for_height(fb->height)']) and 0 <= i_h < i_t,
      'the vertical mode is assigned once from am_fb_rpi4_tall_for_height(fb->height), after the height (%s)' % asg)
    # Q5
    lab = init.find('fc_request:')
    a = init.find('g_req_rung = FB_FIRST_RUNG'); b = init.find('g_fc_virt_req = (g_req_rung == 3u) ? AM_FB_RPI4_TALL_ROWS : AM_FB_RPI4_WIDE_ROWS')
    craw = open(os.path.join(root, FB_C), encoding='utf-8').read()
    fr = re.search(r'#if defined\(AM_CORES_FLIP\) && !defined\(AM_CORES_FLIP_CAL\)\n#define FB_FIRST_RUNG 3u\n#else\n#define FB_FIRST_RUNG 2u\n#endif', craw)
    P('Q5', lab > 0 and 0 <= a < lab and 0 <= b < lab and fr is not None, 'g_req_rung = FB_FIRST_RUNG and g_fc_virt_req from it before fc_request:; FB_FIRST_RUNG 3u (flip, not calibration) else 2u')
    # Q6
    ok6 = True; n6 = 0
    for mm in re.finditer(r'fb->geom_tall\s*=\s*([^;=][^;]*);', init):
        if mm.group(1).strip() == '0u': continue
        n6 += 1
        pre = init[max(0, mm.start() - 80):mm.start()]
        if not re.search(r'if\s*\(\s*fb->geom_tall\s*==\s*0u\s*\)\s*\{\s*$', pre): ok6 = False
    gotos = [mm.start() for mm in re.finditer(r'goto fc_request\s*;', init)]
    i_tv = init.find('fb->geom_tall_virt_h = fb->fc_virt_h'); i_th = init.find('fb->geom_tall_h = fb->height')
    ok6 = ok6 and n6 == 2 and len(gotos) == 2 and 0 <= i_tv < gotos[1] and 0 <= i_th < gotos[1]
    P('Q6', ok6, 'every geom_tall assignment outside the top clear is guarded by == 0u (%d); geom_tall_virt_h / _h assigned before the UNDERGRANT jump' % n6)
    # Q7
    f7 = func(c, 'fb_on_line') or ''
    body = f7[f7.find('{') + 1:]
    stmts = [s for s in body.split('\n') if s.strip()]
    i = 0
    while i < len(stmts) and re.match(r'\s*(volatile\s+)?(const\s+)?[A-Za-z_][A-Za-z0-9_]*\s*\*?\s*[A-Za-z_][A-Za-z0-9_]*(\s*=\s*[^;]+)?;\s*$', stmts[i]) and not re.match(r'\s*(if|return)\b', stmts[i]):
        i += 1
    P('Q7', re.match(r'\s*#ifdef AM_CORES_FRAME_HASH\s*\n\s*if \(line != NULL\) \{\s*\n\s*bh_frame_row\(', '\n'.join(stmts[i:i + 4])) is not None and f7.find('bh_frame_row(') < f7.find('return'),
      "fb_on_line's first statement after its declarations is the hash tap, before every return")
    # Q8
    ok8 = True; why8 = []
    for code, fn in ((c, 'fb_on_line'), (mn, 'efficient_on_line'), (mn, 'lut_on_line')):
        b = func(code, fn) or ''
        bounds = re.findall(r'for\s*\([^;]*;\s*x\s*<\s*([A-Za-z_]+)', b)
        if not bounds or any(x not in ('n', 'head', 'nu', 'nt', 'nh') for x in bounds): ok8 = False; why8.append('%s bounds %s' % (fn, bounds))
        if len(re.findall(r'uint32_t nt = tail;', b)) != 2: ok8 = False; why8.append(fn + ' nt not from tail twice')
        if 'uint32_t nh = (head < fb->width) ? head : fb->width;' not in b: ok8 = False; why8.append(fn + ' nh not from head')
        i_ret = b.find('if (win_row >= nl) {'); i_blk = b.find('AM_FB_RPI4_FIELD_LINES_LONG - 2u'); i_top = b.find('top = win_row * 2u')
        if not (0 <= i_ret < i_blk < i_top): ok8 = False; why8.append(fn + ' order of the nl return, the black block, the head')
        if not re.search(r'if \((am_fb_rpi4_)?tall(\(fb\))? && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u\)', b): ok8 = False; why8.append(fn + ' black block not tall-and-vpos-311 gated')
    P('Q8', ok8, 'every store loop bounded by n / head / nu / nt / nh (nt from tail, nh from head); win_row >= nl returns before the black block and the head; the black only at vpos 311 on the tall frame (%s)' % (why8 or 'ok'))
    # Q9
    g1, gt = func(c, 'gp_grant') or '', func(c, 'gp_tall_cause') or ''
    gp = func(c, 'am_fb_rpi4_geom_print') or ''
    pu1 = sorted(set(re.findall(r'putu\(([^)]*)\)', g1))); put = sorted(set(re.findall(r'putu\(([^)]*)\)', gt)))
    ok9 = pu1 == ['fb->height', 'fb->pitch', 'fb->width'] and put == ['AM_FB_RPI4_TALL_HEIGHT', 'fb->geom_tall_h', 'fb->geom_tall_nbuf', 'fb->geom_tall_virt_h'] \
        and 'putu(fb->fc_virt_h)' in gp and 'putu(fb->fc_nbuf)' in gp
    P('Q9', ok9, "geom_print's grant numbers come from fb-> fields: gp_grant %s; gp_tall_cause %s" % (pu1, put))
    # Q10
    # [R0582 (A-4.D1, CC-15.12 row 6): the sites are am_fb_rpi4_flip (am_fb_rpi4.c) and fc_start's filling (main.c); the publication holds none]
    fl_ = func(c, 'am_fb_rpi4_flip') or ''; pc = func(c, 'am_fb_rpi4_fc_publish_closing') or ''; fs_ = func(mn, 'fc_start') or ''
    n10 = len(re.findall(r'\(uintptr_t\)am_fb_rpi4_clean_rows\(fb\) \* \(uintptr_t\)fb->pitch', fl_ + pc))
    n10m = len(re.findall(r'fc_ctl_fill_clean\([^;]*\(uint64_t\)am_fb_rpi4_clean_rows\(&g_fb\) \* g_fb\.pitch', fs_))
    bad10 = re.findall(r',\s*\(uintptr_t\)fb->height \* \(uintptr_t\)fb->pitch\)', fl_ + pc) + re.findall(r'fc_ctl_fill_clean\([^;]*g_fb\.height\s*\*\s*g_fb\.pitch', fs_)
    cr = func(h, 'am_fb_rpi4_clean_rows') or ''
    P('Q10', n10 == 1 and n10m == 1 and not re.search(r'clean_rows', pc) and not bad10 and '2u * AM_FB_RPI4_TALL_LINES' in cr and 'fb->height' in cr,
      'the clean length is clean_rows x pitch at its 2 sites (am_fb_rpi4_flip %d, fc_start\'s filling %d; R0582: the publication none), never height x pitch (%d); clean_rows = tall ? 2 x TALL_LINES : height' % (n10, n10m, len(bad10)))
    # Q11
    lits = re.findall(r'"((?:[^"\\]|\\.)*)"', c)
    old = sum(len(re.findall(r'\[R0579\] presented area', strip(root, os.path.relpath(os.path.join(dp, f), root)))) for dp, _, fs in os.walk(os.path.join(root, 'src')) for f in fs if f.endswith(('.c', '.h')))
    P('Q11', lits.count('[R0581] presented area: ') == 1 and old == 0 and '[R0581]' not in mn, 'the prefix "[R0581] presented area: " is one literal of am_fb_rpi4.c; no [R0579] line in src (%d)' % old)
    # Q12
    fp = func(c, 'fb_on_line_panel') or ''; la = func(c, 'am_fb_rpi4_panel_latch') or ''
    ok12 = '(top - am_fb_rpi4_panel_top(fb)) >> 1' in fp and 'am_fb_rpi4_panel_top(fb) ^ AM_FB_PANEL_SHOWN_X' in la and not re.search(r'\bAM_FB_PANEL_TOP\b', c)
    P('Q12', ok12, "the panel's source row and the latch's word through am_fb_rpi4_panel_top(fb); AM_FB_PANEL_TOP not named in am_fb_rpi4.c")
    return res

def report(res, quiet=False):
    for n, ok, msg in res:
        if not quiet: print('  [%s] %s: %s' % ('PASS' if ok else 'FAIL', n, msg))
    return all(ok for _, ok, _ in res)

MUT = [
 ('Q1', FB_H, '/* AHRM node0085: "Vertical Blank Stop $1D (29)"', '/* AHRM: "Vertical Blank Stop $1D (29)"'),
 ('Q1', MAIN, '#include "am_fb_rpi4.h"', '#include "am_fb_rpi4.h"\n#undef AM_FB_PANEL_TOP_TALL\n#define AM_FB_PANEL_TOP_TALL 150u'),
 ('Q2', MAIN, 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb),', 'guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE,'),
 ('Q3', MAIN, '        am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32);', '        am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32); g_fb.tall = 1u;'),
 ('Q4', FB_C, '    fb->tall = am_fb_rpi4_tall_for_height(fb->height);', '    fb->tall = am_fb_rpi4_tall_for_height(am_fb_rpi4_req_height(g_req_rung));'),
 ('Q5', FB_C, '#define FB_FIRST_RUNG 3u\n#else\n#define FB_FIRST_RUNG 2u', '#define FB_FIRST_RUNG 3u\n#else\n#define FB_FIRST_RUNG 3u'),
 ('Q6', FB_C, '                if (fb->geom_tall == 0u) {\n                    fb->geom_tall = (ev', '                if (1) {\n                    fb->geom_tall = (ev'),
 ('Q7', FB_C, '    unsigned woven;\n\n#ifdef AM_CORES_FRAME_HASH', '    unsigned woven;\n\n    if (fb == NULL) {\n        return;\n    }\n#ifdef AM_CORES_FRAME_HASH'),
 ('Q8', FB_C, '        uint32_t nh = (head < fb->width) ? head : fb->width;\n', '        uint32_t nh = fb->width;\n'),
 ('Q9', FB_C, '    puts(", height=");\n    putu(fb->height);', '    puts(", height=");\n    putu(AM_FB_RPI4_REQ_HEIGHT);'),
 ('Q10', FB_C, '    fb_clean_lines((uintptr_t)fb->base + back_off,\n                   (uintptr_t)am_fb_rpi4_clean_rows(fb) * (uintptr_t)fb->pitch);', '    fb_clean_lines((uintptr_t)fb->base + back_off,\n                   (uintptr_t)fb->height * (uintptr_t)fb->pitch);'),
 ('Q10', MAIN, '(uint64_t)am_fb_rpi4_clean_rows(&g_fb) * g_fb.pitch,', '(uint64_t)g_fb.height * g_fb.pitch,'),   # R0582 (CC-15.12 row 6): the filling's length height x pitch
 ('Q11', FB_C, '    puts("[R0581] presented area: ");', '    puts("[R0579] presented area: ");'),
 ('Q12', FB_C, '(am_fb_rpi4_panel_top(fb) ^ AM_FB_PANEL_SHOWN_X)', '(AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X)'),
]

def selftest():
    ok_all = True
    res = checks(REPO)
    base_ok = report(res)
    print('  real tree: %s' % ('all of Q1-Q12 pass' if base_ok else 'a check FAILS on the real tree'))
    ok_all &= base_ok
    for chk, rel, old, new in MUT:
        d = tempfile.mkdtemp(prefix='r0581_qchk.', dir=os.environ.get('TMPDIR'))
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
        ok = selftest(); print('check_full_height --selftest: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
    root = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else REPO
    ok = report(checks(root)); print('check_full_height: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
