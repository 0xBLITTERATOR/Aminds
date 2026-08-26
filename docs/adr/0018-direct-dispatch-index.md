# ADR-0018: The Direct Dispatch Index

**Status:** Accepted — **RATIFIED by Francesco in writing,
2026-08-24** ("OK ratifico ADR-0018 ed emendo ADR-0007 e ADR-0017"),
given after the substance was put to him: the mechanism and its
guarantees, the amendment of two ADRs rather than one, the promotion of
ADR-0017 Decision 6's disjointness requirement to a correctness
premise, the §16.3 exception for the machine model's first file-scope
mutable object, the constraint that the index remain outside
`am_cpu_t`, and Alternative E's §4.5.1 reopen trigger. **He ratified as
written and, in the same instruction, confirmed the amendments to
ADR-0007 and ADR-0017**, which are recorded in those documents.

History: AMENDED 2026-08-24 after Gate 2, then adopted under his
instruction of the same day ("OK procedi"), given after both verdicts
and the amended text were reported to him — that ratification has now
arrived.
Francesco authorised the work in writing on 2026-08-24 ("Procedi,
voglio che tu predisponga una nuova ADR e che definisci ed implementi
un sistema di dispatch il più efficiente e moderno possibile").
**Gate 2: two independent reviews, the second run blind (launched in
parallel), both PASS WITH CONDITIONS** — archived verbatim in
`releases/R0365_.../docs/`. Their merged union of **30 conditions** is
applied here. The blind pass **prototyped the change end to end**; its
measurements replace this ADR's original projections throughout.
**Release:** R0365_CPU_Direct_Dispatch_Index
**Date:** 2026-08-24
**Amends:** ADR-0007 (the linear-scan decision) **and ADR-0017
Decision 6**, which re-affirmed that decision three releases ago and
was ratified by Francesco. Naming only ADR-0007 would let one approval
silently do two jobs — the U16 defect ADR-0016's Gate 2 caught. ADR-0017
D6's **disjointness requirement is promoted**, from a safety check on a
row reordering to the correctness premise of the dispatcher itself.

## Context

ADR-0007 chose a flat table of `(mask, match, handler)` rows scanned
linearly, first match wins, when the project decoded a handful of
instructions. It pre-registered its own revisit trigger: *"revisit
if/when the table's size or decode-dimension count makes linear scan or
a flat table a genuine constraint."* ADR-0017 Decision 6 reached that
trigger and answered "keep the flat table" — with a **scan-depth**
measurement (mean 359 → 1,254 comparisons) but no **time**
measurement. R0363 later measured ~2,100 rows walked per delay-loop
iteration, still without a time.

**The time measurement now exists.** `am_cpu_execute_instruction`
timed per opcode at known depths, optimised build:

| Instruction | Row | ns (M1 Pro host) | ns (review host) |
|---|---|---|---|
| `MOVE.L D0,D0` | 185 | 113.4 | 101.9 |
| `NOP` | 281 | 144.0 | 133.3 |
| `SUBQ.L #1,D0` | 767 | 431.8 | 327.0 |
| `BNE.S` | 1,341 | 702.4 | 583.7 |
| unimplemented (full 1,394 scan) | — | 743.9 | 594.3 |

Two independent least-squares fits, on two hosts:

```
cost(row) = 13.0 ns + 0.5200 ns x row    R^2 = 0.99812   (M1 Pro host)
cost(row) = 10.3 ns + 0.4232 ns x row    R^2 = 0.99771   (review host, 23 points)
```

The intercept is the real work; everything above it is search. At row
767 the scan is 95%; at row 1,341, 97%. **The model spends 95–98% of
its time deciding which function to call.**

**Measurement provenance, per R0363's rule.** Both figures are
optimised builds; the first host is a 4-vCPU Linux VM on Apple silicon
whose only clock is a 24 MHz architected counter (41.7 ns/tick,
measured), so every figure below 100 ns is an average over 2,000,000
iterations, not a single observation. The benchmark source is committed
with this release (`tests/bench/`), with its iteration counts, so the
fit can be re-run rather than believed.

**One earlier claim is withdrawn.** This ADR's first issue reported the
memory path at 3.1 ns per opcode fetch and concluded it was "not the
problem". That measurement was taken with **no bus attached**. In the
posture the machine actually runs — bus attached, ADR-0015 charging
every access — `am_memory_read16` costs **10.4 ns**. The linear scan is
still the problem and removing it is still right; but the fetch was
mis-measured, not eliminated, and it becomes the dominant term the
moment the scan is gone (see Consequences).

## Alternatives Considered

- **A — Keep the linear scan.** Rejected. §7.3 ranks Performance fifth
  of six, and fifth is not never; more importantly Manifest §4.5.1
  classifies 50 Hz frame pacing, DMA slot timing and Copper timing as
  **Historical Fidelity requirements, not optional optimisation** — so
  dispatch speed is on a path to becoming a rank-1 question, not a
  rank-5 one. Removing pure search waste costs no other priority
  anything.
- **B — Reorder the table by measured frequency.** Zero-sum under a
  linear scan, and it makes dispatch cost depend on a profile — the
  invisible coupling §16.3 forbids. Rejected.
- **C — Two-level decode (top nibble, then per-family).** Simpler than
  it sounds, but a second level is still a search. Rejected because D
  is simpler *and* strictly better.
- **D — A direct index over the whole 16-bit opcode space (this ADR).**
  **Chosen.**
- **E — Threaded dispatch (computed goto), or a JIT.** Rejected, on
  four checkable grounds rather than on taste:
  (i) **Measured**: after D, the dispatch mechanism itself costs ~0.6 ns
  of ~12 ns per instruction — about 5%. Threading attacks a fraction of
  that. (ii) **Computed goto is not C17**; `&&label` is a GNU extension
  and adopting it would require amending ADR-0001. (iii) **A JIT cannot
  skip the fetch**: ADR-0015 requires every access to charge the bus,
  and that charging *is* the ~10.4 ns that dominates after D; generated
  code must also still perform ADR-0014's per-instruction publication,
  including ADR-0011's trapped-`AM_OK` cases. (iv) **A JIT is a §14.4
  HAL-boundary event** on a target with no MMU and no W^X discipline.
  **Reopen trigger, pre-registered** in ADR-0007's own style: if a
  Raspberry Pi 4 measurement after the Custom Chipset milestone cannot
  hold 50 Hz, this question reopens at rank 1.
- **F — A build-time-generated `static const` index**, on the precedent
  ADR-0017 D6/U10 set for the 280 generated MOVE rows. Scores **better**
  on §16.3 (`.rodata`, compiler-enforced immutability, no guard, no
  runtime collision question) and **worse** on §7.2 and ADR-0014 D4 (a
  second committed artefact, 65,536 entries, that must be kept in step
  with the table by process rather than by construction). Rejected: the
  derived-at-runtime index cannot drift from its source by construction,
  which is the stronger property for a structure this size.


> **AMENDED by ADR-0021 (R0402), 2026-08-26.** Decision 1 says
> uncovered opcodes "reach `AM_ERROR_OPCODE_NOT_IMPLEMENTED`"; they
> now raise Illegal Instruction, vector 4. Decision 5's registered
> §24.3 item describes the savestate restore-hole's failure shape as
> "every opcode would report `NOT_IMPLEMENTED`" — **it is now worse**:
> every opcode would raise vector 4, which is a machine that appears
> to run while trapping forever. Still unreachable (the guard stands),
> but the shape is no longer loud.
>
> Decisions 8 and 10 were *load-bearing in the other direction*:
> ADR-0021's first draft proposed a builder-side counter and both
> forbade it. See ADR-0021 Decision 5.

## Decision

1. **A direct index from opcode to dispatch row.**
   `static uint16_t g_dispatch_index[65536]` — 131,072 bytes in `.bss`,
   measured. Each entry holds `row_number + 1`; **0 means "no row"**,
   the same disclosed absence the scan produced by falling off the end.
   `am_cpu_execute_instruction` performs two dependent loads (the index
   entry, then the row) and one indirect call — **no loop**. The
   `row + 1` encoding caps the table at 65,535 rows; it holds 1,394.
   **20,592 opcodes have no row** and reach `NOT_IMPLEMENTED`.

2. **The index is DERIVED, never transcribed.** `k_opcode_table`
   remains the single source of truth and is **not modified in any
   way** — R0361's front-placement of the 280 MOVE rows is explicitly
   **out of scope** for R0365 and the table is on its zero-diff list.
   The index is built by enumerating, for each row, the opcodes its
   `(mask, match)` pair matches.

3. **`uint16_t` row numbers, not function pointers — for an
   architectural reason, not a cache one.** The dispatcher needs both
   `handler` and `publishes_timing`, and both live in the row. A
   pointer table would therefore need a **second parallel structure**
   to carry the gate — exactly the positional-alignment fragility
   ADR-0014 Alternative B rejected. Row numbers keep one row record as
   the single source of truth. The footprint (128 KB versus 576–786 KB
   for the pointer variants) is a secondary benefit. **The cache
   argument of this ADR's first issue is withdrawn**: the blind review
   built the pointer-table control and measured the two
   indistinguishable on the only real workload the project has.

4. **Built once, from `am_cpu_init`, behind a static guard.**
   `am_cpu_init` continues to `memset` the CPU, set `initialized` and
   return `AM_OK` **on every call** — only the index build is guarded.
   The build sits **after** the `cpu == NULL` check. The builder is
   defined next to `k_opcode_table`; `am_cpu_init` reaches it through a
   **forward declaration** placed immediately above it — relocating
   `am_cpu_init` across 53,000 lines would be exactly the incidental
   refactoring §6.5 forbids.
   **Enumeration is by free-bit subset iteration** (`sub = (sub -
   free) & free` in a do/while), not by testing all 65,536 opcodes per
   row: the cost is the number of covered opcodes, **44,944**, which is
   `sum over rows of 2^popcount(~mask)`. Measured build time: **28.7 µs**,
   once per process. The naive double loop would be 91 M operations and
   is the reading an implementer copying existing in-repo precedent
   would produce, which is why the idiom is named here.

5. **Why "built before first dispatch" is GUARANTEED, not merely
   required.** `am_cpu_execute_instruction` rejects `!cpu->initialized`;
   `cpu->initialized = 1` occurs in exactly one place in the repository,
   inside `am_cpu_init`; and `am_cpu_reset` requires it too. Therefore
   no instance can dispatch without having run the builder. Registered
   under §24.3: if a future release ever restores an `am_cpu_t` into a
   fresh process by copy or snapshot, `initialized` would arrive
   without the build having run, and **every opcode would report
   `NOT_IMPLEMENTED` with the CPU untouched** — legal, silent and
   wrong. No savestate feature exists today; the resolution path is to
   build in the dispatcher's guard instead, or to validate on restore.

6. **The build rejects a row whose `match` has bits outside its
   `mask`.** This is the one input class where the two structures
   genuinely disagree: such a row is unreachable under `(op & mask) ==
   match` and reachable under subset enumeration, so it would go from
   dead code to live dispatch, silently. Zero rows violate it today
   (verified over all 1,394 by both reviews and independently);
   the guard is what keeps that a fact rather than a coincidence.

7. **Collision policy, specified completely.** On a duplicate write the
   **first writer wins**, preserving ADR-0007's first-match-wins
   semantics byte-for-byte, so that even a defective table can never
   change the machine's behaviour. Enforcement is **a host test that
   fails `verify`**, not a runtime report: `assert()` is used nowhere
   in this project and would compile out under `NDEBUG` — precisely the
   Release build Gate 4 must measure on — and the bare-metal target has
   no console. `am_cpu_init`'s signature and contract are unchanged.
   This is deliberate **double entry** with R0361's source-parsing
   assertion, not duplication to be tidied away.

8. **The index is not machine state (§15.6), and §16.3 is engaged
   head-on.** It is a pure function of a `static const` table, carries
   no information about the emulated machine, and can be recomputed
   from nothing at any time: identity, not state. It is invisible to
   `machine_state_equal`, which walks `am_machine_t`'s members — a
   property of **placement**, so the index **must remain outside
   `am_cpu_t`**, stated here because the exclusion depends on it.
   §16.3 prohibits global mutable state, and this **is** the machine
   model's first file-scope mutable object (verified: every other
   file-scope datum in `src/machine/` is `static const`). The defence,
   made rather than assumed: written once, never again; internal to one
   component; never a communication path between components; never
   observable outside `am_cpu.c` (§15.7). The earlier claims that it is
   "the same category as `k_opcode_table`" and "excluded from every
   state comparison" are **withdrawn** — `k_opcode_table` is
   linker-enforced `.rodata` and nothing ever excluded either.

9. **Observable behaviour is unchanged, exactly**, and must be shown
   rather than asserted: Gate 4 proves identity over all 65,536
   opcodes, explicitly including opcode `0x23FA` — the table's only
   `publishes_timing == 0` row, ADR-0017's quarantined cell, and
   therefore the only opcode that exercises the UNAVAILABLE write —
   plus an odd-`pc` Address Error path and an uncovered opcode. The
   UNAVAILABLE write stays **behind `status == AM_OK`**, unchanged.

10. **An independent record of the index** (ADR-0014 Decision 4's
    two-records rule, which applies to any derived structure): a host
    test recomputes the expected first-match row for all 65,536 opcodes
    from the table read independently, and asserts agreement with the
    dispatcher's **observable behaviour**. The index itself is never
    exposed for inspection (§15.7).

11. **The bare-metal dependency is recorded, not inherited.** The
    guard's zero-initialisation on the Raspberry Pi 4 is delivered by
    `src/hal/rpi4/boot.S` zeroing `__bss_start`..`__bss_end` before
    `kernel_main`, with `link.ld` marking `.bss (NOLOAD)` so
    `kernel8.img` grows by **zero bytes** — which is what makes 128 KB
    a non-event, and which `tools/check_rpi4_boot_image.sh` already
    guards. The 16 KiB stack sits **above** `.bss`, so a larger `.bss`
    moves the stack rather than shrinking it: the structural inverse of
    ADR-0016 C10's stack-local hazard, and 128 KB is 10% of the
    ~1.25 MiB `am_memory_t` the project already accepts on that target.
    The machine model is not cross-compiled for the Pi 4 today at all.
    The build loop must use no libc (`-nostdlib -ffreestanding
    -fno-builtin`).

## Consequences

**Measured, not projected.** The blind Gate 2 review prototyped this
change and ran it:

| | wall clock | instructions/s | real Amiga speed |
|---|---|---|---|
| linear scan | 12.75 s | 2.11 M | **2.98x** |
| direct index | 0.75 s | 35.9 M | **50.5x** |

**16.9x, on R0362's timed guest**, with 26,916,013 instructions and
134,782,605 colour clocks **bit-identical** between the two builds and
119/119 suites passing. Per-instruction cost becomes flat with table
depth: ~11–14 ns at every row.

**Workload disclosure (R0363's rule).** That guest is `SUBQ` (row 767)
and `BNE.S` (row 1,341) — the two deepest hot rows in the table, i.e.
the most scan-unfavourable workload the repository contains. Weighted
over a 699-instruction census of R0359's real compiled code, the same
fitted model gives ~22x rather than ~38x. The honest statement is
therefore: **16.9x on the delay loop, on this host, in an optimised
build; a MOVE-heavy mix gains less.** This ADR's first issue quoted
"~70x" with none of that context — the defect R0363 was written to
close, repeated one release later.

**What this does NOT address, and why the reasoning changed.** The
per-instruction residual. Before Gate 2 this ADR justified leaving it
alone as "already good, nothing measured as a problem". That is wrong:
after R0365 the residual is not a residual, it is the **whole** cost,
and ~90% of it is one bus-charged `am_memory_read16` at 10.4 ns. The
§6.5 conclusion is unchanged — R0365 does not touch it, one release one
concept — but it is registered under §24.3 rather than dismissed: any
further speed comes from ADR-0015's access path (an instruction-word
prefetch, a hoisted bus charge), **not from a dispatch structure**.

**Easier.** Dispatch cost stops depending on row position, so future
releases stop paying a positional tax and ADR-0017 D6's front-placement
bargain stops being something anyone must reason about.

**Harder.** The machine model's first file-scope mutable object, and a
construction step whose ordering is guaranteed by Decision 5's
invariant rather than by the type system.

**ADR-0001 is untouched:** construction is at runtime, so no build-time
generation step is introduced.

## Future Implications

If the opcode word stops being the whole decode key — a 68020's
extension-word-dependent forms — the index becomes a first level rather
than the whole answer, the shape Alternative C describes. Nothing here
forecloses it.

If the project becomes multi-threaded, Decision 4's guard needs a
barrier or a documented single-threaded initialisation point.

The honest completion of "the most efficient and modern dispatch
possible": **D is the fastest possible decode** — there is nothing
below one indexed load — and after it, dispatch has stopped being where
the time goes. The next performance question this project faces is a
bus question, not a dispatch question.
