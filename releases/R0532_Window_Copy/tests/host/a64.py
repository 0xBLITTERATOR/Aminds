#!/usr/bin/env python3
"""A tiny AArch64 interpreter for the subset of instructions that the board's LTO clone memcpy.isra.0 uses.
It executes the SHIPPED code (from `aarch64-none-elf-objdump -d`) on given (dest, src, n) and counts the instructions executed,
by path. Memory contents are not simulated (data is irrelevant to a copy's control flow); the addresses of every load/store are
recorded so natural-alignment can be checked. Fails loudly on any mnemonic it does not know."""
import re, sys

LINE = re.compile(r'^\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*?)(?:\s*//.*)?$')
M64 = (1 << 64) - 1

def load(dis, sym):
    ins = {}
    on = False
    for ln in open(dis):
        if re.match(r'^[0-9a-f]+ <' + re.escape(sym) + r'>:$', ln):
            on = True
            continue
        if on:
            if ln.strip() == '':
                break
            m = LINE.match(ln)
            if m:
                ins[int(m.group(1), 16)] = (m.group(2), m.group(3).strip())
    return ins

def reg(s):
    s = s.strip()
    if s in ('xzr', 'wzr'):
        return ('z', 64 if s[0] == 'x' else 32)
    if s == 'sp':
        return (31, 64)
    return (int(s[1:]), 64 if s[0] == 'x' else 32)

class CPU:
    def __init__(self):
        self.r = [0] * 32
        self.n = self.z = self.c = self.v = 0
        self.count = 0
        self.mem = []      # (kind, addr, size)
    def get(self, s):
        i, w = reg(s)
        if i == 'z':
            return 0
        v = self.r[i]
        return v if w == 64 else v & 0xFFFFFFFF
    def put(self, s, v):
        i, w = reg(s)
        if i == 'z':
            return
        self.r[i] = (v & M64) if w == 64 else (v & 0xFFFFFFFF)
    def addflags(self, a, b, carry_in, sub, w):
        mask = (1 << w) - 1
        a &= mask; b &= mask
        if sub:
            b2 = (~b) & mask
        else:
            b2 = b
        res_full = a + b2 + carry_in
        res = res_full & mask
        self.n = (res >> (w - 1)) & 1
        self.z = 1 if res == 0 else 0
        self.c = 1 if res_full > mask else 0
        sa = a >> (w - 1); sb = b2 >> (w - 1); sr = res >> (w - 1)
        self.v = 1 if (sa == sb and sr != sa) else 0
        return res
    def cond(self, c):
        n, z, cc, v = self.n, self.z, self.c, self.v
        t = {'eq': z == 1, 'ne': z == 0, 'cs': cc == 1, 'hs': cc == 1, 'cc': cc == 0, 'lo': cc == 0, 'mi': n == 1, 'pl': n == 0,
             'vs': v == 1, 'vc': v == 0, 'hi': cc == 1 and z == 0, 'ls': not (cc == 1 and z == 0), 'ge': n == v, 'lt': n != v,
             'gt': z == 0 and n == v, 'le': not (z == 0 and n == v), 'al': True}
        return t[c]

def val(cpu, s):
    s = s.strip()
    if s.startswith('#'):
        return int(s[1:], 0)
    return cpu.get(s)

def operand_shift(cpu, parts):
    """parts: [x, 'lsl #n'] etc. -> value.  R0532 A2 rev 2 (Gate 2 blind review, C5): a modifier this interpreter does not
    implement (asr, ror, uxtw, sxtw, uxtb, ..., or any extra operand) RAISES. It used to be ignored, and a permanent gate must
    not read a wrong count from an instruction it does not understand."""
    v = val(cpu, parts[0])
    if len(parts) > 2:
        raise RuntimeError('unsupported operand form: %r' % (parts,))
    if len(parts) > 1:
        m = re.fullmatch(r'(lsl|lsr)\s*#(\d+)', parts[1].strip())
        if not m:
            raise RuntimeError('unsupported operand modifier: %r' % (parts[1],))
        v = (v << int(m.group(2))) & M64 if m.group(1) == 'lsl' else v >> int(m.group(2))
    return v

def split(ops):
    out, cur, depth = [], '', 0
    for ch in ops:
        if ch == '[':
            depth += 1
        if ch == ']':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip()); cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return out

def memaddr(cpu, s):
    """'[x1, x3]' / '[x1]' / '[x4], #16' (post) / '[x1, #8]' -> address (and applies post-index)."""
    m = re.match(r'\[(\w+)(?:,\s*([^\]]+))?\](?:,\s*#(-?\d+))?(!)?$', s.strip())
    if not m:
        raise ValueError('a64.py: memory operand form not implemented: %r' % (s,))
    base, off, post, pre = m.group(1), m.group(2), m.group(3), m.group(4)
    a = cpu.get(base)
    if off:
        off = off.strip()
        if off.startswith('#'):
            a += int(off[1:], 0)
        else:
            p = [x.strip() for x in off.split(',')]
            a += operand_shift(cpu, p)   # raises on anything but a plain register or lsl/lsr
    ea = a & M64
    if post is not None:
        cpu.put(base, cpu.get(base) + int(post))
    if pre:
        cpu.put(base, ea)
    return ea

def run(ins, start, args, maxn=2000000, stop=None, regs=None, loadval=None):
    cpu = CPU()
    cpu.loadval = loadval or {}
    for i, a in enumerate(args):
        cpu.r[i] = a
    for k, v in (regs or {}).items():
        cpu.r[k] = v
    pc = start
    while True:
        if stop is not None and pc == stop:
            return cpu
        mn, ops = ins[pc]
        cpu.count += 1
        if cpu.count > maxn:
            raise RuntimeError('runaway')
        nxt = pc + 4
        p = split(ops) if ops else []
        if mn == 'ret':
            return cpu
        elif mn == 'nop':
            pass
        elif mn == 'mov':
            cpu.put(p[0], val(cpu, p[1]))
        elif mn in ('add', 'sub', 'orr', 'eor', 'and', 'ands', 'adds', 'subs'):
            a = val(cpu, p[1]); b = operand_shift(cpu, p[2:])
            w = reg(p[0])[1]
            if mn == 'add': r = a + b
            elif mn == 'sub': r = a - b
            elif mn == 'orr': r = a | b
            elif mn == 'eor': r = a ^ b
            elif mn == 'and': r = a & b
            elif mn == 'ands':
                r = a & b; mask = (1 << w) - 1; r &= mask
                cpu.n = (r >> (w - 1)) & 1; cpu.z = 1 if r == 0 else 0; cpu.c = 0; cpu.v = 0
            elif mn == 'subs': r = cpu.addflags(a, b, 1, True, w)
            else: r = cpu.addflags(a, b, 0, False, w)
            cpu.put(p[0], r)
        elif mn == 'tst':
            a = val(cpu, p[0]); b = operand_shift(cpu, p[1:]); w = reg(p[0])[1]
            r = (a & b) & ((1 << w) - 1)
            cpu.n = (r >> (w - 1)) & 1; cpu.z = 1 if r == 0 else 0; cpu.c = 0; cpu.v = 0
        elif mn == 'cmp':
            cpu.addflags(val(cpu, p[0]), operand_shift(cpu, p[1:]), 1, True, reg(p[0])[1])
        elif mn == 'ccmp':
            if len(p) != 4:
                raise RuntimeError('unsupported ccmp form: %r' % (ops,))
            nzcv = int(p[2][1:], 0); c = p[3]
            if cpu.cond(c):
                cpu.addflags(val(cpu, p[0]), val(cpu, p[1]), 1, True, reg(p[0])[1])
            else:
                cpu.n, cpu.z, cpu.c, cpu.v = (nzcv >> 3) & 1, (nzcv >> 2) & 1, (nzcv >> 1) & 1, nzcv & 1
        elif mn in ('lsr', 'lsl'):
            if len(p) != 3 or not p[2].startswith('#'):
                raise RuntimeError('unsupported shift form: %r' % (ops,))
            a = val(cpu, p[1]); s = int(p[2][1:], 0)
            cpu.put(p[0], (a >> s) if mn == 'lsr' else (a << s))
        elif mn in ('umull', 'umaddl', 'madd'):
            if mn == 'umull': cpu.put(p[0], val(cpu, p[1]) * val(cpu, p[2]))
            else: cpu.put(p[0], val(cpu, p[1]) * val(cpu, p[2]) + val(cpu, p[3]))
        elif mn == 'csel':
            cpu.put(p[0], val(cpu, p[1]) if cpu.cond(p[3]) else val(cpu, p[2]))
        elif mn == 'cset':
            cpu.put(p[0], 1 if cpu.cond(p[1]) else 0)
        elif mn == 'b':
            nxt = int(p[0].split()[0], 16)
        elif mn.startswith('b.'):
            if cpu.cond(mn[2:]):
                nxt = int(p[0].split()[0], 16)
        elif mn == 'cbz':
            if val(cpu, p[0]) == 0: nxt = int(p[1].split()[0], 16)
        elif mn == 'cbnz':
            if val(cpu, p[0]) != 0: nxt = int(p[1].split()[0], 16)
        elif mn in ('tbz', 'tbnz'):
            bit = (val(cpu, p[0]) >> int(p[1][1:], 0)) & 1
            if (bit == 0) == (mn == 'tbz'): nxt = int(p[2].split()[0], 16)
        elif mn in ('ldrb', 'strb'):
            a_ = memaddr(cpu, p[1])
            cpu.mem.append((mn, a_, 1))
            if mn == 'ldrb' and a_ in cpu.loadval: cpu.put(p[0], cpu.loadval[a_])
        elif mn in ('ldrh', 'strh'):
            cpu.mem.append((mn, memaddr(cpu, p[1]), 2))
        elif mn in ('ldr', 'str'):
            sz = 8 if reg(p[0])[1] == 64 else 4
            cpu.mem.append((mn, memaddr(cpu, p[1]) if len(p) == 2 else memaddr(cpu, p[1] + ', ' + p[2]), sz))
        elif mn in ('ldp', 'stp'):
            sz = 8 if reg(p[0])[1] == 64 else 4
            a = memaddr(cpu, ', '.join(p[2:]))
            cpu.mem.append((mn, a, 2 * sz))
        else:
            raise RuntimeError('unknown mnemonic %s %s at %x' % (mn, ops, pc))
        pc = nxt

def selftest():
    """The interpreter must FAIL on the operand forms it does not implement (C5). Each of these, put into a one-instruction function,
    must raise; a plain form must not."""
    cases = [('add', 'x0, x1, x2, asr #3'), ('add', 'x0, x1, w2, uxtw'), ('add', 'x0, x1, w2, sxtw #2'), ('sub', 'x0, x1, x2, ror #1'),
             ('cmp', 'x0, x1, lsl #2, asr #1'), ('cmp', 'x0, w1, uxtw'), ('tst', 'x0, x1, asr #2'), ('ldrb', 'w0, [x1, w2, uxtw]'),
             ('ccmp', 'x0, x1, #4, eq, x3')]
    bad = 0
    for mn, ops in cases:
        try:
            run({0x1000: (mn, ops), 0x1004: ('ret', '')}, 0x1000, [1, 2, 3])
            print('SELFTEST FAIL: %s %s was accepted' % (mn, ops)); bad += 1
        except RuntimeError as e:
            print('selftest ok: %s %s -> %s' % (mn, ops, e))
    # memaddr (m1, attempt 3): the memory-operand parse raises ValueError, not an assert, on a form it does not implement
    # (python3 -O strips asserts; this case proves the raise survives it). Each is called directly and through a one-instruction function.
    for bad_op in ('[x1], x2', 'x1', '[x1, #8]!junk'):
        try:
            memaddr(CPU(), bad_op)
            print('SELFTEST FAIL: memaddr %r was accepted' % bad_op); bad += 1
        except ValueError as e:
            print('selftest ok: memaddr %r -> %s' % (bad_op, e))
    try:
        run({0x1000: ('ldr', 'x0, [x1], x2'), 0x1004: ('ret', '')}, 0x1000, [1, 2, 3])
        print('SELFTEST FAIL: ldr x0, [x1], x2 was accepted'); bad += 1
    except ValueError as e:
        print('selftest ok: ldr x0, [x1], x2 -> %s' % e)
    memaddr(CPU(), '[x1, #8]!')   # supported forms pass
    memaddr(CPU(), '[x1], #16')
    print('selftest ok: memaddr [x1, #8]! and [x1], #16 accepted')
    run({0x1000: ('cmp', 'x0, x1, lsl #2'), 0x1004: ('ret', '')}, 0x1000, [1, 2, 3])   # a supported form passes
    print('selftest ok: cmp x0, x1, lsl #2 accepted')
    return bad

if __name__ == '__main__':
    if len(sys.argv) == 2 and sys.argv[1] == '--selftest':
        sys.exit(1 if selftest() else 0)
    dis, sym, d, s, n = sys.argv[1], sys.argv[2], int(sys.argv[3], 0), int(sys.argv[4], 0), int(sys.argv[5], 0)
    ins = load(dis, sym)
    start = min(ins)
    c = run(ins, start, [d, s, n])
    print(c.count, 'instructions')
