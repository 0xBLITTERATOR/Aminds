# Minimal baseline-JPEG luminance decoder (pure Python), research instrument. Usage: jpgy.py in.jpg out.pgm
import sys,struct,math
def decode(path):
    b=open(path,'rb').read(); i=2
    qt={}; ht={}; comps=[]; W=H=0; ri=0
    while True:
        m=b[i+1]; L=struct.unpack('>H',b[i+2:i+4])[0]; seg=b[i+4:i+2+L]
        if m==0xDB:
            j=0
            while j<len(seg):
                pq,tq=seg[j]>>4,seg[j]&15; j+=1
                t=list(seg[j:j+64]); j+=64; qt[tq]=t
        elif m==0xC0:
            H,W=struct.unpack('>HH',seg[1:5]); n=seg[5]
            comps=[(seg[6+3*k],seg[7+3*k]>>4,seg[7+3*k]&15,seg[8+3*k]) for k in range(n)]
        elif m==0xC4:
            j=0
            while j<len(seg):
                tc_th=seg[j]; j+=1; cnt=list(seg[j:j+16]); j+=16; n=sum(cnt); syms=seg[j:j+n]; j+=n
                code=0; k=0; tab={}
                for ln in range(1,17):
                    for _ in range(cnt[ln-1]): tab[(ln,code)]=syms[k]; code+=1; k+=1
                    code<<=1
                ht[tc_th]=tab
        elif m==0xDD: ri=struct.unpack('>H',seg[:2])[0]
        elif m==0xDA:
            ns=seg[0]; sel={seg[1+2*k]:(seg[2+2*k]>>4,seg[2+2*k]&15) for k in range(ns)}
            i=i+2+L; break
        i+=2+L
    # entropy data, unstuff
    data=bytearray(); j=i
    while j<len(b):
        if b[j]==0xFF:
            if b[j+1]==0: data.append(0xFF); j+=2; continue
            elif 0xD0<=b[j+1]<=0xD7: data.append(0xFF); data.append(b[j+1]); j+=2; continue
            else: break
        data.append(b[j]); j+=1
    zz=[0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63]
    hmax=max(c[1] for c in comps); vmax=max(c[2] for c in comps)
    mcux=(W+8*hmax-1)//(8*hmax); mcuy=(H+8*vmax-1)//(8*vmax)
    Y=[bytearray(mcux*8*hmax) for _ in range(mcuy*8*vmax)]
    pos=0; bitbuf=0; bitcnt=0; pred={c[0]:0 for c in comps}
    cs=[[math.cos((2*x+1)*u*math.pi/16)*(math.sqrt(0.5) if u==0 else 1)/2 for u in range(8)] for x in range(8)]
    def getbit():
        nonlocal pos,bitbuf,bitcnt
        if bitcnt==0:
            bitbuf=data[pos] if pos<len(data) else 0; pos+=1; bitcnt=8
            if bitbuf==0xFF and pos<len(data) and 0xD0<=data[pos]<=0xD7: pass
        bitcnt-=1; return (bitbuf>>bitcnt)&1
    def huff(tab):
        code=0
        for ln in range(1,17):
            code=(code<<1)|getbit()
            v=tab.get((ln,code))
            if v is not None: return v
        raise ValueError('bad huff')
    def recv(n):
        v=0
        for _ in range(n): v=(v<<1)|getbit()
        return v
    def ext(v,n): return v if v>=(1<<(n-1)) else v-(1<<n)+1 if n else 0
    cnt=0
    for my in range(mcuy):
        for mx in range(mcux):
            if ri and cnt and cnt%ri==0:
                bitcnt=0; 
                # skip RST marker bytes
                while pos<len(data)-1 and not (data[pos]==0xFF and 0xD0<=data[pos+1]<=0xD7): pos+=1
                pos+=2; pred={c[0]:0 for c in comps}
            cnt+=1
            for (cid,h,v,tq) in comps:
                dct,act=sel[cid]
                for by in range(v):
                    for bx in range(h):
                        blk=[0]*64
                        t=huff(ht[0x00|dct]); d=ext(recv(t),t) if t else 0
                        pred[cid]+=d; blk[0]=pred[cid]
                        k=1
                        while k<64:
                            rs=huff(ht[0x10|act]); r=rs>>4; s=rs&15
                            if s==0:
                                if r==15: k+=16; continue
                                break
                            k+=r; 
                            if k>63: break
                            blk[zz[k]]=ext(recv(s),s); k+=1
                        if cid==1:
                            q=qt[tq]; f=[blk[n]*q[n] if False else 0 for n in range(64)]
                            # dequant: qt stored in zigzag order
                            dq=[0]*64
                            for n in range(64): dq[zz[n]]=qt[tq][n]
                            f=[blk[n]*dq[n] for n in range(64)]
                            # separable idct
                            tmp=[0.0]*64
                            for yy in range(8):
                                for xx in range(8):
                                    tmp[yy*8+xx]=sum(f[yy*8+u]*cs[xx][u] for u in range(8) if f[yy*8+u])
                            for xx in range(8):
                                for yy in range(8):
                                    s_=sum(tmp[vv*8+xx]*cs[yy][vv] for vv in range(8))+128
                                    s_=0 if s_<0 else 255 if s_>255 else int(s_+0.5)
                                    Y[my*8*vmax+by*8+yy][mx*8*hmax+bx*8+xx]=s_
    return W,H,Y
if __name__=='__main__':
    W,H,Y=decode(sys.argv[1])
    open(sys.argv[2],'wb').write(b'P5\n%d %d\n255\n'%(W,H)+b''.join(bytes(Y[y][:W]) for y in range(H)))
