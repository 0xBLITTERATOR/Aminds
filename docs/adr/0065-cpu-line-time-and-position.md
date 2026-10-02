# ADR-0065 — The 68000's line: its time, its position, its debt, its interrupts, and ε

- **Status:** **PROPOSED, revision 6 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. **Written on Manifest Erratum
  E2 as proposed** (the 68000–Blitter pair; Francesco's choice A). Revision 1 FAILED its blind
  Gate 2 (B1, B2, B8, C5); revision 2 FAILED attempt 2 (BL2, BL3, C-b, C-e, C-g, C-h); revision 3
  FAILED attempt 3 (X1, K4–K6, K8); revision 4 FAILED attempt 4 (Y2, Y3,
  L2, L5); revision 5 FAILED attempt 5 (Z1–Z3, M1–M3, M5, M6 —
  `gate2_blind_review_5.md`), after which the error model was rebuilt on
  E2. Awaiting a sixth blind Gate 2 and Francesco's
  ratification (§6.3). Implements
  Manifest v2.0 §17.3 as amended by E2 (the budget's unit, the CPU's
  position, the CPU's view of interrupts), §20.3 and §20.4.
- **Scope:** the new machine's CPU process. The MC68000's instruction
  semantics and its own instruction timing (the Reference's, through the
  CPU milestone and R0425's prefetch model) are **kept**; only the bus
  coupling and the interrupt sampling change.

## Decisions

### D1 — Line time is the CPU's own clock, charged by the Reference's instruction timing

The CPU keeps its per-instruction cycle counts. Line time runs 454 CPU
clocks, 0..453 (227 colour clocks × 2; PAL only). Each instruction's cycles are
charged as it executes; the CPU's **position** is `line_time / 2` in
colour clocks. Under E2 this position is the hardware's whenever the
state the CPU observed in the line is the hardware's: its slot waits are
real (D2), its instruction timing the Reference's. The Manifest's word
"estimated" survives for the cases D5 names, where the CPU observes
something one line late.

### D2 — A chip access is charged to the slot the pair's grant rule gives it, which positions it

An arbitrated access (chip RAM, slow RAM, custom registers) takes the
**slot the pair's grant rule grants it at or after the current position**
(ADR-0064 D3: the first open slot of either parity when no blit holds the
bus; under a nasty-off blit, the released slot after three unsatisfied
clocks; under a nasty-on blit, the first open slot the template leaves) —
the Reference's `cpu_slot_is_eligible` and monitor, run inside the pair;
the access's position is that slot's; line time advances to it if behind. ROM, CIA (on the E clock, ADR-0024's ESYNC arithmetic kept as a
closed-form duration) and internal cycles charge time only. A write's
event carries the opportunity's position; a `VHPOSR`/`VPOSR` read returns
the position **of its own opportunity** (after it is charged) and the exact
line number (minor of revision 1 settled).

### D3 — When the budget ends: stall and debt, specified (findings C5, C-g)

Two straddles. **(a)** An access finds no opportunity left in the line:
the instruction is suspended with that access pending; at the next line
**first** the pending access is served at the first opportunity **at or
after the overrun position** (the clocks the instruction had already run
past the line's end, finding K5) and charged there (its own two colour clocks are *not* in the debt), **then**
the instruction's remaining cycles — the debt — are charged, **then** new
instructions begin. **(b)** An instruction's internal, ROM or CIA cycles
run past the line's 454 clocks with no chip access pending (§20.3's main
case): the instruction completes in the line's time accounting, and the
overrun — the clocks past 454 — is the debt charged at the start of the
next line before any new instruction, so that the next line's estimated
positions start at the overrun, not at 0. Unspent budget never carries.
Debt is deterministic because the budget is.

### D4 — The CPU's view of interrupts and of the registers that report them (findings B8, BL3, C-e)

The CPU samples its interrupt priority level at the instruction boundaries
the MC68000 defines, against a view that includes, at its current
position p: **(a)** raises positioned ≤ p from sources it may
observe — the Copper's raises and the Copper's `INTENA`/`INTREQ` writes of
this line, its own `INTREQ` `SET` writes, the CIAs' timer/TOD/serial raises
(in its own process, exact on the E clock); **(b)** raises it can compute
in closed form from published state — each audio channel's `AUDxIR` at its
sample positions from period and length; **the Blitter's `BLIT` at its
exact completion slot, from the pair's own process** (E2), `VERTB` at line 0 position 0 (the Reference's
disclosed first-frame gap kept); **(c)** the disk's and serial port's
raises, positioned at the line's last position, seen at the next line
start; **(d)** its own acknowledges and enable changes immediately. Raises,
acknowledges and enable changes in this view are ordered by the merge's
tie-break, so the level never disagrees with the published `INTREQ` at the
barrier **and**, between barriers, **every CPU read of `INTREQR`, `INTENAR`,
`DMACONR` (its `BBUSY` and `BZERO` bits exact, from the pair) and `VPOSR`/`VHPOSR` is served from this same view** (finding
BL3): a handler that reads `INTREQR` sees the bit that raised its level.
The interrupt acknowledge cycle is an ESYNC cycle (ADR-0024 A1), charged
as a closed-form E-clock duration, not as an opportunity; `STOP` ends at
the position of the first raise in the view at or above its mask, or
re-evaluates at the next line start if none. Exception processing is charged at the
MC68000's cycle counts, its stack and vector accesses as opportunities,
which positions the handler's first write.

### D5 — ε: one dimensionless bound per stage, from the in-line blind spots E2 leaves, counted from the Reference's trace, confirmed by measurement (findings B1, BL2, K8, Y2 (d), Z2, M1, M2, M5, M6)

**What remains estimated under E2.** The CPU's position differs from the
hardware's only where it observes something the schedule delivers a line
late or where its slot budget differs from the hardware's for a line. The
sources, each bounded by **one line** per occurrence, in **lines of CPU
progress**:

- **T_cop** — a line in which the CPU writes `COPJMPx`, `COPxLC`, the
  Copper's `DMACON` bit, or a word of the running Copper list (§17.6):
  the Copper acts at the next barrier, so the CPU keeps the even open
  slots the Copper would have taken for the rest of that line — at most
  `(227 − p)/227` lines gained, once per such line — and the Copper's
  own output is one line late, which a Copper raise the CPU then waits on
  passes to it: **≤ 1 line per such line**, counting both.
- **T_copwait** — a Copper `WAIT` for blitter-finished whose blit
  completes in the WAIT's own line resolves at the next line start
  (ADR-0063 D1 (2)): the Copper's later writes and raises in that line
  move by ≤ 1 line; a CPU waiting on such a raise inherits it: **≤ 1 line
  per such WAIT**.
- **T_fetch** — a line in which the CPU writes `BPLCON0`, `DDFSTRT/STOP`
  or a display or sprite enable (ADR-0063 D1 (5)): the pair's open slots
  differ from the hardware's by the cells the change took or freed, **≤ 1
  line per such line**.
- **T_latency** — Paula and the disk see the CPU's writes one barrier
  late, so an `AUDxIR`, `DSKBLK` or `DSKSYN` raise, and the serial raises,
  may be positioned up to one line from the hardware's; a CPU waiting on
  one — by interrupt or by polling `INTREQR` — is displaced by **≤ 1
  line per such raise it waits on**. Each new write re-anchors the
  channel, so the displacement of Paula's output itself never exceeds one
  line (§17.8's audio rule); only the CPU's waits accumulate it.

No term for the Blitter: its arbitration, start, words and completion are
exact in the pair. No term for nasty sharing. No term for a blit's start.

**Accumulation and the one number — no resynchronisation claimed.** A
displacement of the CPU's program time persists until an external wait
absorbs it; five reviews showed that stating *which* waits do so exactly
is not decidable with the rigour §17.8 needs, so revision 6 claims none
and takes the loose bound: for a stage of the Oracle's Progress (its
anchors), **B_stage = 1 + Σ terms of the stage** (lines), with the Σ over
every occurrence the Reference's trace shows in the stage, and
**ε_stage = B_stage / L_stage** — dimensionless, one per stage. The
Oracle's Frames per-event bound in the stage is `ceil(ε_stage · L_stage)`
= B_stage lines, symmetric (`line−bound−1 .. line+bound`, R0513 amended
as its own release); its Progress bound is `ceil(ε_stage · (A_k − A_0))`
fields **plus one** (the residual at A_0, attempt 5's M2 — R0515 amended
as its own release); its audio events carry the same bound (R0514
amended as its own release). The bound is sound because every term is a
worst case and nothing resets it; it is tight enough to reject what the
design cannot produce when the stage's occurrences are few — the demos'
Copper-control writes are of the order of one per frame — and **R-SK8**
below reopens it if a stage's B_stage exceeds a stated magnitude
(attempt 5's M6). Resynchronisation points are a later tightening, if
ever needed, under their own ADR amendment with their own blind review.

**Counted from the Reference, frozen before any candidate runs (finding
K8).** The occurrences — CPU writes to the Copper-control registers and
into the running list, Copper `WAIT`s on blitter-finished whose blit
completes in their line, CPU display-control writes, and the audio, disk
and serial raises the CPU waits on (a wait = a handler entry for that
level whose `INTREQR` read or vector shows the bit, or an `INTREQR` poll
loop on it; **an exec `Wait()` on a signal a handler sets is charged
through the handler's entry**, so OS-mediated waits need no recognition —
attempt 5's M5) — are read from the exporter's own record of the
Reference run: the CPU bus-cycle trace of `am_bus_trace_attach` (granted
cycles with their request and grant clocks, instruction boundaries) and
a register-write and interrupt-entry log **to be added to
`tools/refexport` at Gate 1 of the first implementing release** (no edit
to `reference/`; attempt 6's W7 — no such log exists today; attempt 5's
M1: the hook records no slots; none are needed). Written per title to **`golden/<title>/epsilon.txt`**, one
line per stage, `E <stage> <eps> <B> <n_cop> <n_copwait> <n_fetch>
<n_latency>`. Measurement at the first implementing release **confirms
measured ≤ derived**; a measurement above the bound is a defect, never a
new tolerance.

## Alternatives

- **A fixed cycle share without positions** — rejected: no positions.
- **Opportunities in the past** — rejected: program order would run
  backwards within one source.
- **ε = 0 with a per-stage allowance (revision 1)** — rejected by B1.
- **ε measured on the acceptance set (revision 2)** — rejected by BL2: a
  tolerance fitted to the run it judges; the formula above is derived
  first and the measurement only confirms it.
- **ε with resynchronisation points (revisions 4–5)** — withdrawn: not
  decidable with the rigour §17.8 needs (attempt 4's Y3, attempt 5's Z3);
  the loose bound without resets is sound.
- **The nasty-off, blit-start and blit-length terms (revisions 3–5)** —
  gone with E2: the pair makes them exact.

## Consequences

- The CPU's accessors are the surface of change in `am_cpu.c`'s 619
  bus-coupled sites; instruction tables untouched; R0425's prefetch kept
  as timing with its bus cycles as opportunities.
- ε is one dimensionless bound per stage and title, counted in lines of
  CPU progress from the Reference's trace, with the measurement as
  confirmation; a release that changes the schedule re-derives it.
- Three Oracle amendments, each **its own release** (§28.3) before the
  first verdict on this machine: R0513's symmetric per-event span;
  R0514's audio events with a bound; R0515's Progress bound plus one at
  A_0 (attempt 4's L7, attempt 5's M2, M3).

## Residuals and decisions for Francesco

- **R-SK4** The CIAs' only in-line writer is the CPU (the chipset's TOD
  and the keyboard's `SP` arrive at the barrier) — confirmed at Gate 1
  against ADR-0022/0024.
- **R-SK8** B_stage magnitude: if any stage's B_stage exceeds **two
  fields of lines** (625) on a title, the bound is too loose to reject
  what the design cannot produce; trigger: the first `epsilon.txt` of each
  title — then resynchronisation points are specified under their own
  amendment and blind review.
- **Decision for Francesco:** ratify D1–D5 together with Erratum E2; D5's
  ε is the short derivation he is asked to read, because the Oracle's
  acceptance rests on it.
