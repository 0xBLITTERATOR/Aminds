import sys
def load(fn):
    d = open(fn,'rb').read(); parts = []; i = 0
    while len(parts) < 4:
        while d[i:i+1].isspace(): i += 1
        if d[i:i+1] == b'#':
            while d[i:i+1] != b'\n': i += 1
            continue
        j = i
        while not d[j:j+1].isspace(): j += 1
        parts.append(d[i:j]); i = j
    i += 1
    w, h = int(parts[1]), int(parts[2])
    return w, h, d[i:]
w, h, a = load(sys.argv[1]); _, _, b = load(sys.argv[2])
print('size', w, h)
rows = {}
for y in range(h):
    for x in range(w):
        o = (y*w + x)*3
        if a[o:o+3] != b[o:o+3]:
            rows.setdefault(y, []).append((x, tuple(a[o:o+3]), tuple(b[o:o+3])))
for y, l in sorted(rows.items()):
    xs = [p[0] for p in l]
    print('row', y, 'n', len(l), 'x', min(xs), '-', max(xs))
    from collections import Counter
    print('  base->c3 colour pairs:', Counter((p[1], p[2]) for p in l).most_common(6))
    # runs
    runs = []; 
    for x in xs:
        if runs and x == runs[-1][1] + 1: runs[-1][1] = x
        else: runs.append([x, x])
    print('  runs:', runs[:20])
