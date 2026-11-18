#!/usr/bin/env python3
# R0564 (the blind Gate 2 of ADR-0086 A1, condition C-3): EVIDENCE, NOT A GATE. Compares every function of two board images,
# normalised (immediates and addresses masked, registers kept), and prints the entries of named functions modulo 16 and 64.
#
#   python3 -I image_compare.py BASE_LST OTHER_LST [LABEL]     (objdump -d listings, raw words or not)
#
# Functions are matched by name with GCC's clone suffixes stripped (fb_on_line.lto_priv.0 -> fb_on_line); a name that occurs more than
# once is compared as the sorted list of its bodies. A function present in one image only is listed as such.
import re
import sys

HDR = re.compile(r'^([0-9a-f]+) <([^>]+)>:$')
INS = re.compile(r'^\s*([0-9a-f]+):\t(?:[0-9a-f]{8} \t)?([^\t]+)(?:\t(.*))?$')
SUFFIX = re.compile(r'(\.[A-Za-z_]+\.[0-9]+)+$')
NAMED = ('fb_on_line', 'am_bus_present', 'am_bus_deliver_rows', 'fb_on_frame', 'ks_cut', 'gov_present_gated')


def parse(text):
    fns, cur = {}, None
    for line in text.splitlines():
        m = HDR.match(line)
        if m:
            cur = (int(m.group(1), 16), [], m.group(2))
            fns.setdefault(SUFFIX.sub('', m.group(2)), []).append(cur)
            continue
        if cur is None:
            continue
        m = INS.match(line)
        if m:
            ops = (m.group(3) or '').split('//')[0].strip()
            ops = re.sub(r'\b[0-9a-f]+ <[^>]+>', '<T>', ops)
            ops = re.sub(r'#-?(0x[0-9a-f]+|\d+)', '#I', ops)
            cur[1].append((m.group(2).strip() + ' ' + ops).strip())
    return fns


def calls(body):
    return sum(1 for x in body if x.startswith('bl ') or x.startswith('blr '))


def main(argv):
    if len(argv) < 3:
        print('usage: image_compare.py BASE_LST OTHER_LST [LABEL]')
        return 2
    a, b = parse(open(argv[1]).read()), parse(open(argv[2]).read())
    label = argv[3] if len(argv) > 3 else 'other'
    only_a = sorted(set(a) - set(b))
    only_b = sorted(set(b) - set(a))
    diff = []
    same = 0
    for n in sorted(set(a) & set(b)):
        ba = sorted(tuple(f[1]) for f in a[n])
        bb = sorted(tuple(f[1]) for f in b[n])
        if ba == bb:
            same += 1
        else:
            diff.append((n, sum(len(x) for x in ba), sum(len(x) for x in bb), sum(calls(x) for x in ba), sum(calls(x) for x in bb)))
    print('image_compare: base vs %s: %d functions in common, %d identical normalised, %d differ; %d only in base, %d only in %s'
          % (label, len(set(a) & set(b)), same, len(diff), len(only_a), len(only_b), label))
    print('functions that differ (name: instructions base -> %s; calls bl/blr base -> %s):' % (label, label))
    for n, ia, ib, ca, cb in diff:
        print('  %-40s %5d -> %5d   calls %3d -> %3d' % (n, ia, ib, ca, cb))
    print('only in base: ' + (', '.join(only_a) if only_a else 'none'))
    print('only in %s: %s' % (label, ', '.join(only_b) if only_b else 'none'))
    print('entries (address, mod 16, mod 64), base | %s:' % label)
    for n in NAMED:
        ea = ', '.join('0x%x %d %d' % (f[0], f[0] % 16, f[0] % 64) for f in a.get(n, [])) or 'absent'
        eb = ', '.join('0x%x %d %d' % (f[0], f[0] % 16, f[0] % 64) for f in b.get(n, [])) or 'absent'
        print('  %-22s %-24s | %s' % (n, ea, eb))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
