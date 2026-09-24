# R0499 — blind Gate 2 of DTP Research Release I

## Attempt 1 — revision 1 (2026-09-24, blind Opus 5) — FAIL

**The reviewer reached Gate B independently on the same record** and
argued each of the other three gates down from the frozen releases. The
FAIL is the document that carries the decision, not the decision: eight
blocking findings, every one verified at source by the session before it
was applied.

| # | finding | the session's own verification | applied in revision 2 |
|---|---|---|---|
| B-1 | §6 **inverted R0491's mandatory three-way classification** — three of the four cadences it called "execution" (the line, the 64-clock sample, the field) are **Aminds-architectural** in the frozen release, and three execution boundaries were dropped; the 64-clock cadence was classed both ways six lines apart | `hal_execution_boundary.md:742–749` read: the classification is exactly as the reviewer states | §6's two bullets rewritten from that passage |
| B-2 | "two boundaries R0491 classed E" reads the brief's **§8 E** (HAL abstraction cost) as a class, and reclassifies the keyboard boundary | `hal_execution_boundary.md:182–184`: the keyboard's per-field visibility is **Aminds-architectural** (§3.5), the sinks' work inside the clock **execution** (§3.8) | restated |
| B-3 | the exactness proofs quoted without their conditions, and I1–I3 applied to a candidate they do not govern | `determinism_proof.md:97–101` (the chain is CONDITIONAL on R0490's untested same-core argument) and `:126–133` (the presentation worker's proof is three platform properties) | both stated in §1, §8, §12 and the release document |
| B-4 | **3.32× quoted as the machine's speed**, which R-PERF1 forbids in writing, as the load-bearing premise of "the machine does not need it" | `PLATFORM_INPUT_MILESTONE_STATE.md` R-PERF1: *"Do NOT quote 3.19x as the machine's speed — it is one stage's micro-workload"*, owner Francesco | the limb **rewritten**: the real workload is 1.15–1.26× [M, board], the demo misses Francesco's own criterion, and the reason multicore does not close it is **R-PERF3** — the demo's time goes into a tight register-polling loop neither candidate touches |
| B-5 | **DTP-10 names Release I by name** as the owner that quotes both ladders; revision 1 quoted one | `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:135` | both ladders quoted in §6 with the state file's own note that every verdict stands |
| B-6 | five section locators do not carry their claim, and no citation pass was recorded | each checked at source | all five corrected; a citation pass and an acceptance/validation block added |
| B-7 | the HAL's 8.3–9.1 % / 33–41 % attributed to the busy guest; it is the **real workload's**, [I] by the reciprocal, derived from the busy guest's measured 12 of 135 | `hal_execution_boundary.md:137–146` | restated with convention, run and environment (DTP-4) |
| B-8 | Gate C's condition short: R0494 §5 hands this release two more — **item 2's rate** and **the net Core 0 saving** — and they are the two that need no second core | `determinism_proof.md:582–587` | the table is now seven, with a "needs a released core?" column |
| C-1…C-10 | evidence classes missing on eight figures; Q10 wrong for the presentation worker; the matrix missing five columns and six participants; the 118 sprint called a repayment where R-PERF2 calls it a **defect**; the verdict **legislated** rather than recommended; DTP-2 handed as the only open item where the state file records three; §14 incomplete; no evidence-sources block; 40–200 ns is a round trip; the joins column dropped R0494's counts | each read at source | all applied |
| M-1…M-9 | the ratio window, the thirteen mechanisms' "plus three", the slack qualifier, Denise's condition, "before the landing", the CIA/disk/serial class (**B, declined on mass**, not A), the ring in the shared state, the dependency-graph section's thinness and its two unnamed non-historical rows, §2.5's carve-outs | read | all applied |

**Two arguments the reviewer made that improved the report rather than
corrected it**, and both are adopted:

1. *"The report should stop leaning on 'the machine does not need it'."*
   Stated honestly the need argument **inverts** — there is a live,
   owner-set criterion the machine misses — and Gate B survives for a
   better reason: R-PERF3 says the demo's dominant cost is chipset
   register reads in a tight CPU poll loop, which neither candidate
   touches.
2. *"The Gate B qualification is the report's best paragraph and should
   be its headline."* — that deferral is not a performance technique on
   one core is the measured, counter-intuitive, reusable result, and the
   one a future release is most likely to get backwards.

Attempt 2 follows on revision 2.
