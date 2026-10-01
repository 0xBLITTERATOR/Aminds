# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED, revision 2 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. Revision 1 FAILED its blind
  Gate 2 (findings B3, B4, C4 and three minors, all applied here). Awaiting
  a second blind Gate 2 and Francesco's ratification (§6.3). Implements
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

### D1 — The fixed owners' slots, exactly, from the Reference's own tables, inside the plan walk

At each position of ADR-0063's plan walk, the owner of the slot follows
from the published state **as modified by the Copper's writes at or before
that position**: refresh at the Reference's **three placed** refresh slots
(`$01/$03/$05`; the fourth is unplaced, CC-24 — kept as the Reference
has it); disk at `$07–$0B` when enabled; audio at `$0D–$13` by channel
enable; sprites at their sixteen positions by channel activity
(ADR-0028); bitplanes in the DDF window's cells by BPU and resolution
(ADR-0026's table: lores odd cells for planes 1–4, even cells 2 and 6 for
planes 5–6, hires every cell). The Reference's functions that answer
"whose is this slot" are reused unchanged. Slots no fixed owner takes are
**open** — of either parity, as R0506 found the hardware grants them.

### D2 — The Copper's slots, at its own positions, with the Reference's cost model

The Copper fetches each instruction word in an open even slot (two per
MOVE; a WAIT fetches its two words, idles until its position, then takes
its wake cycle; a SKIP compares three cycles after its second word,
R0505's C-CP-A2) — **the Reference's `cop_tick` cost model, reused as a
per-position function** within the walk. Its slots are taken from the
open slots at their positions, ahead of the Blitter and the CPU, as the
priority order has it.

### D3 — The Blitter's plan, from line-start state, with the Reference's nasty monitor replayed (finding B3)

A blit in progress — or one the Copper starts in this walk at its position
(finding B4) — takes slots per its per-word template (ADR-0036 D5,
convention C-BL1: every template entry a slot, idle included; C-BL19: no
fill-mode extra — the Reference's conventions, unchanged until hardware
says otherwise, R-BL-IDLE). **Nasty on (`BLTPRI` = 1):** every open slot
after the fixed owners and the Copper, up to the blit's need. **Nasty off:**
the Reference's own monitor is **replayed over the line's clock sequence
during the walk** under a stated assumed CPU demand — *the CPU wants every
clock* — exactly as the Reference counts it: a counter of the CPU's
unsatisfied colour clocks, **whoever took them** (bitplanes, Copper or
Blitter), saturating at three, releasing the next open slot to the CPU and
resetting. This is closed-form and independent of the CPU's real demand,
as §18.3 requires. **Its cost, disclosed under §17.6 (finding C4):** when
the CPU is off the chip bus (Kickstart's `WaitBlit` loop running from ROM
touches chip once per iteration), the slots released under the assumed
demand go unused and the blit runs slower than on the hardware — in
dense-fetch lines, where the monitor saturates on bitplane clocks, the
Blitter may be left little; the magnitude is measured by the Oracle on
*Workbench 1.3*'s boot and on *State of the Art*'s nasty-off scenes, and
is this ADR's R-SK3. The Blitter's words are thereby **placed at
positions**, which makes its completion a closed-form position (ADR-0067)
and its results positioned writes.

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
- **"Three of every four open slots" (revision 1)** — rejected by finding
  B3: not the Reference's rule nor node012B's; the replayed monitor is.
- **Re-deriving the fixed tables** — rejected: they are board-validated
  ground, inherited as code.

## Consequences

- The Blitter's nasty-off throughput differs from the Reference's where
  the CPU's real demand is below the assumed one; disclosed (D3) and
  measured.
- The Reference's measured cases (R0506's `test_copper` MOVE run, R0496's
  nasty cases, R0494's blit spans) become the plan's acceptance tests,
  restated as per-line totals and positions.

## Residuals and decisions for Francesco

- **R-SK3** The assumed-demand model's cost, measured per title; trigger:
  an Oracle failure on a nasty-off scene that the disclosure explains —
  then the model is revisited (for instance, demand assumed only in lines
  where the CPU made a chip access in the previous line).
- **Decision for Francesco:** ratify D1–D5; D3's assumed demand is the one
  choice the Manifest's text does not dictate.
