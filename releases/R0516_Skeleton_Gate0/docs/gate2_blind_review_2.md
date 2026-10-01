# ADR-0063 / 0064 / 0065 revision 2 — blind Gate 2, attempt 2 (2026-10-02): FAIL

Reviewer: a second subagent (Opus), given the Manifest as amended by
Erratum E1, the Roadmap, attempt 1's report and dispositions, the three
revision-2 drafts, the Reference's grant loop, nasty monitor and Copper
tick, and the Oracle's specs. Four blocking findings, eight conditions,
six minors; of attempt 1's findings B4–B7 and C1–C7 met, B1–B3 and B8 not
fully. The author accepts all four blocking findings and every condition;
dispositions below, the report verbatim after them.

## Dispositions (the author's, 2026-10-02) → revision 3

| finding | disposition |
|---|---|
| **BL1** the replayed nasty monitor under "the CPU wants every clock" is not the Reference's rule (a 68000 cannot request on every clock; a grant takes two clocks that count as no denial; the flag is set in clock N and consumed in N+1) | accepted — the assumed demand becomes **the highest access rate the Reference's own grant loop can generate**: a virtual CPU that requests again on the first clock after each two-clock grant; the replay keeps the flag lag and the hold on a closed slot; the difference to the real CPU is disclosed in **both** directions |
| **BL2** ε measured on the set it judges is circular; the blit bound's throughput term has no value | accepted — ε gets an **analytic formula** (the worst share of a line's opportunities the plan can misattribute, from BL1's model, plus BL4's audio/disk term), handed to the Oracle; the measurement only confirms measured ≤ derived |
| **BL3** `INTREQR`, `DMACONR` (`BBUSY`, `BZERO`) must read through the CPU's interrupt view, or a handler re-enters until the barrier | accepted — the reads go through D4's view with the same tie-break |
| **BL4** audio and disk slots are taken only on an actual transfer, which the Reference decides per slot; "by enable" gives slots away | accepted — Paula's DMA requests (from published period, length and pointer) and the disk FIFO's per-slot transfers (from published drive state) move **into the plan walk**, closed-form, acyclic |
| C-a double-booked slots after a CPU enable/BPU write | accepted — the fetch in a slot the plan gave away does happen (the hardware's owner wins), displacing the CPU's or Blitter's opportunity there; a fetch and an event at one position: fetch first (the DMA cycle precedes a write landing in the same clock) |
| C-b the R0513 span must be symmetric | accepted — R0513 amended as a dependency: rows `line−bound−1 .. line+bound` |
| C-c §17.6 does not list five of the disclosed losses | accepted — **an erratum E2 to §17.6 is proposed to Francesco** listing them |
| C-d E1's clearing rule per register; `ICR` out of the merge | accepted — settled register by register at R-SK1; `ICR` is CPU-private |
| C-e interrupt view gaps (IACK is ESYNC; `STOP` wake; Copper's `INTENA`; `COPER` twice) | accepted |
| C-f the blit bound can swamp the cap | accepted — a blit whose destination is displayed within its run writes its words **at their own positions** (§17.3 allows it); the bound shrinks to the per-word estimate |
| C-g straddle through internal/ROM cycles is debt too | accepted |
| C-h resynchronisation points defined | accepted — a resync point is a wait on an exact event: a CIA timer interrupt, `VERTB`, a Copper raise, or a `VHPOSR`/`VPOSR` read **compared against a constant** (a beam wait), each named in the exporter's trace |
| minors | accepted |

---

## The report, verbatim
VERDICT: FAIL

BLOCKING FINDINGS

BL1. ADR-0064 D3: the replayed nasty monitor is not the Reference's rule, and the disclosure about it is false. The Reference counts a denial only while the 68000 has an access waiting (am_bus.c 646/656); a granted access then takes two colour clocks (settle_debt) and neither counts as a denial; no 68000 can request on every clock. Under "the CPU wants every clock": in open regions the release comes every 4 clocks (revision 1's 3-of-4 under a new name; the Reference at highest real demand releases every 5); in a 4-plane lores DDF region the replay gives the CPU 1 of 2 open slots, the Reference 1 of 3. Fix: base the assumed demand on the highest access rate a 68000 can produce as the grant loop generates it (request again on the first clock after each two-clock grant); replay the flag lag and the hold on a closed slot; disclose the difference in both directions.

BL2. ADR-0065 D5 (and ADR-0063 D6(iii)): the Oracle's tolerances are fitted to the run they judge — ε "measured against the Reference's per-slot traces on the three titles" then "given to the Oracle"; the analytic bound is named, never written; the blit bound's throughput term has no value. Contradicts R0515 ("derives its own before any comparison ... is a verdict") and §17.8 ("derived from §17.3's error model"). Fix: write the analytic bound as a formula, hand that to the Oracle, use the measurement only to confirm measured ≤ derived.

BL3. ADR-0065 D4 with ADR-0063 D3: INTREQR can disagree with the CPU's own level — D4(b) raises the IPL on closed-form raises (AUDxIR, BLIT) that D3's read view does not include; Exec's level-4 handler reads INTREQR, finds no bit, RTEs, and re-enters until the barrier. Fix: INTREQR, DMACONR's BBUSY/BZERO read through exactly the view D4 defines, same tie-break.

BL4. ADR-0064 D1: audio and disk slots follow the enable bit, not the actual transfer. The Reference marks a slot taken only when a word moves (aud_service ~5417 on a pending request; dsk_tick ~6177 when transferred; otherwise the slot stays open, node012B). "By enable" gives away slots; dma_slot_taken is a side effect of engines ADR-0063 runs after the walk. Contradicts §18.3 ("computed exactly") and §17.6 (audio DMA "stays exact"); makes "the fixed owners contribute nothing" false. Fix: move Paula's DMA request and the disk FIFO's per-slot transfer into the plan walk (both depend only on published state).

CONDITIONS

C-a. ADR-0063 D1(5): double-booked slots undefined after a CPU enable/BPU write; and the order of a fetch and a write at the same position in the merge.
C-b. ADR-0065 D5 against R0513: withdrawing "never earlier" makes the span one-sided; require line−bound−1..line+bound and name the R0513 amendment.
C-c. Several losses "disclosed under §17.6" are not in §17.6's list (slot budget not following a CPU BPLCON0 write; the Blitter not seeing same-line DMACON/Blitter-register writes; the Copper not seeing the Blitter's same-line chip writes; collisions two lines late; DSKBYTR polling holding one byte in four). Map to a clause or raise an erratum.
C-d. E1's clearing rule applied to every state-changing read: single-bit flags (DSKBYT, RBF) still lose a new byte; the CIA ICR is a merge event yet CIAs are CPU-private — the clear applied twice. Settle per register at R-SK1; take ICR out of the merge.
C-e. ADR-0065 D4 gaps: the acknowledge is an ESYNC cycle (ADR-0024 A1), not an opportunity; STOP's wake position; the Copper's same-line INTENA writes; COPER listed twice.
C-f. ADR-0063 D6(iii): the blit bound leaves out the BLTSIZE write's estimate error and a large blit's span swamps the cap; name a trigger for writing words at their own positions when the destination is displayed.
C-g. ADR-0065 D3: the straddle through internal/ROM cycles (§20.3's main case) is not stated as debt.
C-h. ADR-0065 D5: resynchronisation points undefined (a VHPOSR read is not a resync; the BLIT interrupt is itself estimated).

MINOR

- ADR-0063 D5 vs D1(2): the Blitter's words are produced in the walk before the CPU runs; reconcile.
- ADR-0063 D1(2): a WAIT on blitter-finished resolves one clock after completion (cop_tick before blt_tick); a completion in a later line leaves the WAIT pending into that line's walk.
- ADR-0064 D1 "as R0506 found the hardware grants them": R0506 rests on hypothesis-grade cross-checks.
- ADR-0063 D4(d): order of a fetch and an event at the same position.
- ADR-0065 D5 "the Copper nothing": false — the Copper ignores the CPU's same-line COPJMP/COPxLC/DMACON writes.
- ADR-0065 D4(b): VERTB "at line 0 position 0" should cite the Reference's disclosed first-frame gap.

ATTEMPT-1 FINDINGS: B1 NOT MET (ε measured, circular; R0513 span not updated) · B2 NOT MET (blit bound's term has no value; BLTSIZE error left out) · B3 NOT MET (assumed demand not producible; open regions back to 3-of-4) · B4 MET · B5 MET subject to C-a · B6 MET · B7 MET via E1 (generalisation C-d) · B8 MET in structure, not for register reads (BL3), incomplete (C-e) · C1 MET · C2 MET except ICR (C-d) · C3 MET (D2's ICR contradicts) · C4 MET as disclosure, magnitude/direction wrong (BL1) · C5 MET for the waiting-access case; C-g · C6 MET · C7 MET. All attempt-1 minors met.
