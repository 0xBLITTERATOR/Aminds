# ADR-0065 — The 68000 under v2.1: unchanged inside the bus process; what it observes across the barrier; the Oracle's error bound is zero

*(Title under v2.0: "The 68000's line: its time, its estimated position,
its debt, its interrupts, and ε". The number is kept; the estimate, the
budget and the debt are withdrawn in Manifest v2.1.)*

- **Status:** **PROPOSED, revision 7 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. **Written on Manifest v2.1 as
  proposed.** History: revisions 1–6 FAILED six blind Gate 2 reviews, the
  blocking findings of this ADR all on ε — its derivation, its units, its
  resynchronisation points, its vacuity (B1, BL2, X1, Y2, Y3, Z1–Z3,
  W3–W7); the sixth review's W7 (a cited exporter log that did not exist)
  was corrected at once. Awaiting a seventh blind Gate 2 and Francesco's
  ratification (§6.3). Implements Manifest v2.1 §17.3 (the 68000 inside
  the bus process), §17.8 (ε), §20.3 and §20.4.
- **Scope:** the new machine's 68000, which is the Reference's
  `am_cpu.c` with its 619 bus-coupled sites **untouched**.

## Decisions

### D1 — The 68000's timing, bus coupling and interrupt sampling are the Reference's

The MC68000's instruction semantics, its instruction timing, R0425's
prefetch model, ADR-0015's timed bus path, ADR-0024 A1's ESYNC cycles
for the CIAs, and the interrupt priority sampling at instruction
boundaries against the live `INTREQ`/`INTENA` are kept as code inside
the bus process (ADR-0064 D1). Every chip access is granted at its slot
by the Reference's arbitration; `VHPOSR`/`VPOSR` return the true beam
position; `BBUSY`, `BZERO`, `DMACONR`, `INTREQR`, `DSKBYTR`, `SERDATR`
and the CIAs' registers are read live, as on the hardware. There is no
estimated position, no per-line budget, no debt, no stall at a line's
end (ADR-0064 D3).

### D2 — What the 68000 observes across the barrier, and when

Three things reach the 68000 one or two lines after the hardware would
deliver them, all disclosed in Manifest v2.1 §17.6: **(a)** `CLXDAT` —
Denise composes line N during N+1 and publishes its collision bits into
barrier N+1, so a collision produced in line N is readable from line
N+2; a read in between clears only the bits it returned (Erratum E1);
**(b)** the peripherals' line signals — a drive's `/RDY`, `/TRK0`,
`/CHNG`, index and the keyboard's byte at CIA-A's `SP`, the mouse and
joystick counter steps, the serial line's received bits — applied at the
next line start from the state the bus process published (the CIA write
that caused a step reaches the drive one barrier late, and the drive's
answer one barrier later); **(c)** the input script's events, at the
barrier, as in the Reference's exporter. Of these, the acceptance set
exercises only (b) and (c) (`docs/register_access_counts/`: `CLXDAT`,
`DSKBYTR` and `SERDATR` are read zero times); (b)'s latencies are
mechanical quantities of milliseconds and are **identical in the
Reference's exporter**, which applies input at the barrier too, so the
Oracle sees no difference from them.

### D3 — The CIAs are inside the bus process

The CIAs run on the E clock inside the bus process, as in the Reference
(ADR-0022, ADR-0024 A1): their timers, TOD and serial shifters are the
68000's to read at their exact clocks; their port lines are driven by
the peripherals' publications at line start (D2 (b)). R-SK4 of revision
1 is confirmed by construction.

### D4 — Interrupts are all inside the bus process

Every interrupt source — `VERTB`, the Copper's, the Blitter's, the four
audio channels', the disk's, the serial port's, the CIAs' — is a member
of the bus process and raises at its exact clock; the 68000's
acknowledge is a write at its clock. v2.0's positioned-event merge of
raises and acknowledges (revisions 1–6 D4) has nothing left to merge
and is withdrawn.

### D5 — ε is zero, stated and measured

Manifest v2.1 §17.3 states no estimated position, so the error model
§17.8 asks for has **no terms**: **ε = 0** for every title and every
stage. The exporter writes `golden/<title>/epsilon.txt` as `E <stage> 0 0`
for the record, emits no `F` or `A` events (ADR-0063 D6), and the Oracle
compares rows, audio and progress exactly. The measurement that
confirms it is the Oracle's own verdict on the acceptance set at the
first implementing release: Reference golden output against the new
machine, **PASS with zero admitted rows, zero audio deviation and zero
drift**, or a defect. The one disclosed blind spot, `CLXDAT` (D2 (a)),
is not an ε term: it changes *what* a program reads, not *when* the
68000 runs, and no acceptance title reads it (R-SK2 of ADR-0063 carries
the trigger).

## Alternatives

- **A per-line budget with an estimated position and a derived ε**
  (Manifest v2.0; revisions 1–6, five formulations) — withdrawn: six blind
  reviews found each unsound or empty, for reasons recorded verbatim in
  `releases/R0516_Skeleton_Gate0/docs/`; Francesco chose A2.
- **Resynchronisation points to bound the accumulated displacement**
  (revisions 4–5) — withdrawn: not decidable with §17.8's rigour; moot at
  ε = 0.
- **Collisions computed inside the bus process** (ε = 0 including
  `CLXDAT`) — declined by Francesco; disclosed instead (ADR-0063 R-SK2).

## Consequences

- `am_cpu.c` is not a surface of change in this milestone; the CPU's
  Gate 4 suites (R0001–R0324, R0425, R0506) run against the bus process
  unchanged.
- The Oracle's R0513–R0515 tools are used at ε = 0; no amendment to
  them is required for this machine (the three proposed in revisions 4–6
  are withdrawn).
- `epsilon.txt` is written so that a future release that introduces an
  estimate has a place to put a non-zero value and must derive it under
  §17.8.

## Residuals and decisions for Francesco

- **R-SK4** — confirmed by construction (D3).
- **R-SK8** — withdrawn (revision 7): no bound to watch.
- **Decision for Francesco:** ratify D1–D5 together with Manifest v2.1.
