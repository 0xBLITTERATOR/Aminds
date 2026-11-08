#!/usr/bin/env python3
"""R0555 research (Roadmap section 6, no Gates): the two-core chain simulated from per-line costs.

Input: the host line profile (lp.txt, from the research patch lineprof.patch): per closed serial s
    s t_close_ns cumD_ns d_ns vpos eof
c[s] = core 0's own work for line s = (t[s] - t[s-1]) - (cumD[s] - cumD[s-1]); d[s] = Denise's replay of s.

The host's absolute costs are not the board's (R0553 G4-1). The SHAPE is taken from the host; the LEVEL from the
board: per 5 s window the host's c and d are scaled so that their means equal the board's O_P and D_1 for that
window (k_spooky_reading.py's figures, passed on the command line). That is an assumption, stated, not a measure.

Schedules (cycles; B = 96,450 a line):
  A  shipped (ADR-0080 D8.3 + D7.4): after closing s core 0 waits for Denise through s-1; at the field's last line
     through s.
  L  the lazy prototype (F6): only the field-end wait.
  F  Denise a field behind: no field-end wait; core 0 waits only when the pool (POOL records) is full.
Denise starts s at max(publish of s, her end of s-1) + WAKE when she had gone idle.
"""
import sys, argparse, statistics

B = 96450.0

def load(path):
    rows = []
    with open(path) as f:
        for ln in f:
            p = ln.split()
            rows.append((int(p[0]), int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5])))
    rows.sort()
    lines = []   # (serial, c_ns, d_ns, eof)
    for i in range(1, len(rows)):
        s, t, cd, d, vp, eof = rows[i]
        ps, pt, pcd = rows[i - 1][0], rows[i - 1][1], rows[i - 1][2]
        if s != ps + 1:
            continue
        lines.append((s, (t - pt) - (cd - pcd), d, eof))
    return lines

def fields(lines):
    """split into whole fields (the line with eof=1 is a field's last line)"""
    out, cur, started = [], [], False
    for s, c, d, eof in lines:
        if started:
            cur.append((c, d))
        if eof:
            if started and cur:
                out.append(cur)
            cur, started = [], True
    return out

def sim(flds, sched, wake, pool):
    """returns per field: (T cycles, core-0 wait, field-end wait, Denise idle, Denise sleeps)"""
    res = []
    t0 = 0.0          # core 0's clock
    dend = 0.0        # Denise's end of her last replay
    pub_hist = []     # publish times of lines not yet replayed (for F's pool)
    dend_hist = {}    # global line index -> Denise's end time
    g = 0
    for fl in flds:
        fstart = t0
        wait = wend = idle = 0.0
        sleeps = 0
        n = len(fl)
        for i, (c, d) in enumerate(fl):
            # F: the pool - core 0 cannot close line g if line g-pool is not replayed
            if sched == 'F' and g - pool in dend_hist and dend_hist[g - pool] > t0:
                wait += dend_hist[g - pool] - t0; t0 = dend_hist[g - pool]
            e = t0 + c                       # core 0 closes and publishes g
            if dend < e:
                idle += e - dend; sleeps += 1
                ds = e + wake
            else:
                ds = dend
            dend = ds + d
            dend_hist[g] = dend
            dend_hist.pop(g - pool - 2, None)
            last = (i == n - 1)
            if sched == 'A' and not last and g >= 1:
                need = dend_hist.get(g - 1, 0.0)
                if need > e: wait += need - e; e = need
            if last and sched in ('A', 'L'):
                if dend > e: wend += dend - e; e = dend
            t0 = e
            g += 1
        res.append((t0 - fstart, wait, wend, idle, sleeps, n))
    return res

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('lp')
    ap.add_argument('--window', action='append', default=[],
                    help='t:first_field:last_field:O_P:D_1  (fields counted from the profile\'s first whole field + offset)')
    ap.add_argument('--field-offset', type=int, default=0, help='absolute field number of the profile\'s first whole field')
    ap.add_argument('--wake', type=float, default=0.0)
    ap.add_argument('--pool', type=int, default=256)
    ap.add_argument('--dscale', type=float, action='append', default=[1.0])
    a = ap.parse_args()
    flds = fields(load(a.lp))
    print(f"# {len(flds)} whole fields; first = field {a.field_offset}; wake = {a.wake:.0f} cycles; pool = {a.pool}")
    for w in a.window:
        t, f0, f1, op, d1 = w.split(':')
        f0, f1, op, d1 = int(f0) - a.field_offset, int(f1) - a.field_offset, float(op), float(d1)
        sel = flds[max(f0, 0):f1]
        if not sel:
            print(f"t={t}: no fields"); continue
        cs = [c for fl in sel for c, d in fl]; ds = [d for fl in sel for c, d in fl]
        kc, kd = op / statistics.fmean(cs), d1 / statistics.fmean(ds)
        lps = statistics.fmean(len(fl) for fl in sel)
        print(f"t={t}: {len(sel)} fields, {lps:.1f} lines/field; host c mean {statistics.fmean(cs):.0f} ns, d mean {statistics.fmean(ds):.0f} ns; "
              f"scaled to O_P {op:.0f}, D_1 {d1:.0f}")
        for x in sorted(set(a.dscale)):
            sc = [[(c * kc, d * kd * x) for c, d in fl] for fl in sel]
            for sched in ('A', 'L', 'F'):
                r = sim(sc, sched, a.wake, a.pool)[1:]   # first field: warm-up
                nl = sum(q[5] for q in r)
                T = sum(q[0] for q in r) / nl
                Tmax = max(q[0] / q[5] for q in r)
                W = sum(q[1] for q in r) / nl; WE = sum(q[2] for q in r) / nl; I = sum(q[3] for q in r) / nl
                sl = statistics.fmean(q[4] for q in r)
                print(f"   d x{x:.2f} {sched}: T_P {T:8.0f} ({100*T/B:5.1f} % of B)  worst field {Tmax:8.0f} ({100*Tmax/B:5.1f} %)  "
                      f"wait/line: merge {W:6.0f} field-end {WE:6.0f}   Denise idle/line {I:6.0f}  sleeps/field {sl:5.1f}")

if __name__ == '__main__':
    main()
