# ADR-0065 — The 68000 under v2.1: unchanged inside the bus process; what it observes across the barrier; the Oracle's error bound is zero

*(Title under v2.0: "The 68000's line: its time, its estimated position,
its debt, its interrupts, and ε". The number is kept; the estimate, the
budget and the debt are withdrawn in Manifest v2.1; the file name
`0065-cpu-line-time-and-position.md` is kept with the number.)*

- **Status:** **PROPOSED, revision 11 (2026-10-02)** — revision 7 FAILED the seventh blind Gate 2 (the drive's latency claim, a citation, `CLXDAT`'s wording), revision 8 the eighth (the HAL-side models' steps, a citation, the exercised inputs); applied here — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. **Written on Manifest v2.1 as
  proposed.** History: revisions 1–6 FAILED six blind Gate 2 reviews, the
  blocking findings of this ADR all on ε — its derivation, its units, its
  resynchronisation points, its vacuity (B1, BL2, X1, Y2, Y3, Z1–Z3,
  W3–W7); the sixth review's W7 (a cited exporter log that did not exist)
  was corrected at once. Revision 9 passed the ninth's scrutiny but for text in the other two documents; revision 10 PASSED the tenth blind Gate 2 WITH CONDITIONS (none on this ADR beyond its Status line). **Before Francesco for ratification** (§6.3). Implements Manifest v2.1 §17.3 (the 68000 inside
  the bus process), §17.8 (ε), §20.3 and §20.4.
- **Scope:** the new machine's 68000, which is the Reference's
  `am_cpu.c` with its 619 bus-coupled sites **untouched**.

## Decisions

### D1 — The 68000's timing, bus coupling and interrupt sampling are the Reference's

The MC68000's instruction semantics, its instruction timing, R0425's
prefetch model, ADR-0015's timed bus path, ADR-0024's E-synchronised CIA
cycles (and its Amendment A1's autovectored acknowledge), and the interrupt priority sampling at instruction
boundaries against the live `INTREQ`/`INTENA` are kept as code inside
the bus process (ADR-0064 D1). Every chip access is granted at its slot
by the Reference's arbitration; `VHPOSR`/`VPOSR` return the true beam
position; `BBUSY`, `BZERO`, `DMACONR`, `INTREQR`, `DSKBYTR`, `SERDATR`
and the CIAs' registers are read live, as on the hardware. There is no
estimated position, no per-line budget, no debt, no stall at a line's
end (ADR-0064 D3).

### D2 — What the 68000 observes across the barrier, and when

Three things cross the barrier, all disclosed in Manifest v2.1 §17.6: **(a)** `CLXDAT` —
Denise composes line N during N+1 and publishes its collision bits into
barrier N+1, so a collision produced at clock c of line N enters the register at barrier N+1 (the first step boundary at or after line N+1's last clock): a read in the window c..barrier misses it and clears what it returned; the first read after the barrier returns it; every read with no window since the previous read returns the Reference's value (the exact residual, §17.6); a read in between clears only the bits it returned (Erratum E1);
**(b)** the HAL-side models' machine-facing steps — the keyboard model's tick at CIA-A's `SP`, the pointing model's field hook, the serial line's far end, a disk image inserted or ejected — executed at the barrier's step boundary against the bus process's live state (ADR-0063 D1 (5)), where the Reference's exporter executes them. **The drive is not one of
them**: it is a member of the bus process (ADR-0063 D1 (2)), so a motor,
step or select written to CIA-B reaches its pins at the write's clock,
its `/RDY`, `/TRK0`, `/CHNG` and index are sensed live, and its word
stream, `DSKSYNC`, `DSKBLK` and the index interrupt are at the
Reference's clocks (the seventh review's V1); **(c)** the input script's events, at the first step boundary at or after the named line's start — the Reference's exporter's own predicate, so both machines apply
them at the same boundary. Of these, the acceptance set exercises only (b) — every field, through the keyboard model's sync and power-up traffic and the pointing model's field hook — and not (a) (`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`: `CLXDAT`, `DSKBYTR` and `SERDATR` are read zero times) nor (c) (the golden runs use no input script); (b) executes where the Reference's exporter executes it, so the Oracle sees no difference from it.

### D3 — The CIAs are inside the bus process

The CIAs run on the E clock inside the bus process, as in the Reference (ADR-0022; E-synchronised access per ADR-0024's own decisions, the acknowledge per its Amendment A1): their timers, TOD and serial shifters are the
68000's to read at their exact clocks; their port lines are driven by the drive
live, inside the bus process, and by the HAL-side models' machine-facing steps at the barrier (D2 (b)). R-SK4 of revision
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
is outside ε's model: a different value read can change the program's
path, and so its timing; it is disclosed, no acceptance title reads it,
and R-SK2 of ADR-0063 carries the trigger.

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
