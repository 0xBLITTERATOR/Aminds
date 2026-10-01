# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED, revision 3 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. Revision 1 FAILED its blind
  Gate 2 (B3, B4, C4); revision 2 FAILED attempt 2 (BL1, BL4, C-a and
  minors — `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_2.md`),
  all applied here. Awaiting a third blind Gate 2 and Francesco's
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
adopted; not a hardware measurement). **Double booking (finding C-a):** when
a CPU write honoured at step (5) of ADR-0063 D1 enables a channel or raises
BPU mid-line, the fetch in a slot the plan had left open **does happen**
(the hardware's owner wins the slot) and the CPU's or Blitter's opportunity
there is displaced to the next; a fetch and an event at one position are
ordered **fetch first** (the DMA cycle precedes a write landing in the same
clock).

### D2 — The Copper's slots, at its own positions, with the Reference's cost model

The Copper fetches each instruction word in an open even slot (two per
MOVE; a WAIT fetches its two words, idles until its position, then takes
its wake cycle; a SKIP compares three cycles after its second word,
R0505's C-CP-A2) — **the Reference's `cop_tick` cost model, reused as a
per-position function** within the walk. Its slots are taken from the
open slots at their positions, ahead of the Blitter and the CPU, as the
priority order has it.

### D3 — The Blitter's plan, from line-start state, with the Reference's nasty monitor replayed at the highest demand a 68000 can produce (finding BL1)

A blit in progress — or one the Copper starts in this walk at its position
— takes slots per its per-word template (ADR-0036 D5, C-BL1 and C-BL19
kept, R-BL-IDLE). **Nasty on:** every open slot after the fixed owners and
the Copper, up to the blit's need. **Nasty off:** the Reference's own
monitor is replayed over the line's clock sequence during the walk,
driven by a **virtual 68000 at the highest access rate the Reference's
grant loop can generate** — it has an access waiting from the first clock
after each two-clock grant (the Reference charges a granted cycle two
colour clocks, `settle_debt`, during which nothing is denied), it is
denied every clock the slot is closed or taken, the denial flag set in
clock N is consumed in N+1, the count saturates at three and **holds on a
closed slot**, the release is the next open slot and resets the count. In
an all-open stretch this releases one slot in **five** (grant 2, denied 3),
not one in four: the Reference's own rate at maximum demand. The replay is
closed-form and independent of the real CPU, as §18.3 requires.

**Its cost, disclosed in both directions (findings C4, BL1):** the real
68000's demand is at most this and usually less. Where it is less (a
`WaitBlit` loop from ROM touching chip once per iteration), the slots the
replay released go unused and the blit runs **slower** than on the
hardware; where the real CPU would have been denied *more* clocks than the
virtual one (it never is — the virtual one is denied the maximum), none.
So the Blitter under nasty off is **never faster** than the hardware's and
is slower by at most the released fifth of the open slots in lines where
the CPU stays off the bus. That bound is a term of ε (ADR-0065 D5) and a
§17.6 disclosure (Erratum E2, proposed). The Blitter's words are placed
at positions; its completion is a closed-form position (ADR-0067).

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
- **"Three of every four open slots" (revision 1), and "the CPU wants every
  clock" (revision 2)** — rejected by findings B3 and BL1: neither is a
  demand a 68000 can produce; the virtual 68000 at the grant loop's own
  maximum rate is.
- **Re-deriving the fixed tables** — rejected: they are board-validated
  ground, inherited as code.

## Consequences

- The Blitter under nasty off is never faster than the hardware's and
  slower by at most the released fifth of the open slots where the CPU is
  off the bus; disclosed (D3), a term of ε, measured.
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
