# usage: count_static.py FILE.s [sym ...]  - instructions per global/local function label of a gcc -S file (static count, no inlining adjustments)
import re,sys,collections
cur=None; c=collections.Counter()
for l in open(sys.argv[1]):
    m=re.match(r'^([A-Za-z_][A-Za-z0-9_.]*):',l)
    if m: cur=m.group(1); continue
    m=re.match(r'^\s+([a-z][a-z0-9.]*)\s',l)
    if m and not m.group(1).startswith('.') and cur: c[cur]+=1
want=sys.argv[2:]
for k in (want or sorted(c)): print('  %-28s %5d instructions'%(k,c[k]))
