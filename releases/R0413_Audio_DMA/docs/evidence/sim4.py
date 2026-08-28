#!/usr/bin/env python3
"""
Independent CCK-level execution of ADR-0029 rev 4:
  - D2's BINDING arc table, as printed in docs/adr/0029-audio-dma.md
  - D9's re-raise rule (service in state 001 re-raises aud_dr, evaluated
    at the MOMENT OF SERVICE, before arrival-driven transitions)
  - SRC-6's added decrement on 101->010 (the arrival's length count)
  - CC-22 (word delivered the same CCK as the slot)
  - F-AU14c (terminal count: perfin/lenfin at VALUE 1)
Written from the ADR text alone; the attempt-3 tooling was NOT read first.
"""
IDLE, DMA_START, OUT_HI, OUT_LO, FIRST_DISCARD = 0, 1, 2, 3, 5
NAMES = {0:"000", 1:"001", 2:"010", 3:"011", 5:"101"}
LINE = 227
SLOT = {0:0x0D, 1:0x0F, 2:0x11, 3:0x13}

class Sim:
    def __init__(self, N, PER, ch=0, A=0x1000, napnav=1, ap=0, log=None,
                 dmasen_note=True, src6_gated=True, src6=True):
        self.N, self.PER, self.ch, self.A = N, PER, ch, A
        self.napnav, self.ap = napnav, ap
        self.dmasen_note = dmasen_note   # NOTE reading: dmasen latched = lenfin when a request is raised
        self.src6, self.src6_gated = src6, src6_gated
        # state
        self.state = IDLE
        self.lencnt = 0; self.percnt = 0
        self.dr = 0; self.dmasen = 0; self.intreq2 = 0
        self.dat = None; self.dat_pending = 0
        self.outbuf = None
        self.ptr = 0; self.lc = A
        self.on = 1; self.ip = 0
        self.ev = []           # (cck, kind, detail)
        self.fetches = []      # (cck, addr, word, is_restart)
        self.bounds = []       # (cck, arc, word_started, lenfin, intreq2_set, ir)
        self.irs = []          # cck of AUDxIR
    # memory: in-block words W1..WN at A..A+2(N-1); anything else tagged X
    def mem(self, addr):
        off = addr - self.A
        if off % 2: return "ODD"
        i = off // 2
        if 0 <= i < self.N: return "W%d" % (i+1)
        return "X%+d" % i
    @property
    def lenfin(self): return self.lencnt == 1
    @property
    def perfin(self): return self.percnt == 1

    def service(self, t):
        """slot service; CC-22 same-CCK delivery"""
        if not (self.dr and self.on): return
        reraise = (self.state == DMA_START)      # D9's pin: evaluated at the moment of service
        restart = bool(self.dmasen)
        if restart:
            self.ptr = self.lc
        addr = self.ptr
        w = self.mem(addr)
        self.dat = w; self.dat_pending = 1
        self.ptr = addr + 2
        self.dr = 0; self.dmasen = 0
        if reraise:
            self.dr = 1                           # D9
        self.fetches.append((t, addr, w, restart))
        self.ev.append((t, "FETCH", "%s addr=$%04X -> %s%s" %
                        ("RESTART" if restart else "fetch", addr, w,
                         " (re-raise, D9)" if reraise else "")))

    def raise_dr(self, latch_lenfin_now):
        self.dr = 1
        if self.dmasen_note:
            if latch_lenfin_now:
                self.dmasen = 1
    def step(self, t):
        # 1. slot service
        if t % LINE == SLOT[self.ch]:
            self.service(t)
        # 2. arcs
        s = self.state
        if s == IDLE:
            if self.on:
                self.state = DMA_START
                self.lencnt = self.N            # lencntrld
                self.dr = 1; self.dmasen = 1    # AUDxDR, dmasen (the forced case)
                self.percnt = self.PER          # percntrld
                self.ev.append((t, "ARC", "000->001 [lencntrld=%d, AUDxDR, dmasen, percntrld]" % self.N))
            else:
                self.percnt = self.PER
        elif s == DMA_START:
            if not self.on:
                self.state = IDLE
            elif self.dat_pending:
                self.state = FIRST_DISCARD
                self.audxir(t, "001->101 latch interrupt")
                if not self.lenfin:
                    self.lencnt -= 1
                self.ev.append((t, "ARC", "001->101 DISCARD %s [AUDxIR, lencount -> %d]" % (self.dat, self.lencnt)))
                self.dat_pending = 0
        elif s == FIRST_DISCARD:
            if not self.on:
                self.state = IDLE
            elif self.dat_pending:
                lf = self.lenfin
                self.state = OUT_HI
                self.percnt = self.PER
                self.outbuf = self.dat          # pbufld1
                acts = ["volcntrld", "percntrld", "pbufld1(%s)" % self.dat]
                if self.src6 and ((not self.src6_gated) or (not lf)):
                    self.lencnt -= 1
                    acts.append("lencount[SRC-6] -> %d" % self.lencnt)
                if self.napnav:
                    self.raise_dr(lf)
                    acts.append("AUDxDR%s" % (" (dmasen: lenfin)" if (lf and self.dmasen_note) else ""))
                self.dat_pending = 0
                self.bounds.append((t, "101->010", self.outbuf, lf, False, False))
                self.ev.append((t, "ARC", "101->010 [%s]" % ", ".join(acts)))
        elif s == OUT_HI:
            if self.perfin:
                self.state = OUT_LO
                acts = []
                if self.ap:
                    acts.append("pbufld2")
                    if self.on: self.raise_dr(self.lenfin); acts.append("AUDxDR")
                    if self.intreq2: self.audxir(t, "010->011 attach"); self.intreq2 = 0; acts.append("AUDxIR(intreq2)")
                    self.audxir(t, "010->011 SRC-5 literal print"); acts.append("AUDxIR[SRC-5]")
                self.percnt = self.PER
                acts.append("percntrld")
                self.ev.append((t, "ARC", "010->011 [%s]" % ", ".join(acts)))
            else:
                self.percnt -= 1
        elif s == OUT_LO:
            if self.perfin:
                if self.on or not self.ip:
                    lf = self.lenfin
                    consumed = self.intreq2
                    self.intreq2 = 0
                    ir = False
                    acts = []
                    if lf and self.on and self.dat_pending:
                        self.lencnt = self.N; acts.append("lencntrld=%d" % self.N)
                    if (not lf) and self.on and self.dat_pending:
                        self.lencnt -= 1; acts.append("lencount -> %d" % self.lencnt)
                    i2 = False
                    if lf and self.on and self.dat_pending:
                        self.intreq2 = 1; i2 = True; acts.append("intreq2")
                    if self.on and self.dat_pending:
                        self.dat_pending = 0
                    self.outbuf = self.dat; acts.append("pbufld1(%s)" % self.dat)
                    if self.on and self.napnav:
                        self.raise_dr(lf)
                        acts.append("AUDxDR%s" % (" (dmasen: lenfin)" if (lf and self.dmasen_note) else ""))
                    self.percnt = self.PER; acts.append("percntrld")
                    if consumed and self.on and self.napnav:
                        self.audxir(t, "011->010 block-done (intreq2 pipeline)"); ir = True
                        acts.append("AUDxIR[block-done]")
                    if self.napnav and not self.on:
                        self.audxir(t, "011->010 manual word interrupt"); acts.append("AUDxIR[manual]")
                    self.state = OUT_HI
                    self.bounds.append((t, "011->010", self.outbuf, lf, i2, ir))
                    self.ev.append((t, "ARC", "011->010 [%s]" % ", ".join(acts)))
                else:
                    self.state = IDLE
                    self.ev.append((t, "ARC", "011->000 exit"))
            else:
                self.percnt -= 1
    def audxir(self, t, why):
        self.ip = 1
        self.irs.append((t, why))
        self.ev.append((t, "AUDxIR", why))
    def run(self, cycles):
        for t in range(cycles):
            self.step(t)
        return self
