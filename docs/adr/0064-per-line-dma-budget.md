# ADR-0064 — The per-line DMA budget: slots as a budget, not an interleaving

- **Status:** **PROPOSED, revision 5 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. Revision 1 FAILED its blind
  Gate 2 (B3, B4, C4); revision 2 FAILED attempt 2 (BL1, BL4, C-a); revision 3 FAILED attempt 3
  (X1–X3, K1, K2); revision 4 FAILED attempt 4 (Y1, Y2, L4, L6 —
  `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_4.md`), all
  applied here. Awaiting a fifth blind Gate 2 and Francesco's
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
(5) of ADR-0063 D1 enables a **display or sprite** channel or raises BPU
mid-line (audio and disk enables are seen at the barrier — ADR-0065 D5's
T_latency; finding L6), the fetch in a
slot the plan had left open **does happen** (the hardware's owner wins the
data path) **and the budget is not touched**: the CPU's or Blitter's
opportunity in that slot stands as planned, so nothing already positioned
moves — the slot serves both, a disclosed approximation (Erratum E2) that
costs one word of chip bandwidth per such slot — the bandwidth the
hardware would have had to deny one of the two — and keeps §17.3's "the
Blitter depends on nothing in the line" and "what is fixed from line-start
state is only the CPU's and the Blitter's budget" literally true; what it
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

### D3 — The Blitter's plan, from line-start state, with the Reference's nasty monitor replayed against a virtual 68000 that repeats the previous line's demand (findings BL1, X1, X2, K1, Y1, Y2)

A blit in progress — or one the Copper starts in this walk at its position
— takes slots per its per-word template (ADR-0036 D5, C-BL1 and C-BL19
kept, R-BL-IDLE). **Nasty on:** every open slot after the fixed owners and
the Copper, up to the blit's need. **Nasty off:** the Reference's own
monitor — a counter of the CPU's unsatisfied colour clocks whoever took
them, the flag set in clock N consumed in N+1, saturating at three and
holding on a closed slot, the release the next open slot of either parity
(`reference/src/machine/am_chipset.c`, `blt_tick`, D7-A2) — is replayed
over the line's clock sequence during the walk against a **virtual
68000**. The virtual 68000's demand is **line-start state, taken from
something the supply cannot censor** (finding Y1): the real CPU's **gap
sequence of the previous line** — for each chip access it made, the CPU
clocks from the end of that access to its next request, a quantity of the
instruction stream's own timing, not of the bus — together with its
**entry state** at this line's start (the monitor's count and flag, and
the clocks to the CPU's next request, or a request pending). The virtual
CPU runs that sequence **closed-loop** through the monitor, with **no
limit on its count**: each release it obtains is followed by the next
recorded gap; when the sequence is exhausted, or when the real CPU ended
the previous line with an access pending, it **continues at the cap** —
the highest rate the Reference's grant loop can generate, an access
waiting from the first clock after each two-clock grant. The gap
sequence, the monitor's count and flag and the virtual CPU's phase are
**private walk state, published at the barrier and hashed** (finding K1).
This is closed-form and independent of the CPU's demand *in the line*, as
§18.3 requires; it repeats the previous line's demand with one line of
lag, and the cap on exhaustion means a sparse or empty previous line can
never starve this one (revision 4's *count* of accesses could: granted
accesses are bounded by the releases they themselves generate, so the
count could only fall — the lock-in finding Y1 traced).

**What the slot simulation shows (kept with this release:
`releases/R0516_Skeleton_Gate0/docs/gate2_attempt3_reviewer_slot_sim.py`,
`gate2_rev5_steady_check.py`, `gate2_rev5_transition_sweep.py`; the
monitor's semantics in the simulation checked against `blt_tick`).** Over
every lores plane count 0–6, sprites on and off, and a CPU whose gap is
constant at 0–39 clocks: **under constant demand the replay reproduces
the Reference's accesses in 5,596 of 5,600 simulated lines and differs by
one access in the other four**; from an empty history a dense CPU gets
the Reference's 39 accesses from the first line (no lock-in). **In a
transition line** — one whose demand differs from the previous line's —
the fixed release positions give the real CPU more or fewer accesses than
the Reference, where every release follows three denied clocks after its
own request: at worst the CPU runs **65 % faster** (4 planes with sprites,
previous gap 1, real gap 4: 23 → 38) or **87 % slower** (no planes,
previous gap ≥ 33, real gap 0: 46 → 6) than the hardware in that line, and
the Blitter, taking the open slots not released, runs **46 % faster**
(sparse previous demand, dense real: 56 → 82 words, 6 planes with sprites)
or **33 % slower** (dense previous, sparse real: 83 → 56) than the
hardware in that line. The released share itself is **one slot in five**
in an all-open stretch and **one in three** where the odd slots are taken
(the DDF window of ≤ 4 lores planes, the sprite band): 39 of 128 open
slots on the lores 4-plane line. These four figures are the ones Erratum
E2 carries (ADR-0063 R-SK6) and the ones ADR-0065 D5's T_nasty and
T_blitlen use. The Blitter's words are placed at positions; its
completion is a closed-form position (ADR-0067, whose Gate 2 rechecks
this section).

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
  clock" (revision 2), the maximum producible rate alone (revision 3),
  the previous line's *count* of accesses (revision 4)** — rejected by
  findings B3, BL1, X1 and Y1: the first two are not demands a 68000 can
  produce; the third is, but makes a real CPU with sparser demand up to
  61 % faster than the hardware in every nasty-off line; the fourth is
  censored by its own supply and can lock a CPU out for a whole blit. The
  previous line's gap sequence is a property of the instruction stream,
  not of the bus, and the cap on exhaustion keeps it from censoring.
- **Re-deriving the fixed tables** — rejected: they are board-validated
  ground, inherited as code.

## Consequences

- Under nasty off, in a line whose CPU demand equals the previous line's,
  the CPU and the Blitter get the hardware's slots; in a transition line
  the CPU may run up to 65 % faster or 87 % slower and the Blitter up to
  46 % faster or 33 % slower than the hardware, for that line; both are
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
