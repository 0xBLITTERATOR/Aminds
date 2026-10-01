# ADR-0063 / 0064 / 0065 revision 3 — blind Gate 2, attempt 3 (2026-10-02): FAIL

Reviewer: a third subagent (Opus), given the Manifest as amended, the
Roadmap, both earlier reports with dispositions, the revision-3 drafts, the
Reference's grant loop, nasty monitor, audio and disk engines, Copper tick,
and the Oracle's specs. It traced the grant loop and the monitor through a
slot-table simulation. Three blocking findings, eight conditions, six
minors; of the twenty-seven prior findings twenty are met. The author
accepts all three blocking findings and the conditions; dispositions below,
the report verbatim after them.

## Dispositions (the author's, 2026-10-02) → revision 4

| finding | disposition |
|---|---|
| **X1** the ε derivation's premise is false (the replay fixes the released slots' positions; a real CPU with sparser demand waits less than in the Reference, so the new CPU runs **faster** than the hardware under nasty off — traced: 34–52 % more chip accesses per line); the numeric example is wrong (one release in three under odd-taken patterns: 0.30, not 0.20); T_cop wrong (the Copper takes even slots, nearly all open slots of a ≤4-plane lores line); the **blit-start term is missing** (the barrier start frees the CPU in the `BLTSIZE` line and delays every completion up to a line, accumulating across `WaitBlit` chains); a CPU waiting on an estimated event has error too | accepted — D5 is rewritten from the replay over the actual slot table against the worst real-CPU latency pattern, with a blit-start term (up to 227 − p per blit, accumulating across chains) and per-event terms for estimated raises; T_cop over even open slots; the numbers recomputed and shown with the simulation the reviewer left (`sim.py`, copied into this release's docs) |
| **X2** the proposed Erratum E2 states a wrong bound (a fifth; it is a third under odd-taken patterns) and omits the CPU-faster direction | accepted — E2 restated per slot pattern and in both directions **before** it goes to Francesco |
| **X3** the double-booking rule (fetch displaces the CPU's or Blitter's opportunity) contradicts §17.3 ("the Blitter depends on nothing in the line") and ADR-0063 D1 (5) | accepted — the budget stays fixed; a double-booked slot serves both the fetch and the opportunity, disclosed in E2 |
| K1 the virtual 68000's state carries across lines | accepted — private walk state, published and hashed |
| K2 audio computed in three places | accepted — one function owned by the walk, consumed by Paula's step and the CPU's view; the data source stated; attach-modulation's dependence on fetched data disclosed |
| K3 per-word blit positioning is machine semantics | accepted — moved to D3/D5 with a closed-form trigger at blit start (destination range intersects the planes the published display fetches) |
| K4 resync points not decidable | accepted — decidable trace rules only (a `VERTB` or CIA-timer handler entry; a Copper raise; a `VHPOSR`/`VPOSR` read in a loop whose exit compares the read value with an immediate — recognised by the exporter from the instruction stream); per-context counts; `WaitBlit` and CPU-started timers dropped |
| K5 the pending access must be served at or after the overrun position | accepted |
| K6 "T_fix: zero" false | accepted — per-event terms for Paula's/disk's one-barrier latency on CPU writes and for the D1 (5) mismatch |
| K7 E2 incomplete | accepted — `DSKBYTR`'s one-in-four, the Blitter not seeing same-line chip writes, the CPU-faster direction |
| K8 ε from the candidate's own plan | accepted — the lines carrying terms are read from the **Reference's golden per-slot trace** (its own blits and Copper-control writes), frozen per title before any candidate run |
| minors | accepted |

---

## The report, verbatim
VERDICT: FAIL

BLOCKING FINDINGS

X1. ADR-0065 D5: the ε formula starts from a false premise, its numbers are wrong, and it leaves out the largest error term. The replay fixes where the released slots fall, using the virtual 68000's phase; a real CPU with sparser demand meets those fixed slots with less waiting than in the Reference, where every release needs three denied clocks after its own request. Traced (lores 4-plane line, sprites on, CPU making one chip access then g internal colour clocks): g=2: Reference 29 accesses per line, new machine 39 (+34 %); g=4: 23 vs 35 (+52 %). "T_blit ≤ 128/5" holds only in an all-open stretch; in a 4-plane lores DDF window and the sprite band every odd slot is taken and the replay releases 1 of 3 open slots: 39 releases on the example line, 0.30 not 0.20. T_cop "at most half": the Copper takes even slots; in a ≤4-plane lores line almost all open slots are even. Missing term: the blit starting at the barrier (§17.3's own named approximation) — in the BLTSIZE line the Reference's CPU loses slots to the blit (none under nasty-on), the new CPU runs free; every completion comes up to a line late; a chain of k WaitBlit blits drifts up to k lines. "A CPU off the chip bus has no error" is false: waiting on any estimated event adds drift. Contradicts §17.8 "derived from §17.3's error model". Fix: derive the bound from the replay over the actual slot table against the worst real-CPU latency pattern; add a blit-start term (up to 227 − p_BLTSIZE per blit, accumulating across chains); per-event terms for estimated raises; recompute T_cop over even open slots.

X2. ADR-0064 D3 / Consequences and ADR-0063 R-SK6 (Erratum E2): the proposed Manifest text states a wrong bound ("a fifth" — a third under odd-taken patterns, ≈30 % of a lores 4-plane line), put to Francesco as an erratum to a section that says "disclosed here in full" (§6.4); "both directions" covers the Blitter only, the CPU-faster direction is undisclosed. Fix: state the bound per slot pattern, add the CPU-faster direction, correct E2 before it goes to Francesco.

X3. ADR-0064 D1 (the C-a fix) contradicts ADR-0063 D1(5) and §17.3: a CPU-enabled fetch "displaces the CPU's or Blitter's opportunity" after the CPU has run and the walk placed the Blitter's words — the CPU's positioned accesses would move with no re-run defined, the Blitter's completion would move with a CPU write in the same line; contradicts "the Blitter depends on nothing in the line", "its slots come from its own line-start plan", "what is fixed from line-start state is only the CPU's and the Blitter's budget", and D1(5)'s "the slot budget stays the plan's". Fix: keep the budget fixed; the double-booked slot serves both (disclosed), or the fetch is suppressed; no displacement.

CONDITIONS

K1. ADR-0064 D3: the virtual 68000's state at line start (deny count, pending flag, grant phase) is unspecified; state it as private walk state, published and hashed.
K2. Audio computed in three places (the walk's DMA requests, Paula's step, the CPU view's AUDxIR) that must agree; only the walk sees the Copper's audio writes; attach modulation depends on fetched data whose image is unstated. One function owned by the walk; state the data source; disclose.
K3. ADR-0063 D6(iii): per-word positioning is a machine-semantics change inside an exporter decision; it contradicts D3/D5's "publish at completion"; the trigger must be a closed-form test at blit start; the per-word bound must include the barrier-start offset.
K4. ADR-0065 D5: resynchronisation points not mechanically decidable; a CIA one-shot started by the CPU inherits its error; WaitBlit completion is estimated; an interrupt anchors only its handler's context. Decidable trace rules, per-context counts, drop WaitBlit and CPU-started timers.
K5. ADR-0065 D3(a): a pending access after internal cycles past 454 served at the line's first opportunity can land before the overrun (a DIVU then a write: up to 60 clocks early); serve it at the first opportunity at or after the overrun position.
K6. ADR-0065 D5 "T_fix: zero" is false: CPU writes to DMACON, DSKLEN, audio registers seen a barrier late; the D1(5) mismatch; disk/serial raises at line end. Add per-event terms.
K7. Erratum E2 incomplete: DSKBYTR's one-in-four dropped; "the Blitter does not see the CPU's or disk's same-line chip-RAM writes" missing; the CPU-faster direction missing.
K8. ε from "the plan alone" of the machine being judged lets a candidate loosen its own tolerance; derive the lines from the Reference's golden per-slot trace or freeze ε per title before any candidate run.

MINOR

- ADR-0065 D1: "0..454" should be 454 clocks, 0..453.
- ADR-0065 D4: STOP re-evaluates at the next line start, it does not "wake".
- ADR-0065/0064 Consequences still say "measured", contradicting D5's derived-first.
- ADR-0063 D2: SERDATR/RBF as read-to-clear is doubtful (RBF clears through INTREQ); settle at R-SK1.
- ADR-0064 Consequences: "R0494's blit spans" — R0494 is the determinism proof; cite the actual blit-span measurement.
- ADR-0063 D4(d): the DSKBYT "kept" claim holds only if disk byte events carry exact positions.

PRIOR FINDINGS: B1 NOT MET (derivation wrong/incomplete, X1) · B2 NOT MET (barrier-start offset missing) · B3 MET (replay traced: 1 in 5 open, 1 in 3 under odd-taken; magnitude wrong, X2) · B4 MET · B5 MET (double booking breaks it, X3) · B6 MET · B7 MET · B8 MET · C1 MET (K3) · C2 MET · C3 MET · C4 NOT MET (X2) · C5 MET (K5 new) · C6 MET · C7 MET · BL1 MET for the rule, NOT MET for the disclosure (X2) · BL2 NOT MET in substance (X1) · BL3 MET · BL4 MET in structure (K2) · C-a NOT MET (X3) · C-b MET · C-c NOT MET (K7, X2) · C-d MET · C-e MET · C-f MET in intent (K3) · C-g MET (K5) · C-h NOT MET (K4).
