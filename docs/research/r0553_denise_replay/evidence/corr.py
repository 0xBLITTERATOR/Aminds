import re,sys,glob,math
def board(f):
    d={}
    for m in re.finditer(rb'\[CK\] (\d+) 1 rp=(\d+) bt=\d+ bc=(\d+)', open(f,'rb').read()):
        d[int(m.group(1))]=int(m.group(3))/int(m.group(2))
    return d
def host(prefix):
    d={}
    for f in glob.glob(prefix+'.w*.txt'):
        kv={}
        lines=open(f).read().split('\n')
        h=lines[0].split(); a,b=map(int,h[3].split('-')); wall=float(h[5])
        for l in lines[1:]:
            if l: k,v=l.split(); kv[k]=int(v)
        t=b//50
        d[t]=dict(kv, wall=wall, ns=kv['replay_ticks']/kv['replays']/24e6*1e9, share=kv['replay_ticks']/24e6/wall)
    return d
SK='/home/francesco/projects/Aminds/releases/R0552_SIMD_Paths_Gate0/tests/target/sitting_k/k1-k-spooky.log'
CK='/home/francesco/projects/Aminds/releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c1-k-capricorn.log'
for name,bf,hp in (('spooky',SK,sys.argv[1]+'/spooky'),('capri',CK,sys.argv[1]+'/capri')):
    B=board(bf); H=host(hp)
    print('==',name,' t  board_D1  host_ns/line  host_D_share_of_wall  board/host_ns')
    xs=[];ys=[]
    for t in sorted(H):
        if t in B and t>=15:
            print('%4d %8.0f %8.0f %6.1f%% %7.1f'%(t,B[t],H[t]['ns'],100*H[t]['share'],B[t]/H[t]['ns']))
            xs.append(H[t]['ns']); ys.append(B[t])
    n=len(xs); mx=sum(xs)/n; my=sum(ys)/n
    r=sum((x-mx)*(y-my) for x,y in zip(xs,ys))/math.sqrt(sum((x-mx)**2 for x in xs)*sum((y-my)**2 for y in ys))
    print('n %d pearson r %.4f mean board/host %.1f'%(n,r,sum(y/x for x,y in zip(xs,ys))/n))
