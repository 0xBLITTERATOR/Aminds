# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED, revision 6 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. **Written on Manifest Erratum
  E2 as proposed** (the 68000–Blitter pair; Francesco's choice A). Revision 1 FAILED its blind
  Gate 2 (B3, B4, C4); revision 2 FAILED attempt 2 (BL1, BL4, C-a); revision 3 FAILED attempt 3
  (X1–X3, K1, K2); revision 4 FAILED attempt 4 (Y1, Y2, L4, L6); revision
  5 FAILED attempt 5 (Z1, Z2 — `gate2_blind_review_5.md`), after which the
  nasty-off mechanism was abandoned, not revised. Awaiting a sixth blind
  Gate 2 and Francesco's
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
rest into a per-line budget; from Erratum E2 that budget belongs to the
68000–Blitter pair, which grants it slot by slot by the Reference's own
rule, so that no component's line depends on another's demand in the same
line and the pair's internal arbitration is exact.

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
(5) of ADR-0063 D1 enables a **display or sprite** channel or raises BPU
mid-line (audio and disk enables are seen at the barrier — ADR-0065 D5's
T_latency; finding L6), the fetch in a
slot the plan had left open **does happen** (the hardware's owner wins the
data path) **and the budget is not touched**: the CPU's or Blitter's
opportunity in that slot stands as planned, so nothing already positioned
moves — the slot serves both, a disclosed approximation (Erratum E2) that
costs one word of chip bandwidth per such slot — the bandwidth the
hardware would have had to deny one of the two — and keeps §17.3's "what is fixed
from line-start state is only the pair's budget" (E2) literally true; what it
qualifies is §18.3's "computed exactly" for the fixed owners, named in E2
(finding L4). A fetch
and an event at one position are ordered **fetch first**.

### D2 — The Copper's slots, at its own positions, with the Reference's cost model

The Copper fetches each instruction word in an open even slot (two per
MOVE; a WAIT fetches its two words, idles until its position, then takes
its wake cycle; a SKIP compares three cycles after its second word,
R0505's C-CP-A2) — **the Reference's `cop_tick` cost model, reused as a
per-position function** within the walk. Its slots are taken from the
open slots at their positions, ahead of the Blitter and the CPU, as the
priority order has it.

### D3 — The pair's budget is the open-slot list; inside the pair, the Reference's grant rule, slot by slot (E2)

The open slots of the line — those D1 and D2 leave — are the
**68000–Blitter pair's budget**, as a position-ordered list published
with the plan. Inside the pair (ADR-0063 D1 (3)) each open slot is granted
by **the Reference's own rule, unchanged**: while a blit holds the bus its
per-word template takes the slot (ADR-0036 D5; C-BL1's idle-cycle claim
and C-BL19 kept, R-BL-IDLE stands); under nasty off the monitor — the
CPU's unsatisfied colour clocks counted whoever took them, the flag set in
clock N consumed in N+1, saturating at three and holding on a closed slot
— releases the next open slot of either parity to the 68000 (D7-A2,
C-BL22); with no blit holding the bus the 68000 takes the first open slot
of either parity (ADR-0015 D4 as amended by R0506). The CPU's demand the
monitor sees is the **real** CPU's, because both live in one process:
nothing is assumed, nothing is replayed, and the five substitutes of
revisions 1–5 (three slots in four; the maximum rate; the previous line's
count; the previous line's gap sequence) are gone with their error terms.
A blit starts at its `BLTSIZE`'s position — the CPU's or the Copper's
blit-start event from the walk — and holds the bus from the next slot the
template claims, as in the Reference. The walk's slot classes, the
Copper's claims and the audio/disk takes are inputs to the pair's grant
loop exactly as `bpl_claimed`, `cop_claimed` and `dma_slot_taken` are
inputs to `am_bus.c`'s loop today; the loop and `blt_tick`'s monitor are
kept as code, fed from the list instead of from the engines' ticks.

The slot simulations kept with R0516 (`gate2_attempt3_reviewer_slot_sim.py`,
`gate2_rev5_*.py`) remain as the record of why the independent Blitter
was abandoned; no figure from them is normative here.

### D4 — The CPU's budget: what remains, in two dimensions

The CPU's **chip-bus opportunities** are the open slots the pair's grant
rule gives it, decided slot by slot as it runs (D3); its **line time** is
227 colour clocks in its own clocks (two per colour clock). ADR-0065
charges each chip access to the slot the rule grants it at or after the
CPU's position — which positions the access exactly as the Reference does
— and each non-chip cycle to time only; when the line's open slots run
out the CPU stalls to the line's end, the access served in the next line
(ADR-0065 D3).

### D5 — The plan is published and traceable

The line's plan — slot owners by position, the Copper's take, the
open-slot list — and the pair's grants over it are part
of the barrier's published state, hashed with it, and exportable per
line, so that a per-line comparison with the Reference's per-slot trace is
possible where a discrepancy needs explaining.

## Alternatives

- **Counting slots without positions** — rejected: no position for writes.
- **The Blitter independent of the CPU inside the line, its nasty-off
  share from a line-start substitute for the CPU's demand** (revisions
  1–5: three of every four open slots; the CPU wants every clock; the
  maximum producible rate; the previous line's count; the previous line's
  gap sequence) — abandoned by Francesco's choice A after five blind
  Gate 2 failures (B3, BL1, X1, Y1, Z1): each substitute is wrong by a
  large bounded amount in some lines (analytically up to a whole line
  slower or 0.65 faster for the CPU, −36 %/+57 % for the Blitter), and no
  sound ε bound was found for the consequence.
- **Re-deriving the fixed tables** — rejected: they are board-validated
  ground, inherited as code.

## Consequences

- Blitter–CPU arbitration is exact, nasty on and off; the Blitter's
  slot behaviour, line mode, fill and R0507's hand comb carry over from
  the Reference as they are.
- The Blitter's work runs on the CPU's core — one independent component
  fewer (Roadmap §9B's *Independent Components* count four, per E2).
- The Reference's measured cases (R0506's `test_copper` MOVE run, R0496's
  nasty cases, R0495's blit-span probe and R0496's recorded spans) become
  the plan's and the pair's acceptance tests, restated per line.

## Residuals and decisions for Francesco

- **R-SK3** — withdrawn (revision 6): there is no assumed demand.
- **Decision for Francesco:** ratify D1–D5 together with Erratum E2.
