import sys,zlib,struct
def rdp(p):
    b=open(p,'rb').read(); parts=b.split(b'\n',3); w,h=map(int,parts[1].split()); return w,h,parts[3]
def wrg(p,w,h,px):
    raw=b''.join(b'\0'+px[y*w:(y+1)*w] for y in range(h))
    def ch(t,d): c=struct.pack('>I',len(d))+t+d; return c+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(p,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,0,0,0,0))+ch(b'IDAT',zlib.compress(raw,6))+ch(b'IEND',b''))
if __name__=='__main__':
    w,h,px=rdp(sys.argv[1])
    x0,x1,y0,y1,s=(list(map(int,sys.argv[3:8])) if len(sys.argv)>3 else (0,w,0,h,1))
    rows=[]
    for y in range(y0,y1):
        r=px[y*w+x0:y*w+x1]
        r=b''.join(bytes([v])*s for v in r)
        rows+=[r]*s
    wrg(sys.argv[2],(x1-x0)*s,(y1-y0)*s,b''.join(rows))
