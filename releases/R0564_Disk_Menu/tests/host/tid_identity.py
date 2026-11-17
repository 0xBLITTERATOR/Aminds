#!/usr/bin/env python3
# R0564 T-ID, the identity form (ADR-0086 Amendment A1.7 revision 2; spec revision 3 delta revision 2, 10.2's T-ID row; the blind
# Gate 2 of A1, conditions C-1 and C-2). tid_compare.py stays as the record of the ratified form's comparison and its failure.
#
#   python3 -I tid_identity.py BASE_LST BASE_NM ON_LST ON_NM      exit 0 PASS, 1 FAIL, 2 input error
#   python3 -I tid_identity.py --selftest BASE_LST BASE_NM        every mutant must FAIL and the base must PASS against itself
#
# BASE_LST / ON_LST: `aarch64-none-elf-objdump -d` (RAW words shown: no --no-show-raw-insn) of the whole ELF.
# BASE_NM / ON_NM:   `aarch64-none-elf-nm -n` of the same ELF.
#
# The rules:
#  (S) the symbol: exactly ONE symbol in the symbol table whose name matches ^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$ (so fb_on_line,
#      fb_on_line.lto_priv.0, fb_on_line.isra.0 match; fb_on_line_panel does not), in each ELF, and the listing holds that function.
#  (W) the words: the same number of instructions, and every instruction word EQUAL RAW, except the words that form a data address:
#      an `adrp xN` and each later `add xM, xN, #imm` / load / store `[xN, #imm]` that completes it inside the function (before xN is
#      written again). For those, the word with its address field masked (adrp: immlo and immhi; add/load/store: imm12) must be equal,
#      AND the address page + lo12 resolved through the symbol table (the greatest symbol at or below it) must give the SAME
#      symbol+offset in both builds. An adrp none of whose completions is found is compared raw. A branch to a target outside the
#      function (none in fb_on_line today, a leaf) is compared by its masked word and the target's symbol+offset.
#  (A) the layout: the same entry address modulo 64.
#  (R) the reach: in the ON listing, no branch of any kind (b, bl, b.cond, cbz/cbnz, tbz/tbnz) in ANY function other than fb_on_line
#      itself has fb_on_line's entry as its target. fb_on_line's own internal branches, and every other function's internal branches,
#      are not matched (C-1). Taking its address (adrp/add) is allowed: it is how the sink and the panel's pointer reach it.
import bisect
import re
import sys

FN_NAME = re.compile(r'^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$')
HDR = re.compile(r'^([0-9a-f]+) <([^>]+)>:$')
INS = re.compile(r'^\s*([0-9a-f]+):\t([0-9a-f]{8}) \t([^\t]+)(?:\t(.*))?$')
TGT = re.compile(r'\b([0-9a-f]+) <[^>]+>')
XREG = re.compile(r'^\s*([xw])(\d+)\b')
BRANCH = re.compile(r'^(b|bl|b\.[a-z]+|cbz|cbnz|tbz|tbnz)$')
DATA_TYPES = set('bBdDrRgGsSvV')


def parse_listing(text):
    """name -> {'addr': entry, 'ins': [(addr, word, mnem, ops)]}, in listing order."""
    fns, cur = {}, None
    for line in text.splitlines():
        m = HDR.match(line)
        if m:
            cur = {'addr': int(m.group(1), 16), 'ins': []}
            fns[m.group(2)] = cur
            continue
        if cur is None:
            continue
        m = INS.match(line)
        if m:
            cur['ins'].append((int(m.group(1), 16), int(m.group(2), 16), m.group(3).strip(), (m.group(4) or '').split('//')[0].strip()))
    return fns


def parse_nm(text):
    syms = []
    for line in text.splitlines():
        p = line.split()
        if len(p) == 3:
            syms.append((int(p[0], 16), p[1], p[2]))
    syms.sort()
    return syms


def resolver(syms):
    data = [(a, n) for a, t, n in syms if t in DATA_TYPES]
    addrs = [a for a, _ in data]

    def res(addr):
        i = bisect.bisect_right(addrs, addr) - 1
        if i < 0:
            return '?+0x%x' % addr
        return '%s+0x%x' % (data[i][1], addr - data[i][0])
    return res


def text_resolver(syms):
    text = [(a, n) for a, t, n in syms if t in 'tTwW']
    addrs = [a for a, _ in text]

    def res(addr):
        i = bisect.bisect_right(addrs, addr) - 1
        return '?' if i < 0 else '%s+0x%x' % (text[i][1], addr - text[i][0])
    return res


def adrp_page(addr, word):
    immlo = (word >> 29) & 3
    immhi = (word >> 5) & 0x7FFFF
    imm = (immhi << 2) | immlo
    if imm & (1 << 20):
        imm -= 1 << 21
    return (addr & ~0xFFF) + (imm << 12)


def ldst_imm12(word, mnem):
    # unsigned-offset load/store: imm12 scaled by the access size (bits 31:30 for the integer forms)
    size = (word >> 30) & 3
    scale = size if mnem not in ('ldrb', 'strb', 'ldrsb') else 0
    if mnem in ('ldrh', 'strh', 'ldrsh'):
        scale = 1
    return ((word >> 10) & 0xFFF) << scale


MASK_ADRP = ~((0x7FFFF << 5) | (3 << 29)) & 0xFFFFFFFF
MASK_IMM12 = ~(0xFFF << 10) & 0xFFFFFFFF
MASK_B26 = 0xFC000000
MASK_B19 = ~(0x7FFFF << 5) & 0xFFFFFFFF


def normalise(fn, res_data, res_text):
    """Per instruction: ('raw', word) or ('addr', masked word, symbol+offset) or ('ext', masked word, target)."""
    out = []
    ins = fn['ins']
    lo, hi = fn['addr'], (ins[-1][0] + 4) if ins else fn['addr']
    pages = {}                      # register number -> (index of the adrp, page)
    completed = {}                  # adrp index -> [resolved]
    for k, (a, w, mn, ops) in enumerate(ins):
        regs = re.findall(r'\b[xw](\d+)\b', ops)
        entry = ('raw', w)
        if mn == 'adrp':
            r = XREG.match(ops)
            pages[r.group(2)] = (k, adrp_page(a, w))
            entry = ('adrp', k)
        elif mn == 'add' and re.match(r'x(\d+), x(\d+), #0x[0-9a-f]+$', ops) and re.match(r'x(\d+), x(\d+)', ops).group(2) in pages:
            src = re.match(r'x(\d+), x(\d+)', ops).group(2)
            ai, page = pages[src]
            addr = page + ((w >> 10) & 0xFFF)
            completed.setdefault(ai, []).append(res_data(addr))
            entry = ('addr', w & MASK_IMM12, res_data(addr))
        elif re.match(r'^(ldr|str|ldrb|strb|ldrh|strh|ldrsw|ldrsb|ldrsh)$', mn):
            m = re.search(r'\[x(\d+), #(0x[0-9a-f]+|\d+)\]$', ops)
            if m and m.group(1) in pages:
                ai, page = pages[m.group(1)]
                addr = page + ldst_imm12(w, mn)
                completed.setdefault(ai, []).append(res_data(addr))
                entry = ('addr', w & MASK_IMM12, res_data(addr))
        elif BRANCH.match(mn):
            t = TGT.search(ops)
            if t:
                ta = int(t.group(1), 16)
                if not (lo <= ta < hi):
                    mask = MASK_B26 if mn in ('b', 'bl') else MASK_B19
                    entry = ('ext', w & mask, res_text(ta))
        # a register written by any instruction other than the completing ones ends its adrp's reach
        d = XREG.match(ops)
        if d and mn != 'adrp' and not mn.startswith('st') and not mn.startswith('cmp') and not BRANCH.match(mn) and entry[0] != 'addr':
            pages.pop(d.group(2), None)
        out.append(entry)
    final = []
    for k, e in enumerate(out):
        if e[0] == 'adrp':
            w = ins[k][1]
            final.append(('addr', w & MASK_ADRP, tuple(completed[k])) if k in completed else ('raw', w))
        else:
            final.append(e)
    return final


def the_fn(lst, nm, label, errs):
    names = sorted({n for a, t, n in nm if t in 'tTwW' and FN_NAME.match(n)})
    if len(names) != 1:
        errs.append('(S) %s: %d symbols match ^fb_on_line(\\.[A-Za-z_]+\\.[0-9]+)*$ (%s), want exactly one' % (label, len(names), ', '.join(names)))
        return None, None
    if names[0] not in lst:
        errs.append('(S) %s: the symbol %s is not a function of the listing' % (label, names[0]))
        return None, None
    return names[0], lst[names[0]]


def compare(base_lst_t, base_nm_t, on_lst_t, on_nm_t):
    errs, notes = [], []
    bl, bn = parse_listing(base_lst_t), parse_nm(base_nm_t)
    ol, on = parse_listing(on_lst_t), parse_nm(on_nm_t)
    bname, bf = the_fn(bl, bn, 'base', errs)
    oname, of = the_fn(ol, on, 'on', errs)
    if errs:
        return errs, notes
    notes.append('(S) one symbol each: base %s at 0x%x, on %s at 0x%x' % (bname, bf['addr'], oname, of['addr']))
    # (A)
    if bf['addr'] % 64 != of['addr'] % 64:
        errs.append('(A) entry modulo 64 differs: base 0x%x (%d), on 0x%x (%d)' % (bf['addr'], bf['addr'] % 64, of['addr'], of['addr'] % 64))
    else:
        notes.append('(A) entry modulo 64 equal (%d)' % (bf['addr'] % 64))
    # (W)
    if len(bf['ins']) != len(of['ins']):
        errs.append('(W) instruction count differs: base %d, on %d' % (len(bf['ins']), len(of['ins'])))
    else:
        nb = normalise(bf, resolver(bn), text_resolver(bn))
        no = normalise(of, resolver(on), text_resolver(on))
        bad, addrw = [], 0
        for k, (x, y) in enumerate(zip(nb, no)):
            if x != y:
                bad.append('+0x%x: base %s %s | on %s %s' % (4 * k, bf['ins'][k][2], bf['ins'][k][3], of['ins'][k][2], of['ins'][k][3]))
            elif x[0] == 'addr':
                addrw += 1
        raw_diff = sum(1 for (x, y) in zip(bf['ins'], of['ins']) if x[1] != y[1])
        if bad:
            errs.append('(W) %d instruction(s) differ beyond the data-address rule: %s' % (len(bad), '; '.join(bad[:12])))
        else:
            notes.append('(W) %d instructions; %d raw words differ, all of them data-address words resolving to the same symbol+offset '
                         '(%d data-address words in all)' % (len(bf['ins']), raw_diff, addrw))
            for k, e in enumerate(no):
                if e[0] == 'addr' and of['ins'][k][2] != 'adrp':
                    notes.append('    +0x%x %s -> %s' % (4 * k, of['ins'][k][2], e[2]))
    # (R)
    entry = of['addr']
    reach = []
    for name, fn in ol.items():
        if name == oname:
            continue
        for a, w, mn, ops in fn['ins']:
            if BRANCH.match(mn):
                t = TGT.search(ops)
                if t and int(t.group(1), 16) == entry:
                    reach.append('%s at 0x%x: %s %s' % (name, a, mn, ops))
    if reach:
        errs.append('(R) %d branch(es) from other functions to fb_on_line\'s entry: %s' % (len(reach), '; '.join(reach[:8])))
    else:
        notes.append('(R) no branch from any other function to fb_on_line\'s entry 0x%x' % entry)
    return errs, notes


def report(errs, notes):
    for n in notes:
        print('  [INFO] ' + n)
    for e in errs:
        print('  [FAIL] ' + e)
    print('T-ID (identity): %s' % ('PASS' if not errs else 'FAIL'))
    return 0 if not errs else 1


# ------------------------------------------------------------------ the selftest's mutants
def fn_block(text, name):
    """(start line index of the header, end line index exclusive) of function `name` in a listing."""
    lines = text.splitlines()
    for i, l in enumerate(lines):
        m = HDR.match(l)
        if m and m.group(2) == name:
            j = i + 1
            while j < len(lines) and lines[j].strip() != '' and not HDR.match(lines[j]):
                j += 1
            return lines, i, j
    return lines, None, None


def set_word(line, word):
    m = INS.match(line)
    return line.replace('\t%s \t' % m.group(2), '\t%08x \t' % word, 1)


def mutants(lst, nm):
    """Yield (name, mutated listing, mutated nm); every one must FAIL."""
    nmp = parse_nm(nm)
    name = [n for a, t, n in nmp if t in 'tTwW' and FN_NAME.match(n)][0]
    fl = parse_listing(lst)
    fn = fl[name]
    entry = fn['addr']
    lines, i, j = fn_block(lst, name)
    # M1: one register changed: bit 0 of the function's first ldrh word (its Rt field: another register)
    k = next(n for n in range(i + 1, j) if INS.match(lines[n]) and INS.match(lines[n]).group(3) == 'ldrh')
    w = int(INS.match(lines[k]).group(2), 16)
    l2 = lines[:]
    l2[k] = set_word(lines[k], w ^ 1)
    yield 'M1 one register changed', '\n'.join(l2) + '\n', nm
    # M2: the entry moved by 8 bytes (every address of the function and its symbol shifted)
    def shift(l, d):
        m = HDR.match(l)
        if m:
            return '%016x <%s>:' % (int(m.group(1), 16) + d, m.group(2))
        m = INS.match(l)
        if m:
            return l.replace('%x:' % int(m.group(1), 16), '%x:' % (int(m.group(1), 16) + d), 1)
        return l
    l2 = lines[:i] + [shift(l, 8) for l in lines[i:j]] + lines[j:]
    nm2 = '\n'.join(('%016x %s %s' % (a + 8, t, n)) if n == name else ('%016x %s %s' % (a, t, n)) for a, t, n in nmp) + '\n'
    yield 'M2 entry moved by 8', '\n'.join(l2) + '\n', nm2
    # M3 / M4: a bl / a b to the entry from another function
    other = next(n for n, f in fl.items() if n != name and len(f['ins']) > 4)
    lo, oi, oj = fn_block(lst, other)
    a0 = fl[other]['ins'][1][0]
    for mn, enc in (('bl', 0x94000000), ('b', 0x14000000)):
        l2 = lo[:]
        off = ((entry - a0) >> 2) & 0x3FFFFFF
        l2[oi + 2] = '   %x:\t%08x \t%s\t%x <%s>' % (a0, enc | off, mn, entry, name)
        yield 'M%d a %s to the entry from %s' % (3 if mn == 'bl' else 4, mn, other), '\n'.join(l2) + '\n', nm
    # M5: a clone symbol beside it
    nm2 = nm + '%016x t fb_on_line.isra.0\n' % (entry + 0x10000)
    yield 'M5 a clone symbol fb_on_line.isra.0', lst, nm2
    # M5b: a .cold part beside it
    nm2 = nm + '%016x t fb_on_line.cold.0\n' % (entry + 0x10000)
    yield 'M5b a clone symbol fb_on_line.cold.0', lst, nm2
    # M6: an adrp+add pair re-pointed to another .bss symbol (the add's imm12 moved to another symbol on the same page, or the page too)
    res = resolver(nmp)
    for n in range(i + 1, j):
        m = INS.match(lines[n])
        if m and m.group(3) == 'adrp':
            a = int(m.group(1), 16)
            wa = int(m.group(2), 16)
            page = adrp_page(a, wa)
            n2 = n + 1
            m2 = INS.match(lines[n2])
            if not (m2 and m2.group(3) == 'add'):
                continue
            target = page + ((int(m2.group(2), 16) >> 10) & 0xFFF)
            here = res(target).split('+')[0]
            cands = [(sa, sn) for sa, st, sn in nmp if st in 'bB' and sn != here and sa != target]
            sa, sn = min(cands, key=lambda c: abs(c[0] - target))
            newpage = sa & ~0xFFF
            imm = (newpage - (a & ~0xFFF)) >> 12
            wa2 = (wa & MASK_ADRP) | ((imm & 3) << 29) | (((imm >> 2) & 0x7FFFF) << 5)
            wb2 = (int(m2.group(2), 16) & MASK_IMM12) | ((sa & 0xFFF) << 10)
            l2 = lines[:]
            l2[n] = set_word(lines[n], wa2)
            l2[n2] = set_word(lines[n2], wb2)
            yield 'M6 the LUT pair re-pointed to %s' % sn, '\n'.join(l2) + '\n', nm
            # M7: the same symbol, another offset
            l2 = lines[:]
            l2[n2] = set_word(lines[n2], int(m2.group(2), 16) + (4 << 10))
            yield 'M7 the LUT pair at +4', '\n'.join(l2) + '\n', nm
            break
    # M8: an instruction count changed (one nop appended inside the function)
    l2 = lines[:j] + ['   %x:\td503201f \tnop' % (fn['ins'][-1][0] + 4)] + lines[j:]
    yield 'M8 one instruction added', '\n'.join(l2) + '\n', nm


def main(argv):
    if len(argv) == 4 and argv[1] == '--selftest':
        lst, nm = open(argv[2]).read(), open(argv[3]).read()
        errs, notes = compare(lst, nm, lst, nm)
        if errs:
            print('[FAIL] selftest: the base does not pass against itself: ' + '; '.join(errs))
            return 1
        print('[PASS] selftest: the base passes against itself (its internal branches are not matched by (R))')
        ok = True
        for name, l2, n2 in mutants(lst, nm):
            e2, _ = compare(lst, nm, l2, n2)
            if e2:
                print('[PASS] selftest: %s -> FAIL (%s)' % (name, e2[0][:140]))
            else:
                print('[FAIL] selftest: %s PASSED' % name)
                ok = False
        return 0 if ok else 1
    if len(argv) != 5:
        print('usage: tid_identity.py BASE_LST BASE_NM ON_LST ON_NM | --selftest BASE_LST BASE_NM')
        return 2
    errs, notes = compare(*(open(p).read() for p in argv[1:5]))
    return report(errs, notes)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
