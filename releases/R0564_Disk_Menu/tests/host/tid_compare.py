#!/usr/bin/env python3
# R0564 T-ID (ADR-0086 Acceptance 10; spec 10.2's T-ID row): compare fb_on_line's two existing store loops, and the rest of the
# function, between the base ELF's and the ON ELF's disassembly.
#
#   python3 -I tid_compare.py BASE_LISTING ON_LISTING       (listings: objdump -d --no-show-raw-insn of each ELF, whole)
#   python3 -I tid_compare.py --selftest BASE_LISTING        (the comparison must PASS against itself and FAIL on a copy with one
#                                                             register of a store loop changed)
#
# The rules, as the spec states them:
#   - exactly ONE symbol matching fb_on_line or fb_on_line.* in each listing;
#   - the two store loops: each from its head label to its back-branch; a store loop is a backward branch's range, straight-line up to
#     that branch (no other branch or return inside it: a backward jump to a join point is not a loop body), that holds the colour-table load (ldr wN, [xM, xK, lsl #2]) - the woven one has one store in it, the doubled one two;
#   - normalised: addresses removed; branch targets inside the function -> offset from the loop's head; targets and literal addresses
#     outside the function -> the symbol objdump names (without its offset); an `add` of the low 12 bits right after an `adrp` of the same
#     register -> <lo12>; REGISTERS ARE NOT RENAMED (a different allocation is a difference);
#   - pass: the two loops' normalised sequences equal, and the rest of fb_on_line differs only by: the load of panel_top_x, `eor` with
#     0x80000000, `sub`, `cmp`, one conditional branch, the argument moves into x0-x6, and one `b fb_panel_line` (a tail call); a frame
#     record (stp x29, x30) in the ON function is a failure.
# Exit 0 = PASS, 1 = FAIL, 2 = usage / input error.
import re
import sys

FN_RE = re.compile(r'^([0-9a-f]+) <(fb_on_line(?:\.[^>]*)?)>:$')
INS_RE = re.compile(r'^\s*([0-9a-f]+):\t([^\t]+)(?:\t(.*))?$')
TGT_RE = re.compile(r'\b([0-9a-f]+) <([^>+]+)(?:\+0x([0-9a-f]+))?>')


def functions(text):
    """Every fb_on_line* function in the listing: name -> [(addr, mnemonic, operands)]."""
    out, cur, name = {}, None, None
    for line in text.splitlines():
        m = FN_RE.match(line)
        if m:
            name = m.group(2)
            cur = out.setdefault(name, [])
            continue
        if cur is None:
            continue
        if line.strip() == '':
            cur, name = None, None
            continue
        m = INS_RE.match(line)
        if m:
            ops = (m.group(3) or '').split('//')[0].strip()
            cur.append((int(m.group(1), 16), m.group(2).strip(), ops))
    return out


def target_of(ops):
    m = TGT_RE.search(ops)
    return (int(m.group(1), 16), m.group(2)) if m else (None, None)


def norm(ins, fname, base_addr):
    """Normalise one instruction; base_addr: the loop head (in-function targets become offsets from it), or None (-> '<in>')."""
    out = []
    prev_adrp = None
    for addr, mn, ops in ins:
        t, sym = target_of(ops)
        o = ops
        if t is not None:
            if sym == fname:
                rep = ('<+%d>' % (t - base_addr)) if base_addr is not None else '<in>'
            else:
                rep = '<%s>' % sym
            o = TGT_RE.sub(rep, o, count=1)
        if mn == 'add' and prev_adrp is not None:
            m = re.match(r'(x\d+), (x\d+), #0x[0-9a-f]+$', o)
            if m and m.group(1) == prev_adrp and m.group(2) == prev_adrp:
                o = '%s, %s, <lo12>' % (m.group(1), m.group(2))
        prev_adrp = o.split(',')[0] if mn == 'adrp' else None
        out.append((mn + ' ' + o).strip())
    return out


def store_loops(ins, fname):
    """The store loops: (head index, back-branch index, number of stores) for each backward branch holding the colour-table load."""
    idx = {a: i for i, (a, _, _) in enumerate(ins)}
    loops = []
    for j, (a, mn, ops) in enumerate(ins):
        t, sym = target_of(ops)
        if t is None or sym != fname or t >= a or not mn.startswith('b'):
            continue
        i = idx.get(t)
        if i is None:
            continue
        body = ins[i:j + 1]
        if any(m.startswith('b') or m.startswith('cb') or m.startswith('tb') or m == 'ret' for _, m, _ in body[:-1]):
            continue   # not a straight-line loop body: a backward jump to a join point
        if any(m == 'ldr' and re.search(r'\[x\d+, x\d+, lsl #2\]', o) for _, m, o in body):
            nstr = sum(1 for _, m, _ in body if m == 'str')
            loops.append((i, j, nstr))
    return loops


def one_fn(text, label, errs):
    fns = functions(text)
    if len(fns) != 1:
        errs.append('%s: %d symbols match fb_on_line or fb_on_line.* (%s), want exactly one' % (label, len(fns), ', '.join(sorted(fns))))
        return None, None
    (name, ins), = fns.items()
    return name, ins


def compare(base_text, on_text, want_call=True):
    errs, notes = [], []
    bn, bi = one_fn(base_text, 'base', errs)
    on, oi = one_fn(on_text, 'on', errs)
    if errs:
        return errs, notes
    bl, ol = store_loops(bi, bn), store_loops(oi, on)
    for kind, nstr in (('woven', 1), ('doubled', 2)):
        b = [l for l in bl if l[2] == nstr]
        o = [l for l in ol if l[2] == nstr]
        if len(b) != 1 or len(o) != 1:
            errs.append('%s store loop: base has %d, on has %d (want one each)' % (kind, len(b), len(o)))
            continue
        bs = norm(bi[b[0][0]:b[0][1] + 1], bn, bi[b[0][0]][0])
        os_ = norm(oi[o[0][0]:o[0][1] + 1], on, oi[o[0][0]][0])
        if bs == os_:
            notes.append('%s store loop: %d instructions, equal' % (kind, len(bs)))
        else:
            errs.append('%s store loop differs:\n      base: %s\n      on:   %s' % (kind, ' | '.join(bs), ' | '.join(os_)))
    if any(mn == 'stp' and 'x29, x30' in ops for _, mn, ops in oi):
        errs.append('the ON fb_on_line has a frame record (stp x29, x30): not a leaf any more')
    # the rest: a multiset difference, with in-function targets as '<in>'
    bs, os_ = norm(bi, bn, None), norm(oi, on, None)
    from collections import Counter
    cb, co = Counter(bs), Counter(os_)
    extra = list((co - cb).elements())
    missing = list((cb - co).elements())
    allowed = []
    left = []
    for x in extra:
        if re.match(r'ldr w\d+, \[x0, #\d+\]$', x) and not any(a.startswith('ldr') for a in allowed):
            allowed.append(x)
        elif re.match(r'eor w\d+, w\d+, #0x80000000$', x) and not any(a.startswith('eor') for a in allowed):
            allowed.append(x)
        elif re.match(r'sub w\d+, w\d+, w\d+$', x) and not any(a.startswith('sub') for a in allowed):
            allowed.append(x)
        elif re.match(r'cmp w\d+, #0xff$', x) and not any(a.startswith('cmp') for a in allowed):
            allowed.append(x)
        elif re.match(r'b\.(ls|hi|lo|cc|cs|hs) <in>$', x) and not any(a.startswith('b.') for a in allowed):
            allowed.append(x)
        elif re.match(r'mov [xw][0-6], [xw]\d+$', x):
            allowed.append(x)
        elif x == 'b <fb_panel_line>':
            allowed.append(x)
        else:
            left.append(x)
    if want_call and 'b <fb_panel_line>' not in allowed:
        errs.append('no tail call `b fb_panel_line` in the ON function')
    if left or missing:
        errs.append('the rest of fb_on_line differs beyond the permitted list: %d instructions only in ON outside it: %s; %d only in base: %s'
                    % (len(left), ' | '.join(left[:40]), len(missing), ' | '.join(missing[:40])))
    notes.append('ON additions inside the permitted list: %s' % (' | '.join(allowed) if allowed else 'none'))
    return errs, notes


def report(errs, notes):
    for n in notes:
        print('  [INFO] ' + n)
    for e in errs:
        print('  [FAIL] ' + e)
    print('T-ID: %s' % ('PASS' if not errs else 'FAIL'))
    return 0 if not errs else 1


def main(argv):
    if len(argv) == 3 and argv[1] == '--selftest':
        text = open(argv[2]).read()
        errs, _ = compare(text, text, want_call=False)
        if errs:
            print('[FAIL] selftest: the base does not pass against itself: ' + '; '.join(errs))
            return 1
        # one register of the doubled store loop changed
        name, ins = one_fn(text, 'base', [])
        loops = [l for l in store_loops(ins, name) if l[2] == 2]
        if len(loops) != 1:
            print('[FAIL] selftest: no doubled store loop in the base')
            return 1
        a = ins[loops[0][0]][0]
        lines = text.splitlines()
        for k, line in enumerate(lines):
            m = INS_RE.match(line)
            if m and int(m.group(1), 16) == a and m.group(3):
                regs = re.findall(r'\b[wx](\d+)\b', m.group(3))
                r = regs[0]
                nr = str((int(r) + 1) % 29)
                lines[k] = line.replace(m.group(3), re.sub(r'\b([wx])%s\b' % r, lambda q: q.group(1) + nr, m.group(3), count=1), 1)
                break
        errs2, _ = compare(text, '\n'.join(lines) + '\n', want_call=False)
        if not errs2:
            print('[FAIL] selftest: a copy with one register changed in the doubled loop passed')
            return 1
        print('[PASS] selftest: the base passes against itself; a copy with one register changed fails (%s)' % errs2[0].splitlines()[0])
        return 0
    if len(argv) != 3:
        print(__doc__ or 'usage: tid_compare.py BASE_LISTING ON_LISTING | --selftest BASE_LISTING')
        return 2
    errs, notes = compare(open(argv[1]).read(), open(argv[2]).read())
    return report(errs, notes)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
