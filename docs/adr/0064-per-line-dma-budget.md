# ADR-0064 — The bus process: the Frozen Reference's bus loop kept whole, and the per-slot arbitration it carries

*(Title under v2.0: "The per-line DMA budget: slots as a budget, not an
interleaving". The budget is withdrawn in Manifest v2.1; the ADR number
and the file name `0064-per-line-dma-budget.md` are kept, as §10.1 keeps
identifiers.)*

- **Status:** **RATIFIED by Francesco 2026-10-02** (revision 11, with Manifest v2.1 and Roadmap v2.1) — Scanline Skeleton milestone, R0516 Gate 0, decision 2 of 7. Ten blind Gate 2 reviews preceded ratification; their history is in `releases/R0516_Skeleton_Gate0/docs/adr_history.md`, not here. Implements Manifest v2.1 §18.3 and §20.4.  **Amended by ADR-0067 (R0519, ratified 2026-10-03)** in the clauses that carry its inline note.
- **Scope:** the new machine's bus process. The Reference's slot model is
  **kept as code**, not as the source of counts: R0395's frozen grid
  classes, ADR-0026's bitplane cells, ADR-0028's sprite positions,
  ADR-0036's per-word template and conventions, ADR-0015 D4 as amended by
  R0506, node012B's monitor as `blt_tick` implements it (D7-A2).

## Context

Agnus allocates each colour clock's slot to one owner: refresh, disk,
audio, sprites and bitplanes at fixed positions, the Copper and the
Blitter on demand, the 68000 in the first open slot of either parity
(R0506); with `BLTPRI` clear the Blitter releases a slot after three colour clocks of an unsatisfied 68000 (node012B, ADR-0036 D7-A2.1). The Reference implements this per
clock in `am_bus.c`'s grant loop (`cpu_slot_is_eligible`, the slot loop)
and `am_chipset.c`'s engines (`bpl_claimed`, `cop_claimed`,
`dma_slot_taken`, `blt_tick`'s monitor), board-validated across R0395–
R0506. Manifest v2.1 §18.3 keeps exactly this inside the bus process.

## Decisions

### D1 — The arbitration is the Reference's, per slot, unchanged

The bus process's slot arbitration is `am_bus_cpu_cycle`'s grant loop, `am_bus_elapse`'s clock advance and the engines',
copied from `reference/src/machine` at the named commit (`8aa205e5`)
with **no semantic change**: fixed owners from the grid and the display
state as the Copper and the CPU write it at their clocks; the Copper's even-slot fetches with R0505's SKIP timing (C-CP-A2); the Blitter's per-word
template, C-BL1's idle claims *[Amendment A3 (R0549), ADR-0036, RATIFIED 2026-11-01: superseded — C-BL1 as A3 rewrote it: idle entries and D entries with nothing pending claim nothing; C-BL24, C-BL25 added; both trees change identically (R0549).]*, C-BL19, C-BL22's either-parity release;
the 68000's first open slot of either parity; the monitor at every colour
clock. The 68000's demand the monitor sees is the real one. Nothing is
computed from line-start state; no slot is double-booked; no plan exists.

### D2 — What changes in the loop: publication, not arbitration

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** "Paula's output (ADR-0067) produces the sample one line later from them" → on the single-threaded schedules Paula's output produces the sample by the end of the tap's step (ADR-0067 D3); on cores, at most one line behind (§17.6), its timing ADR-0067's C-0067-CORES.

Two call sites change their destination and nothing changes their
timing: where `den_tick` consumed a fetched word or a register write, the
word or write is **appended to the line record** (ADR-0063 D2) at the
same clock; where the bus's tap handed `am_chipset_audio_output`'s result to the
sink at every 64th clock, that stage's inputs (the channels' output
sample and volume) are appended instead and Paula's output (ADR-0067)
produces the sample one line later from them; the channel state machines
stay here. The
engines' *claims* on slots — `bpl_claimed`, `cop_claimed`,
`dma_slot_taken`, `blt_claimed` — are untouched, so the 68000's
eligibility at every clock is the Reference's.

### D3 — The line boundary inside the bus process

The bus process runs whole steps (`am_machine_step`: one instruction, one interrupt entry, or one colour clock while `STOP`ped) until the beam has passed the line's last clock; the barrier is the first step boundary at or after that point, several barriers at one boundary in line order when a step spans several line ends (ADR-0063 D1), and the line
record is stamped per colour clock so that a straddling instruction's
clocks fall in the lines they belong to. All state is kept across calls:
a blit, a Copper `WAIT`, a disk word, a drive revolution, an audio period
in progress simply continue, as they do across any two clocks of the
Reference. The line boundary is a point where the process **publishes and
is hashed**, not a point where anything inside it is cut, deferred or
charged. (v2.0's debt,
stall and opportunity rules — revisions 1–6 of ADR-0065 D3 — are
withdrawn.)

### D4 — Blit start, Copper `WAIT` on blitter-finished, `DSKLEN`, audio writes: all exact

Every question raised in review about these — the blit's start
position (§17.3's provisional item 4), the Copper's `WAIT`/`SKIP` with
`BFD` clear seeing a blit the CPU started in the same line, a `DSKLEN`
missing a sync passing in its own line, an `AUDxLC/LEN` write in the
line of a reload — is resolved by construction: each is a member of the
bus process observing another at its colour clock, as in the Reference.
They are listed here so a later reader knows they were considered, not
forgotten.

### D5 — The bus process's state is published and traceable

The bus process's line-end state is part of the barrier's hash
(ADR-0063 D5). The Reference's `am_bus_trace_attach` hook is kept in the
bus process, so a per-cycle comparison with the Reference's own trace is
possible where a discrepancy needs explaining; the exporter may attach it
in a diagnostic mode (ADR-0069).

## Alternatives

- **A per-line budget of chip-bus opportunities, with the Blitter–CPU
  share computed from line-start state** (Manifest v2.0; revisions 1–5:
  three of every four open slots, the CPU wants every clock, the maximum
  producible rate, the previous line's count, the previous line's gap
  sequence) — withdrawn: each substitute is wrong by a large bounded
  amount in some lines (analytically a whole line slower or 0.65 faster
  for the CPU, −36 %/+57 % for the Blitter), shown by five blind reviews
  and the simulations kept in R0516's `docs/`.
- **The 68000–Blitter pair with the Copper and the DMA engines in a
  line-start plan** (Erratum E2; revision 6) — the pair sound, the plan's
  blind spots not boundable; withdrawn with A2.
- **Re-deriving the slot model from the AHRM for the new machine** —
  rejected: the Reference's is board-validated ground, inherited as code
  (Smallest Correct Change, §6.5).

## Consequences

- Blitter–CPU arbitration, blit start and completion, the Copper's
  `WAIT`s, disk sync and audio reloads are exact; R0507's hand comb and
  R0506's parity rule carry over as they are.
- The Blitter's work runs on the bus process's core — one of the
  consequences Francesco accepted with A2 (Roadmap v2.1 §9B's headroom
  statement).
- The Reference's slot and arbitration suites (R0395–R0506's `test_*`)
  apply to the bus process unchanged and are run against it at Gate 4 of
  the first implementing release; suites that observe Denise's output or
  the audio sink through the loop are re-homed (ADR-0063 Consequences).

## Residuals and decisions for Francesco

- **R-SK3** — withdrawn (revision 6): there is no assumed demand.
- **R-SK9** The bus process's internal order is cycle-identical to the
  Reference's today as a measured property (§4.4 note, §17.8), not a
  constraint: a release that reorders its internal work (clock batching,
  R0500's O-3 for instance) must pass the Oracle exactly; trigger — any
  such release names this residual at its Gate 0.
- **Decision for Francesco:** ratify D1–D5 together with Manifest v2.1.
