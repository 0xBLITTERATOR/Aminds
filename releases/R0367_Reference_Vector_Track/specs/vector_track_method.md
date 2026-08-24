# Specification — The Reference-Vector Comparison Method

Normative for this track. A later release that changes any rule here
changes it *here* first (Manifest §11.1).

## S-1 — Case shape

A case is `{name, length, initial, final, transactions}`. `initial` and
`final` each carry d0-d7, a0-a7, usp, ssp, sr, pc, `prefetch[2]`, and a
`ram` list of `[address, byte]` pairs. `length` is the instruction's
duration **in clock periods**.

`prefetch[2]` has no counterpart in this model and is **not compared**.
This is a stated exclusion, not an oversight: Aminds does not model a
prefetch pipeline as visible state, and inventing one to match the
corpus would be fabricated architecture.

`transactions` (the bus trace) is **not compared by this harness**.
Comparing it is the Visual68000-derived cycle-exact bus-trace goal,
which is a separate and later track; this harness deliberately runs on
flat memory and therefore has no bus trace to offer.

## S-2 — The pc offset (normative)

The corpus records MAME's `m_au`, which is **this model's pc + 4**.

- Load: `cpu.pc = initial.pc - 4`.
- Compare: `cpu.pc + 4 == final.pc`.

The constant is 4 and it is a measured property of the corpus, not a
tuning parameter. It must be **re-measured** for any instruction family
that writes the pc — branches, jumps, returns, exception-taking forms —
before that family's results are reported. A family whose offset has
not been measured is not reportable.

## S-3 — Flat memory (normative)

The runner links `am_memory_{read,write}{8,16,32}` through `--wrap`
onto a flat 16 MiB array, addresses masked to 24 bits, big-endian.

Rationale (Gate 0, F-V4): the corpus addresses the whole 24-bit space;
the machine models an Amiga 500 map in which most of it is unmapped.
With the map in the way NOP agreed on 6% of cases; without it, 100%.

Cost, stated: the timed bus path (ADR-0015) is bypassed. This costs
nothing for this comparison because `length` is compared against the
**published** `last_instruction_timing.n` cell (ADR-0014), which the
CPU computes for itself, not against bus activity.

Constraint: this lever is **test-local and stays test-local**. No file
under `src/` may acquire knowledge of it (Manifest §15.7). The
machine's own address map keeps its own suites and its own authority
(ADR-0016).

## S-4 — The five dimensions

Compared per case, tallied separately, and reported separately:
registers (d0-d7, a0-a6, usp, ssp), sr (all 16 bits), pc (per S-2),
memory (every byte `final.ram` names), cycles (`n` against `length`).

`a7` is not compared directly; usp and ssp are, and a7 is whichever of
them the S bit selects.

## S-5 — Exception cases are excluded from the headline, never hidden

A case in which this model publishes `AM_CPU_TIMING_KIND_CONVENTION`
took an exception. Its cycle cell then reports the exception-entry
convention, not the instruction's duration, so the cycle dimension is
**not comparable** for that case.

Such cases are counted, reported as their own line, and excluded from
the agreement figure. **Every published figure from this track states
its exclusion count beside it.** A percentage from this harness quoted
without its exclusion count is a misreported measurement, of exactly
the kind R0363 exists to prevent.

## S-6 — A disagreement is a question, not a verdict

Normative, and the reason this specification exists.

The corpus is a second implementation's answer, generated from MAME,
whose own README warns that its bugs are reproduced in the vectors. In
this project's authority order (Manifest §11.1) it does not outrank the
MC68000 Programmer's Reference Manual, and it is not an Authorized
Technical Ground Truth source (§4.3.1).

Therefore: **no divergence reported by this harness may be resolved by
changing the CPU until it has been investigated against the manual and
the investigation recorded.** The permitted outcomes of an
investigation are (a) the model is wrong and is corrected, with the
manual cited; (b) the corpus is wrong and the case is quarantined, with
the reason recorded; (c) the harness is wrong and is fixed. Silently
tuning the model to raise a percentage is none of the three and is
forbidden.
