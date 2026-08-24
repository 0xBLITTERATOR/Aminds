# Gate 2 — Architecture Review of ADR-0018, "The Direct Dispatch Index"

**Release:** R0365 (drafted as R0364; renumbered when the Release-build
repair took that identifier) · **Reviewer:** `gate-architecture-review`
subagent, PASS 1 of 2 · **Model:** Opus, effort Max · 2026-08-24

*Archived verbatim. Pass 2 was launched in parallel and could not see
this document.*

## VERDICT: PASS WITH CONDITIONS — 18 conditions, 8 recommendations

The central decision is right, and its two load-bearing factual premises are true — I re-derived both independently. The table is disjoint (0 collisions over all 1,394 rows x 65,536 opcodes) and covers exactly 44,944 opcodes, the ADR's own figure to the unit. What the document does not yet have is the specification precision that would let two implementers produce the same binary, an honest restatement of its headline number under the rule R0363 instituted one release ago, and a governance amendment it omits.

## 1. What is genuinely new

**(a) Named by the ADR.** Instruction decode stops being a search and becomes an address computation; position in the table stops carrying meaning.

**(b) NOT named: the machine model's first mutable global.** `src/machine/` today contains **zero** file-scope mutable objects — every file-scope datum is `static const`. `g_dispatch_index` would be the first, landing directly on §16.3's phrase *"The architecture must avoid: global mutable state."* Decision 7 argues §15.6 (correctly) but never engages §16.3.

**(c) A new precondition on the dispatcher.** `am_cpu_execute_instruction` becomes a function of `(cpu, memory, g_dispatch_index)`, the third populated by a side effect elsewhere.

## 2. Findings

**Q1 — behaviour preservation.** Verified: 1,394 rows, 44,944 covered opcodes (= sum of 2^freebits), 0 collisions, all five quoted row numbers correct. First-match therefore equals only-match for all 65,536 inputs; 20,592 have no row. The `publishes_timing == 0` path is live for exactly one opcode — row 263 (0-based), `{0xFFFF, 0x23FA}`, ADR-0017's quarantined cell — so the entire UNAVAILABLE branch has a test population of one.

**The one divergence class:** a row with `match` bits outside `mask` is unreachable under the scan and reachable under subset enumeration. Zero rows today; nothing enforces it; the failure would be a silently-implemented illegal opcode.

**Q2 — Decision 5.** The judgement is right (first-match-wins *hides* overlap by construction), the specification is not. It answers none of: which row wins; through what channel it reports; whether `am_cpu_init` fails; what happens on a target with no console; what a future author actually sees. `assert()` appears in zero source files project-wide and compiles out under `NDEBUG` — the Release build that matters. The right shape already exists: `test_cpu_move_matrix.c` fails `verify` on a collision, at test time, on the host. Also: R0361's proof is a source-text parse plus a coverage cross-check, not a proof over the compiled table — the conclusion holds but "proved by exhaustive scan" overstates the instrument. And the dispatcher's correctness would come to depend on an assertion in another release's MOVE-family test file (§16.3).

**Q3 — §15.6.** Conclusion correct; two supporting sentences wrong. "Same category as the table itself" — no: `k_opcode_table` is linker-enforced `.rodata`, the index is mutable `.bss`; immaterial to §15.6, **material to §16.3**. "Excluded from every state comparison" is vacuous — nothing ever included either.

**Q4 — `am_cpu_init`.** Right place, and the invariant is airtight: `cpu->initialized` is set in exactly one place (`am_cpu.c:13`), checked before dispatch, and `am_cpu_reset` requires it too. That sentence is the entire correctness argument and does not appear in the ADR. **Factual error:** Decision 4's "every later `am_cpu_init` sees the guard and returns immediately" is false — it must `memset` and set `initialized` every call; only the build is guarded. An implementer following the text literally breaks the suite. Also registered: `initialized` survives a struct copy, so a future savestate would silently make every opcode `NOT_IMPLEMENTED`.

**Q5 — 128 KB `.bss` on the Pi 4.** Acceptable; nothing must change. `.bss` is NOLOAD so `kernel8.img` grows by zero bytes; `boot.S` adds 16,384 zeroing iterations; the stack sits **above** `.bss` so it moves rather than shrinking — the structural inverse of ADR-0016 C10's hazard; `am_memory_t` is already ~1.25 MiB on that target. And the machine model is not cross-compiled for the Pi 4 at all today. Decision 3's cache argument is M1-shaped: a Cortex-A72 has 32 KB L1d and 1 MB L2, so neither candidate is L1-resident.

**Q6 — Alternative E.** Conclusion right, reasoning partly rationalising: it reaches for the priority order when concrete grounds were available — computed goto is a GNU extension (would need ADR-0001 amended); a JIT must still honour ADR-0014's publication contract; runtime codegen is a §14.4 event on a target with no MMU. Also the "established emulators" appeal is uncited and, if credited, argues for the pointer table Decision 3 rejects. And §4.5.1 makes frame/DMA/Copper timing **Historical Fidelity, not optimisation** — so the reopen trigger must be registered.

**Q7 — the projection.** Arithmetic reproduces (slope 0.52004, intercept 12.98, R² 0.99818). Overstated three ways: the workload is the most scan-unfavourable in the repository (a MOVE-heavy mix projects ~5–8x, not 70x); the R0363-mandated qualifiers are dropped in the sentence most likely to be quoted; and the host is a 4-vCPU VM whose only clock is a 24 MHz counter (41.7 ns/tick) — the 13 ns intercept is a third of one tick, recoverable only by averaging, undisclosed. The benchmark is not in the repository: Reproducibility (4th) sacrificed for Performance (5th).

**Q8 — under-specification.** Ten items; five produce observably different behaviour: collision policy; stray match bits; "returns immediately"; guard placement relative to the `NULL` check; what the dispatcher does if the index is somehow unbuilt.

## 3. Priority order and boundaries

Historical Fidelity untouched today, improved tomorrow via §4.5.1. Architectural Correctness is the weakest column — first mutable global and a new runtime precondition, neither engaged. Maintainability clearly improved. **Reproducibility is regressed by the document as written.** Performance is the point, and Alternative A's reasoning is sound. §16.3 is touched twice and unaddressed both times.

## 4. Governance

**The `Amends:` line is incomplete.** The decision actually in force is **ADR-0017 Decision 6**, written the same day and **ratified in writing**. ADR-0018 does not mention it. This is the U16 shape ADR-0016's Gate 2 caught: a signature must not silently do two jobs. ADR-0017 D6's disjointness requirement is also **promoted** — from a safety check on a reordering to the dispatcher's correctness premise — and that promotion must be recorded.

## 5. §6.5

Satisfied in substance. One leak: Consequences says R0361's front-placement "could be reverted for readability" — a second change to the same structure in the same release with no measured need. Strike or defer explicitly.

## CONDITIONS (18)

1. Amend **ADR-0017 Decision 6** explicitly, not only ADR-0007; record the promotion of its disjointness requirement.
2. Correct Decision 4's "returns immediately"; state where the build sits relative to the `NULL` check.
3. State the invariant that makes Decision 4 correct; register the savestate/struct-copy hole under §24.3.
4. Specify the collision policy completely: first writer wins; enforcement is a test that fails `verify`; no `assert()`; `am_cpu_init` unchanged; no console dependency.
5. Close the stray-match-bit divergence class.
6. Do not let the dispatcher's correctness depend on a MOVE-family test file from another release.
7. Provide an independent record of the index (ADR-0014 D4); do not expose the index (§15.7).
8. Gate 4 must be full-opcode-space equivalence, shown not asserted, explicitly including `0x23FA`, an odd-`pc` path and an uncovered opcode.
9. Restate the performance claim under R0363's rule: build, host and **workload**; add a MOVE-weighted figure.
10. Commit the benchmark, or downgrade the fit; disclose the 41.7 ns clock granularity and the averaging.
11. Add Alternative F (build-time-generated `static const` index) and record why it loses.
12. Engage §16.3 head-on; record the first file-scope mutable in `src/machine/`; correct the two wrong sentences in Decision 7.
13. Fence the scope: no table reordering; zero-diff on `k_opcode_table`.
14. Update the table's own source comment, which states the linear-scan decision as current.
15. Replace "128 KB of `.bss`" with the checked facts (NOLOAD, boot.S, stack above `.bss`, model not yet in the target build, no libc in the build loop).
16. Re-argue Decision 3 on the reference target and lead with the architectural reason: `publishes_timing` lives in the row, so a pointer table needs a second parallel structure — what ADR-0014 Alternative B rejected.
17. Produce Gate 0 and Gate 1 artifacts before Gate 3.
18. Register Alternative E's reopen trigger, citing §4.5.1.

## RECOMMENDATIONS (8)

1. Cite §4.5.1 in Alternative A. 2. Strengthen Alternative E with the checkable grounds. 3. Say "the fastest possible *decode*", and state the residual. 4. Cite the emulator precedent or drop it. 5. Consider building in the dispatcher behind the same guard. 6. Draw the ADR-0016 C10 comparison. 7. **Escalate Gate 3 to `gate-new-mechanism-implementation` (Opus)** — a single wrong entry out of 44,944 is invisible to every test that exists today. 8. Record 20,592, the number of opcodes with no row.

Recommendation for Francesco's approval, not a completed gate-pass. No repository file was modified by this review.
