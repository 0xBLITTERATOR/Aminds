import sys, struct
def load(fn):
    d = open(fn,"rb").read(); i = 8; out = {}
    while i < len(d):
        f, n = struct.unpack_from('<IH', d, i); i += 6
        out[f] = struct.unpack_from('<%dQ' % n, d, i); i += 8*n
    return out
a, b = load(sys.argv[1]), load(sys.argv[2])
for f in sorted(a):
    if f in b and a[f] != b[f]:
        rows = [k for k in range(min(len(a[f]), len(b[f]))) if a[f][k] != b[f][k]]
        print('field', f, 'rows differ (index in field order):', rows)
