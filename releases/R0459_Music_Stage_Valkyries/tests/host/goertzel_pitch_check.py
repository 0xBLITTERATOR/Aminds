import struct, math, sys
d=open(sys.argv[1],'rb').read(); data=d[44:]; n=len(data)//4
L=[0]*n; R=[0]*n
for i in range(n):
    L[i],R[i]=struct.unpack_from('<hh',data,4*i)
RATE=3546895/64
def g(x,f,a,b):
    w=2*math.pi*f/RATE; c=2*math.cos(w); s1=s2=0.0
    for v in x[a:b]:
        s=v+c*s1-s2; s2=s1; s1=s
    return math.sqrt(max(s1*s1+s2*s2-c*s1*s2,0))/(b-a)
def note(m): return 440*2**((m-69)/12)
def test(label, ch, t0, t1, midi_n):
    x=L if ch=='L' else R; a=int(t0*RATE); b=int(t1*RATE)
    vals={k:g(x,note(midi_n+k),a,b) for k in (-2,-1,0,1,2)}
    best=max(vals,key=vals.get)
    print(f"{label:34s} {ch} {t0:5.2f}-{t1:5.2f}s expect {note(midi_n):7.1f} Hz: " + ' '.join(f"{k:+d}:{vals[k]:.0f}" for k in sorted(vals)) + f"  -> {'OK' if best==0 else 'OFF by %+d' % best}")
def energy(x,a,b): return math.sqrt(sum(v*v for v in x[a:b])/(b-a))
print("RMS L/R whole piece: %.0f / %.0f" % (energy(L,0,n), energy(R,0,n)))
print("RMS L/R last 0.3 s (after fade): %.0f / %.0f" % (energy(L,n-int(0.3*RATE),n), energy(R,n-int(0.3*RATE),n)))
# frame 0 = the first line-40 sample after DMA on; the tap started ~ at load: small offset, windows chosen inside notes
test("theme D5 held (eighths 12-15)", 'L', 2.45, 2.95, 74)
test("theme low D4 (AUD1)", 'R', 2.45, 2.95, 62)
test("bass B2 beat 1 bar 1 (eighths 9-12)", 'R', 1.85, 2.3, 47)
test("theme A5 (eighths 30-33)", 'L', 6.05, 6.55, 81)
test("theme A#5 held (eighths 102-127)", 'L', 21.0, 24.5, 82)
test("theme low A#4 held (AUD1)", 'R', 21.0, 24.5, 70)
test("bass E3 bar 15 beat 1 (eighths 135-138)", 'R', 27.05, 27.55, 52)
