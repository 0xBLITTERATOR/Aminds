# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED, revision 4 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. Revision 1 FAILED its blind
  Gate 2 (B3, B4, C4); revision 2 FAILED attempt 2 (BL1, BL4, C-a); revision 3 FAILED attempt 3
  (X1–X3, K1, K2 — `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_3.md`),
  all applied here. Awaiting a fourth blind Gate 2 and Francesco's
  ratification (§6.3). Implements
  Manifest v2.0 §18.3 and §20.4.
- **Scope:** the new machine. The Reference's slot model is **kept as the
  source of the counts** (R0395's frozen grid classes, ADR-0026's bitplane
  cells, ADR-0028's sprite positions, ADR-0036's per-word template and
  its conventions C-BL1/C-BL19, ADR-0015 D4 as amended by R0506).

## Context

Agnus allocates each colour clock's slot to one owner: refresh, disk,
audio, sprites and bitplanes at fixed positions, the Copper and the
Blitter on demand, the 68000 in the first open slot of either parity
(R0506). Manifest §18.3 keeps the fixed owners' slots exact and turns the
rest into a per-line budget, so that no component's line depends on
another's demand in the same line.

## Decisions

### D1 — The fixed owners' slots, exactly, from the Reference's own tables and transfer conditions, inside the plan walk

At each position of ADR-0063's plan walk, the owner of the slot follows
from the published state **as modified by the Copper's writes at or before
that position**: refresh at the Reference's **three placed** refresh slots
(`$01/$03/$05`; the fourth unplaced, CC-24); sprites at their sixteen
positions by channel activity (ADR-0028); bitplanes in the DDF window's
cells by BPU and resolution (ADR-0026's table). **Audio and disk take a
slot only when a word actually moves** (finding BL4), exactly as the
Reference decides it per slot: an audio channel's slot `$0D+2n` is taken
when the channel has a **DMA request pending** at that position — which
is a closed form of published state: the channel's period counter,
length, pointer and the two samples per word (the Reference's `aud_dr`
logic, reused as a per-position function of the published channel state);
the disk's slots `$07–$0B` are taken when the drive's serialiser delivers
a word the DMA accepts at that position — a closed form of the published
drive state (track position, word sync, `DSKLEN`; the Reference's
`dsk_tick` transfer condition reused). Both therefore live **in the walk**,
not after it, and the walk stays acyclic: neither depends on the CPU, the
Copper or the Blitter. Slots no fixed owner takes are **open**, of either
parity (R0506 — a hypothesis-grade cross-check reading that the Reference
adopted; not a hardware measurement). **Double booking (findings C-a, X3):** when a CPU write honoured at step
(5) of ADR-0063 D1 enables a channel or raises BPU mid-line, the fetch in a
slot the plan had left open **does happen** (the hardware's owner wins the
data path) **and the budget is not touched**: the CPU's or Blitter's
opportunity in that slot stands as planned, so nothing already positioned
moves — the slot serves both, a disclosed approximation (Erratum E2) that
costs one word of chip bandwidth per such slot and keeps §17.3's "the
Blitter depends on nothing in the line" and "what is fixed from line-start
state is only the CPU's and the Blitter's budget" literally true. A fetch
and an event at one position are ordered **fetch first**.

### D2 — The Copper's slots, at its own positions, with the Reference's cost model

The Copper fetches each instruction word in an open even slot (two per
MOVE; a WAIT fetches its two words, idles until its position, then takes
its wake cycle; a SKIP compares three cycles after its second word,
R0505's C-CP-A2) — **the Reference's `cop_tick` cost model, reused as a
per-position function** within the walk. Its slots are taken from the
open slots at their positions, ahead of the Blitter and the CPU, as the
priority order has it.

### D3 — The Blitter's plan, from line-start state, with the Reference's nasty monitor replayed against a virtual 68000 whose demand is line-start state (findings BL1, X1, X2, K1)

A blit in progress — or one the Copper starts in this walk at its position
— takes slots per its per-word template (ADR-0036 D5, C-BL1 and C-BL19
kept, R-BL-IDLE). **Nasty on:** every open slot after the fixed owners and
the Copper, up to the blit's need. **Nasty off:** the Reference's own
monitor — a counter of the CPU's unsatisfied colour clocks whoever took
them, the flag set in clock N consumed in N+1, saturating at three and
holding on a closed slot, the release the next open slot — is replayed
over the line's clock sequence during the walk against a **virtual
68000**. The virtual 68000's demand is **line-start state**: it issues as
many chip accesses in the line as the real CPU made **in the previous
line** (a published count), spaced as the real one spaced them (its
published inter-access pattern), **capped** at the highest rate the
Reference's grant loop can generate (an access waiting from the first
clock after each two-clock grant). The monitor's count, flag and the
virtual CPU's phase are **private walk state, published at the barrier
and hashed** (finding K1). This is closed-form and independent of the
CPU's demand *in the line*, as §18.3 requires, and tracks the real demand
with one line of lag instead of assuming its maximum.

**Its cost, disclosed in both directions and per slot pattern (findings
BL1, X1, X2).** The replay fixes *where* the released slots fall. A real
CPU whose demand in this line differs from the previous line's meets
those fixed slots with more or less waiting than it has in the Reference,
where every release follows three denied clocks after its own request:
the new CPU can run **faster** than the hardware (sparser demand than
assumed: it finds releases waiting) or **slower** (denser demand: it
finds none). The worst case, from the slot-table simulation kept at
`releases/R0516_Skeleton_Gate0/docs/gate2_attempt3_reviewer_slot_sim.py`:
on a lores 4-plane line with sprites, a CPU making one chip access every
2–4 internal clocks gets **29–23 accesses in the Reference and up to
39–35 under the maximum-rate assumption** (+34 % to +52 %); with the
previous-line demand as the assumption the error is zero in steady state
and bounded by that worst case in the line where demand changes. The
Blitter's side: under the maximum-rate assumption it is never faster than
the hardware's and slower by the released share — **one slot in five** in
an all-open stretch, **one in three** where the odd slots are taken (the
DDF window of ≤ 4 lores planes, the sprite band): about 30 % of a lores
4-plane line's open slots in the worst line. These are the figures
Erratum E2 carries (ADR-0063 R-SK6). The Blitter's words are placed at
positions; its completion is a closed-form position (ADR-0067).

### D4 — The CPU's budget: what remains, in two dimensions

The CPU's **chip-bus opportunities** are the open positions not taken by
D1–D3, as a list. Its **line time** is 227 colour clocks in its own clocks
(two per colour clock). ADR-0065 charges each chip access to the next
unused opportunity at or after the CPU's estimated position, which
positions the access, and each non-chip cycle to time only; when the
opportunities run out the CPU stalls to the line's end, the access served
at the next line's first opportunity (ADR-0065 D3).

### D5 — The plan is published and traceable

The line's plan — slot owners by position, the Copper's take, the
Blitter's placed words and completion, the CPU's opportunities — is part
of the barrier's published state, hashed with it, and exportable per
line, so that a per-line comparison with the Reference's per-slot trace is
possible where a discrepancy needs explaining.

## Alternatives

- **Counting slots without positions** — rejected: no position for writes.
- **The nasty-off share from the CPU's actual demand** — rejected by
  §18.3's words and by the acyclic wait.
- **"Three of every four open slots" (revision 1), "the CPU wants every
  clock" (revision 2), the maximum producible rate alone (revision 3)** —
  rejected by findings B3, BL1 and X1: the first two are not demands a
  68000 can produce; the third is, but makes a real CPU with sparser
  demand up to 52 % faster than the hardware. The previous line's measured
  demand, capped at that rate, is line-start state and tracks the truth
  with one line of lag.
- **Re-deriving the fixed tables** — rejected: they are board-validated
  ground, inherited as code.

## Consequences

- Under nasty off the Blitter is never faster than the hardware's and is
  slower by at most one slot in five (open stretches) or one in three
  (odd-taken patterns) in a line whose demand assumption is too high; the
  CPU may run faster or slower than the hardware in such a line; both are
  terms of ε (ADR-0065 D5), derived first and confirmed by measurement.
- The Reference's measured cases (R0506's `test_copper` MOVE run, R0496's
  nasty cases, R0495's blit-span probe and R0496's recorded spans) become the plan's acceptance tests,
  restated as per-line totals and positions.

## Residuals and decisions for Francesco

- **R-SK3** The assumed-demand model's cost, measured per title; trigger:
  an Oracle failure on a nasty-off scene that the disclosure explains —
  then the model is revisited (for instance, demand assumed only in lines
  where the CPU made a chip access in the previous line).
- **Decision for Francesco:** ratify D1–D5; D3's assumed demand is the one
  choice the Manifest's text does not dictate.
