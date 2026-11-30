#!/usr/bin/env python3
"""R0575 sitting reader (docs/gate3/run_sheet_r0575_it.txt; specs/menu_frame.txt 10, ADR-0086 A5.10). Reads ONE boot's UART capture.
usage: python3 -I -B read_sitting_r0575.py <log> --boot 1|2 [--name r0575-f] [--df0 Wb13_1.adf] [--rule-l <path of R0558's rule_l_reader.py>]
Verdicts (exit): BOOT n PASS (0), BOOT n FAIL (1), BOOT n INVALID (3: a capture that is not a complete boot of the named image; it does not count and is REPEATED).
What it reads (the criteria were written first, in spec 10 and the sitting plan):
  both boots: the banner names the image (r0575-f), carries disk-menu=on, ext-drives=on and disk=<df0>, and not board-hash=on; '[XD] drives.txt: absent - profile a500_pal' (no card edit); the presented
              area line reads 672 x 512; the menu opened and closed ('[R0564] menu opened at field N' before 'closed at field M'); no FATAL.
  boot 2:     R0558's rule_l_reader.py exits 0 (rule L: lead_min_us >= -5,000 us in EVERY window, throttled 0): THE CRITERION IS THE BOUND, not the increment (a window reading cannot resolve about 23 us a field).
              Printed beside it, as INFORMATION and not as a criterion: the windows that contain open time, the worst of them and the worst of the run, against R0572's boot 1 (open worst -1,073 us at t = 40, run worst
              -2,375 us at t = 110, menu closed) and R0564's boot 4 (open -1,173 us at t = 35, -1,756 us at t = 40; -3,106 us at t = 120, closed). A complete boot has windows to t >= 300.
His eye (the frame, the margin, the text, the backdrop) is his answer on the run sheet; this reader does not see it.
"""
import re, subprocess, sys, os

def main():
    a = sys.argv[1:]
    if not a or a[0].startswith('-'):
        print(__doc__); sys.exit(2)
    log = a[0]; boot = None; name = 'r0575-f'; df0 = 'Wb13_1.adf'
    rl = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'R0558_Spooky_Core0', 'tests', 'target', 'rule_l_reader.py')
    i = 1
    while i < len(a):
        if a[i] == '--boot': boot = int(a[i + 1]); i += 2
        elif a[i] == '--name': name = a[i + 1]; i += 2
        elif a[i] == '--df0': df0 = a[i + 1]; i += 2
        elif a[i] == '--rule-l': rl = a[i + 1]; i += 2
        else: print('unknown argument', a[i]); sys.exit(2)
    if boot not in (1, 2): print('--boot 1|2 is required'); sys.exit(2)
    txt = open(log, 'rb').read().decode('latin-1')
    lines = txt.split('\n')
    invalid, fail, info = [], [], []
    head = '\n'.join(lines[:40])
    m = re.search(r'=== Aminds IMAGE: (\S+) \[([^\]]*)\]', head)
    if not m:
        invalid.append('CAPTURE-LATE: no banner in the first 40 lines (a log that starts late does not count)')
    else:
        if m.group(1) != name: invalid.append('WRONG-IMAGE: banner names %s, expected %s' % (m.group(1), name))
        for w in ('disk-menu=on', 'ext-drives=on', 'disk=' + df0):
            if w not in m.group(2): invalid.append('WRONG-IMAGE: the banner lacks %s' % w)
        if 'board-hash=on' in m.group(2): invalid.append('WRONG-IMAGE: the banner carries board-hash=on')
    if '[XD] drives.txt: absent - profile a500_pal' not in txt:
        invalid.append('WRONG-CARD: no "[XD] drives.txt: absent - profile a500_pal" (this sitting has no drives.txt)')
    if '[R0550] presented area: 672 x 512' not in txt:
        fail.append('the presented area line does not read 672 x 512 (the wide grant the frame was designed for)')
    mo = re.search(r'\[R0564\] menu opened at field (\d+)', txt); mc = re.search(r'\[R0564\] menu closed at field (\d+)', txt)
    if not mo or not mc or int(mc.group(1)) <= int(mo.group(1)):
        fail.append('the menu did not open and close in order (no "menu opened at field N" before "menu closed at field M")')
    if 'FATAL' in txt: fail.append('a FATAL line in the capture')
    st = re.findall(r'\[R0449 KS\] t=(\d+)s frame=(\d+) .*?lead_min_us=(\S+)', txt)
    ts = [(int(t), int(f), l) for t, f, l in st]
    if boot == 2:
        if not ts or ts[-1][0] < 300:
            invalid.append('BOOT-NOT-COMPLETED: the last status line is t=%s (a complete Spooky Town boot has windows to t >= 300)' % (ts[-1][0] if ts else 'none'))
        if os.path.isfile(rl):
            p = subprocess.run([sys.executable, '-I', rl, log], capture_output=True, text=True)
            ok = (p.returncode == 0)
            print(p.stdout.rstrip().split('\n')[-1])
            if not ok: fail.append("rule L does not hold (R0558's reader: exit %d)" % p.returncode)
        else:
            invalid.append("R0558's rule_l_reader.py not found at %s" % rl)
        if mo and mc and ts:
            fo, fc = int(mo.group(1)), int(mc.group(1)); prev_t, prev_f = 0, 0; opn = []; allw = []
            for t, f, l in ts:
                try: lv = int(l)
                except ValueError: lv = None
                allw.append((t, lv))
                if f > fo and prev_f < fc: opn.append((t, lv))
                prev_t, prev_f = t, f
            ov = [x for x in opn if x[1] is not None]; av = [x for x in allw if x[1] is not None]
            if ov and av:
                wo = min(ov, key=lambda x: x[1]); wa = min(av, key=lambda x: x[1])
                info.append('INFO windows with open time (fields %d..%d): %s' % (fo, fc, ', '.join('t=%d %d' % x for x in opn if x[1] is not None)))
                info.append('INFO worst with the menu open: t=%d %d us; worst of the run: t=%d %d us (the bound is -5,000 us). Beside it (information, not criteria): R0572 boot 1 open worst -1,073 us (t=40), run worst -2,375 us (t=110, closed); R0564 boot 4 open -1,173 (t=35), -1,756 (t=40), -3,106 (t=120, closed).' % (wo[0], wo[1], wa[0], wa[1]))
    else:
        if not ts or ts[-1][0] < 30:
            invalid.append('BOOT-NOT-COMPLETED: Workbench did not run long enough to open the menu (the last status line is t=%s)' % (ts[-1][0] if ts else 'none'))
    for x in info: print(x)
    if invalid:
        print('BOOT %d INVALID (%s)' % (boot, '; '.join(invalid))); sys.exit(3)
    if fail:
        print('BOOT %d FAIL (%s)' % (boot, '; '.join(fail))); sys.exit(1)
    print('BOOT %d PASS (the capture; the look is his)' % boot); sys.exit(0)

main()
