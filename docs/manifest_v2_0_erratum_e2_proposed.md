# Manifest v2.0 — Erratum E2, PROPOSED (2026-10-02): the 68000 and the Blitter are one process inside the line

**Status: SUPERSEDED 2026-10-02, never ratified** — after the sixth blind Gate 2 Francesco chose A2 (the bus process, `releases/R0516_Skeleton_Gate0/docs/decision_bus_process.md`); the change is drafted as Manifest v2.1, not as this erratum. Kept as history. *(Original header follows.)*

**Status: PROPOSED, for Francesco's ratification.** Not applied to the
Manifest until he ratifies it, as E1 was (2026-10-02). Origin: five blind
Gate 2 failures of ADR-0063/0064/0065 on one mechanism — the nasty-off
split of a line's open slots between the 68000 and the Blitter from
line-start state — and Francesco's choice **A** of 2026-10-02
(`releases/R0516_Skeleton_Gate0/docs/decision_cpu_blitter_one_process.md`).

## The reading he confirmed, restated

The 68000 and the Blitter run as **one process inside the line** — the
*68000–Blitter pair* — after the Copper and from published state; inside
the line they share the open slots exactly as the Frozen Reference's grant
loop shares them, nasty on and off, because the monitor sees the real
CPU's demand. A blit starts at the `BLTSIZE` write's own position, mid-line;
no cross-core wait remains inside a line. Everything else of v2.0 stands:
the scanline barrier, the merge and its tie-break, the Copper first and
exact, Denise one line behind, Paula, the disk, the CIAs and the serial
port from published state, the CPU's writes at a deterministic position,
the Oracle's definition. The cost is one independent component fewer: the
Blitter's work stays on the CPU's core. The provisional blit-start choice
(item 4 of the 2026-09-29 ratification) is settled by this reading without
the measurement, which stays on record (peak 2 blit starts per scanline,
`docs/research/blit_start_rate/`); item 7 ("independent except the named
schedule") is narrowed by one component.

## The amendments, sentence by sentence

**§17.3, "Within the line" bullet.** Replace *"the 68000 executes its
per-line cycle budget (§18.3); the Copper processes its list to the line's
WAIT positions; the Blitter performs its per-line share;"* with *"the
Copper processes its list to the line's WAIT positions; the 68000 and the
Blitter, as one process, execute the line over the open slots the Copper
and the fixed owners leave (§18.3);"*.

**§17.3, "What a component may observe" bullet.** Replace *"the
**Blitter** depends on nothing in the line (below)"* with *"the **Blitter**
runs inside the 68000's process and shares its view (below)"*; and in
the concrete list replace *"it sees `BBUSY` set the instant it writes
`BLTSIZE` (its own write)"* with *"it sees `BBUSY` set the instant it
writes `BLTSIZE`, the blit's words as the Blitter writes them and its
completion at its exact slot, because the Blitter runs in its process"*.

**§17.3, "When a blit starts" bullet.** Replace the whole bullet with:
*"**When a blit starts.** A blit starts at the position of the `BLTSIZE`
that requested it — the CPU's deterministic position or the Copper's exact
one — and proceeds slot by slot inside the 68000–Blitter process under
the Reference's grant rule (§18.3), so that `WaitBlit` loops, line-draw
loops and self-modifying blits behave as on the hardware; its chip-RAM
writes are positioned per word and merged by position with everyone
else's. The provisional choice ratified on 2026-09-29 (a start at the
barrier, decided on the measured blit-start rate) is **settled** by
Erratum E2: the measurement (peak two starts per scanline) stays on record
and is no longer decisive."*

**§17.3, "Positions of effects" bullet.** Replace *"What is fixed from
line-start state is only the **CPU's and the Blitter's budget** (§18.3),
never the Copper's effects."* with *"What is fixed from line-start state
is only the **68000–Blitter pair's budget** — the open slots (§18.3) —
never the Copper's effects."*

**§17.3, "The one cross-core wait, named" bullet.** Replace the whole
bullet with: *"**No cross-core wait inside a line.** The Blitter's results
are produced in the 68000's own process, so a CPU read of chip RAM a blit
writes, or of `BLTZERO`, is an ordinary read of its own process's view.
Every other dependency inside a line is the schedule's (Copper → pair →
Denise) or a published value."*

**§17.6, the disclosed list.** Replace *"the Blitter–CPU nasty sharing
computed from line-start state rather than from the CPU's demand in the
line; **a blit starting at the barrier after its `BLTSIZE`**, so software
that waits between blits runs at most about one blit per scanline and a
blit's content lands a line later than on the hardware; the Blitter's
completion seen at an estimated position;"* with *"the slot budget not
following a CPU display-control write or a display or sprite enable
within its line — the fetch does, and a slot so double-booked serves both
the fetch and the planned opportunity, one word of chip bandwidth more
than the hardware had; the Blitter and the Copper not seeing the disk
DMA's same-line chip-RAM writes, and the Copper not seeing the Blitter's;
a Copper `WAIT` for blitter-finished resolving at the next line's start
when the completion falls in its own line; collisions reaching the CPU two
lines after the line that produced them; `DSKBYTR` served in the line
from the bytes' positions computed from the drive state published at the
barrier;"*. Replace *"Paula seeing the CPU's audio-register writes at the
next barrier, one line late;"* with *"Paula seeing the CPU's
audio-register, sample-buffer and `DMACON` audio-bit writes at the next
barrier, one line late — under attach modulation the next period or
volume being the word fetched from the previous barrier's image;"*.
Delete *"and a blit started at a barrier seeing the CPU's writes made
after its `BLTSIZE` in that line, which on the hardware would race it"*.
Replace the closing sentence with *"Each is bounded by the Oracle
(§17.8); **none affects the beam, the fixed display and audio DMA, the
Blitter–CPU arbitration, or the Copper's positions — every Copper write
honoured at its exact position — which stay exact; the Copper's and the
Blitter's reads of chip RAM see the barrier's image plus their own
process's writes.**"*

**§18.3.** Replace *"the Copper's and the Blitter's demand-driven slots
are charged from each one's own line-start plan; the 68000's chip-bus
opportunities in the line are what remains. Blitter–CPU sharing within a
line follows a documented per-line rule for nasty-on and nasty-off,
**computed from line-start state** so that it cannot depend on the CPU's
own demand in the same line — an approximation §17.6 discloses."* with
*"the Copper's demand-driven slots are charged from its own line-start
plan; the open slots that remain are the **68000–Blitter pair's budget**,
and inside the pair they are granted slot by slot by the Reference's own
rule — the first open slot of either parity to the 68000 when no blit
holds it, the Blitter's per-word template, and node012B's nasty-off
release after three unsatisfied cycles — computed from the pair's own
demand, which is exact because both live in one process."*

**§19.6.** Replace the v2.0 paragraph with: *"From v2.0 (E2) the Blitter
runs **inside the 68000's process**: a blit starts at its `BLTSIZE`'s
position and proceeds slot by slot under §18.3's rule, its results
positioned writes per word, its busy and zero flags exact events
(§17.3). It depends on nothing outside that process inside a line."*

**Revision history.** Add after E1: *"**Erratum E2 (2026-10-02, proposed;
ratified …)**: after five blind Gate 2 failures of the Skeleton's first
three ADRs on the nasty-off slot split from line-start state, Francesco
chose to run the 68000 and the Blitter as one process inside the line
(§17.3, §17.6, §18.3, §19.6 amended as above); the provisional blit-start
choice of 2026-09-29 is settled by it."*

## Consequential edits to Roadmap v2.0 (non-normative, his to approve with E2)

- §9B *Independent Components*: *"Copper, Denise, Blitter, Paula, CPU"*
  becomes *"Copper, Denise, Paula, the 68000–Blitter pair"* — four
  releases, not five; the Blitter's text *"(its per-line share, publishing
  results and flags at the barrier)"* is dropped.
- §9B *SMP Substrate*, acceptance: the dependency graph *"Copper → CPU,
  both → Denise pipelined, the Blitter's cross-core wait"* becomes
  *"Copper → pair → Denise pipelined"*.
- `docs/manifest_v2_0_covering_note.md`: a one-line note under items 4
  and 7 pointing here.

## What this does not change

The Frozen Reference and its ADR record; the Oracle (§17.8) and its
tools; the acceptance set; the priority orders; scanline determinism
(§4.4); the barrier, the merge and its tie-break; Denise's lag and
Erratum E1.
