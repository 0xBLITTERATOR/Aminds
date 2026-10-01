# ADR-0063 / 0064 / 0065 — blind Gate 2, attempt 1 (2026-10-01): FAIL

Reviewer: a subagent (Opus) given only the Manifest v2.0 (§4.4, 17.2,
17.3, 17.6, 17.8, 18.3, 20.3, 20.4), the Roadmap's Scanline Skeleton and
Perceptual Oracle paragraphs, the three drafts, the Reference's
`am_bus.c` and slot classes, and the Oracle's two specs. Its report,
verbatim, follows the dispositions.

## Dispositions (the author's, 2026-10-01)

| finding | accepted? | what changes in revision 2 |
|---|---|---|
| **B1** ε does not accumulate — wrong; contradicts §17.8's "bounded relative to the stage's length" | **accepted** | ADR-0065 D5 is rewritten: ε is the worst relative difference in CPU throughput between the budget and the Reference, derived from D2–D4 and **measured** against the Reference's per-slot traces on the acceptance set before it is stated; R0515's `ε·L` form stays; the per-event bound is derived from the longest open-loop span (no beam/interrupt resync) or measured; "never earlier" withdrawn |
| **B2** blit events need their own bound; plane writes are at the displayed row | **accepted** | ADR-0063 D6: blit events carry start offset + duration + throughput drift; plane-write events emitted at the displayed row and only when it is within the beam's bound (the race case) — which also answers C6 |
| **B3** the nasty-off "3 of 4 open slots" is not the Reference's rule (it counts the CPU's unsatisfied *colour clocks*, whoever took them) | **accepted** | ADR-0064 D3: the Reference's monitor is run over the line's clock sequence at line start under the stated assumed-demand model — closed-form, CPU-independent — and the result is the rule |
| **B4** Copper / fixed plan / Blitter form a cycle; Copper-started blits are missing from the plan | **accepted** | ADR-0063 D1 + ADR-0064 D2/D3: one joint walk in position order of Copper, fixed plan and Blitter (none depends on the CPU, so still acyclic); a blit the Copper starts enters the plan at its position |
| **B5** the CPU's display-register writes are not honoured by fetch | **accepted** | the *budget* plan stays fixed from line-start state + Copper (§17.3: "what is fixed … is only the CPU's and the Blitter's budget"); fetch addresses and enables are evaluated after the CPU, honouring its positioned writes; the budget/fetch mismatch disclosed under §17.6 |
| **B6** Denise indexed one barrier late; a single array merged in place cannot serve a fetch earlier than a write | **accepted** | indices fixed (line N−1 from barrier N−2 + line N−1's writes); the previous image kept for one line (or undo logs — chosen at revision 2 with the cost stated); Denise(N−1) placed inside line N with its publication's barrier named |
| **B7** `CLXDAT` read-to-clear wipes collisions the CPU never saw; **§17.3 is self-inconsistent** ("barrier N+1 does not wait for Denise(N)" vs "Denise's publications for line N merge at barrier N+1") | **accepted — Francesco's** | the ADR cannot choose between "the clear removes only the bits present in the value read" and "Denise's lagged publications merge after the line's state-changing reads" without an erratum to §17.3; **put to him below** |
| **B8** no decision on the CPU's interrupt view within the line | **accepted** | a new decision in ADR-0065 (or ADR-0068): which raises the IPL includes within the line and at what position, how exception processing is charged, how the CPU's view applies the merge's tie-break |
| C1–C7, minors | accepted | applied in revision 2 (writer list with Blitter and disk; the Blitter's own-write overlay spanning the blit; line-end state vs events partitioned; the CIAs' one reading and rank; the nasty-off cost disclosed under §17.6; debt accounting fixed; `INTREQ`/`INTENA`/`DMACON` kinds; the engine order, the refresh count, the lores-cell wording, the Copper WAIT cost, the NTSC long line, the VHPOSR read's position, R-SK2) |

**The one thing that needs Francesco before revision 2 can close ADR-0063
D4:** B7's erratum. Two readings of §17.3, each consistent on its own:

- **(i)** *Denise's lagged publications merge first at barrier N+1, and a
  state-changing read clears only the bits that were present in the value
  it returned* — the CPU keeps what it saw, Denise's late collisions
  survive to the next read. Software reads `CLXDAT` once per frame in
  practice; this reading loses nothing and keeps the Manifest's "cannot
  clear collisions it never saw" literally true.
- **(ii)** *Denise's lagged publications merge after the line's own
  state-changing reads* — simpler, but then "merge at barrier N+1 before
  line N+1's own events" is false and must be rewritten.

The author recommends **(i)**, with §17.3's sentence "barrier N+1 does not
wait for Denise(N)" amended to "barrier N+1 takes Denise(N)'s publications
first, which are ready because Denise(N) ran during line N+1 — the barrier
waits for no process, it consumes a result that precedes it" — one
sentence, a Manifest erratum, his to ratify.

---

## The report, verbatim
VERDICT: FAIL

BLOCKING FINDINGS

B1. ADR-0065 D5: the ε derivation is wrong, and its Progress form contradicts §17.8. D5 says the error "does not accumulate in time" and only "shifts which instruction starts a line". That shift is the error. A write's line is set by which instruction is running, so any mismatch between the budget's CPU throughput and the hardware's builds up over every open-loop stretch until the software resyncs on the beam or an interrupt (a long handler, a decrunch or precalc phase, MFM decode, the whole Workbench boot). It contradicts §17.8: "drift bounded relative to the stage's length"; "ε = 0 plus 1 field when a handler crosses" is an additive constant, and nothing defined can compute the "handler crossing" condition; R0515's spec already models the error as accumulating. The per-event bound = 1 line and "never earlier" are unsupported: the CPU can run ahead of the hardware as well as behind. Fix: bound ε as the worst relative difference in CPU throughput between budget and Reference, derived from D3/D4 and checked against Reference per-slot traces; keep R0515's ε·L; derive the per-event bound from the longest open-loop span, or measure it; drop "never earlier".

B2. ADR-0063 D6 (with 0065 D5): the 1-line bound for blit-completion events is unfounded. A blit's writes are positioned at completion, it starts at the barrier, and its nasty-off throughput differs from the hardware's; a multi-line blit racing the beam differs over its whole duration. For chip-RAM writes into a displayed plane the affected row is the row where that address is displayed, not the beam line of the write. Fix: blit events get their own bound (start offset + duration + throughput drift); plane-write events at the displayed row, only when within the bound of the beam.

B3. ADR-0064 D3: the nasty-off rule does not render the Reference's rule or node012B. The Reference counts the CPU's unsatisfied colour clocks whoever caused them (am_chipset.c ~7370) and releases the next open slot; D3 applies "three of every four consecutive open slots". In dense fetch regions the Reference's counter saturates on bitplane-taken clocks and the CPU gets nearly every open slot; D3 still hands the Blitter 3/4 of them. Fix: run the Reference's monitor over the line's CCK sequence under the assumed-demand model at line start.

B4. ADR-0063 D1 steps (2)/(3)/(5) and ADR-0064 D2/D3 depend on each other in a cycle: the Copper's fetch positions need the bitplane slots of step (3); step (3) needs the Copper's writes; a Copper WAIT for blitter-finished needs the Blitter's completion, which depends on the Copper's slots; a Copper-started blit begins mid-line but D3 builds the plan from line-start state and never includes it. Fix: one joint walk in position order of Copper, fixed plan and Blitter; D3 includes Copper-started blits from their position.

B5. ADR-0063 D1(3)/(8): the CPU's display-register writes are not honoured by fetch ("fetch addresses come from the plan", built before the CPU runs). Contradicts §17.3: "The 68000's writes carry the deterministic estimated position ... and are honoured at that position." Fix: separate the budget plan (fixed at line start plus Copper writes) from fetch-address and enable evaluation, run after the CPU; disclose the budget/fetch mismatch under §17.6.

B6. ADR-0063 D1(8)/D3: Denise's data source is mis-indexed (line N−1 needs barrier N−2 plus line N−1's writes) and the storage model cannot supply it (the array already holds image N when Denise runs; per-writer logs merged in place cannot recover pre-write values). Step (8) also runs after the barrier it is said to merge into. Fix: fix the indices; keep the previous image or undo logs for one line; state the cost; place Denise(N−1) inside line N and name the barrier its publication enters.

B7. ADR-0063 D4(b), inheriting §17.3: CLXDAT read-to-clear erases collisions the CPU never saw — the CPU reads CLXDAT in line N from barrier N−1, lacking Denise(N−1)'s collisions; Denise's publications merge first, then the CPU's positioned clear wipes them. Contradicts §17.3 ("a CPU read in line N+1 cannot clear collisions it never saw"); and "barrier N+1 does not wait for Denise(N)" conflicts with "Denise's publications for line N merge at barrier N+1". Fix: the clear removes only the bits present in the value read, or Denise's lagged publications merge after the line's state-changing reads; either needs Francesco — the Manifest text needs an erratum.

B8. ADR-0065 (and 0063): no decision on how the CPU samples interrupts within a line — which raises the IPL includes and at what position, how exception processing is charged, how the CPU's view applies the merge's tie-break. Workbench 1.3 (VERTB, CIA timer.device, BLIT, AUD, DSKBLK) depends on all of this.

CONDITIONS

C1. ADR-0063 D3: the CPU's view omits the Blitter's writes at or after completion; disk DMA writes chip RAM but is left out of the writers; the Blitter's read-your-own-writes overlay must span the whole blit.
C2. ADR-0063 D4(a): line-end state versus events is not partitioned (shared registers from events only, private state from line-end state).
C3. CIAs: D1(6) places them after the CPU while calling them inside the CPU's process; D4 gives them a rank; record one reading, place them in step (4).
C4. ADR-0064 D3 / Consequences: "the CPU wants every slot" wastes the reserved quarter when the CPU is off the chip bus (Kickstart's WaitBlit loop from ROM); blits run materially slower; disclose under §17.6.
C5. ADR-0065 D3: debt accounting underspecified (order of "served at the first opportunity" and "remaining cycles charged"; whether the stalled access's own two CCK are in the debt).
C6. ADR-0063 D6: an event for every CPU write into a fetched plane makes the per-frame cap cover most rows; restrict to writes that race the beam.
C7. ADR-0063 D2: INTREQ writes with SET are raises; INTENA and DMACON set/clear need kinds.

MINOR

- ADR-0063 Context's engine order is wrong (am_chipset_tick runs aud, dsk, ser, bpl, cop, spr, den, blt; the AHRM priority is not expressed by engine order — the Reference's own comment ~10468).
- ADR-0064 D1 "refresh (4)": the table places three ($01/$03/$05; the fourth unplaced, CC-24).
- ADR-0064 D1's "lores odd cells that the 68000 never had" is pre-R0506 reasoning.
- ADR-0064 D2's Copper cost leaves out the WAIT's two fetches and wake cycle.
- ADR-0065 D1's "456 on the long line" is NTSC; PAL has no 228-CCK lines.
- ADR-0065 D5's "4 colour clocks on a 4-plane lores line" is unexplained.
- ADR-0065 D4: whether a VHPOSR read returns the position before or after its own opportunity.
- ADR-0063 R-SK2 is moot (the Copper cannot write chip RAM); the real same-line path is Copper-started blits (B4).
