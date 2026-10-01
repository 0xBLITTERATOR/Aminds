# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED 2026-10-01** (Scanline Skeleton milestone, R0516
  Gate 0, decision 2 of 7). **Blind Gate 2 attempt 1 (2026-10-01): FAIL** — eight blocking
  findings, all accepted, recorded with their dispositions in
  `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_1.md`; revision 2
  follows, after Francesco's erratum on §17.3 (finding B7). Then a second
  blind Gate 2 and his ratification (§6.3). Implements Manifest v2.0 §18.3 and §20.4.
- **Scope:** the new machine. The Reference's slot model (R0395's frozen
  grid classes, ADR-0016 C8, ADR-0026/0028/0036's claims) is **kept as
  the source of the counts** and not re-derived.

## Context

Agnus allocates each colour clock's memory slot to one owner: refresh, disk,
audio, sprites and bitplanes at fixed positions (AHRM Figure 6-9, kept
exactly in the Reference's `am_chipset_slot_class` and the bitplane cell
table), the Copper and the Blitter on demand, the 68000 in what remains
(R0506: the first open slot of either parity). Manifest §18.3 keeps the
fixed owners' slots **exact** and turns the rest into a per-line
**budget** of chip-bus opportunities, so that no component's progress in
the line depends on another's demand in the same line.

## Decisions

### D1 — The fixed plan of a line is computed exactly from the Reference's own tables

At step (3) of the line (ADR-0063 D1), from the published `DMACON`,
`BPLCON0`, `DDFSTRT/STOP`, `DIWSTRT/STOP`, the sprite state and the disk
and audio enables — **as modified by the Copper's positioned writes of
this line, at their positions** — the line's fixed slots are listed:
refresh (4), disk (3 when enabled), audio (4, by channel enable), sprites
(the 16 positions by channel activity, ADR-0028's rules), bitplanes (the
cells of the DDF window by BPU and resolution, ADR-0026's table; lores
odd cells "that the 68000 never had", even cells 2 and 6 for planes 5–6,
hires every cell). The Reference's functions that answer "whose is slot
`hpos`" are **reused unchanged** to build the list — they are pure
functions of position and state. The list is exact because the fixed
owners' positions are the hardware's; what changes is only that they are
listed once per line instead of discovered clock by clock.

### D2 — The Copper's slots are charged from its own line walk

The Copper's line (ADR-0066) consumes one even open slot per instruction
word, two per MOVE, WAITs idle; its walk is a function of published state
alone, so its slots are known before the CPU runs. They are subtracted
from the open slots at their exact positions.

### D3 — The Blitter's plan is computed from line-start state

From the published blit state (a blit in progress with its remaining
words and its per-word slot template, ADR-0036 D5's template kept as the
*cost model*, idle entries included under C-BL1 — the Reference's
convention, unchanged until hardware says otherwise) and `BLTPRI`, the
Blitter's share of the line's open slots is decided **before the CPU
runs**: nasty on — every open slot after the fixed plan and the Copper,
up to the blit's remaining need; nasty off — the Reference's release rule
(one slot in four to the CPU after three denials) applied as a **ratio
on the line's open slots**: the Blitter takes at most three of every four
consecutive open slots while the CPU has demand *assumed* (the CPU's
demand in the line cannot be known at line start; §18.3 says the rule is
computed from line-start state so that it cannot depend on it; the
assumption is "the CPU wants every slot it could use", which is the
conservative reading of node012B's "unsatisfied for three consecutive
memory cycles"). The Blitter's words of the line are thereby placed at
positions, which is what makes its completion a closed-form position
(ADR-0067) and its results positioned writes.

### D4 — The CPU's budget is what remains, in two dimensions

The CPU's **chip-bus opportunities** of the line are the open slots not
taken by D1–D3, as a list of positions. Its **line time** is 227 colour
clocks (the long line's 228 and the short-frame rules by ADR-0040) in its
own clocks (two CPU clocks per colour clock). The CPU's line (ADR-0065)
charges each chip access to the next unused opportunity at or after its
current estimated position — which gives the access its position — and
each non-chip cycle to time only; when the opportunities run out it stalls
to the line's end with the instruction in flight carried as debt.

### D5 — The budget is published and traceable

The line's plan — the fixed list, the Copper's take, the Blitter's share,
the CPU's opportunities — is part of the barrier's published state and
hashed with it (determinism), and the exporter can emit it per line for
the acceptance set, so that a per-line comparison with the Reference's
per-slot trace is possible where a discrepancy needs explaining.

## Alternatives

- **Counting slots, not positioning them.** A budget of *N* opportunities
  without positions cannot give a CPU write a position; §17.3 needs the
  position for the merge and for Denise. Rejected.
- **The Blitter's nasty-off share from the CPU's actual demand.**
  Rejected by §18.3's words; it would make the Blitter's line depend on
  the CPU's, breaking the Blitter's independence and the acyclic wait.
- **Re-deriving the fixed slot tables.** Rejected: they are the
  Reference's board-validated ground; the new machine inherits them as
  code.

## Consequences

- The Blitter's throughput under nasty off differs from the Reference's
  by the ratio's rounding within a line; disclosed under §17.6; measured
  by the Oracle on *State of the Art*'s blitter scenes when that title is
  required (Independent Components milestone).
- The CPU's per-line speed equals the Reference's in slot count exactly
  when the Copper and Blitter take what they would have taken; the
  Reference's measured cases (R0506's `test_copper` MOVE run, R0496's
  nasty cases) become the budget's acceptance tests, re-stated as per-line
  totals.

## Residuals and decisions for Francesco

- **R-SK3** The nasty-off ratio's exact form (three of four consecutive
  open slots) is the per-line rendering of node012B's rule; its
  per-slot form is the Reference's. Trigger to revisit: an Oracle
  failure on a nasty-off title that the ratio explains.
- **Decision for Francesco:** ratify D1–D5; D3's assumption ("the CPU
  wants every slot") is the one choice not dictated by the Manifest's
  text and is named here for him.
