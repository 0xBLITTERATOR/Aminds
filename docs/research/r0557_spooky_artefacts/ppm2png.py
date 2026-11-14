import sys,zlib,struct
def rd(p):
    d=open(p,'rb').read()
    # P6 w h 255
    parts=[];i=0
    while len(parts)<4:
        while d[i:i+1].isspace(): i+=1
        j=i
        while not d[j:j+1].isspace(): j+=1
        parts.append(d[i:j]);i=j
    i+=1
    w,h=int(parts[1]),int(parts[2])
    return w,h,d[i:i+w*h*3]
def wr(p,w,h,px):
    raw=b''.join(b'\0'+px[y*w*3:(y+1)*w*3] for y in range(h))
    def ch(t,b): 
        c=struct.pack('>I',len(b))+t+b
        return c+struct.pack('>I',zlib.crc32(t+b)&0xffffffff)
    open(p,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw,6))+ch(b'IEND',b''))
if __name__=='__main__':
    # usage: out.png scale in1.ppm [in2.ppm ...]  -> montage vertical stack, scale 1 or 2 nearest, optional crop via env
    import os
    out=sys.argv[1]; sc=int(sys.argv[2]); ins=sys.argv[3:]
    crop=os.environ.get('CROP')  # x0,y0,x1,y1
    imgs=[]
    for f in ins:
        w,h,px=rd(f)
        if crop:
            x0,y0,x1,y1=map(int,crop.split(','))
            rows=[px[(y*w+x0)*3:(y*w+x1)*3] for y in range(y0,y1)]
            px=b''.join(rows); w,h=x1-x0,y1-y0
        if sc>1:
            rows=[]
            for y in range(h):
                r=px[y*w*3:(y+1)*w*3]
                r=b''.join(r[i:i+3]*sc for i in range(0,len(r),3))
                rows+= [r]*sc
            px=b''.join(rows); w*=sc;h*=sc
        imgs.append((w,h,px))
    W=max(i[0] for i in imgs); H=sum(i[1] for i in imgs)
    buf=bytearray()
    for w,h,px in imgs:
        for y in range(h):
            r=px[y*w*3:(y+1)*w*3]; buf+=r+b'\0'*((W-w)*3)
    wr(out,W,H,bytes(buf))
