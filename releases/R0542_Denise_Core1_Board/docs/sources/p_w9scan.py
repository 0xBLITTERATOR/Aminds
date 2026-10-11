import re,sys,collections
dis=sys.argv[1]; root=sys.argv[2]
funcs={}; order=[]; cur=None
ins_re=re.compile(r'^\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$')
sym_re=re.compile(r'^([0-9a-f]{16}) <(.+)>:$')
for l in open(dis):
    m=sym_re.match(l.rstrip())
    if m: cur=m.group(2); funcs[cur]=[int(m.group(1),16),[]]; order.append(cur); continue
    m=ins_re.match(l)
    if m and cur: funcs[cur][1].append((int(m.group(1),16),m.group(2),m.group(3).strip()))
addr2f={v[0]:k for k,v in funcs.items()}
seen=set(); todo=[root]; hist=collections.Counter(); bad=[]
while todo:
    f=todo.pop()
    if f in seen: continue
    seen.add(f)
    for a,op,args in funcs[f][1]:
        hist[op]+=1
        if op in('bl','b') or op.startswith('b.') or op in('cbz','cbnz','tbz','tbnz'):
            m=re.search(r'<([^>+]+)(\+0x[0-9a-f]+)?>',args)
            if m:
                t=m.group(1)
                if t!=f and t in funcs and not m.group(2): todo.append(t)
                elif t!=f and t in funcs and m.group(2) is not None: pass
        if op in('br','blr','wfe','wfi','sev','sevl','svc','hvc','smc','ldxr','ldaxr','stxr','stlxr','ldaxp','ldadd','swp','cas','casa','casal','ldclr','ldset'): bad.append((f,hex(a),op,args))
        if op in('msr','mrs'): bad.append((f,hex(a),op,args))
print("reachable functions:",sorted(seen))
print("instructions:",sum(hist.values()))
print("watched instructions:")
for b in bad: print("  ",b)
print("bl targets summary:")
tg=collections.Counter()
for f in seen:
    for a,op,args in funcs[f][1]:
        if op=='bl':
            m=re.search(r'<([^>]+)>',args); tg[m.group(1) if m else args]+=1
for k,v in tg.items(): print("  ",k,v)
