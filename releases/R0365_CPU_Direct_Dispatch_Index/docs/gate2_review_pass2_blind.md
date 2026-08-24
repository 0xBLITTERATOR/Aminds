# Gate 2 — Independent Architecture Review of ADR-0018: The Direct Dispatch Index

**Release:** R0365 (drafted as R0364) · **Reviewer:** PASS 2 of 2, RUN
BLIND, evidence-first · 2026-08-24
**Review host:** aarch64 Linux VM on Apple silicon, 4 cores, GCC 14.2.0.
Not the host the ADR measured on; slope figures differ accordingly.

*Archived verbatim. Launched in parallel with pass 1 and unable to see
it. This pass was additionally instructed to reproduce the ADR's
measurements and to PROTOTYPE the proposal. It did both.*

## VERDICT: PASS WITH CONDITIONS (11 conditions)

The decision is right, and by a wider margin than the ADR argues. I reproduced the problem, prototyped the proposal end to end, and proved behaviour identical over the whole 16-bit opcode space and over a 26.9-million-instruction guest run. The conditions are about the ADR *text* and the Gate 1 specification, not the choice: as written it under-specifies at least four points that would yield two different implementations, contains two measurement claims I could not reproduce, and omits the ADR it actually overturns.

## 1. What is genuinely new

A second representation of the dispatch table (derived-and-must-not-drift — the category ADR-0014 D4's two-records rule exists for); the project's **first process-lifetime mutable global inside the machine model**; the first construction step that must precede any dispatch; the first 128 KB static allocation aimed at a 16 KiB-stack target.

## 2. Reproducing the measurements

**Baseline build fails on a pristine tree** — pre-existing, not ADR-0018's doing, but material:

```
tests/machine/test_cpu_move_matrix.c:1396:13: error: 'strncpy' output may be
  truncated copying 63 bytes from a string of length 63
  [-Werror=stringop-truncation]
```

The default build type is Debug, so nobody has hit it. It matters because Gate 4 must measure on Release, and the file that will not compile is the one carrying the disjointness invariant Decision 5 depends on. Proceeding with the warning suppressed: `ctest -j4` → **119/119**.

**Structural claims — all four verified exactly**, from a probe that `#include`s `am_cpu.c` and reads the real table:

```
ROWS = 1394          enumeration cost (sum 2^freebits) = 44944
covered opcodes = 44944       collisions = 0
linear-vs-index mismatches over all 65536 opcodes = 0
rows with publishes_timing == 0 : 1
```

All five quoted row depths correct (185 / 281 / 767 / 1341 / 1352).

**The cost model reproduces in shape, not slope.** 23 points, 2 M iterations each, `-O3 -DNDEBUG`, bus attached:

```
ALL 23 points      : 10.32 ns + 0.4232 ns x row   R^2 = 0.99771
the ADR's own six  : 14.32 ns + 0.4275 ns x row   R^2 = 0.99749
ADR claim          : 13.00 ns + 0.5200 ns x row   R^2 = 0.99812
```

Slope ~20% lower on my host; the qualitative claim survives intact — at row 767 scanning is 95.2%, at row 1341 97.3%. The ADR's "97–98%" is right.

**The "3.1 ns memory path" claim does NOT reproduce.** 20 M calls each:

```
am_memory_read16 (bus ATTACHED, chip window): 10.401 ns
am_memory_read16 (NO bus attached)          :  2.680 ns
am_memory_storage_read16                    :  2.817 ns
```

The ADR's 3.1 ns matches the **unbused** posture. Every real opcode fetch in a composed machine — which is what the ADR's own headline ratio comes from — costs **10.4 ns, 3.4x more**. This turns out to be the most consequential correction in the review.

## 3. Prototyping the proposal

I patched a `/tmp` copy of `am_cpu.c` into exactly the shape Decisions 1 and 4 describe and rebuilt the whole tree.

**Correctness:** `ctest -j4` → **119/119**, including `test_cpu_move_matrix`, whose disjointness assertion and 65,536-opcode faithfulness proof both pass unchanged, and which calls `am_cpu_init` 65,536 times in a loop — the exact stress the guard exists for.

**End-to-end performance**, R0362's timed guest, same binary, three runs each:

| build | wall clock | instructions/s | real Amiga speed |
|---|---|---|---|
| baseline | 12.753 / 12.684 / 12.788 s | 2.11 M | **2.980x / 2.996x / 2.971x** |
| direct index | 0.760 / 0.744 / 0.746 s | 35.9 M | **49.999x / 51.056x / 50.917x** |

**26,916,013 steps and 134,782,605 colour clocks — bit-identical in both builds.** Twenty lines, every interval in tolerance. **Measured speedup 16.9x; 2.98x → 50.5x real Amiga speed.**

**Per-instruction cost after the change** — flat to within noise across the whole table depth:

| op | row | before | after |
|---|---|---|---|
| MOVE.L D0,D0 | 185 | 101.91 | **14.25** |
| NOP | 281 | 133.31 | **11.61** |
| SUBQ.L #1,D0 | 767 | 326.97 | **12.43** |
| BNE.S | 1341 | 583.70 | **12.31** |
| unimplemented | none | 594.25 | **11.04** |

**Build cost and footprint:** `dispatch_index_build()` **28.7 µs** (best of 5); `sizeof` **131,072 bytes** exactly; guarded re-entry 0.000 ns.

**Decision 3 tested against its own rationale.** I built a third tree with a `{handler, publishes_timing}` slot table — 786 KB — and ran the same guest: **50.642x / 50.530x / 49.695x versus 49.999x / 51.056x / 50.917x. Indistinguishable.** Honest caveat: this workload's opcode working set is tiny and cannot discriminate cache residency, and I have no workload that can. The conclusion is not that Decision 3 is wrong — 128 KB is right on footprint alone — but that it asserts a performance reason it did not measure, in the very decision that says "this is a trade, not an obvious truth."

## 4. Findings

**1 — Behaviour preservation.** Identical, exhaustively: 0/65,536 mismatches, 0/119 failures, bit-identical 26.9 M-instruction run. The UNAVAILABLE gate is preserved verbatim (one row, `0x23FA`) and the write must stay **behind `status == AM_OK`** — the existing comment explains why, and an implementer restructuring the branch could lose it. Two future divergences the ADR does not name: **(a)** a row with `match` bits outside `mask` is dead under the scan and live under the index — none today, verified; **(b)** a future overlapping row, whose outcome depends on a policy the ADR does not state.

**2 — Decision 5.** Principle right and an improvement. But every available answer has a problem the ADR has not confronted: `assert()` vanishes under `NDEBUG`, the build that matters; printing deepens a libc dependency on a component destined for `-nostdlib` and still leaves dispatch behaviour undefined; returning an error changes `am_cpu_init`'s contract and every call site including a 65,536-call loop. Also "the build reports it" reads as compile-time; it is runtime.

**3 — §15.6.** Sound, and true for a mechanical reason the ADR does not give: `machine_state_equal` walks `am_machine_t`'s members explicitly, so anything outside it is invisible — **provided the index stays outside `am_cpu_t`**, which the ADR never says. The stronger justification: the index is a pure function of a `const` table carrying zero information about the guest. **The boundary actually touched hardest is §16.3, and the ADR is silent on it.**

**4 — Decision 4.** Right place, invariant airtight: `initialized` is set at exactly one place and checked before dispatch; no bypass path exists. The ADR should say *why it is guaranteed*, since that is the whole safety argument. **Structural point missed:** `am_cpu_init` is at line 7, `k_opcode_table` at line 53196 — a forward declaration is the §6.5-minimal answer; relocating `am_cpu_init` would be the refactoring §6.5 forbids. **Bare metal:** the guard's zero-initialisation is delivered by `boot.S` zeroing `.bss` before `kernel_main`, with `link.ld` marking it NOLOAD — real, benign, undocumented.

**5 — 128 KB on the Pi 4.** Acceptable; nothing changes. NOLOAD means zero bytes added to `kernel8.img`, and the image-size guard's own failure message names NOLOAD as the thing keeping it passing. The RPi4 build does not link `aminds_machine` at all today. `.bss` is in fact the safest choice given the 16 KiB stack constraint.

**6 — Alternative E is intellectually honest**, and my measurements justify it far better than the ADR does:

```
indexed dispatch of an unimplemented opcode: 11.04 ns
am_memory_read16 through the bused path:     10.40 ns
  => the dispatch mechanism itself: ~0.6 ns
NOP, fully dispatched and published:         11.61 ns
```

**After ADR-0018, dispatch is ~5% of per-instruction cost and the bused fetch is ~90%.** Threading attacks a fraction of 0.6 ns; a JIT cannot skip the fetch because ADR-0015 requires the charge. D is the right terminal structure, and the honest completion of the answer is that dispatch has stopped being where the time goes.

**7 — The projection.** Defensible in shape, optimistic by ~28% at the top end. I measure 35.9 M inst/s and 50.5x, not ~50 M and ~70x. **Why it falls short is the 3.1 ns error**: the projection assigned the fetch 3.1 ns when it costs 10.4. That makes two ADR sentences wrong at the moment it takes effect — "the memory path... neither is the problem" (it was mis-measured, not eliminated, and becomes dominant), and "Not addressed: the 13 ns intercept... nothing measured as a problem" (after this release the intercept *is* the whole cost and has an identified dominant component). The §6.5 conclusion is right and I endorse it; the justification is not.

**8 — Under-specification.** The enumeration algorithm: "enumerating the free bits" admits a 91 M-operation reading that matches existing in-repo precedent (`test_cpu_move_matrix.c` does exactly that double loop), while the 44,944 claim requires the subset idiom `sub = (sub - free) & free`, which is non-obvious and unmentioned. Also: the sentinel's bound (65,535 rows); the now-dead loop variable under `-Werror`; where the index sits relative to the table.

## 5. Factual errors

1. **"3.1 ns per opcode fetch"** — 10.40 ns in the posture the machine runs in. Most consequential.
2. **"nobody had a measurement"** — ADR-0017 D6 records mean scan depth 359 → 1,254, and R0363 measured ~2,100 rows per iteration. What nobody had was a **time**.
3. **"A pointer table would be 512 KB"** — that drops `publishes_timing`, which the dispatcher reads on every call. Honestly 576 KB, or 786 KB as a struct table. The error *strengthens* Decision 3's conclusion, which is why it should be fixed.
4. Decision 3's cache rationale is asserted, not measured, and my control cannot detect the claimed effect.
5. "the build reports it" reads as build-time; it is runtime.
6. The `Amends:` line names ADR-0007 only.
7. "44,944" is given as "measured at" with no derivation; it is exactly right and *derivable* as the sum of 2^popcount(~mask).

## 6. §6.5

Well bounded — my prototype's diff is three edits confined to `am_cpu.c`. Two edges: the MOVE front-placement revert must be explicitly out of scope; and the disjointness invariant moving into the runtime build is scope *addition* presented as a side effect rather than as a second deliverable with its own failure policy.

**Process observation:** every subdirectory of the release folder is empty. There is no Release Document and no specification on disk.

## CONDITIONS (11)

1. Reject a row whose `match` has bits outside its `mask` — the one case where the two structures genuinely disagree.
2. State the collision policy: first writer wins (the only choice preserving §24.2), and whether execution continues.
3. State the report mechanism, surviving `NDEBUG` and `-nostdlib`. Bare `assert()` is not acceptable.
4. State that the index must remain outside `am_cpu_t`.
5. Address §16.3 explicitly: this is the machine model's first global mutable state.
6. Correct the two cost-model statements (10.4 ns fetch; the intercept becomes the whole cost, ~90% one bused fetch). Keep the §6.5 conclusion, change the justification. Restate the projection as measured: 2.98x → 50.5x, 35.9 M inst/s, not ~70x.
7. Record why "built before first dispatch" is guaranteed, not merely required.
8. Specify how `am_cpu_init` reaches a builder defined after the table — forward declaration, not relocation.
9. Record the bare-metal dependency: `boot.S` zeroing, `link.ld` NOLOAD, `kernel8.img` unchanged.
10. Specify the enumeration algorithm; name the subset idiom. (Measured: 28.7 µs.)
11. Fix the amendment record and the scope boundary: **(a)** add ADR-0017 Decision 6 to `Amends:` — it is the decision actually in force and it was ratified; **(b)** state that R0361's front-placement is explicitly out of scope.

## RECOMMENDATIONS (8)

1. **Fix the Release-build failure before Gate 4** — pre-existing, and arguably its own tiny release; it should not be smuggled into this one. 2. Say the two disjointness checks are deliberate double entry. 3. Record the sentinel's bound. 4. Move the NOLOAD fact into "Harder". 5. Register the successor work under §24.3: further speed is a bus question. 6. Confirm ADR-0001's build model is untouched. 7. Re-cast Decision 3 as a footprint decision; drop the unearned cache reason. 8. **Escalate Gate 3**, on the strength of Conditions 1, 3 and 10.

## Closing

I set out to break it and could not: every structural number is exactly right, the cost model reproduces at R² 0.998, the prototype passes 119/119 and reproduces a 26.9 M-instruction run to the colour clock, and the payoff is 16.9x. Its weaknesses are all of one kind — conclusions stated without measurement, and choices left to an implementer who did not know they were choices.

One thing this review adds that the ADR should adopt: **Alternative E is not stopping short.** After the index, dispatch costs ~0.6 ns of ~12. Francesco asked for the most efficient and modern dispatch possible, and D is it — the honest completion is that the next question is a bus question, not a dispatch question.

Recommendation for Francesco's approval. Nothing in the repository was modified by this review.
