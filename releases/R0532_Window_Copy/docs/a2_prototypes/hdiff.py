#!/usr/bin/env python3
"""Normalised disassembly diff of the 68000 handlers (symbols handle_*) between two images.
Normalisation: addresses and encodings removed; comments removed; branch/call/adrp targets kept as <symbol+offset> only; an immediate
that is added to / used as an offset from an adrp-defined register (a link-time address) is masked. Two handlers are equal when their
normalised instruction lists are equal. usage: hdiff.py a.dis b.dis"""
import re, sys
LINE = re.compile(r'^\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$')
HDR = re.compile(r'^[0-9a-f]+ <(.*)>:$')

def strip(name):
    return re.sub(r'(\.(lto_priv|isra|constprop|part|cold)\.\d+)+$', '', name)

def load(path):
    funcs = {}
    cur = None
    for ln in open(path):
        h = HDR.match(ln.rstrip('\n'))
        if h:
            cur = strip(h.group(1)) if h.group(1).startswith('handle_') else None
            if cur is not None:
                funcs[cur] = []
            continue
        if cur is None:
            continue
        m = LINE.match(ln)
        if not m:
            continue
        mn, ops = m.group(2), m.group(3)
        ops = re.sub(r'\s*//.*$', '', ops).strip()
        funcs[cur].append((mn, ops))
    return funcs

def norm(ins):
    out = []
    taint = set()
    for mn, ops in ins:
        # targets: "898d4 <sym+0x14>" -> "<sym+0x14>" with the lto/isra suffixes dropped from the symbol
        ops2 = re.sub(r'\b[0-9a-f]{4,}\s+<([^>]+)>', lambda m: '<' + re.sub(r'(\.(lto_priv|isra|constprop|part|cold)\.\d+)+', '', m.group(1)) + '>', ops)
        regs = re.findall(r'\b[xw]\d+\b', ops2)
        if mn == 'adrp':
            r = regs[0]
            taint.add('x' + r[1:])
            sym = re.search(r'<[^>]+>', ops2)
            out.append('adrp ' + r + ' ' + (sym.group(0) if sym else 'X'))
            continue
        # a masked immediate when an address-tainted register is the base or the addend
        if taint and re.search(r'#0x[0-9a-f]+|#\d+', ops2):
            base = None
            m = re.search(r'\[(x\d+)', ops2)
            if m:
                base = m.group(1)
            elif mn == 'add' and len(regs) >= 2:
                base = 'x' + regs[1][1:]
            if base in taint:
                ops2 = re.sub(r'#0x[0-9a-f]+|#\d+', '#ADDR', ops2)
        # a write to a register clears its taint
        if regs and mn not in ('str', 'strb', 'strh', 'stp', 'cmp', 'tst', 'cbz', 'cbnz', 'tbz', 'tbnz', 'bl', 'b', 'br', 'blr', 'ret', 'ccmp') and not mn.startswith('b.'):
            taint.discard('x' + regs[0][1:])
        out.append(mn + ' ' + ops2)
    return out

def main(a, b, verbose=False):
    A, B = load(a), load(b)
    na = {k: norm(v) for k, v in A.items()}
    nb = {k: norm(v) for k, v in B.items()}
    common = sorted(set(na) & set(nb))
    diff = [k for k in common if na[k] != nb[k]]
    return len(A), len(B), len(common), diff

if __name__ == '__main__':
    la, lb, lc, d = main(sys.argv[1], sys.argv[2])
    print('handlers: %d / %d, common %d, differing %d' % (la, lb, lc, len(d)))
    if len(sys.argv) > 3:
        print('\n'.join(d))
