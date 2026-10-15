#!/usr/bin/env python3
# flip_cells_timed.py - R0546 Gate 3 part A (ADR-0084 D4.1, D4.8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b;
# A-Q5 b; A-Q6 b"; specs/flip_core.md 3.5 T-TIMED): the time-driven model of the buffer pipeline, the Gate 1 prototype's p1_timed.py
# (docs/prototype/) UNCHANGED below this comment (the model does not include the header: it models the protocol of ADR-0084 D4 in Python).
# run_flip_cells_tests.sh runs it and requires its output to reproduce docs/prototype/p1_timed.out to the figure (tables B to F, the safety
# table D, the cost tables E and C of SPEC 3.5).
"""
p1_timed.py - R0546 Gate 1 revision 3, PROTOTYPE P1b'' (non-normative; revision 2's model with the two-stage pipeline of Gate 2 attempt 2 B2, the hold of 2P + m, and NO wrap bursts: Gate 2 C1).  A TIME-DRIVEN model of the flip core's buffer pipeline with the
hold ACTUALLY SPECIFIED, issue jitter, publication jitter, a publication delay after the cut, a round trip and a physical display that
applies the offset at once (O1) or at a vertical-sync latch (O2).  It replaces rev 1's p1_steady.py, whose hold was a knife-edge
(Gate 2 attempt 1, B1).  It models the BUFFER PROTOCOL of ADR-0084 D4 (cut -> closing -> published -> taken -> busy -> held -> released);
it does not model pixels, rows or the machine.

Time is in microseconds.  Core 2's target is T_k = k*P (P = 20000, the display period).  Core 0 cuts a field at c_n = n*PF + u + U(0,w)
(PF = the governor's field period, 19967 by default, which beats against P and drifts the phase 33 us per field), and publishes the
closing buffer d_c later (the rest of the drain and the 1.3 MB clean).  Core 2, at a target, releases nothing it did not schedule,
takes the newest publication (counting older ones as fdrop), reserves it, posts the offset at T_k + skew (skew uniform in [0, js]),
and gets the reply rt later.  The firmware processes the request a in [0, rt] after the issue (a = rt*frac, frac uniform) and
  O1 (AT ONCE)  the display switches at the processing instant;
  O2 (LATCHED)  the display switches at the first latch V_j = j*P + lam at or after the processing instant.
  O2S2 (LATCHED, TWO STAGES)  the display switches at the SECOND latch at or after the processing instant (Gate 2 attempt 2, B2: the firmware defers the
                offset to its own interrupt and the register it writes is itself latched at the following frame boundary).
Hold rules (what happens to the buffer X that leaves the screen):
  H0        released at the reply
  H1        released at reply + P + m                                   (ADR-0084 rev 2 D4.5, reply-anchored, released AT EXPIRY)
  HP2       released at reply + 2P + m                                  (ADR-0084 rev 3 D4.5: safe under the one-stage and the two-stage pipeline)
  H2        released at the first grid point T_j + lam + m at or after the reply (needs the latch located, D9 locator)
  R1_NEWTS  rev 1 as the MODEL had it: expiry t_issue + P, released at a target when expiry <= target
  R1_ADR    rev 1 as ADR D4.4-D4.5 WROTE it: expiry t_issue + 21000, released at a target
  R1_SPEC   rev 1 as SPEC 4.2 and the prototype worker WROTE it: expiry t_issue + P + 21000, released at a target
  R1_EXP    the issue-anchored hold released AT EXPIRY between targets (the variant Gate 2 B1 (c)/(e) names): expiry t_issue + P + 1000
(in every rule a buffer is released only once; a rule that releases a buffer the display still shows or is about to show counts in unsafe_rel)
Counts (per run): fl (flips issued), fdrop (published, never shown), frep (vblanks with nothing new), cdrop (cuts with no free buffer),
unsafe_rel (a buffer released while the display still shows it or is about to), unsafe_cut (a cut chose a buffer the display shows
or is about to show), and the mean/max publication-to-display latency.
"""
import heapq, random, sys

P = 20000


def run(N=4, hold="H1", model="O2", lam=2000, rt=1000, rtfrac="uniform", js=50, w=0, PF=19967, u=0, delay=1500,
        fields=12800, m=1000, seed=1, dc=None, burst=0.0):
    rng = random.Random(seed)
    ev = []
    seq = [0]

    def push(t, kind, arg=None):
        seq[0] += 1
        heapq.heappush(ev, (t, seq[0], kind, arg))

    horizon = fields * PF
    cuts = [n * PF + u + (rng.random() * w if w else 0) for n in range(1, fields + 1)]
    for n in range(len(cuts) - 2, -1, -1):          # a step that spans a field wrap delivers two markers at once (burst)
        if burst and rng.random() < burst:
            cuts[n] = cuts[n + 1] - 1
    cuts.sort()
    for n, c in enumerate(cuts, 1):
        push(c, "cut", n)
    k = 1
    while k * P < horizon:
        push(k * P, "target", k)
        k += 1
    # latches
    if model in ("O2", "O2S2"):
        j = 0
        while j * P + lam < horizon + 4 * P:
            push(j * P + lam, "latch", j)
            j += 1
    # state
    st = dict(D=1, closing=[], pubq=[], busy={0}, S=0, held=[], disp=0, pend=None, stg=None, fl=0, fdrop=0, frep=0, cdrop=0,
              unsafe_rel=0, unsafe_cut=0, ages=[], pubt={}, lastrel=0)
    st["busy"] = {0}
    sw_time = {}
    D = st

    def release_due(t):
        keep = []
        for (b, texp, mode) in D["held"]:
            if texp <= t and mode == "expiry":
                do_release(b, t)
            else:
                keep.append((b, texp, mode))
        D["held"] = keep

    def do_release(b, t):
        if b == D["disp"] or b == D["pend"] or b == D["stg"]:
            D["unsafe_rel"] += 1
        D["busy"].discard(b)

    while ev:
        t, _, kind, arg = heapq.heappop(ev)
        # expiry-released holds are processed lazily at every event time (core 2 releases them when it spins past the expiry)
        # to be exact, process at their own expiry: push a release event instead
        if kind == "cut":
            reserved = set(D["busy"]) | {D["D"]} | set(D["closing"]) | set(D["pubq"])
            free = [b for b in range(N) if b not in reserved]
            if free:
                nb = free[0]
                if nb == D["disp"] or nb == D["pend"] or nb == D["stg"]:
                    D["unsafe_cut"] += 1
                D["closing"].append(D["D"])
                fin = D["D"]
                D["D"] = nb
                d = delay if dc is None else dc(rng)
                push(t + d, "publish", fin)
            else:
                D["cdrop"] += 1
        elif kind == "publish":
            if arg in D["closing"]:
                D["closing"].remove(arg)
                D["pubq"].append(arg)
                D["pubt"][arg] = t
        elif kind == "release":
            b, = arg
            # still held? (it may have been released already by a target)
            for i, (hb, texp, mode) in enumerate(D["held"]):
                if hb == b and texp == t and mode == "expiry":
                    D["held"].pop(i)
                    do_release(b, t)
                    break
        elif kind == "target":
            # rev-1 holds are released AT TARGETS only
            keep = []
            for (b, texp, mode) in D["held"]:
                if mode == "target" and texp <= t:
                    do_release(b, t)
                else:
                    keep.append((b, texp, mode))
            D["held"] = keep
            if D["pubq"]:
                new = D["pubq"][-1]
                D["fdrop"] += len(D["pubq"]) - 1
                D["pubq"] = []
                D["busy"].add(new)
                D["fl"] += 1
                ti = t + (rng.random() * js if js else 0)
                if rtfrac == "uniform":
                    a = rng.random() * rt
                elif rtfrac == "worst":
                    a = rt
                else:
                    a = 0
                push(ti, "issue", (new, ti, a))
            else:
                D["frep"] += 1
        elif kind == "issue":
            new, ti, a = arg
            # the firmware processes at ti + a; the reply is at ti + rt
            push(ti + a, "process", new)
            push(ti + rt, "reply", (new, ti))
        elif kind == "process":
            new = arg
            if model == "O1":
                D["disp"] = new
                D["ages"].append(t - D["pubt"].get(new, t))
            else:
                D["pend"] = new
        elif kind == "latch":
            if model == "O2S2":
                if D["stg"] is not None:
                    D["disp"] = D["stg"]
                    D["ages"].append(t - D["pubt"].get(D["stg"], t))
                    D["stg"] = None
                if D["pend"] is not None:
                    D["stg"] = D["pend"]
                    D["pend"] = None
            elif D["pend"] is not None:
                D["disp"] = D["pend"]
                D["ages"].append(t - D["pubt"].get(D["pend"], t))
                D["pend"] = None
        elif kind == "reply":
            new, ti = arg
            old = D["S"]
            D["S"] = new
            if old == new:
                continue
            if hold == "H0":
                do_release(old, t)
            elif hold == "HP2":
                texp = t + 2 * P + m
                D["held"].append((old, texp, "expiry"))
                push(texp, "release", (old,))
            elif hold == "H1":
                texp = t + P + m
                D["held"].append((old, texp, "expiry"))
                push(texp, "release", (old,))
            elif hold == "H2":
                # the first grid point T_j + lam at or after the reply; the release is m after it
                g = (int((t - lam) // P) + (0 if (t - lam) % P == 0 else 1)) * P + lam
                texp = g + m
                D["held"].append((old, texp, "expiry"))
                push(texp, "release", (old,))
            elif hold == "R1_NEWTS":
                D["held"].append((old, ti + P, "target"))
            elif hold == "R1_ADR":
                D["held"].append((old, ti + 21000, "target"))
            elif hold == "R1_EXP":
                texp = ti + P + 1000
                D["held"].append((old, texp, "expiry"))
                push(texp, "release", (old,))
            elif hold == "R1_SPEC":
                D["held"].append((old, ti + P + 21000, "target"))
            else:
                raise SystemExit("unknown hold " + hold)
    ages = D["ages"]
    return dict(fl=D["fl"], fdrop=D["fdrop"], frep=D["frep"], cdrop=D["cdrop"], unsafe_rel=D["unsafe_rel"], unsafe_cut=D["unsafe_cut"],
                age_mean=(sum(ages) / len(ages)) if ages else 0, age_max=max(ages) if ages else 0, shown=len(ages))


def fmt(r):
    return "fl=%d fdrop=%d frep=%d cdrop=%d unsafe_rel=%d unsafe_cut=%d age=%.0f/%.0f us" % (
        r["fl"], r["fdrop"], r["frep"], r["cdrop"], r["unsafe_rel"], r["unsafe_cut"], r["age_mean"], r["age_max"])


def tab_rev1_regression():
    print("== A. Gate 2 B1 reproduced: rev 1's hold rules, N=4, one publication per period (PF = P) at phase u, rt=1000, per 2000 periods")
    print("   (cut and publication at the same instant, delay 0, no publication jitter; max over u in 0..19000 step 1000 of (cdrop+fdrop) / frep)")
    for rule, js in (("R1_NEWTS", 0), ("R1_NEWTS", 50), ("R1_ADR", 50), ("R1_SPEC", 50)):
        worst = (0, 0)
        for u in range(0, 20000, 1000):
            r = run(N=4, hold=rule, model="O2", lam=2000, rt=1000, js=js, PF=P, u=u, delay=0, fields=2000, seed=3)
            worst = max(worst, (r["cdrop"] + r["fdrop"], r["frep"]))
        print("   %-9s issue jitter %2d us : worst-u (cdrop+fdrop)/frep %d/%d" % (rule, js, worst[0], worst[1]))


MODELS = (("O1", 0), ("O2", 2000), ("O2S2", 2000))


def tab_rules_grid():
    print("== B. The rules at the worst publication phase: 2000 periods, PF = P, delay 1500 us, issue jitter 50 us, rt uniform [0, rt], N = 4, 5, 6")
    print("   per cell: worst over the 20 publication phases u = 0..19000 step 1000 of cdrop+fdrop (frep in brackets); unsafe_rel+unsafe_cut summed")
    for model, lam in MODELS:
        for hold in ("H1", "HP2"):
            for N in (4, 5, 6):
                cells = []
                unsafe = 0
                for rt in (200, 1000, 2000, 4000):
                    wc = (0, 0)
                    for u in range(0, 20000, 1000):
                        r = run(N=N, hold=hold, model=model, lam=lam, rt=rt, js=50, PF=P, u=u, delay=1500, fields=2000, seed=5)
                        wc = max(wc, (r["cdrop"] + r["fdrop"], r["frep"]))
                        unsafe += r["unsafe_rel"] + r["unsafe_cut"]
                    cells.append("rt%d:%d(%d)" % (rt, wc[0], wc[1]))
                print("   %-4s %-3s N=%d  %s   unsafe=%d" % (model, hold, N, "  ".join(cells), unsafe))


def tab_beat():
    print("== C. The beat: PF = 19967 against P = 20000 (phase drifts 33 us per field through the whole period), 12,800 fields, publication jitter w, delay 1500 +/- 1000 us,")
    print("   issue jitter 50 us, rt uniform [0, 2000], hold HP2 (reply + 2P + m, m = 1000); totals per run; seeds 1..3 mean; NO wrap bursts (Gate 2 C1)")
    for model, lam in MODELS:
        for w in (0, 500, 2000):
            for N in (4, 5, 6):
                tot = dict(fl=0, fdrop=0, frep=0, cdrop=0, unsafe_rel=0, unsafe_cut=0)
                for sd in (1, 2, 3):
                    r = run(N=N, hold="HP2", model=model, lam=lam, rt=2000, js=50, w=w, PF=19967, u=0, delay=1500, fields=12800, seed=sd,
                            dc=lambda g: 500 + g.random() * 2000)
                    for kk in tot:
                        tot[kk] += r[kk]
                print("   %-4s w=%4d HP2 N=%d : fl=%d cdrop=%d fdrop=%d frep=%d unsafe=%d" % (
                    model, w, N, tot["fl"] // 3, tot["cdrop"] // 3, tot["fdrop"] // 3, tot["frep"] // 3, tot["unsafe_rel"] + tot["unsafe_cut"]))


def tab_rule():
    print("== E. The cost of the buffer count under HP2 (ADR-0084 rev 3 D4.1): cdrop over the beat, 12,800 fields, publication jitter 0, 2, 6 and 12 ms,")
    print("   delay 500..2500 us, issue jitter 50 us, rt uniform [0, rt], NO wrap bursts; the WORST seed of 1..3 (a cdrop is a field the cut found no free buffer for)")
    for model, lam in MODELS:
        for w in (0, 2000, 6000, 12000):
            for rt in (200, 2000):
                out = []
                for N in (3, 4, 5, 6):
                    cd = 0
                    for sd in (1, 2, 3):
                        r = run(N=N, hold="HP2", model=model, lam=lam, rt=rt, js=50, w=w, PF=19967, u=0, delay=1500, fields=12800, seed=sd,
                                dc=lambda g: 500 + g.random() * 2000)
                        cd = max(cd, r["cdrop"])
                    out.append("N=%d cdrop=%d" % (N, cd))
                print("   %-4s w=%5d rt<=%4d : %s" % (model, w, rt, "  ".join(out)))


def tab_h1_cost():
    print("== F. The cost of A-Q6 (a), revision 2's hold H1 (reply + P + m): cdrop over the beat, 12,800 fields, publication jitter 0, 2, 6 and 12 ms,")
    print("   delay 500..2500 us, issue jitter 50 us, rt uniform [0, rt], NO wrap bursts; the WORST seed of 1..3 (compare table E, the hold HP2)")
    for model, lam in (("O1", 0), ("O2", 2000)):
        for w in (0, 2000, 6000, 12000):
            for rt in (200, 2000):
                out = []
                for N in (3, 4, 5):
                    cd = 0
                    for sd in (1, 2, 3):
                        r = run(N=N, hold="H1", model=model, lam=lam, rt=rt, js=50, w=w, PF=19967, u=0, delay=1500, fields=12800, seed=sd,
                                dc=lambda g: 500 + g.random() * 2000)
                        cd = max(cd, r["cdrop"])
                    out.append("N=%d cdrop=%d" % (N, cd))
                print("   %-4s w=%5d rt<=%4d : %s" % (model, w, rt, "  ".join(out)))


def tab_unsafe():
    print("== D. Safety of the hold rules against the physics (the hold must never release a buffer the display shows or will show)")
    print("   rt in {200, 1000, 4000, 12000} us (a slow reply: a = rt, the latest the firmware may process), latch at lam = 2000, issue at T..T+50, N=6;")
    print("   600 periods; unsafe_rel+unsafe_cut over every u (0..18000 step 2000) and every rt")
    for model, lam in MODELS:
        for hold in ("H0", "H1", "HP2", "H2", "R1_NEWTS", "R1_ADR", "R1_EXP"):
            if model != "O1" and hold == "H2":
                pass
            n = 0
            for rt in (200, 1000, 4000, 12000):
                for u in range(0, 20000, 2000):
                    r = run(N=6, hold=hold, model=model, lam=lam, rt=rt, js=50, PF=P, u=u, delay=1500, fields=600, seed=9, rtfrac="worst")
                    n += r["unsafe_rel"] + r["unsafe_cut"]
            print("   %-4s %-9s : %d unsafe events" % (model, hold, n))
    print("   R1_EXP (issue-anchored, released at expiry) by round trip, O2, worst case a = rt:")
    for rt in (200, 500, 900, 1000, 1100, 2000, 4000, 12000):
        n = 0
        for u in range(0, 20000, 2000):
            r = run(N=6, hold="R1_EXP", model="O2", lam=2000, rt=rt, js=50, PF=P, u=u, delay=1500, fields=600, seed=9, rtfrac="worst")
            n += r["unsafe_rel"] + r["unsafe_cut"]
        print("     rt=%5d us : %d unsafe events" % (rt, n))


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "all"
    if which in ("all", "A"):
        tab_rev1_regression()
    if which in ("all", "B"):
        tab_rules_grid()
    if which in ("all", "C"):
        tab_beat()
    if which in ("all", "E"):
        tab_rule()
    if which in ("all", "D"):
        tab_unsafe()
    if which in ("all", "F"):
        tab_h1_cost()
