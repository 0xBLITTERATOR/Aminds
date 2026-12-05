#!/usr/bin/env python3
"""R0580 Gate 4 - the DIAGNOSTIC reading of the two extra boots of his answer to the boot-3 question
(docs/gate4/risposte_p.md, "a: Pico R0579 + F lungo (Recommended)"), written 2026-12-05 BEFORE either capture exists.

It is NOT a verdict reader of the sitting: it does not decide PASS/FAIL of R0580. It says only whether Spooky Town, from
the boot to the first "[R0564] menu opened" (or to the end of the capture), kept real time through the heavy stretch.

Usage: python3 -I -B diag_spooky_r0580.py <capture.log> <expected banner, e.g. r0579-p or r0580-f> [--until 365]

Outcomes, first that applies:
  WRONG-IMAGE  the banner "=== Aminds IMAGE: <name> " is not exactly once with the expected name
  NO-WINDOWS   no status line
  SLOWS        the first status window with t >= 35 (5-second windows after t=30, as the sitting's row 2) whose ratio != 100,
               or lead_min_us < -5000, or throttled != 0 ; printed with t, ratio, lead
  SHORT        no such window, but the last window read (menu closed) ends before --until
  HOLDS        every window from t=35 to at least --until: ratio 100, lead_min_us >= -5000, throttled 0
Each outcome prints the window count, the worst lead and where, and the windows from t=290 on.
"""
import re
import sys

STATUS = re.compile(r"\[R0449 KS\] t=(\d+)s frame=\d+.*?ratio=(\d+).*?lead_min_us=(-?\d+).*?throttled=(0x[0-9a-fA-F]+)")


def read(path, banner, until):
    text = open(path, "rb").read().decode("latin-1").replace("\x00", "")
    names = re.findall(r"=== Aminds IMAGE: (\S+) ", text)
    if names != [banner]:
        return "WRONG-IMAGE", "banners=%s" % (",".join(names) or "none"), []
    cut = text.find("[R0564] menu opened")
    body = text if cut < 0 else text[:cut]
    rows = []
    for line in body.split("\n"):
        m = STATUS.search(line)
        if not m:
            continue
        t, ratio, lead, thr = int(m.group(1)), int(m.group(2)), int(m.group(3)), int(m.group(4), 16)
        if rows and t <= rows[-1][0]:
            break  # a machine-time rewind: the Spooky leg ends there
        rows.append((t, ratio, lead, thr))
    if not rows:
        return "NO-WINDOWS", "-", rows
    worst = min(rows, key=lambda r: r[2])
    digits = "windows=%d last_t=%d worst_lead=%d at t=%d" % (len(rows), rows[-1][0], worst[2], worst[0])
    for t, ratio, lead, thr in rows:
        if t >= 35 and (ratio != 100 or lead < -5000 or thr != 0):
            return "SLOWS", "t=%d ratio=%d lead=%d throttled=0x%x; %s" % (t, ratio, lead, thr, digits), rows
    if rows[-1][0] < until:
        return "SHORT", digits, rows
    return "HOLDS", digits, rows


def main(argv):
    args = [a for a in argv[1:]]
    until = 365
    if "--until" in args:
        i = args.index("--until")
        until = int(args[i + 1])
        del args[i:i + 2]
    if len(args) != 2:
        print(__doc__)
        return 2
    outcome, digits, rows = read(args[0], args[1], until)
    tail = " ".join("%d:%d:%d" % (t, r, l) for t, r, l, _ in rows if t >= 290)
    print("DIAG: %s | %s" % (outcome, digits))
    print("from t=290 (t:ratio:lead_us): %s" % (tail or "-"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
