# Least-squares model of the BOARD's D_1 (K images: K1 Spooky, R0542 c1 Capricorn) over the HOST's exact per-line event counts
# (the machine is deterministic and the board computes what the host computes, so the counts are the board's counts).
import re,glob,sys
def board(f):
    return {int(m.group(1)):int(m.group(3))/int(m.group(2)) for m in re.finditer(rb'\[CK\] (\d+) 1 rp=(\d+) bt=\d+ bc=(\d+)', open(f,'rb').read())}
def counts(prefix):
    d={}
    for f in glob.glob(prefix+'.w*.txt'):
        L=open(f).read().split('\n'); a,b=map(int,L[0].split()[3].split('-'))
        kv={k:int(v) for k,v in (l.split() for l in L[1:] if l)}; n=kv['replays']
        d[b//50]={k:v/n for k,v in kv.items()}
    return d
SK='/home/francesco/projects/Aminds/releases/R0552_SIMD_Paths_Gate0/tests/target/sitting_k/k1-k-spooky.log'
CK='/home/francesco/projects/Aminds/releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c1-k-capricorn.log'
X=[];Y=[];tags=[]
feats=['spr_active','shift_active','per_inwin','per_border','quiet_runs']
for name,bf,cp in (('spooky',SK,'count/spooky'),('capri',CK,'count/capri')):
    B=board(bf); C=counts(cp)
    for t in sorted(C):
        if t in B and t>=15: X.append([C[t][k] for k in feats]+[1.0]); Y.append(B[t]); tags.append((name,t))
n=len(X); m=len(X[0])
A=[[sum(X[r][i]*X[r][j] for r in range(n)) for j in range(m)] for i in range(m)]; bb=[sum(X[r][i]*Y[r] for r in range(n)) for i in range(m)]
for i in range(m):
    p=max(range(i,m),key=lambda r:abs(A[r][i])); A[i],A[p]=A[p],A[i]; bb[i],bb[p]=bb[p],bb[i]
    for r in range(m):
        if r!=i:
            f=A[r][i]/A[i][i]; A[r]=[a-f*c for a,c in zip(A[r],A[i])]; bb[r]-=f*bb[i]
coef=[bb[i]/A[i][i] for i in range(m)]
pred=[sum(c*x for c,x in zip(coef,row)) for row in X]
res=[y-p for y,p in zip(Y,pred)]; my=sum(Y)/n
r2=1-sum(e*e for e in res)/sum((y-my)**2 for y in Y)
print('windows %d  R^2 %.4f  max |residual| %.0f cycles (%.1f%% of B)'%(n,r2,max(abs(e) for e in res),100*max(abs(e) for e in res)/96450))
for k,c in zip(feats+['const'],coef): print('  %-14s %9.1f A72 cycles per event'%(k,c))
print('decomposition of D_1 by the model (cycles per line):')
for name,t in (('spooky',80),('spooky',90),('spooky',320),('spooky',360),('spooky',280),('capri',185),('capri',150)):
    i=tags.index((name,t)); row=X[i]
    parts=['%s %.0f'%(k,c*x) for k,c,x in zip(feats+['const'],coef,row)]
    print('  %-6s t=%3d board %6.0f model %6.0f | %s'%(name,t,Y[i],pred[i],', '.join(parts)))
