#!/usr/bin/env python3
"""R0588 Gate 0: the case maker of inject_sitting_r0588.sh - one edit of a real capture's status lines, written to a scratch file (never in place).
  mk_case_r0588.py <op> <in> <out> [args] [--banner f|wb13|old|hash|none|<text>]
The input is a file of "[R0449 KS] t=..." lines (a real board capture's status lines, R0587's fixtures); the output is a capture: a banner line first, then the
lines, edited by <op>:
  keep                      the lines as they are
  cut-after T               the lines up to and including t=T
  cut-mid T                 the lines up to t=T-5, then t=T's line cut after 200 characters, no newline (a capture ended by the power-off or the receive path)
  ratio T V | thr T HEX | lead T V | awlate T V     set the window's ratio, throttled (hex), lead_min_us, aw late
  cdrop T N | fdrop T N | frep T N                   add N to the cumulative counter from the window t=T on (one drop at T)
  freeze T                  from t=T the cumulative cdrop, fdrop, frep stay at their value of the window before, and every aw late is 0 (the strict-clean case)
  lose T                    the window t=T's line is lost
  corrupt T                 one byte of the window's `aw:` block replaced (a damaged byte)
  nul T                     NUL bytes inserted in the window's line (the receive path's NULs, removed by the reader)
  nul-boot                  NUL bytes inserted in the banner line only
  reset T                   the window t=T is followed by one with t=5 again (a /KBRST reset)
  fatal T                   a FATAL line after the window t=T
  flipref T                 the window t=T carries " flip: refused" in place of its flip block
"""
import re, sys

BANNERS = {
    "f": "=== Aminds IMAGE: r0588-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on simd=neon ext-drives=on disk=State of the Art (Spaceballs).adf] ===",
    "wb13": "=== Aminds IMAGE: r0588-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on simd=neon ext-drives=on disk=Wb13_1.adf] ===",
    "old": "=== Aminds IMAGE: r0586-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on simd=neon ext-drives=on disk=State of the Art (Spaceballs).adf] ===",
    "hash": "=== Aminds IMAGE: r0588-h [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on simd=neon ext-drives=on disk=State of the Art (Spaceballs).adf board-hash=on id=e884ae3e6b87994c6ef08e95260472347c518c79] ===",
    "none": "",
}


def tof(l):
    m = re.match(r"\[R0449 KS\] t=(\d+)s", l)
    return int(m.group(1)) if m else None


def setkv(l, pat, rep):
    n, c = re.subn(pat, rep, l, count=1)
    assert c == 1, "pattern %s not found" % pat
    return n


def main(a):
    op, src, dst = a[0], a[1], a[2]
    args = a[3:]
    banner = "f"
    if "--banner" in args:
        i = args.index("--banner")
        banner = args[i + 1]
        args = args[:i] + args[i + 2:]
    L = [l.rstrip("\r\n") for l in open(src, "rb").read().decode("latin-1").split("\n") if l.strip()]
    T = int(args[0]) if args and args[0].lstrip("-").isdigit() else None
    out, tail, cum = [], "", {}
    for l in L:
        t = tof(l)
        if op == "cut-after" and t > T:
            break
        if op == "cut-mid" and t >= T:
            tail = l[:200]
            break
        if op == "lose" and t == T:
            continue
        if t == T:
            if op == "ratio":
                l = setkv(l, r" ratio=\d+ ", " ratio=%s " % args[1])
            elif op == "thr":
                l = setkv(l, r" throttled=0x[0-9A-Fa-f]+", " throttled=0x%s" % args[1])
            elif op == "lead":
                l = setkv(l, r"(lead_min_us=)\S+", r"\g<1>%s" % args[1])
            elif op == "awlate":
                l = setkv(l, r"(lead_min_us=\S+ late=)\d+", r"\g<1>%s" % args[1])
            elif op == "corrupt":
                l = setkv(l, r" aw: fields=", " aw:?fields=")
            elif op == "nul":
                l = l[:150] + "\0\0\0" + l[150:]
            elif op == "flipref":
                l = setkv(l, r" flip: on n=.*? fstkhw=\d+", " flip: refused")
        if op in ("cdrop", "fdrop", "frep") and t is not None and t >= T:
            l = setkv(l, r"( %s=)(\d+)" % op, lambda m: m.group(1) + str(int(m.group(2)) + int(args[1])))
        if op == "freeze" and t is not None:
            if t >= T:
                for k in ("cdrop", "fdrop", "frep"):
                    l = setkv(l, r"( %s=)\d+" % k, r"\g<1>%d" % cum[k])
                l = setkv(l, r"(lead_min_us=\S+ late=)\d+", r"\g<1>0")
            else:
                for k in ("cdrop", "fdrop", "frep"):
                    cum[k] = int(re.search(r" %s=(\d+)" % k, l).group(1))
        out.append(l)
        if op == "reset" and t == T:
            out.append(re.sub(r"t=\d+s", "t=5s", l, count=1))
        if op == "fatal" and t == T:
            out.append("FATAL site=status stall")
    b = BANNERS.get(banner, banner)
    if op == "nul-boot":
        b = b[:20] + "\0\0" + b[20:]
    body = ([b] if b else []) + out
    open(dst, "wb").write(("\n".join(body) + ("\n" if not tail else "\n" + tail)).encode("latin-1"))


main(sys.argv[1:])
