import sys, zlib, struct
def readppm(p):
    d=open(p,'rb').read()
    # P6\nW H\n255\n
    parts=d.split(b'\n',3)
    assert parts[0]==b'P6'
    w,h=map(int,parts[1].split()); 
    return w,h,parts[3]
def png(path,w,h,rgb):
    raw=b''.join(b'\0'+rgb[y*w*3:(y+1)*w*3] for y in range(h))
    def ch(t,d): 
        c=struct.pack('>I',len(d))+t+d
        return c+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw,6))+ch(b'IEND',b''))
def diff(a,b):
    w,h,A=readppm(a); _,_,B=readppm(b)
    xs=[];ys=[];n=0
    for y in range(h):
        ra=A[y*w*3:(y+1)*w*3]; rb=B[y*w*3:(y+1)*w*3]
        if ra!=rb:
            for x in range(w):
                if ra[x*3:x*3+3]!=rb[x*3:x*3+3]:
                    n+=1; xs.append(x); ys.append(y)
    return w,h,n,(min(xs),min(ys),max(xs),max(ys)) if n else None
def sidebyside(a,b,out,box=None,scale=2):
    w,h,A=readppm(a); _,_,B=readppm(b)
    x0,y0,x1,y1=box if box else (0,0,w-1,h-1)
    cw=x1-x0+1; ch_=y1-y0+1
    rows=[]
    for y in range(y0,y1+1):
        ra=b''.join(A[(y*w+x)*3:(y*w+x)*3+3]*scale for x in range(x0,x1+1))
        rb=b''.join(B[(y*w+x)*3:(y*w+x)*3+3]*scale for x in range(x0,x1+1))
        gap=b'\xff\x00\xff'*scale*4
        line=ra+gap+rb
        for _ in range(scale): rows.append(line)
    W=(cw*2)*scale+4*scale; 
    png(out,W,len(rows),b''.join(rows))
if __name__=='__main__':
    if sys.argv[1]=='diff': print(diff(sys.argv[2],sys.argv[3]))
    elif sys.argv[1]=='sbs':
        box=tuple(map(int,sys.argv[5].split(','))) if len(sys.argv)>5 else None
        sidebyside(sys.argv[2],sys.argv[3],sys.argv[4],box,int(sys.argv[6]) if len(sys.argv)>6 else 2)
