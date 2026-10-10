#!/usr/bin/env python3
"""R0536 (specs/barrier_instrument.md 5.3) - the goldens of the host unit test, produced INDEPENDENTLY of the C code.

This is a second implementation, in Python and from the specification's text (sections 2.3-2.4 and 5.3), of what core 0's side must do in the
fake world test_smp_bar.c builds; test_smp_bar.c runs the real smp_bar.c in that world and its printed output and counters must equal these
files byte for byte. Nothing here reads smp_bar.c.

THE FAKE WORLD (test_smp_bar.c implements the same; the constants are restated there):
  cycle clock   bar_cyc() returns the clock, then advances it by STEP; every poll of an acknowledgement word (bar_ldar or bar_ldr) advances it
                by POLL; the harness advances it by LINE_COST[class] before each line boundary of T7.
  tick clock    bar_cnt() returns 0, 1, 2, ... on successive reads.
  bar_freq()    FREQ, so Part A's bound is FREQ/500 = 100 ticks and the shadow's FREQ/10000 = 5 ticks.
  the worker    a poll of worker n's acknowledgement word runs its script first, then returns the word. 'at-once': the newest sequence published
                to n is acknowledged on the first poll after its publish. 'after-K-polls': a sequence is acknowledged once its word has been polled
                K times since its publish (the newest such sequence; the polls, not the clock, drive it). A script may refuse some sequences.
                Acknowledging s writes the check word (ECHO: the sum of the data cell's eight words, or a wrong value if scripted) and then the
                packed word  s | xd<<32 | wt<<44 | nl<<56 | miss<<63  with xd = s % 7, wt = 40 + s % 9, nl = 10 + s % 5 (STREAM, else 0),
                miss = (STREAM and s % 17 == 3).
Usage: python3 -I gen_golden.py <output-directory>
"""
import os
import sys

FREQ, STEP, POLL, C0 = 50000, 20, 30, 1000000
ISAR0, CTR = 0x0000000000A11120, 0x000000008444C004
SCHED = "AAABABA1BBB11A1A3113B33B133A31B3"          # spec 2.4 / ADR-0075 D7.3
CLS = {"A": 0, "B": 1, "1": 2, "3": 3}
LINE_COST = [1000, 1010, 1020, 1030]
NF, NL, S0 = 128, 312, 1000
N_A, WARM, CAL_N = 65536, 256, 4096
HB, TB = 512, 256
K = 0x0101010101010101
M64, M32 = (1 << 64) - 1, (1 << 32) - 1
CMD_ECHO, CMD_STREAM, CMD_MODE, CMD_PING = 1, 2, 3, 4
MON, SPIN, DMB, SEV = 0, 1, 2, 3


class Hist:
    def __init__(self, nb, sh):
        self.nb, self.sh, self.h, self.n, self.mn, self.mx, self.sum = nb, sh, [0] * (HB + 1), 0, M64, 0, 0

    def add(self, v):
        b = v >> self.sh
        self.h[b if b < self.nb else self.nb] += 1
        self.n += 1
        self.sum += v
        self.mn, self.mx = min(self.mn, v), max(self.mx, v)

    def pct(self, num, den):
        """the lower edge of the bucket of the ceil(n*num/den)-th smallest sample, held inside [min, max]; the overflow bucket answers max."""
        if self.n == 0:
            return 0
        want, acc = (self.n * num + den - 1) // den, 0
        for i in range(self.nb):
            acc += self.h[i]
            if acc >= want:
                return min(max(i << self.sh, self.mn), self.mx)
        return self.mx

    def maxv(self):
        return self.mx if self.n else 0


def s32(x):
    x &= M32
    return x - (1 << 32) if x & 0x80000000 else x


class World:
    def __init__(self):
        self.cyc, self.cnt = C0, 0
        self.seqn = [0, 0, 0, 0]
        self.ack = [0, 0, 0, 0]               # the packed word
        self.chk = [0, 0, 0, 0]
        self.pend = [{}, {}, {}, {}]          # after-K-polls: seq -> polls since its publish
        self.pay = [{}, {}, {}, {}]           # seq -> (cmd, a0)
        self.script = ["at-once"] * 4
        self.kpolls = [3] * 4
        self.allow = [None] * 4               # None, or a predicate on the sequence
        self.wrong_chk = [None] * 4           # a sequence whose ECHO check word is wrong
        self.dat = [[0] * 8 for _ in range(4)]

    def cycf(self):
        v = self.cyc
        self.cyc += STEP
        return v

    def cntf(self):
        v = self.cnt
        self.cnt += 1
        return v

    def publish(self, n, seq, cmd, a0):
        self.cntf()                           # TPUB
        self.seqn[n] = max(self.seqn[n], seq)
        self.pay[n][seq] = (cmd, a0)
        self.pend[n][seq] = 0

    def do_ack(self, n, s):
        cmd, a0 = self.pay[n][s]
        if cmd == CMD_ECHO:
            c = sum(self.dat[n]) & M64
            if self.wrong_chk[n] == s:
                c ^= 1
            self.chk[n] = c
        else:
            self.chk[n] = 0
        nl = (10 + s % 5) if cmd == CMD_STREAM else 0
        miss = 1 if (cmd == CMD_STREAM and s % 17 == 3) else 0
        self.ack[n] = (s & M32) | ((s % 7) << 32) | ((40 + s % 9) << 44) | (nl << 56) | (miss << 63)
        for q in [q for q in self.pend[n] if q <= s]:
            del self.pend[n][q]

    def poll(self, n):
        self.cyc += POLL
        sc = self.script[n]
        ok = self.allow[n] or (lambda s: True)
        cur = self.ack[n] & M32
        if sc == "at-once":
            s = self.seqn[n]
            if s > cur and ok(s):
                self.do_ack(n, s)
        elif sc == "after":
            for q in self.pend[n]:
                self.pend[n][q] += 1
            c = [q for q, k in self.pend[n].items() if k >= self.kpolls[n] and q > cur and ok(q)]
            if c:
                self.do_ack(n, max(c))
        return self.ack[n]


# ---------------------------------------------------------------- core 0's side, from the specification's text
class Core0:
    def __init__(self, w):
        self.w = w
        self.mask = self.dead = 0
        self.cal, self.freq, self.tmo_a, self.tmo_b = 0, FREQ, FREQ // 500, FREQ // 10000
        self.mode = [MON] * 4
        self.seen = [0] * 4
        self.b_on = 0
        self.fields = self.have_field = self.taint = 0
        self.s_prev = self.serial_prev_field = 0
        self.f_x = self.f_b = self.f_ms = self.f_rd = 0
        self.window_reset()
        self.out = []

    def window_reset(self):
        self.nf, self.sumf, self.suml, self.nbv, self.xsv = [0] * 4, [0] * 4, [0] * 4, [0] * 4, [0] * 4
        self.lag, self.to, self.ms, self.rd = [0] * 4, [0] * 4, [0] * 4, [0] * 4
        self.nls = self.nlr = 0
        self.X = [Hist(HB, 3), Hist(HB, 3)]
        self.xd, self.wt = Hist(TB, 0), Hist(TB, 0)

    def wait(self, n, want, tmo):
        i, t0 = 0, 0
        while True:
            v = self.w.poll(n)
            if s32((v & M32) - (want & M32)) >= 0:
                return 0, v
            if i == 0:
                t0 = self.w.cntf()
            i += 1
            if i % 64 == 0 and self.w.cntf() - t0 > tmo:
                return 1, v

    def set_mode(self, n, mode):
        self.w.seqn[n] += 1
        p = self.w.seqn[n]
        self.w.publish(n, p, CMD_MODE, mode)
        r, _ = self.wait(n, p, self.tmo_a)
        if r:
            self.dead |= 1 << (n - 1)
            return 1
        self.mode[n] = mode
        return 0

    def variant(self, name, wmask, mode, cmd):
        A, AXD = Hist(HB, 3), Hist(TB, 0)
        ws = [n for n in (1, 2, 3) if (wmask >> (n - 1)) & 1]
        k, w_ok, chk_bad, to, rounds = len(ws), 1, 0, 0, 0
        if wmask & self.dead:
            w_ok = 0
        for n in ws:
            if not w_ok:
                break
            if mode != MON and self.set_mode(n, mode):
                w_ok, to = 0, to + 1
        r = 0
        while w_ok and r < N_A + WARM:
            seq = {}
            for n in ws:
                if cmd == CMD_ECHO:
                    s = self.w.seqn[n] + 1
                    self.w.dat[n] = [(s + i * K) & M64 for i in range(8)]
            t0 = self.w.cycf()
            for n in ws:
                self.w.seqn[n] += 1
                seq[n] = self.w.seqn[n]
                self.w.publish(n, seq[n], cmd, 0)
            for n in ws:
                rr, _ = self.wait(n, seq[n], self.tmo_a)
                if rr:
                    to += 1
                    self.dead |= 1 << (n - 1)
                    w_ok = 0
            t1 = self.w.cycf()
            if not w_ok:
                break
            for n in ws:
                wv = self.w.poll(n)
                if cmd == CMD_ECHO:
                    want = (8 * seq[n] + 28 * K) & M64
                    self.w.cyc += POLL               # the check word's ldr is a poll of line 1 (the fake charges every load the same)
                    if self.w.chk[n] != want or (wv & M32) != (seq[n] & M32):
                        chk_bad += 1
                if r >= WARM:
                    AXD.add((wv >> 32) & 0xFFF)
            if r >= WARM:
                d = t1 - t0
                A.add(d - self.cal if d > self.cal else 0)
                rounds += 1
            r += 1
        for n in ws:
            if mode != MON and not (self.dead >> (n - 1)) & 1 and self.set_mode(n, MON):
                to += 1
        line = "[BAR] A %s k=%d w=%s" % (name, k, "".join(str(n) for n in ws))
        if rounds == 0:
            self.out.append(line + " void reason=%s" % ("timeout" if to else "dead"))
            return
        line += " n=%d min=%d p50=%d p99=%d max=%d xd50=%d xd99=%d xdmax=%d" % (rounds, A.mn, A.pct(1, 2), A.pct(99, 100), A.mx,
                                                                              AXD.pct(1, 2), AXD.pct(99, 100), AXD.maxv())
        line += (" chk=%d" % chk_bad) if cmd == CMD_ECHO else " chk=-"
        line += " to=%d" % to
        self.out.append(line)

    def cal_phase(self):
        A = Hist(HB, 3)
        for _ in range(CAL_N):
            t0 = self.w.cycf()
            t1 = self.w.cycf()
            A.add(t1 - t0)
        self.cal = A.pct(1, 2)
        self.out.append("[BAR] A id isar0=0x%016X ctr=0x%016X cntfrq=%d cal_min=%d cal_p50=%d cal_max=%d n=%d" %
                        (ISAR0, CTR, self.freq, A.mn, self.cal, A.mx, CAL_N))

    def part_a(self, pmu_ok, usable, ring_ok):
        if not pmu_ok or usable == 0 or not ring_ok:
            self.out.append("[BAR] A void reason=%s" % ("pmu" if not pmu_ok else ("no-worker" if usable == 0 else "ring")))
            return
        self.mask = usable
        self.cal_phase()
        first = usable & -usable
        for n in (1, 2, 3):
            m = 1 << (n - 1)
            if not usable & m:
                continue
            for nm, md in (("rt-mon", MON), ("rt-spin", SPIN), ("rt-dmb", DMB), ("rt-sev", SEV)):
                self.variant(nm, m, md, CMD_ECHO)
        self.variant("ping-mon", first, MON, CMD_PING)
        self.variant("ping-spin", first, SPIN, CMD_PING)
        if usable & 3 == 3:
            self.variant("star-mon", 3, MON, CMD_ECHO)
            self.variant("star-spin", 3, SPIN, CMD_ECHO)
        if usable == 7:
            self.variant("star-mon", 7, MON, CMD_ECHO)
            self.variant("star-spin", 7, SPIN, CMD_ECHO)
        self.mask = usable & ~self.dead
        self.b_on = 1 if self.mask else 0
        self.window_reset()
        self.out.append("[BAR] B begin workers=0x%X sched=%s tmo_us=%d cal=%d" % (self.mask, SCHED, 1000000 // 10000, self.cal))

    # ---- Part B
    def shadow(self, cls, serial):
        live = self.mask & ~self.dead
        wm = (live & -live) if cls == 2 else live
        ws = [n for n in (1, 2, 3) if (wm >> (n - 1)) & 1]
        p, w = {}, {}
        t0 = self.w.cycf()
        for n in ws:
            self.w.seqn[n] += 1
            p[n] = self.w.seqn[n]
            self.w.publish(n, p[n], CMD_STREAM, (serial - 1) & M64)
        for n in ws:
            want = p[n] - 1
            w[n] = self.w.poll(n)
            if s32((w[n] & M32) - (want & M32)) < 0:
                lag = ((want & M32) - (w[n] & M32)) & M32
                self.lag[cls] = max(self.lag[cls], lag)
                r, w[n] = self.wait(n, want, self.tmo_b)
                if r:
                    self.to[cls] += 1
                    self.dead |= 1 << (n - 1)
        t1 = self.w.cycf()
        x = t1 - t0 - self.cal if t1 - t0 > self.cal else 0
        self.X[cls - 2].add(x)
        self.f_x += x
        self.f_b += 1
        for n in ws:
            if not (self.dead >> (n - 1)) & 1 and (w[n] & M32) != (self.seen[n] & M32):
                self.seen[n] = w[n]
                self.xd.add((w[n] >> 32) & 0xFFF)
                self.wt.add((w[n] >> 44) & 0xFFF)
                self.f_ms += (w[n] >> 63) & 1
                self.f_rd += 1
                self.nls += (w[n] >> 56) & 0x7F
                self.nlr += 1

    def boundary(self, serial, is_field):
        if not self.b_on:
            return
        cls = CLS[SCHED[self.fields % 32]]
        if cls >= 2:
            self.shadow(cls, serial)
        if is_field:
            s = self.w.cycf()
            if self.have_field and self.taint == 0 and serial > self.serial_prev_field and s > self.s_prev:
                self.nf[cls] += 1
                self.sumf[cls] += s - self.s_prev
                self.suml[cls] += serial - self.serial_prev_field
                self.nbv[cls] += self.f_b
                self.xsv[cls] += self.f_x
                self.ms[cls] += self.f_ms
                self.rd[cls] += self.f_rd
            self.have_field = 1
            if self.taint:
                self.taint -= 1
            self.s_prev, self.serial_prev_field = s, serial
            self.f_x = self.f_b = self.f_ms = self.f_rd = 0
            self.fields += 1

    def status(self):
        if not self.b_on:
            return " bar=void"
        self.taint = 32

        def cls_txt(c, tag):
            t = tag + "%d/%s/%d" % (self.nf[c], (str(self.sumf[c] // self.suml[c]) if self.suml[c] else "-"), self.suml[c])
            if c >= 2:
                x = self.X[c - 2]
                t += "/%d/%d/%d/%d/%d/%d/%d/%d/%d" % (self.nbv[c], self.xsv[c], x.pct(1, 2), x.pct(99, 100), x.maxv(), self.lag[c],
                                                      self.to[c], self.ms[c], self.rd[c])
            return t
        s = cls_txt(0, " bar: A=") + cls_txt(1, " B=") + cls_txt(2, " 1=") + cls_txt(3, " 3=")
        for tag, h in ((" xd=", self.xd), (" wt=", self.wt)):
            s += tag + "%d/%d/%d" % (h.pct(1, 2), h.pct(99, 100), h.maxv())
        s += " rl=%d/%d dead=0x%X" % (self.nls, self.nlr, self.dead & 0xF)
        self.window_reset()
        return s


# ---------------------------------------------------------------- the tests' goldens
def t4():
    """bar_publish's event order per discipline, even and odd sequence, to worker 1 (fresh state)."""
    out = []
    for mode, mname in ((MON, "MON"), (DMB, "DMB"), (SEV, "SEV")):
        for seq in (2, 3):
            b = 0x40 + ((seq & 1) << 5)
            ev = ["str ctl1+0x%02x" % (b + 0x00), "str ctl1+0x%02x" % (b + 0x10), "cnt", "str ctl1+0x%02x" % (b + 0x08)]
            if mode == DMB:
                ev += ["dmb", "str ctl1+0x00"]
            elif mode == SEV:
                ev += ["stlr ctl1+0x00", "dsb", "sev"]
            else:
                ev += ["stlr ctl1+0x00"]
            out.append("T4 %s seq=%d: %s" % (mname, seq, " | ".join(ev)))
    return out


def t5():
    out = []
    cases = [("healthy", {}), ("wrong-chk-100", {"wrong": 100}), ("never", {"never": True}), ("dead", {"dead": True}),
             ("spin-no-mode-in", {"spin": True, "refuse_mode": SPIN}), ("spin-no-mode-back", {"spin": True, "refuse_mode": MON})]
    for name, o in cases:
        w = World()
        c = Core0(w)
        c.cal = 20
        if o.get("wrong"):
            w.wrong_chk[1] = o["wrong"]
        if o.get("never"):
            w.allow[1] = lambda s: False
        if o.get("dead"):
            c.dead = 1
        if "refuse_mode" in o:
            rm = o["refuse_mode"]
            w.allow[1] = lambda s, rm=rm: not (w.pay[1].get(s, (0, 0))[0] == CMD_MODE and w.pay[1][s][1] == rm)
        if o.get("spin"):
            c.variant("rt-spin", 1, SPIN, CMD_ECHO)
        else:
            c.variant("rt-mon", 1, MON, CMD_ECHO)
        out.append("T5 %s: %s dead=0x%X" % (name, c.out[-1], c.dead))
    return out


def t6():
    out = []
    for name, args in (("pmu", (0, 7, 1)), ("no-worker", (1, 0, 1)), ("ring", (1, 7, 0)), ("full", (1, 7, 1))):
        w = World()
        c = Core0(w)
        c.part_a(*args)
        out += ["T6 %s: %s" % (name, l) for l in c.out]
    return out


def t7():
    out = []
    runs = [("plain", {}), ("print40", {"print": 40}), ("backwards", {"back": 60}), ("timeout5", {"to1": True}), ("after3", {"after": True}),
            ("calsat", {"cal": 10 ** 9})]
    for name, o in runs:
        w = World()
        c = Core0(w)
        c.b_on, c.mask, c.dead, c.cal = 1, 7, 0, o.get("cal", 25)
        if o.get("after"):
            w.script = ["after"] * 4
        if o.get("to1"):
            w.allow[1] = lambda s: s <= 3
        serial, status = S0, None
        for f in range(NF):
            for ln in range(NL):
                if o.get("back") == f and ln == 0:
                    serial = 500
                w.cyc += LINE_COST[CLS[SCHED[f % 32]]]
                serial += 1
                c.boundary(serial, ln == NL - 1)
            if o.get("print") and f == o["print"] - 1:
                status = c.status()
        for k in range(4):
            out.append("T7 %s cls=%d nf=%d sumf=%d suml=%d nbv=%d xsv=%d lag=%d to=%d ms=%d rd=%d" % (
                name, k, c.nf[k], c.sumf[k], c.suml[k], c.nbv[k], c.xsv[k], c.lag[k], c.to[k], c.ms[k], c.rd[k]))
        out.append("T7 %s nls=%d nlr=%d dead=0x%X fields=%d pub=%d/%d/%d" % (name, c.nls, c.nlr, c.dead, c.fields, w.seqn[1], w.seqn[2], w.seqn[3]))
        if status is not None:
            out.append("T7 %s status=%s" % (name, status))
    return out


def t8():
    # the specification's three goldens (5.3), verbatim
    return [" bar: A=62/115000/19344 B=62/115010/19344 1=62/115020/19344/19344/7737600/408/416/416/1/0/3/19300 "
            "3=62/115030/19344/19344/23212800/1216/1232/9000/2/0/4/58000 xd=4/6/6 wt=44/48/48 rl=100000/9000 dead=0x0",
            " bar: A=0/-/0 B=0/-/0 1=0/-/0/0/0/0/0/0/0/0/0/0 3=0/-/0/0/0/0/0/0/0/0/0/0 xd=0/0/0 wt=0/0/0 rl=0/0 dead=0x0",
            " bar=void"]


def main():
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)
    for name, fn in (("golden_t4.txt", t4), ("golden_t5.txt", t5), ("golden_t6.txt", t6), ("golden_t7.txt", t7), ("golden_t8.txt", t8)):
        with open(os.path.join(d, name), "w") as f:
            f.write("\n".join(fn()) + "\n")


if __name__ == "__main__":
    main()
