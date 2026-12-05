#!/usr/bin/env python3
"""derive_t_r0580.py - R0580 Gate 3 (Opus 5.5), RE-L.3b (1)-(2): "Gate 3 re-derives T_F (T_P) from the base's capture and the reader prints it". Reads ONE capture IN PLACE
(it is not in the repository), checks its sha256 first, and prints T = the end of the last 5-second window that holds, before the first "[R0564] menu opened", with
lead_min_us >= -5,000, ratio 100 and throttled 0, every earlier window holding too (the first violated window ends the reading). Usage:
  python3 -I -B derive_t_r0580.py <capture> <sha256>
"""
import hashlib
import re
import sys


def main(argv):
    if len(argv) != 3:
        print(__doc__); return 2
    raw = open(argv[1], "rb").read()
    got = hashlib.sha256(raw).hexdigest()
    if got != argv[2]:
        print("[FAIL] %s: sha256 %s, not %s" % (argv[1], got, argv[2])); return 1
    L = raw.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1").split("\n")
    menu = next((i for i, l in enumerate(L) if l.startswith("[R0564] menu opened")), len(L))
    T, n, worst = 0, 0, None
    for i, l in enumerate(L[:menu]):
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        if not m:
            continue
        a = re.search(r" lead_min_us=(-?\d+|none) late=(\d+)", l)
        r = re.search(r" ratio=(\d+) ", l)
        th = re.search(r" throttled=(0x[0-9A-Fa-f]+)", l)
        lead = None if (a is None or a.group(1) == "none") else int(a.group(1))
        if (lead is not None and lead < -5000) or r is None or int(r.group(1)) != 100 or (th is not None and int(th.group(1), 16) != 0):
            print("  the first violated window ends at t=%s: the reading stops there" % m.group(1))
            break
        T, n = int(m.group(1)), n + 1
        if lead is not None and (worst is None or lead < worst[0]):
            worst = (lead, T)
    print("%s: sha256 OK; the first menu line is line %s; %d windows hold before it; T = %d s; the lowest lead_min_us %s at t=%s" % (
        argv[1], (menu + 1) if menu < len(L) else "none", n, T, worst[0] if worst else "-", worst[1] if worst else "-"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
