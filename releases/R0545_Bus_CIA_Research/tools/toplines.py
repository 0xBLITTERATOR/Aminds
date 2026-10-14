import sys,subprocess,collections,re
sf,exe,topn=sys.argv[1],sys.argv[2],int(sys.argv[3])
base=None;pcs=[]
for l in open(sf):
    if l.startswith('M '):
        p=l.split()
        if base is None and l.rstrip().endswith(exe.split('/')[-1]) and ' 00000000 ' in l: base=int(p[1].split('-')[0],16)
    elif l.startswith('S '): pcs.append(int(l[2:],16))
offs=collections.Counter(pc-base for pc in pcs); uniq=sorted(offs)
out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',exe]+[hex(o) for o in uniq],capture_output=True,text=True).stdout.split('\n')
info={};cur=None;i=0
while i<len(out):
    l=out[i]
    if re.fullmatch(r'0x[0-9a-f]+',l): cur=int(l,16);info[cur]=[];i+=1
    elif l=='': i+=1
    else: info[cur].append((l,out[i+1] if i+1<len(out) else ''));i+=2
c=collections.Counter(); bus=0
for o,n in offs.items():
    ch=info.get(o) or [('??','??:0')]; loc=ch[0][1].split('/')[-1].split(' ')[0]
    if loc.startswith(('am_denise','am_paula','bench_bus')): continue
    bus+=n; c[(loc,ch[0][0])]+=n
print('bus-process samples',bus,'of',len(pcs))
for (loc,fn),n in c.most_common(topn): print('%5.2f%% %-28s %s'%(100.0*n/bus,loc,fn))
