# ADR-0017: The Generic Effective-Address Layer

**Status:** Proposed — Francesco approved the APPROACH explicitly in
writing on 2026-08-24 ("Procedi con la scelta B"), which is the §6.3
architectural authorisation this ADR needed before being drafted at
all. The ADR's own content still faces Gate 2 (two independent
reviews, the second run blind) before it is Accepted, per this
project's standing practice for every new-architecture ADR.
**Release:** R0361_CPU_Generic_Effective_Address_Layer
**Date:** 2026-08-24

## Context

R0359 executed the project's first real compiled MC68000 binaries and
R0360 closed the eleven decode gaps they exposed. Measuring the
remainder afterwards produced the number that motivates this ADR:

| Area | Legal forms | Decoded before R0361 |
|---|---|---|
| The MOVE matrix (B/W/L × 12 sources × 9 destinations) | 280 | 62 (22%) |
| ADD / SUB / AND / OR / CMP `<ea>` forms | 280 | 271 (97%) |
| MOVEA (`<ea>` → An, W/L) | 24 | 24 (100%) |

The hole is not scattered: it is almost entirely MOVE's
**memory-destination quadrant**, and it is structural rather than
accidental. Three hundred Releases of hand-written per-form handlers
enumerated the matrix the way a human enumerates it — one addressing
mode at a time against a data register — while a compiler uses the
other quadrant constantly. Two throwaway C programs written to
exercise the toolchain hit two further missing forms within minutes
(`MOVE.W #imm,(A7)` for a local array, `MOVE.W #imm,(xxx).W` for a
static one).

The 68000 defines this orthogonally ONCE: an operand is a mode/register
pair, evaluated the same way whoever reads or writes it. The codebase
re-derives that definition per mnemonic, per direction, per size. The
per-form approach has been correct and has produced an exceptionally
well-tested model; it does not scale to the part of the instruction set
that real software actually uses, and every future family with memory
destinations (already: ADD/SUB/AND/OR/EOR to memory; later: the shift
and bit families' memory forms) would multiply the same work again.

### What already exists and must be preserved

- **62 MOVE handlers** whose semantics are pinned by thousands of
  frozen assertions: predecrement/postincrement side-effect ordering,
  the A7 byte-size exception (±2, not ±1), source-before-destination
  extension-word ordering, flag rules (N/Z from the moved value, V/C
  cleared, X untouched), and per-form failure atomicity.
- **The alignment wrapper layer (ADR-0011):** word/long data accesses
  at computed addresses route through `data_read16/32` and
  `data_write16/32`, which raise Address Error on an odd address; byte
  accesses correctly bypass them. Measured across the 62 handlers this
  is already uniform — 38 word/long handlers wrapped, 17 byte handlers
  direct, 7 register-only — so a generic layer that applies the same
  rule by construction changes no observable behaviour.
- **The dispatch table's exactness:** every one of its 1,176 rows
  matches exactly one legal, implemented form, and anything else
  returns `AM_ERROR_OPCODE_NOT_IMPLEMENTED` with the CPU untouched. An
  unimplemented form is a disclosed absence, never a wrong execution.
- **The published-timing invariant (ADR-0014):** every dispatch row
  carries a timing cell; a row that publishes nothing would be a
  silent regression of the all-attached property R0326–R0351 built.

## Alternatives Considered

- **Option A — 218 more hand-written handlers.** Zero new mechanism,
  no ADR needed, and every handler individually readable. Costs
  roughly 15,000 lines for MOVE alone, and pays the same cost again
  for every future family. Rejected by Francesco on 2026-08-24 after
  the trade-off was put to him with these measurements.
- **Option B — a generic effective-address layer (this ADR).** Two
  helpers express the 68000's own orthogonal operand definition once;
  MOVE becomes one handler; future families reuse the layer instead of
  re-deriving it. Costs: a genuinely new mechanism at the centre of a
  dispatcher 300+ Releases built by hand, and a single code path whose
  defects would be systemic rather than local. **Chosen.**
- **Option C — a full table-driven interpreter** (opcode → generic
  decode → generic execute for every mnemonic). The logical endpoint
  of B, and the shape most emulators take. Rejected as a step: it
  would discard the per-form handler structure wholesale, including
  the parts that are correct, well-tested and carry irreplaceable
  documentation of *why* each behaviour is what it is. B reaches the
  same benefit incrementally, family by family, with the existing
  tests acting as the regression proof at each step.
- **Option D — leave the gap, document it.** Already the status quo
  after R0360's registration. Rejected because the gap blocks the
  project's own stated purpose: running historical software.

## Decision

1. **Introduce a generic effective-address layer** in `am_cpu.c`:
   two operations over the 68000's own operand definition, plus the
   extension-word accounting they imply.

   - `ea_read(cpu, memory, mode, reg, size, ext_pc, &value, &out)` —
     evaluates a source operand.
   - `ea_write(cpu, memory, mode, reg, size, ext_pc, value, &out)` —
     evaluates a destination operand and stores into it.

   Both take the address of the operand's FIRST extension word
   (`ext_pc`) and report through `out` how many extension bytes they
   consumed, the trap flag the alignment wrappers produce, and the
   pending register side effect described in Decision 4.

2. **Size is a value, not three copies.** `size ∈ {1, 2, 4}` bytes
   selects byte/word/long behaviour inside the layer. The A7 exception
   is a property of the layer, applied once: a byte-sized
   postincrement or predecrement of A7 moves it by 2, every other
   register by 1 (R0031's finding, now expressed in one place instead
   of seventeen).

3. **The alignment rule is applied by the layer, uniformly:** word and
   long accesses at computed addresses go through the ADR-0011
   wrappers; byte accesses do not, because real hardware imposes no
   alignment constraint on them. Extension-word and immediate reads
   continue to bypass the wrappers (their addresses are even by
   construction). This makes the ADR-0011 rollout complete for every
   form the layer serves, without changing any behaviour that is
   currently observable.

4. **One side-effect rule replaces every per-form ordering
   convention:** *a mode's register side effect commits immediately
   after its own memory access succeeds, and is never rolled back by a
   later failure in the same instruction.*

   This single sentence reproduces every frozen behaviour:
   postincrement commits after its read (so `MOVE.L (An)+,(An)+`
   leaves the source increment standing when the destination write
   fails — R0360's assertion); predecrement commits after its write
   (so a failed write leaves An undecremented — R0034's assertion);
   and a failure before any access leaves the CPU byte-for-byte
   untouched. The rule is stated here because it was previously
   implicit in 62 handlers that happened to agree.

5. **MOVE becomes one handler over the layer**, covering all 280 legal
   cells at B/W/L. The 62 existing MOVE handlers are RETIRED and their
   behaviour is delivered by the generic path. Their tests are not
   retired: they become the regression proof that the generic path is
   behaviour-identical, which is the strongest reason to replace them
   rather than run two code paths for one instruction.

6. **The dispatch table keeps its exactness.** MOVE gets one row per
   legal cell — 280 rows, all pointing at the same handler — rather
   than three broad size rows with legality checked inside the
   handler. The rows are generated data, the handler is code, and the
   property that "a row exists if and only if the form is legal and
   implemented" survives untouched. Illegal encodings continue to
   reach no row at all.

7. **Timing becomes the source's own two-dimensional shape.** The
   User's Manual publishes MOVE's costs as Table 8-2 (byte and word)
   and Table 8-3 (long): source EA down the rows, destination EA
   across the columns. Both are transcribed as 2-D arrays indexed by a
   canonical EA index, and the handler publishes
   `k_timing_move[size][src][dst]`. This replaces 62 scalar constants
   with two tables that mirror the source's own layout — a transcription
   that can be checked against the manual by reading across a row,
   rather than by chasing 280 separately named constants.

8. **Scope of adoption in R0361 is MOVE alone.** MOVEA (24 handlers,
   complete, different flag semantics) and every other family stay
   exactly as they are. Adopting the layer elsewhere is a per-family
   decision for a later Release, taken with that family's own tests as
   the regression proof — the incremental path Option C would have
   skipped.

## Consequences

**Easier.** MOVE's matrix closes completely (280/280) in one Release.
Every future family adopting the layer gets its memory destinations
for the cost of a table row and a call, not a handler. The A7
exception, the alignment rule and the side-effect ordering exist once
each, so a correction to any of them corrects every form at once.

**Harder.** A defect in the layer is systemic: it reaches every form
the layer serves, where a per-form defect reached one. This is the
real cost of the decision and it is accepted deliberately, mitigated
by three things — the 62 retired handlers' existing assertions run
unchanged against the new path, the `--wrap` access-count instrument
measures real bus cycles per form against the published cells, and
R0359's compiled binaries exercise the result as real software.

**Foreclosed.** Nothing is foreclosed by this ADR. Option C remains
reachable later, one family at a time, and Option A remains available
for any family where the orthogonal treatment turns out to be wrong.

**Reading cost.** A reader who wants to know what `MOVE.L (d16,An),
-(An)` does no longer finds a function with that name. This is a real
loss of local readability, and it is paid for by the layer's own
documentation carrying the reasoning that was previously distributed
across 62 comment blocks — including the per-form findings (the A7
exception, the value-before-decrement ordering, the extension-word
order) which must be preserved verbatim in the layer's comments, not
summarised away.

## Hypotheses and conventions introduced

- **H-EA1 (convention, not a hypothesis):** the side-effect rule of
  Decision 4 is a RESTATEMENT of behaviour already asserted by frozen
  tests, not a new claim about hardware. If a future primary source
  shows the 68000 rolling back a postincrement on a later fault, this
  ADR's rule and R0360's assertion fall together.
- **H-EA2:** the canonical EA index used by the timing tables is an
  internal ordering, not a hardware fact. It exists only to make the
  transcription checkable against the manual's own row/column order.

## Future Implications

A future Release adopting the layer for ADD/SUB/AND/OR/EOR must
revisit exactly one thing this ADR did not settle: those families read
AND write the same destination operand (`ADD.L Dn,(An)` is a
read-modify-write), which needs either a third layer operation or an
`ea_read` whose computed address is reusable by a following
`ea_write` without re-evaluating the mode's side effect. Deciding that
here, with no family to test it against, would be architecture without
a case.
