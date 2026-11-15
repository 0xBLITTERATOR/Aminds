#!/usr/bin/env python3
"""Print selected fields of the Kickstart status lines of several captures (read-only)."""
import re, sys
keys = sys.argv[1].split(',')
for path in sys.argv[2:]:
    print('==', path.split('/')[-1])
    for line in open(path, 'rb').read().decode('latin1').splitlines():
        m = re.search(r'KS\] (t=\d+s) (.*)', line)
        if not m: continue
        t = m.group(1)
        if len(sys.argv) and t not in ('t=5s','t=10s','t=15s','t=115s','t=120s','t=125s'): continue
        body = m.group(2)
        # split off the aw: group
        out = [t]
        for k in keys:
            mm = re.search(r'(?:^| )' + re.escape(k) + r'=(\S+)', body if not k.startswith('aw.') else body.split(' aw: ',1)[1])
            if k.startswith('aw.'):
                mm = re.search(r'(?:^| )' + re.escape(k[3:]) + r'=(\S+)', body.split(' aw: ',1)[1])
            out.append(f'{k}={mm.group(1) if mm else "-"}')
        print(' '.join(out))
