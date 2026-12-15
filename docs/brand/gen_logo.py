# docs/brand/gen_logo.py - the Aminds logo, generated from numbers (2026-11-22).
# Writes the SVG files into docs/brand/ (the folder this script lives in), and with
#   python3 -I docs/brand/gen_logo.py --social docs/brand/aminds-social-preview.png
# the 1280 x 640 GitHub social preview. Rationale: docs/brand/README.md.
import math, zlib, struct, os
def ocs(v): return "#"+"".join(c*2 for c in v)
def rgb(v): return tuple(int(c*2,16) for c in v)
# Five bitplanes, top to bottom: an OCS lores picture of 32 colours is built from five planes.
PLANES=["74F","B4D","E46","F84","FB5"]   # violet, magenta, rose, coral, amber ($RGB)
PIXEL="2DE"                               # the lit pixel the planes produce
INK_DARK="EEF"; INK_LIGHT="113"

def symbol_polys(ox=0,oy=0,k=1.0):
    t0=17; step=10; hw=46; hh=23; g=3
    P=[]
    for i in range(4,0,-1):   # chevrons, bottom first
        t=t0+i*step
        P.append((PLANES[i],[(14,t+hh),(60,t+2*hh),(106,t+hh),(106,t+hh-(step-g)),(60,t+2*hh-(step-g)),(14,t+hh-(step-g))]))
    P.append((PLANES[0],[(60,t0),(106,t0+hh),(60,t0+2*hh),(14,t0+hh)]))
    c=(60,t0+hh); ph=10
    P.append((PIXEL,[(c[0],c[1]-ph/2),(c[0]+ph,c[1]),(c[0],c[1]+ph/2),(c[0]-ph,c[1])]))
    return [(col,[(ox+x*k,oy+y*k) for x,y in pts]) for col,pts in P]

# Wordmark "aminds": geometric strokes, x-height 50 (y 10..60), stroke 9, butt caps; the i's dot is a square pixel.
SW=9.0; R=25-SW/2
def wordmark_prims():
    prims=[]; x=0
    def line(x1,y1,x2,y2): prims.append(('L',x1,y1,x2,y2))
    def arc(cx,cy,r,a0,a1): prims.append(('A',cx,cy,r,a0,a1))  # degrees, clockwise in screen coords (y down)
    # a
    arc(x+25,35,R,0,360); line(x+25+R,10,x+25+R,60); x+=25+R+SW/2+13
    # m
    line(x+SW/2,10,x+SW/2,60); arc(x+SW/2+13,30,13,180,360); line(x+SW/2+26,30,x+SW/2+26,60); arc(x+SW/2+39,30,13,180,360); line(x+SW/2+52,30,x+SW/2+52,60); x+=SW/2+52+SW/2+13
    # i
    line(x+SW/2,10,x+SW/2,60); prims.append(('PIX',x,-6,SW,SW)); x+=SW+13
    # n
    line(x+SW/2,10,x+SW/2,60); arc(x+SW/2+16,30,16,180,360); line(x+SW/2+32,30,x+SW/2+32,60); x+=SW/2+32+SW/2+13
    # d
    arc(x+25,35,R,0,360); line(x+25+R,-14,x+25+R,60); x+=25+R+SW/2+13
    # s: two bowls of radius r, stacked so that they meet at the stroke's centre line
    r=(60-SW/2-(10+SW/2))/4; cxs=x+SW/2+r
    arc(cxs,10+SW/2+r,r,90,330)          # upper bowl: bottom, left, top, to the upper-right terminal
    arc(cxs,60-SW/2-r,r,270,510)         # lower bowl: top, right, bottom, to the lower-left terminal
    x+=SW/2+2*r+SW/2
    return prims, x

def arc_path(cx,cy,r,a0,a1):
    if abs(a1-a0)>=360:
        return f"M {cx+r:.2f} {cy:.2f} A {r:.2f} {r:.2f} 0 1 1 {cx-r:.2f} {cy:.2f} A {r:.2f} {r:.2f} 0 1 1 {cx+r:.2f} {cy:.2f}"
    p0=(cx+r*math.cos(math.radians(a0)),cy+r*math.sin(math.radians(a0))); p1=(cx+r*math.cos(math.radians(a1)),cy+r*math.sin(math.radians(a1)))
    large=1 if (a1-a0)%360>180 else 0
    return f"M {p0[0]:.2f} {p0[1]:.2f} A {r:.2f} {r:.2f} 0 {large} 1 {p1[0]:.2f} {p1[1]:.2f}"

def wordmark_svg(prims,ox,oy,k,ink):
    out=[]
    for p in prims:
        if p[0]=='L': out.append(f'<path d="M {ox+p[1]*k:.2f} {oy+p[2]*k:.2f} L {ox+p[3]*k:.2f} {oy+p[4]*k:.2f}" stroke="{ink}" stroke-width="{SW*k:.2f}" fill="none"/>')
        elif p[0]=='A': out.append(f'<path d="{arc_path(ox+p[1]*k,oy+p[2]*k,p[3]*k,p[4],p[5])}" stroke="{ink}" stroke-width="{SW*k:.2f}" fill="none"/>')
        else: out.append(f'<rect x="{ox+p[1]*k:.2f}" y="{oy+p[2]*k:.2f}" width="{p[3]*k:.2f}" height="{p[4]*k:.2f}" fill="{ocs(PIXEL)}"/>')
    return "\n".join(out)

def poly_svg(polys):
    return "\n".join(f'<polygon points="{" ".join(f"{x:.2f},{y:.2f}" for x,y in pts)}" fill="{ocs(c)}" stroke="{ocs(c)}" stroke-width="1.2" stroke-linejoin="round"/>' for c,pts in polys)

def svg(w,h,body,title):
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.0f} {h:.0f}" width="{w:.0f}" height="{h:.0f}"><title>{title}</title>\n{body}\n</svg>\n'

prims,ww=wordmark_prims()
files={}
files["aminds-symbol.svg"]=svg(120,120,poly_svg(symbol_polys()),"Aminds")
for ink,name in ((INK_DARK,"su-scuro"),(INK_LIGHT,"su-chiaro")):
    k=1.0; sym=symbol_polys(0,0,1.0)
    files[f"aminds-logo-orizzontale-{name}.svg"]=svg(120+24+ww,120,poly_svg(sym)+"\n"+wordmark_svg(prims,144,32,1.0,ocs(ink)),"Aminds")
    files[f"aminds-logo-verticale-{name}.svg"]=svg(max(120,ww)+20,120+30+90,poly_svg(symbol_polys((max(120,ww)+20-120)/2,0))+"\n"+wordmark_svg(prims,(max(120,ww)+20-ww)/2,150+16,1.0,ocs(ink)),"Aminds")
    files[f"aminds-wordmark-{name}.svg"]=svg(ww,80,wordmark_svg(prims,0,16,1.0,ocs(ink)),"Aminds")
mono=[(INK_LIGHT,pts) for c,pts in symbol_polys()]
files["aminds-symbol-mono.svg"]=svg(120,120,poly_svg(mono[:-1]),"Aminds")
OUT=os.path.dirname(os.path.abspath(__file__))
# R0592 (ADR-0097 D6, KS-8.4): the SVG-writing loop runs only for the documented no-argument invocation, so that `--social` and an import
# (tools/gen_splash_logo.py) write nothing into docs/brand/. The no-argument behaviour is unchanged byte for byte.
if __name__ == "__main__":
    import sys as _sys
    if len(_sys.argv) == 1:
        for n,s in files.items(): open(os.path.join(OUT,n),"w").write(s)

# Raster check: polygons by scanline, strokes by distance.
def raster_rows(W,H,bg,draws,scale):
    img=[[bg]*W for _ in range(H)]
    for kind,data in draws:
        if kind=='poly':
            col,pts=data; pts=[(x*scale,y*scale) for x,y in pts]
            for yy in range(H):
                yc=yy+0.5; xs=[]
                for a,b in zip(pts,pts[1:]+pts[:1]):
                    if (a[1]<=yc<b[1]) or (b[1]<=yc<a[1]): xs.append(a[0]+(yc-a[1])*(b[0]-a[0])/(b[1]-a[1]))
                xs.sort()
                for x1,x2 in zip(xs[::2],xs[1::2]):
                    for xx in range(max(0,int(x1+0.5)),min(W,int(x2+0.5))): img[yy][xx]=rgb(col)
        else:
            col,prims,ox,oy=data
            for yy in range(H):
                for xx in range(W):
                    x=xx/scale-ox; y=yy/scale-oy; hit=False
                    for p in prims:
                        if p[0]=='L':
                            if p[1]==p[3] and abs(x-p[1])<=SW/2 and min(p[2],p[4])<=y<=max(p[2],p[4]): hit=True
                        elif p[0]=='A':
                            d=math.hypot(x-p[1],y-p[2])
                            if abs(d-p[3])<=SW/2:
                                a=math.degrees(math.atan2(y-p[2],x-p[1]))%360; a0=p[4]%360; span=(p[5]-p[4])
                                if span>=360 or (a-a0)%360<=span: hit=True
                        else:
                            if p[1]<=x<=p[1]+p[3] and p[2]<=y<=p[2]+p[4]: hit=True; img[yy][xx]=rgb(PIXEL); hit=False; break
                        if hit: break
                    if hit: img[yy][xx]=rgb(col)
    return img

# R0592 (KS-8.4): raster() = raster_rows() + the PNG encoder, exactly the former text.
def raster(path,W,H,bg,draws,scale):
    img=raster_rows(W,H,bg,draws,scale)
    raw=b''.join(b'\x00'+bytes(sum(r,())) for r in img)
    ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',W,H,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b''))


# Social preview for GitHub (1280 x 640): the horizontal lockup on the screen colour.
if __name__ == "__main__":
    import sys
    if len(sys.argv) > 1 and sys.argv[1] == "--social":
        out = sys.argv[2]
        Wl = 120 + 24 + ww; scale = 1080 / Wl * 0.62
        ox = (1280 / scale - Wl) / 2; oy = (640 / scale - 120) / 2
        d = [('poly', (c, [(x + ox, y + oy) for x, y in pts])) for c, pts in symbol_polys()] + [('stroke', (INK_DARK, prims, 144 + ox, 32 + oy))]
        raster(out, 1280, 640, rgb("002"), d, scale)
