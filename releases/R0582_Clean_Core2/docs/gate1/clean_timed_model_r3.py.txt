# REVISION 3 (2026-12-07, Gate 1 revision 3, Sonnet 5.5; answers Gate 2 round 2 R-3 and R-4). clean_timed_model_r2.py.txt and clean_timed_model_out_r2.txt are KEPT UNCHANGED (records);
# this file is r2 with TEXT changes only, no change to any computation: (1) R-3: the two sentences of r2's MODEL_NOTE that revision 1 got wrong (L1 "late by up to C"; "G = 1800 ... a cost of L2
# that L1 does not have") are struck and replaced by the true statements; (2) R-4: `burst` is R0546's PARAMETER, not R0546's value (R0546's own value is 0: its Gate 2 attempt 2, C1, removed wrap bursts as
# unsourced, flip_cells_timed.py:8); the 0.02 of table K3 is R0582's OWN ASSUMPTION; (3) the regression line names clean_timed_model_out_r3.txt. The tables are unchanged by these edits (the output
# clean_timed_model_out_r3.txt reproduces r2's tables to the figure: see its tail).
# REVISION 2 (2026-12-07, Gate 1 revision 2, Sonnet 5.5; answers Gate 2 round 1 B-3, B-4, N-6; revision 1 is clean_timed_model.py.txt, kept, its output clean_timed_model_out.txt kept).
# What revision 2 changes in the model (the lines marked R0582-r2): (1) B-3: a target that falls inside a clean is TAKEN AT THE CLEAN'S END (what the code does: core 2 notices the target
# only when the atomic clean ends) and takes the NEWEST publication AT THAT INSTANT; if that publication arrived during the clean it needs its own clean, started at once, and is posted at its end
# (up to 2C after the target); (2) N-6: core 2 cleans only the NEWEST uncleaned publication when it becomes free (CC-6.2): a publication that arrives while core 2 is busy WAITS, and a newer
# one supersedes it (never cleaned, as in the code), and L2 cleans only the newest deferred publication after the target's post; (3) B-4: L2's guard G can be a number, or "self" = the largest
# clean core 2 has itself measured so far (FS_CLN_MAX's source), with the clean's duration varying (cj: +-fraction, an outlier option); (4) the `burst` parameter (two markers delivered at once)
# is run in table K3; (5) counters dgt (posts later than C: a second clean was needed). Still not modelled, said: core 2's busy time in the post's round trip, in the health call and in the
# re-anchor (a publication arriving then waits up to a few hundred us more: for lateness harmless, it is roughly a period from its target).
# R0582 Gate 1 (Sonnet 5.5, 2026-12-07): clean_timed_model.py.txt = releases/R0546_Flip_Core/tests/host/flip_cells_timed.py (the part above its table functions) with the R0582 additions
# (arguments C, rule, G of run(); the lines marked R0582) and R0582 tables K and K2 in place of R0546 tables A-F. Run as: python3 -I -B clean_timed_model.py (copy to a .py first).
# Regression: with C = 0 every run() figure equals the original flip_cells_timed.run to the figure (checked on four configurations at Gate 1, see clean_timed_model_out_r3.txt tail).
# Not a test yet: Gate 3 installs it as tests/host/clean_timed_model.py (specs CC-15.5).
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
        fields=12800, m=1000, seed=1, dc=None, burst=0.0, C=0, rule="L1", G=None, cj=0.0, outl=0.0):
    rng = random.Random(seed)
    rc = random.Random(seed + 1000)      # R0582-r2: a separate stream for the clean's duration, so that cj = 0 draws nothing from rng (C = 0 regression, and revision 1's streams unchanged)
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
              unsafe_rel=0, unsafe_cut=0, ages=[], pubt={}, lastrel=0, lrep=0, lover=0, c2busy=0, cl={}, ivl=[], delayed=0, dsum=0, dmax=0, dgt=0, cwait=None, ptarget=None, gmax=0, nclean=0, seen=set(), ndefer=0)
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

    # ---- R0582-r2: core 2's clean machinery (CC-4.1, CC-6.2, CC-8.2) ----
    def cdur():                                   # one clean's duration: C, or C varying (cj), with an occasional outlier (outl: probability of 2C)
        d = C
        if cj:
            d = C * (1.0 + cj * (2.0 * rc.random() - 1.0))
        if outl and rc.random() < outl:
            d = 2.0 * C
        return d

    def start_clean(b, t):                        # core 2 is idle at t and starts the atomic clean of b
        d = cdur()
        D["c2busy"] = t + d; D["cl"][b] = t + d; D["nclean"] += 1
        D["ivl"].append((t, t + d)); D["ivl"] = D["ivl"][-8:]
        if d > D["gmax"]:
            D["gmax"] = d                         # the self-measured guard: the largest clean core 2 has timed so far (FS_CLN_MAX's reading); known at the clean's end, consulted only after it
        if D["cwait"] == b:
            D["cwait"] = None
        push(t + d, "cleandone", b)

    def try_start(t):                             # core 2 is idle at t: clean the newest uncleaned publication, unless L2's guard defers it
        b = D["cwait"]
        if b is None:
            return
        Tn = (int(t // P) + 1) * P
        if rule == "L2" and G is not None:
            g = D["gmax"] if G == "self" else G   # "self": the largest measured so far (0 before the first clean: the first clean starts on sight)
            if Tn - t < g:
                if (b, D["pubt"][b]) not in D["seen"]:                # one count per deferred PUBLICATION (the buffer index is re-used)
                    D["seen"].add((b, D["pubt"][b])); D["ndefer"] += 1
                return
        start_clean(b, t)

    def take(te):                                 # the take at the instant te (the target's time, or the end of the clean in progress at the target): core 2 is idle
        T0 = D["ptarget"] if D["ptarget"] is not None else te
        D["ptarget"] = None
        if rule == "L2":
            cand = [b for b in D["pubq"] if D["cl"].get(b) is not None and D["cl"][b] <= te]
            if cand:
                new = cand[-1]; k = D["pubq"].index(new)
                D["fdrop"] += k; D["pubq"] = D["pubq"][k + 1:]          # older ones never shown; newer uncleaned ones wait (tail stops at the taken slot)
            else:
                new = None
        else:
            new = D["pubq"][-1] if D["pubq"] else None
            if new is not None:
                D["fdrop"] += len(D["pubq"]) - 1; D["pubq"] = []
        if new is not None:
            D["busy"].add(new)
            D["fl"] += 1
            if rule == "L1" and D["cl"].get(new) is None:
                start_clean(new, te)                                   # the newest arrived during the clean in progress: its own clean, started at once
            tpost = max(te, D["cl"][new]) if rule == "L1" else te
            if tpost > T0:
                D["delayed"] += 1; D["dsum"] += tpost - T0; D["dmax"] = max(D["dmax"], tpost - T0)
                if C and tpost - T0 > C * 1.0001:
                    D["dgt"] += 1
            ti = tpost + (rng.random() * js if js else 0)
            if rtfrac == "uniform":
                a = rng.random() * rt
            elif rtfrac == "worst":
                a = rt
            else:
                a = 0
            push(ti, "issue", (new, ti, a))
            tend = ti + rt
        else:
            D["frep"] += 1
            tend = te
        if C:
            push(tend, "trystart", None)                              # L2: the deferred clean starts after the post's reply; L1: a waiter, if any, starts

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
                if C:
                    D["cl"][arg] = None                                        # R0582-r2: a re-published buffer is a NEW publication, uncleaned (the mark is keyed by publication, CC-6.1)
                    D["cwait"] = arg                                           # R0582-r2: the newest uncleaned publication; a still older waiter is superseded (never cleaned: CC-6.2)
                    if t >= D["c2busy"]:
                        try_start(t)                                           # core 2 is idle: it sees the new head on its next spin pass
                else:
                    D["cl"][arg] = t
        elif kind == "release":
            b, = arg
            be = [e for (s_, e) in D["ivl"] if s_ <= t < e]
            if be:
                for i, (hb, texp, mode) in enumerate(D["held"]):
                    if hb == b and texp == t and mode == "expiry":
                        D["held"][i] = (hb, be[0], mode); push(be[0], "release", (b,)); break
                continue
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
            if C and t < D["c2busy"]:
                D["ptarget"] = t                                         # R0582-r2 (B-3): a clean is in progress; core 2 notices the target only when it ends, and takes THEN (the newest at that instant)
            else:
                take(t)
        elif kind == "cleandone":
            if D["ptarget"] is not None:
                take(t)                                                  # the target that fell inside this clean is served first (CC-4.3: the target check precedes the head check in a spin pass)
            else:
                try_start(t)
        elif kind == "trystart":
            if t >= D["c2busy"]:
                try_start(t)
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
                if D["pend"] is not None: D["lover"] += 1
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
            elif D["pend"] is None:
                D["lrep"] += 1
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
                age_mean=(sum(ages) / len(ages)) if ages else 0, age_max=max(ages) if ages else 0, shown=len(ages),
                lrep=D["lrep"], lover=D["lover"], ndefer=D["ndefer"], delayed=D["delayed"], dmean=(D["dsum"] / D["delayed"]) if D["delayed"] else 0, dmax=D["dmax"],
                dgt=D["dgt"], nclean=D["nclean"], gmax=D["gmax"])



MODEL_NOTE = """
R0582 Gate 1 extension of R0546's p1_timed.py (flip_cells_timed.py): everything above this line is that file UNCHANGED except the arguments C, rule and G of
run() and the places marked R0582. [model] output, not a measurement. What was added:
  C      core 2's clean time of one publication, microseconds (0 = today: core 0 cleans before publishing, the publication time already carries it)
  The clean is ATOMIC (not chunked) and starts when core 2 sees the new head (its spin reads head on every pass), unless the rule defers it; cleans are serial
  on core 2; a target that falls inside a clean is served at the clean's end; a hold whose release falls due during a clean is released at its end (N6).
  rule L1 "post late": at a target core 2 takes the NEWEST publication (as today: tail = head, D4.4 unchanged) and posts at max(T, the end of a clean in
         progress, the end of that publication's own clean). [r3, R-3: the sentence "the post is late by up to C" of revisions 1 and 2's note is SUPERSEDED, it was false for two close
         publications: late by at most C when the publication taken is the one just cleaned, by at most 2C when a newer one arrived during the clean (the paragraph REVISION 2 below, CC-4.5).]
  rule L2 "show the old one again": core 2 CANNOT post on time while an atomic clean runs, so the only way to post on time is not to start a clean that would
         not end before the target: a publication seen less than G microseconds before the next target is NOT cleaned then (DEFERRED); at the target core 2
         takes the newest publication whose clean is COMPLETE (tail stops at the taken slot, D4.4 amended; if none is newer than the last taken, a repeat),
         posts on time, and after the post's reply cleans the deferred publication, which is then shown a period later or superseded.
         G = C is the ORACLE guard (core 2 knows its own clean time exactly); G = 1800 is a FIXED guard, the top of the computed range of C (a variant shown only so that he sees it).
         [r3, R-3: the sentences "G = 1800 is the fixed guard ... (what a ratified constant could be before the sitting has measured C). A guard is a number the sitting does not yet
         have: that is a cost of L2 that L1 does not have." of revisions 1 and 2's note are SUPERSEDED, they were false (Gate 2 round 1 B-4): core 2 times every clean already, and the guard
         recommended for L2 is G = "self", the largest clean core 2 has itself timed this boot, with no ratified constant (the paragraph REVISION 2 below, CC-8.2).]
  New counters: delayed (posts later than the target by the clean: count, percent of flips, mean and max us), ndefer (L2: cleans deferred past a target),
  lrep (display latches with nothing new: a repeat the viewer sees), lover (a posted offset overwritten by a later one before any latch: a flip never shown).
REVISION 2 (Gate 2 round 1): THE TAKE INSTANT (B-3). A target that falls inside a clean is noticed when the clean ends (the clean is atomic and the target check precedes the head
  check in a spin pass); core 2 then takes the NEWEST publication at THAT instant. If it is the one just cleaned, the post follows at once (late by the rest of that clean, at most C).
  If a newer publication arrived DURING the clean, it is the one taken: its own clean starts at once and the post follows its end: late by up to 2C (needing two publications within C).
  A publication that arrives while core 2 is busy WAITS (cwait); a newer one supersedes it, so only the newest uncleaned publication is ever cleaned (CC-6.2).
  L2's guard G: a number (G = C the ORACLE guard, G = 1800 the FIXED one), or G = "self": the largest clean core 2 has itself timed so far (FS_CLN_MAX's source; 0 before the first
  clean, so the first clean starts on sight) - no ratified constant (B-4). cj: the clean's duration varies uniformly +-cj around C (a model parameter, a choice, NOT a measurement:
  the interference core 0 causes is the sitting's number); outl: probability that a clean takes 2C (one slow clean raises the self-measured guard for good: L2's residue).
  dgt counts posts later than C (two cleans in the delay). `burst` is R0546's PARAMETER (a step spanning a field wrap delivers two markers at once), NOT R0546's VALUE: in R0546 the value is 0
  (its Gate 2 attempt 2, C1, found the burst premise unsourced and rebuilt the model with no wrap bursts, flip_cells_timed.py:8). It is 0 in K; the 0.02 of K3 is R0582's OWN ASSUMPTION
  (2 percent of paired cuts), a choice, not a measurement and not R0546's. For calibration the board: R0581 S2 at t = 380 s counts fdrop 48 of 18511 publications (0.26 percent) for ANY two
  publications between consecutive targets (docs/gate0/evidence/flip_windows_r0581_s2_f.txt), against this model's fdrop of 180 of about 12800 cuts (1.4 percent) without bursts and 424 (3.3 percent)
  with 0.02: the model is pessimistic about close publications, not optimistic. The frequency of the 2C case is therefore NOT KNOWN; the bound 2C is the code's (CC-4.5).
Parameters of the runs below (all [model], from R0546 table C's own values and the Gate 0 captures): N = 5, hold HP2 (reply + 2P + m, m = 1000), O2
(latched display), PF = 19967 (the beat), publication jitter w, delay 500..2500 us (core 0's drain, as table C; the removed clean would make it about C
earlier: a phase shift only, the beat sweeps every phase), issue jitter 50 us, round trip uniform [0, 400] us (the board's p99 is 324-368 us, Gate 0 4.2),
12,800 fields, seeds 1..3 averaged. lam = the latch's distance after the target: the free time between the target and the display's latch. NOT SOURCED
(ADR-0084 D4.5 "[unverified]"); annotation A-2 sets phi = phi_1 - J with J = 3,112 us, so the slack lies near 3.1 ms; the runs span lam = 1,000, 2,000 and
3,200 us to show where a late post stops costing a repeat.
"""

def avg(rs, k):
    return sum(r[k] for r in rs) / len(rs)

def one(C, rule, lam, w, G=None, N=5, burst=0.0, cj=0.0, outl=0.0):
    return [run(N=N, hold="HP2", model="O2", lam=lam, rt=400, js=50, w=w, PF=19967, u=0, delay=1500, fields=12800, seed=sd,
                dc=lambda g: 500 + g.random() * 2000, C=C, rule=rule, G=G, burst=burst, cj=cj, outl=outl) for sd in (1, 2, 3)]

def row(label, rs):
    fl = avg(rs, "fl")
    print("   %-26s fl=%6.0f delayed=%5.0f (%4.2f%%) delay mean/max=%4.0f/%4.0f us (>C:%4.0f) ndefer=%5.0f cdrop=%4.0f fdrop=%4.0f frep=%4.0f lrep=%4.0f lover=%3.0f unsafe=%d age=%5.0f/%5.0f" % (
        label, fl, avg(rs, "delayed"), 100.0 * avg(rs, "delayed") / max(fl, 1), avg(rs, "dmean"), avg(rs, "dmax"), avg(rs, "dgt"), avg(rs, "ndefer"), avg(rs, "cdrop"),
        avg(rs, "fdrop"), avg(rs, "frep"), avg(rs, "lrep"), avg(rs, "lover"), sum(r["unsafe_rel"] + r["unsafe_cut"] for r in rs), avg(rs, "age_mean"), avg(rs, "age_max")))

def tab_clean():
    print("== K. R0582 revision 2: the clean on core 2 under the two late rules. N = 5, O2, HP2, means of seeds 1..3 (12,800 fields each). Clean duration constant = C unless a row says cj/outl.")
    print("   L2 guards: G=C the ORACLE (core 2 knows C exactly), G=1800 the FIXED constant, G=self the largest clean core 2 has itself timed so far (B-4), with the clean varying +-10 percent (cj=0.1);")
    print("   'self+slow' adds one clean in 200 taking 2C (one slow clean raises the self-measured guard for good); 'L1 cj' is L1 with the same varying clean, for comparison.")
    for w in (500, 2000):
        for lam in (1000, 2000, 3200):
            print("-- publication jitter w = %d us, latch %d us after the target" % (w, lam))
            row("C=0 (today)", one(0, "L1", lam, w))
            for C in (400, 560, 1000, 1300, 1800):
                row("C=%4d L1" % C, one(C, "L1", lam, w))
                row("C=%4d L1 cj=0.1" % C, one(C, "L1", lam, w, cj=0.1))
                row("C=%4d L2 G=C" % C, one(C, "L2", lam, w, G=C))
                row("C=%4d L2 G=self cj=0.1" % C, one(C, "L2", lam, w, G="self", cj=0.1))
                row("C=%4d L2 self+slow" % C, one(C, "L2", lam, w, G="self", cj=0.1, outl=0.005))
                row("C=%4d L2 G=1800" % C, one(C, "L2", lam, w, G=1800))

def tab_k3():
    print("== K3. L1's bound (Gate 2 round 1 B-3): the take at the clean's END; the post is late by up to C when the publication taken is the one just cleaned, by up to 2C when a newer one arrived")
    print("   during the clean (two publications within C). w = 500, latch 2,000 us, N = 5; burst = 0 and 0.02 (the parameter exists in R0546's model with the value 0; 0.02 is R0582's OWN ASSUMPTION, 2 percent of paired cuts, a step spanning a field wrap delivering two markers at once; the board's fdrop is 0.26 percent); seeds 1..3.")
    for C in (400, 560, 1000, 1800):
        for burst in (0.0, 0.02):
            row("C=%4d L1 burst=%.2f" % (C, burst), one(C, "L1", 2000, 500, burst=burst))
    print("   (the same with w = 2,000)")
    for C in (560,):
        for burst in (0.0, 0.02):
            row("C=%4d L1 burst=%.2f w=2000" % (C, burst), one(C, "L1", 2000, 2000, burst=burst))

def tab_t10():
    print("== K2. the Spooky Town t = 10 window's shape: 250 fields (5 s), every publication 10 ms or more before its target (u = 8,533 us puts the first publication 10.0 ms")
    print("   before its target; the beat PF - P = -33 us a field then moves it to 18.3 ms before it by the 250th; fph p95 = 11,000 us measured at t = 10); w = 0, 500; seeds 1..3 averaged")
    for lam in (2000, 3200):
        print("-- latch %d us after the target" % lam)
        for w in (0, 500):
            for C, rule, G in ((0, "L1", None), (560, "L1", None), (1800, "L1", None), (560, "L2", 1800), (560, "L2", "self"), (1800, "L2", 1800)):
                rs = [run(N=5, hold="HP2", model="O2", lam=lam, rt=400, js=50, w=w, PF=19967, u=8533, delay=1500, fields=250, seed=sd, C=C, rule=rule, G=G) for sd in (1, 2, 3)]
                row("w=%d C=%4d %s%s" % (w, C, rule, (" G=%s" % G) if G else ""), rs)

def regress():
    """C = 0 of this file against the ORIGINAL flip_cells_timed.run (path in the environment variable R0546_TIMED), same arguments, 3,000 fields."""
    import importlib.util, os
    path = os.environ.get("R0546_TIMED")
    spec = importlib.util.spec_from_file_location("orig_timed", path); orig = importlib.util.module_from_spec(spec); spec.loader.exec_module(orig)
    keys = ("fl", "fdrop", "frep", "cdrop", "unsafe_rel", "unsafe_cut", "age_mean", "age_max", "shown")
    bad = 0
    print("== REGRESSION (revision 2): run(C=0) of this file against the original flip_cells_timed.run, same arguments, 3,000 fields: " + ", ".join(keys))
    for kw in (dict(N=5, model="O2", lam=2000, w=500, rt=400), dict(N=5, model="O2S2", lam=2000, w=2000, rt=2000), dict(N=4, model="O1", lam=0, w=0, rt=200), dict(N=6, model="O2", lam=3200, w=500, rt=400)):
        a = run(hold="HP2", fields=3000, seed=1, dc=lambda g: 500 + g.random() * 2000, **kw)
        b = orig.run(hold="HP2", fields=3000, seed=1, dc=lambda g: 500 + g.random() * 2000, **kw)
        same = all(a[k] == b[k] for k in keys); bad += not same
        print("   N=%d %s lam=%d w=%d rt=%d: %s" % (kw["N"], kw["model"], kw["lam"], kw["w"], kw["rt"], "SAME" if same else "DIFFERS " + str([(k, a[k], b[k]) for k in keys if a[k] != b[k]])))
    print("   (regression bad: %d)" % bad)

if __name__ == "__main__":
    import sys
    if "--regress" in sys.argv:
        regress(); sys.exit(0)
    print(MODEL_NOTE)
    tab_clean()
    tab_k3()
    tab_t10()
