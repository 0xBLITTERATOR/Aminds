#!/usr/bin/env python3
"""check_visible_area.py - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt
3, P1-P15: R0550's P1-P11 carried over to the three rungs, plus P12-P15). Model in force: Opus 5.5.
Structural checks that pin what a test cannot. Comment-blind (gcc -fpreprocessed -dD -E -P keeps directives and string literals, strips comments).
  usage: check_visible_area.py [ROOT]            run P1-P15 on the tree at ROOT (default: this repository); exit 0 only if all pass
         check_visible_area.py --selftest        run P1-P15 on the real tree (must pass) and one scratch mutant per check (each must FAIL its own check)
Deviations from the spec's wording, recorded in docs/gate3/gate3_implementation_notes.txt: P3 requires pres_first, head_cols and tail_cols in every sink
(the spec's (4b) also lists pres_cols; the sinks read head_cols / tail_cols, which the header defines THROUGH pres_cols, and naming pres_cols in a sink
would be dead code) and forbids pad_cols there (no sink writes the pad); P2's literal ban is the decimal one (the hex 0x48 / 0x36 / 0x0F ban lives in
tests/check_display_window_spelling.sh (3b), scoped to the three files this release edits).
R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; R0581
specs/full_height.txt section 4). Amended IN PLACE, no new check: P5 reads the [R0581] literals (FH-6.1, FH-6.2), P9 the first rung FB_FIRST_RUNG (FH-5.2),
P14 admits the black at vpos 311's bound nh (head capped at the width, FH-2.3b), P15 the granted height; the anchors of the mutants of P2, P3, P4, P6 and P9
re-pointed to the moved text.
"""
import os, re, subprocess, sys, shutil, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
FB_H, FB_C, MAIN = 'src/hal/rpi4/am_fb_rpi4.h', 'src/hal/rpi4/am_fb_rpi4.c', 'src/hal/rpi4/main.c'
RPI4 = 'src/hal/rpi4'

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

NAMES = ['AM_FB_RPI4_HB_SCREEN_CCK', 'AM_FB_RPI4_HB_END_CCK', 'AM_FB_RPI4_HB_START_CCK', 'AM_FB_RPI4_LINE_PERIODS', 'AM_FB_RPI4_BLANK_END_PERIOD',
         'AM_FB_RPI4_BLANK_START_PERIOD', 'AM_FB_RPI4_PRES_FIRST_PERIOD', 'AM_FB_RPI4_PRES_PERIODS', 'AM_FB_RPI4_PRES_MARGIN_PERIODS',
         'AM_FB_RPI4_MID_BORDER_LORES', 'AM_FB_RPI4_MID_MARGIN_PERIODS', 'AM_FB_RPI4_MID_FIRST_PERIOD', 'AM_FB_RPI4_MID_PERIODS',
         'AM_FB_RPI4_REQ_WIDTH', 'AM_FB_RPI4_REQ_WIDTH_MID', 'AM_FB_RPI4_REQ_WIDTH_STD']
DEC_BAN = r'(^|[^0-9A-Za-z_.])(186|938|908|784|722|969|242|672|666|670|914|913)[uUlL]*([^0-9A-Za-z_]|$)'

def statements(code):
    """the stripped text cut into statements at ';' (a _Static_assert spanning lines is one statement)"""
    return code.split(';')

def checks(root):
    res = []
    def P(n, ok, msg): res.append((n, bool(ok), msg))
    h, c, mn = strip(root, FB_H), strip(root, FB_C), strip(root, MAIN)
    hraw = open(os.path.join(root, FB_H), encoding='utf-8').read()
    # P1 the constants are #defined once each, in the header; the block carries node004C and node006F; PRES_BORDER_LORES is retired everywhere
    cnt = {}; border = 0
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            if f.endswith(('.c', '.h', '.S')):
                t = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
                for n in NAMES:
                    k = len(re.findall(r'^[ \t]*#[ \t]*define[ \t]+' + n + r'\b', t, re.M))
                    if k: cnt.setdefault(n, []).append((os.path.relpath(os.path.join(dp, f), root), k))
                border += len(re.findall(r'\bAM_FB_RPI4_PRES_BORDER_LORES\b', strip(root, os.path.relpath(os.path.join(dp, f), root)))) if f.endswith(('.c', '.h')) else 0
    pc = func(h, 'am_fb_rpi4_pres_cols') or ''
    table = 'AM_FB_RPI4_PRES_PERIODS' in pc and 'AM_FB_RPI4_MID_PERIODS' in pc and not re.search(r'2u\s*\*', pc)   # MV31's structural pin: the table form, not 640 + 2 x margin
    ok1 = all(cnt.get(n) == [(FB_H, 1)] for n in NAMES) and 'node004C' in hraw and 'node006F' in hraw and border == 0 and table
    P('P1', ok1, 'the %d constants are #defined once each in %s, the block cites node004C and node006F, PRES_BORDER_LORES is used nowhere, pres_cols is the table form (%s; border %d; table %s)'
      % (len(NAMES), FB_H, {n: cnt.get(n) for n in NAMES if cnt.get(n) != [(FB_H, 1)]} or 'ok', border, table))
    # P2 no bare decimal literal of the band, the rungs or the line in src/hal/rpi4, outside the AM_FB_RPI4_ definitions and the R0579-PIN asserts
    bad = []
    for dp, _, fs in os.walk(os.path.join(root, RPI4)):
        for f in sorted(fs):
            if not f.endswith(('.c', '.h')): continue
            rel = os.path.relpath(os.path.join(dp, f), root)
            for st in statements(strip(root, rel)):
                s2 = '\n'.join(l for l in st.splitlines() if not re.match(r'\s*#\s*define\s+AM_FB_RPI4_', l))
                k = s2.find('_Static_assert')
                if k >= 0 and '"R0579-PIN' in s2[k:]: s2 = s2[:k]   # the pin statement itself is exempt (the text before it in the chunk is not)
                if re.search(DEC_BAN, s2, re.M): bad.append('%s: %s' % (rel, re.search(DEC_BAN, s2, re.M).group(0).strip()))
    P('P2', not bad, 'no bare literal 186 938 908 784 722 969 242 672 666 670 914 913 in src/hal/rpi4 outside the definitions and the R0579-PIN asserts (%s)' % (bad[:5] or 'none'))
    # P3 the three sinks name pres_first, head_cols, tail_cols and never pad_cols
    ok3 = True; why = []
    for code, fn in ((c, 'fb_on_line'), (mn, 'efficient_on_line'), (mn, 'lut_on_line')):
        b = func(code, fn)
        if b is None: ok3 = False; why.append(fn + ' not found'); continue
        for hlp in ('am_fb_rpi4_pres_first(', 'am_fb_rpi4_head_cols(', 'am_fb_rpi4_tail_cols('):
            if hlp not in b: ok3 = False; why.append('%s lacks %s' % (fn, hlp))
        if 'am_fb_rpi4_pad_cols(' in b: ok3 = False; why.append(fn + ' names pad_cols')
    P('P3', ok3, 'fb_on_line, efficient_on_line, lut_on_line name pres_first, head_cols, tail_cols and not pad_cols (%s)' % (why or 'ok'))
    # P4 the copy call
    m = re.search(r'guest_set_present_window\s*\(([^;]*)\)\s*;', mn, re.S)
    P('P4', m and all(k in m.group(1) for k in ('am_fb_rpi4_copy_lines(&g_fb)', 'am_fb_rpi4_copy_first(&g_fb)', 'am_fb_rpi4_copy_periods(&g_fb)')),
      'the copy call names am_fb_rpi4_copy_lines, _first and _periods')
    # P5 the boot line's literals exist once each, in am_fb_rpi4.c; main.c holds none and calls the function once; [R0550] is retired from src
    # R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-6.1, FH-6.2, specs/full_height.txt section 4): the prefix literal is
    # '[R0581] presented area: '; the WIDE form's blanking literal ends before its closing (the tall cause may follow it, "): " or "); "), so it is
    # ' black: horizontal blanking, AHRM node004C'; the narrow form's ' request; pitch=' is ' request; ' (the grant follows: 'granted width=', ', height=', ', pitch=';
    # ', height=' is not counted: the UNDERGRANT tall cause prints it too, FH-6.2 revision 3, so it is legitimately two literals);
    # main.c holds no '[R0581]'. Was: '[R0579] presented area: ', ' black: horizontal blanking, AHRM node004C); ', ' request; pitch=', '[R0579]' not in main.c.
    frags = ['[R0581] presented area: ', ", lines ", "; the AHRM's unblanked band (node004C), the standard window centred; machine data to period ",
             ", then the next row's periods ", ' black: horizontal blanking, AHRM node004C', '; the previous rectangle, ADR-0058 A3): ', ', the standard window only): ',
             'granted width=', ', pitch=', 'the firmware granted width=', ' request; ', 'the firmware granted virt_h=', ' request was refused', ' requested again; ',
             '-row request was also refused, ', ' rows requested', '; in force: virt_h=']
    lits = re.findall(r'"((?:[^"\\]|\\.)*)"', c)
    multi = [f for f in frags if sum(1 for l in lits if l == f) != 1]
    r0550 = sum(len(re.findall(r'\[R0550\] presented area', strip(root, os.path.relpath(os.path.join(dp, f), root)))) for dp, _, fs in os.walk(os.path.join(root, 'src')) for f in fs if f.endswith(('.c', '.h')))
    ok5 = not multi and '[R0581]' not in mn and len(re.findall(r'\bam_fb_rpi4_geom_print\s*\(', mn)) == 1 and r0550 == 0
    P('P5', ok5, 'the boot line literals exist once each in am_fb_rpi4.c; main.c holds none and calls am_fb_rpi4_geom_print once; no [R0550] line in src (%s; R0550 %d)' % (multi or 'ok', r0550))
    # P6 margin_periods read only in am_fb_rpi4_margin; written only in init (the clear and the grant)
    others = 0
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for f in fs:
            rel = os.path.relpath(os.path.join(dp, f), root)
            if f.endswith(('.c', '.h')) and rel not in (FB_H, FB_C):
                others += len(re.findall(r'\bmargin_periods\b', strip(root, rel)))
    hm = re.findall(r'\bmargin_periods\b', h)
    fmargin = func(h, 'am_fb_rpi4_margin') or ''
    cuses = re.findall(r'[^;\n]*\bmargin_periods\b[^;\n]*', c)
    init = func(c, 'am_fb_rpi4_init') or ''
    writes_ok = len(cuses) == 2 and all(re.search(r'->margin_periods\s*=[^=]', u) for u in cuses) and len(re.findall(r'\bmargin_periods\b', init)) == 2
    ok6 = others == 0 and len(hm) == 1 + len(re.findall(r'\bmargin_periods\b', fmargin)) and writes_ok
    P('P6', ok6, 'margin_periods is read only in am_fb_rpi4_margin and written only in am_fb_rpi4_init: other files %d, header %d, driver %d' % (others, len(hm), len(cuses)))
    # P7 the margin is assigned from the granted width, once; g_req_rung is not an argument of it
    calls = re.findall(r'am_fb_rpi4_margin_for_width\s*\(([^)]*)\)', c)
    ok7 = calls.count('fb->width') == 1 and all(a in ('fb->width', 'uint32_t granted_w') for a in calls)
    P('P7', ok7 and not any('g_req_rung' in a for a in calls), 'the margin is assigned from am_fb_rpi4_margin_for_width(fb->width) exactly once (%s)' % calls)
    # P8 the UNDERGRANT jump after fc_nbuf, before the boot clear; both rungs' digits assigned before it
    gotos = [mm.start() for mm in re.finditer(r'goto fc_request\s*;', init)]
    i_nbuf = init.find('fb->fc_nbuf = (n >= AM_FB_RPI4_FC_NMIN)'); i_clear = init.find('zero_len')
    i_wv = init.find('fb->geom_wide_virt_h = fb->fc_virt_h'); i_mv = init.find('fb->geom_mid_virt_h = fb->fc_virt_h')
    ok8 = len(gotos) == 2 and 0 <= i_nbuf < gotos[1] < i_clear and 0 <= i_wv < gotos[1] and 0 <= i_mv < gotos[1] and i_nbuf < i_wv and i_nbuf < i_mv
    P('P8', ok8, 'the UNDERGRANT jump follows fc_nbuf, precedes the boot clear; geom_wide_virt_h and geom_mid_virt_h are assigned before it (gotos %d)' % len(gotos))
    # P9 g_req_rung = 2 and g_fc_virt_req = WIDE_ROWS before the label fc_request:
    # R0581: A6 replaced this rule (FH-5.1, FH-5.2) - the first rung is FB_FIRST_RUNG (3 in a flip image, 2 otherwise) and the first request's rows follow it.
    # Was: g_req_rung = 2u and g_fc_virt_req = AM_FB_RPI4_WIDE_ROWS.
    lab = init.find('fc_request:')
    a = init.find('g_req_rung = FB_FIRST_RUNG'); b = init.find('g_fc_virt_req = (g_req_rung == 3u) ? AM_FB_RPI4_TALL_ROWS : AM_FB_RPI4_WIDE_ROWS')
    P('P9', lab > 0 and 0 <= a < lab and 0 <= b < lab, 'g_req_rung = FB_FIRST_RUNG and g_fc_virt_req = (rung 3 ? TALL_ROWS : WIDE_ROWS) are assigned at the top of init, before fc_request: (R0581: A6 replaced this rule)')
    # P10 every geom_fallback / geom_second assignment outside the top clear is guarded by == 0u
    ok10 = True; n10 = {}
    for fld in ('geom_fallback', 'geom_second'):
        n10[fld] = 0
        for mm in re.finditer(r'fb->' + fld + r'\s*=\s*([^;=][^;]*);', init):
            if mm.group(1).strip() == '0u': continue
            n10[fld] += 1
            pre = init[max(0, mm.start() - 80):mm.start()]
            if not re.search(r'if\s*\(\s*fb->' + fld + r'\s*==\s*0u\s*\)\s*\{\s*$', pre): ok10 = False
    P('P10', ok10 and n10 == {'geom_fallback': 2, 'geom_second': 2}, 'every assignment of geom_fallback and geom_second outside the top clear is guarded by == 0u (%s)' % n10)
    # P11 the zero-readback default names am_fb_rpi4_req_width(g_req_rung)
    m = re.search(r'fb->width\s*=\s*\(granted_w\s*!=\s*0u\)\s*\?\s*granted_w\s*:\s*([^;]*);', init)
    P('P11', m and 'am_fb_rpi4_req_width(g_req_rung)' in m.group(1) and 'AM_FB_RPI4_REQ_WIDTH' not in m.group(1),
      'the zero-readback default for fb->width is am_fb_rpi4_req_width(g_req_rung), not a constant')
    # P12 fb_on_line's first statement (after its declarations) is the hash tap, under AM_CORES_FRAME_HASH, before every return
    f12 = func(c, 'fb_on_line') or ''
    body = f12[f12.find('{') + 1:]
    stmts = [s for s in re.split(r'\n', body) if s.strip()]
    i = 0
    while i < len(stmts) and re.match(r'\s*(volatile\s+)?(const\s+)?[A-Za-z_][A-Za-z0-9_]*\s*\*?\s*[A-Za-z_][A-Za-z0-9_]*(\s*=\s*[^;]+)?;\s*$', stmts[i]) and not re.match(r'\s*(if|return)\b', stmts[i]):
        i += 1
    tail12 = '\n'.join(stmts[i:i + 4])
    P('P12', re.match(r'\s*#ifdef AM_CORES_FRAME_HASH\s*\n\s*if \(line != NULL\) \{\s*\n\s*bh_frame_row\(', tail12) is not None and f12.find('bh_frame_row(') < f12.find('return'),
      "fb_on_line's first statement after its declarations is the hash tap (#ifdef AM_CORES_FRAME_HASH ... bh_frame_row), before every return")
    # P13 fb_on_line holds exactly the colour[ forms "x + first" twice (the head) and "x" twice (the tail)
    idx = re.findall(r'\bcolour\s*\[\s*([^\]]*?)\s*\]', f12)
    P('P13', sorted(idx) == ['x', 'x', 'x + first', 'x + first'], 'fb_on_line indexes colour[x + first] twice and colour[x] twice, nothing else (%s)' % idx)
    # P14 no sink writes a column at or above head + tail: every store loop's bound is n, head, nu or nt; nt starts at tail; the tail's row starts at column head
    # R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-2.3b, specs/full_height.txt section 4): the tall frame's black at
    # vpos 311 writes line 312's head with a loop bounded by nh, and nh is head capped at the granted width (nh = (head < fb->width) ? head : fb->width): still
    # nothing at or past head + tail. A sink that bounds a loop by nh must assign it so. Was: the bounds n, head, nu, nt only.
    ok14 = True; why14 = []
    for code, fn in ((c, 'fb_on_line'), (mn, 'efficient_on_line'), (mn, 'lut_on_line')):
        b = func(code, fn) or ''
        bounds = re.findall(r'for\s*\([^;]*;\s*x\s*<\s*([A-Za-z_]+)', b)
        if not bounds or any(x not in ('n', 'head', 'nu', 'nt', 'nh') for x in bounds): ok14 = False; why14.append('%s bounds %s' % (fn, bounds))
        if 'nh' in bounds and not re.search(r'\bnh\s*=\s*\(\s*head\s*<\s*fb->width\s*\)\s*\?\s*head\s*:\s*fb->width\s*;', b): ok14 = False; why14.append(fn + ' nh not head capped at the width')
        if 'nt = tail;' not in b.replace('uint32_t nt = tail;', 'nt = tail;'): ok14 = False; why14.append(fn + ' nt not from tail')
        if not re.search(r'\(uintptr_t\)head \* 4u|\+ head;', b): ok14 = False; why14.append(fn + ' tail row not at column head')
    P('P14', ok14, 'every store loop of the three sinks is bounded by n, head, nu or nt (nt from tail), the tail written from column head: nothing at or past head + tail (%s)' % (why14 or 'ok'))
    # P15 geom_print's grant numbers are read from fb-> fields
    g1, g2 = func(c, 'gp_grant') or '', func(c, 'gp_narrow') or ''
    gp = func(c, 'am_fb_rpi4_geom_print') or ''
    pu = sorted(set(re.findall(r'putu\(([^)]*)\)', g1 + g2)))
    causes = re.findall(r'gp_cause\(puts, putu, ([^;]*)\);', gp)
    # R0581: A6 replaced this rule (FH-6.2, M3): gp_grant prints the granted HEIGHT from the struct too. Was: ['fb->pitch', 'fb->width'].
    ok15 = pu == ['fb->height', 'fb->pitch', 'fb->width'] and 'putu(fb->fc_virt_h)' in gp and 'putu(fb->fc_nbuf)' in gp and len(causes) == 3 \
        and all(re.search(r'fb->geom_(wide|mid)_virt_h, fb->geom_(wide|mid)_nbuf$', x.strip()) for x in causes)
    P('P15', ok15, "geom_print's grant numbers come from fb-> fields: gp_grant / gp_narrow print %s; in force fc_virt_h / fc_nbuf; the causes' digits geom_*_virt_h / _nbuf (%d calls)" % (pu, len(causes)))
    return res

def report(res, quiet=False):
    for n, ok, msg in res:
        if not quiet: print('  [%s] %s: %s' % ('PASS' if ok else 'FAIL', n, msg))
    return all(ok for _, ok, _ in res)

# one single-edit mutant per check: (check, file, old, new)
MUT = [
 ('P1', FB_H, '#define AM_FB_RPI4_MID_BORDER_LORES   8u', '#define AM_FB_RPI4_MID_BORDER_LORES   8u\n#define AM_FB_RPI4_PRES_BORDER_LORES 8u\nstatic const unsigned r0579_mut = AM_FB_RPI4_PRES_BORDER_LORES;'),
 ('P2', FB_C, '    head = am_fb_rpi4_head_cols(fb);\n    tail = am_fb_rpi4_tail_cols(fb);\n    if (win_row > nl ||',
               '    head = am_fb_rpi4_head_cols(fb);\n    tail = 938u - 908u;\n    if (win_row > nl ||'),
 ('P3', MAIN, '    head = am_fb_rpi4_head_cols(fb);\n    tail = am_fb_rpi4_tail_cols(fb);\n    if (win_row > nl || (win_row == nl && (tail == 0u || am_fb_rpi4_tall(fb)))) {\n        return;\n    }\n    if (tail != 0u && win_row != 0u && (win_row - 1u) * 2u + 1u < fb->height) {\n        /* the tail: row w writes line w-1\'s columns [head, head + tail), its own periods 0..tail-1 (black past units), below the granted width */\n        uint32_t nt = tail;\n        uint32_t nu;\n\n        row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row - 1u) * 2u) * fb->pitch) + head;\n        row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);\n        if (head + nt > fb->width) {\n            nt = (fb->width > head) ? fb->width - head : 0u;\n        }\n        nu = (line->units < nt) ? line->units : nt;\n        for (x = 0u; x < nu; x++) {\n            uint32_t c = (uint32_t)line->colour[x];',
                '    head = am_fb_rpi4_head_cols(fb);\n    tail = am_fb_rpi4_pres_cols(fb) - head - am_fb_rpi4_pad_cols(fb);\n    if (win_row > nl || (win_row == nl && (tail == 0u || am_fb_rpi4_tall(fb)))) {\n        return;\n    }\n    if (tail != 0u && win_row != 0u && (win_row - 1u) * 2u + 1u < fb->height) {\n        /* the tail: row w writes line w-1\'s columns [head, head + tail), its own periods 0..tail-1 (black past units), below the granted width */\n        uint32_t nt = tail;\n        uint32_t nu;\n\n        row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row - 1u) * 2u) * fb->pitch) + head;\n        row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);\n        if (head + nt > fb->width) {\n            nt = (fb->width > head) ? fb->width - head : 0u;\n        }\n        nu = (line->units < nt) ? line->units : nt;\n        for (x = 0u; x < nu; x++) {\n            uint32_t c = (uint32_t)line->colour[x];'),
 # R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; specs/full_height.txt section 4): the anchors of P2, P3 (fb_on_line's and
 # efficient_on_line's line guard reads nl = am_fb_rpi4_lines( and the tall frame, FH-2.3), P4 (the first-line argument is am_fb_rpi4_copy_first_line(&g_fb),
 # FH-4.1), P6 (A6's four geom_tall* clears follow geom_mid_nbuf) and P9 (g_req_rung = FB_FIRST_RUNG, FH-5.2) re-pointed to the moved text; each mutant is the
 # same edit as before. Was: the R0579 texts (AM_CHIPSET_PAL_STD_WINDOW_LINES guards, AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, geom_mid_nbuf then g_req_rung, g_req_rung = 2u).
 ('P4', MAIN, 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),', 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), AM_CHIPSET_PAL_STD_WINDOW_LINES,'),
 ('P5', MAIN, 'am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32);', 'am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32); uart0_puts("[R0550] presented area: x");'),
 ('P6', FB_C, '    fb->geom_tall_h = 0u;\n    g_req_rung', '    fb->geom_tall_h = 0u; fb->margin_periods = 16u;\n    g_req_rung'),
 ('P7', FB_C, 'am_fb_rpi4_margin_for_width(fb->width);  ', 'am_fb_rpi4_margin_for_width(am_fb_rpi4_req_width(g_req_rung));  '),
 ('P8', FB_C, '            fb->pitch_split = 0u;\n            goto fc_request;\n        }\n    }\n#endif', '            fb->pitch_split = 0u;\n        }\n    }\n#endif'),
 ('P9', FB_C, '    g_req_rung = FB_FIRST_RUNG;   /*', '    /*'),
 ('P10', FB_C, 'if (fb->geom_second == 0u) {\n                    fb->geom_second = 2u;', 'if (1) {\n                    fb->geom_second = 2u;'),
 ('P11', FB_C, ': am_fb_rpi4_req_width(g_req_rung);   /* R0550 (Gate 2 C3)', ': AM_FB_RPI4_REQ_WIDTH;   /* R0550 (Gate 2 C3)'),
 ('P12', FB_C, '    unsigned woven;\n\n#ifdef AM_CORES_FRAME_HASH', '    unsigned woven;\n\n    if (fb == NULL) {\n        return;\n    }\n#ifdef AM_CORES_FRAME_HASH'),
 ('P13', FB_C, '*(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = g_xrgb_lut[line->colour[x] & 0x0FFFu];', '*(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = g_xrgb_lut[line->colour[x + 1u] & 0x0FFFu];'),
 ('P14', FB_C, '                for (; x < nt; x++) {\n                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;\n                }',
               '                for (; x < AM_FB_RPI4_PRES_PERIODS; x++) {\n                    *(volatile uint32_t *)(trow + (uintptr_t)x * 4u) = 0u;\n                }'),
 ('P15', FB_C, '    puts("granted width=");\n    putu(fb->width);', '    puts("granted width=");\n    putu(AM_FB_RPI4_REQ_WIDTH);'),
]

def selftest():
    ok_all = True
    res = checks(REPO)
    base_ok = report(res)
    print('  real tree: %s' % ('all of P1-P15 pass' if base_ok else 'a check FAILS on the real tree'))
    ok_all &= base_ok
    for chk, rel, old, new in MUT:
        d = tempfile.mkdtemp(prefix='r0579_pchk.', dir=os.environ.get('TMPDIR'))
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
        ok = selftest(); print('check_visible_area --selftest: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
    root = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else REPO
    ok = report(checks(root)); print('check_visible_area: %s' % ('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
