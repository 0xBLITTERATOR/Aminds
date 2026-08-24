# ADR-0017: The Generic Effective-Address Layer

**Status:** Accepted — **RATIFIED by Francesco in writing,
2026-08-24** ("ok ratifico"), given after the substance of the
ratification was put to him: the layer becoming the pattern for future
families, H-EA1's status as a hypothesis over the 218 previously
untested cells, the amendment to ADR-0007's one-row-one-handler
expectation, the quarantined cell left disclosed rather than resolved,
the ADDX/ABCD divergence left as §24.3 debt, and the disjointness test
reading the table from source rather than through a new accessor. He
ratified as written, choosing none of the alternative directions
offered.

History of the acceptance: AMENDED 2026-08-24 after Gate 2, then
adopted under his instruction of the same day ("sei autorizzato a
tirare dritto fino al freeze, col pattern «Accepted subject to
ratification» già usato per ADR-0015 e ADR-0016"), given after both
Gate 2 verdicts and the amended text were reported to him — that
ratification has now arrived.
Francesco approved the APPROACH explicitly in writing on 2026-08-24
("Procedi con la scelta B"), which is the §6.3 architectural
authorisation this ADR needed to be drafted at all. **Gate 2 is
complete: two independent reviews, the second run blind (launched in
parallel, unable to see the first), both PASS WITH CONDITIONS** —
archived verbatim in `releases/R0361_.../docs/gate2_review_pass1.md`
and `gate2_review_pass2_blind.md`. Their merged, de-duplicated union of
**15 conditions** is applied in this text, with two corrections made to
the reviews themselves (recorded in §Gate 2 outcome below). Both reviews closed by
submitting their verdicts for Francesco's approval; that approval
arrived as the instruction quoted in the Status above.
**Amended:** Decision 6's answer to ADR-0007's revisit trigger — *"keep
the flat, linearly-scanned table"* — is **superseded by ADR-0018**
(2026-08-24, ratified by Francesco in the same instruction). That
answer was correct when it was given: it had a scan-DEPTH measurement
(mean 359 to 1,254 comparisons) but no TIME measurement, and the time
measurement is what changed the calculus. Two consequences are recorded
here rather than left to be inferred: Decision 6's front-placement of
the 280 MOVE rows becomes moot under an O(1) index (R0365 deliberately
did NOT revert it — §6.5), and Decision 6's **disjointness requirement
is PROMOTED**, from a safety check on a row reordering to the
correctness premise of the dispatcher itself. Everything else in this
ADR — the effective-address layer, its semantics, its timing tables —
is untouched and remains in force.
**Release:** R0361_CPU_Generic_Effective_Address_Layer
**Date:** 2026-08-24

## Context

R0359 executed the project's first real compiled MC68000 binaries and
R0360 closed the eleven decode gaps they exposed. Measuring the
remainder produced the number that motivates this ADR:

| Area | Legal forms | Decoded before R0361 | Derivation |
|---|---|---|---|
| The MOVE matrix | **280** | 62 (22%) | `3 sizes × 12 sources × 8 destinations = 288`, less the 8 illegal byte-size `An`-source cells |
| MOVEA (`<ea>` → An, W/L) | 24 | 24 (100%) | 12 sources × 2 sizes |
| ADD/SUB/AND/OR/CMP `<ea>` forms | — | **250 dispatch rows** (measured) | see note |

**Note on the third row (condition U13).** The first issue of this ADR
claimed "271 of 280 (97%)" for the arithmetic and logic families. That
figure is not reproducible: the measured dispatch-row count for those
five mnemonics is **250**, and no enumeration of their legal `<ea>`
forms reproduces 280 either. The qualitative conclusion is unaffected
and is what the release rests on — those families are essentially
complete while MOVE sits at 22% — but the precise figure is stated as
measured rather than asserted (§7.2).

**MOVE has 8 destinations, not 9.** The 9th column of Tables 8-2/8-3 is
`An`, which is MOVEA — a different mnemonic with different flag
semantics, counted separately above. This correction matters
operationally: Decision 6 generates one dispatch row per legal cell,
and a generator written from the erroneous factorisation would emit 24
rows carrying destination mode `001` — MOVEA's own encodings — which in
a first-match-wins table are either dead or shadow MOVEA entirely.

The hole is not scattered: it is almost entirely MOVE's
**memory-destination quadrant**, and it is structural rather than
accidental. Three hundred Releases of hand-written per-form handlers
enumerated the matrix the way a human enumerates it — one addressing
mode at a time against a data register — while a compiler uses the
other quadrant constantly. Two throwaway C programs written to
exercise the toolchain hit two further missing forms within minutes.

The 68000 defines this orthogonally ONCE: an operand is a mode/register
pair, evaluated the same way whoever reads or writes it. The codebase
re-derives that definition per mnemonic, per direction, per size. The
per-form approach has been correct and has produced an exceptionally
well-tested model; it does not scale to the part of the instruction set
real software uses, and every future family with memory destinations
would multiply the same work again.

### What already exists and must be preserved

- **62 MOVE handlers** whose semantics are pinned by measured frozen
  assertions (`test_cpu_move.c` alone carries 2,293 passing checks).
- **62 PUBLIC opcode constants** `AM_CPU_OPCODE_MOVE_*_MASK/MATCH`
  carrying **3,517 lines** of recorded derivation and referenced **87
  times across 8 test files** (measured at Gate 2).
- **The alignment wrapper layer (ADR-0011)**, whose rollout is already
  uniform across MOVE: 38 word/long handlers wrapped, 17 byte handlers
  direct, 7 with no computed-address access. 38+17+7 = 62, zero
  exceptions.
- **The dispatch table's exactness** (1,176 rows, each matching exactly
  one legal implemented form) and **the all-attached publishing
  invariant** (ADR-0014): measured, 0 rows currently ungated.

## Alternatives Considered

- **Option A — 218 more hand-written handlers.** Zero new mechanism.
  ~15,000 lines for MOVE alone, and the same cost again per family.
  Rejected by Francesco on 2026-08-24 with these measurements in hand.
- **Option B — a generic effective-address layer (this ADR).** Chosen.
- **Option C — a full table-driven interpreter.** The logical endpoint
  of B and the shape most emulators take. Rejected as a *step*: it
  would discard the per-form structure wholesale, including the parts
  that are correct, well-tested and irreplaceably documented. B reaches
  the benefit incrementally, family by family, with existing tests as
  the regression proof at each step.
- **Option D — leave the gap, document it.** The status quo after
  R0360's registration. Rejected: the gap blocks the project's own
  stated purpose, running historical software.

## Decision

1. **Introduce a generic effective-address layer** in `am_cpu.c`:
   `ea_read(cpu, memory, mode, reg, size, ext_pc, &value, &out)` and
   `ea_write(cpu, memory, mode, reg, size, ext_pc, value, &out)`, where
   `ext_pc` is the address of the operand's first extension word and
   `out` reports the extension bytes consumed and the ADR-0011 trap
   flag. **`out` does NOT carry a pending register side effect** — see
   Decision 4, which this clause previously contradicted.

2. **Size is a value, not three copies.** `size ∈ {1,2,4}` bytes
   selects byte/word/long behaviour. The A7 exception is applied once
   in the layer: a byte-sized post/predecrement of A7 moves it by 2,
   every other register by 1. **`size` is the OPERAND width and is not
   the extension-word width**: a byte immediate occupies a full
   extension word (2 bytes), low byte significant.

3. **The alignment rule is applied by the layer, uniformly:** word and
   long accesses at computed addresses go through the ADR-0011
   wrappers; byte accesses do not; extension-word and immediate reads
   bypass them (their addresses are even by construction). Measured at
   Gate 2 against all 62 handlers: this reproduces every existing form
   bit-for-bit and **no form newly raises or newly suppresses an
   Address Error**. It completes ADR-0011's rollout for MOVE.

4. **One side-effect rule, and the layer commits it itself:** *a mode's
   register side effect is committed by the layer immediately after its
   own memory access succeeds, and is never rolled back by a later
   failure in the same instruction.* **The source operand is fully
   evaluated — including its side-effect commit — before the
   destination's effective address is computed.** `ea_read`'s contract
   states in its first sentence that it may modify an address register
   (§16.3: not an undocumented side effect).

   Scope, stated precisely (U3): this rule is a RESTATEMENT of what all
   62 MOVE handlers do, verified at Gate 2 with no counterexample, and
   it agrees with `handle_cmpm_l`. It is **not** universal in the
   codebase: `handle_addx_l_pd`, `handle_subx_l_pd`, `handle_abcd_pd`
   and `handle_sbcd_pd` implement the OPPOSITE all-or-nothing
   convention, observably (a failing destination read rolls the source
   predecrement back; `ABCD -(A0),-(A0)` reads both operands from
   `A0-1`). R0361 deliberately does not touch that family (§6.5); the
   divergence is registered as architectural debt under §24.3, to be
   resolved against a primary source by whichever release next revisits
   it.

5. **MOVE becomes one handler over the layer**, covering all 280 legal
   cells. The 62 existing MOVE **handlers** are retired; the 62 public
   **opcode constants are NOT retired** (U6) — they carry 3,517 lines
   of derivation and 87 test references, and the generated dispatch
   rows are expressed in terms of them, so the behavioural assertions
   compile and run unchanged.

   **Correction to this ADR's first issue (U7):** "their tests run
   unchanged" was false in one respect. Six frozen assertions in
   `test_cpu_move.c` state that a form is `NOT_IMPLEMENTED` and become
   false because that form becomes legal-and-implemented:
   `test_move_w_{ai,pi,pd}_dn_does_not_misdecode_an_direct_source_shape`
   (`0x3008`) and
   `test_move_{l,w,b}_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode`
   (`0x2090`, `0x3090`, `0x1090`). They are **redefined under §24.2 and
   rewritten in place, positively** — the R0261/R0345/R0360 precedent —
   never deleted. Gate 4 confirms no seventh exists. The other eleven
   such assertions use byte-size `An` encodings that stay genuinely
   illegal and remain valid unchanged.

6. **The dispatch table keeps its exactness.** One row per legal cell —
   280 rows pointing at the same handler — so "a row exists if and only
   if the form is legal and implemented" survives. **Table growth and
   ADR-0007's revisit trigger, discharged in writing (U11):** the table
   goes from 1,176 to **1,394 rows**. ADR-0007 pre-registered revisiting
   "if/when the table's size or decode-dimension count (e.g. a matched
   top-level opcode needing its own addressing-mode sub-decode) makes
   linear scan or a flat table a genuine constraint" — R0361 engages
   both limbs, and the answer recorded here is: **keep the flat,
   linearly-scanned table**, because §7.3 ranks Performance fifth and
   the measured cost is bounded. ADR-0007's expectation that "every new
   instruction adds exactly one row and one static handler" is amended
   by this ADR to allow many rows behind one handler.
   The 280 rows are placed **at the front** of the table: MOVE's
   measured mean scan depth would otherwise go from 359 to 1,254
   comparisons for the instruction compiled code uses most. This is
   safe only because Decision 6 also requires a **disjointness
   assertion** over the whole table (U12) — no two rows may match the
   same 16-bit opcode — which does not exist today and which
   first-match-wins would otherwise hide.
   **Provenance of the rows (U10):** they are generated ONCE by a
   script committed under `tools/`, and the generated file is committed
   as ordinary source. No build-time generation step is introduced;
   ADR-0001's build model is untouched.

7. **Timing is the source's own two-dimensional shape**, indexed by
   size CLASS — `k_timing_move_bw` and `k_timing_move_l` — because
   Table 8-2 serves byte and word with cells that are numerically
   identical in all 18 measured pairs; a `[3][…][…]` array would
   transcribe them twice and let them drift.
   **The canonical EA index IS the 68000's own mode/register encoding
   order**, which is also the manual's own row order, so the index is
   derivable rather than declared (this retires H-EA2 as a hypothesis).
   **The destination cost of `-(An)` is NOT the source cost of `-(An)`**
   (4 vs 6 at byte/word, 8 vs 10 at long): a destination predecrement is
   charged as if it were `(An)`. Collapsing the two dimensions into one
   shared per-mode vector — which Decision 1's symmetry invites — puts
   24 cells wrong by 2 clocks each.

   **Cross-checks, replacing "reading across a row" (U4).** ADR-0014
   Decision 4's two-independent-records rule remains in force and is
   satisfied by three test-enforced checks, all measured at Gate 1:
   (a) the tables equal each of the **62** frozen MOVE constants
   (62/62, 0 mismatches); (b) they equal MOVEA's **24** frozen
   constants, which pin the `An` column MOVE never uses (24/24);
   (c) the **additive structural invariant**
   `n = 4 + s[src] + d[dst]`, `r = 1 + sr[src] + dext[dst]`,
   `w ∈ {0,1,2}` holds over **215 of 216 cells**, with an exception
   list of exactly one entry — the cell in Decision 9.
   **The `--wrap` access-count instrument validates `r` and `w` only
   and is structurally blind to `n`** (U5); `n` is covered by (a)-(c)
   plus per-form published-value assertions, and the instrument gains a
   MOVE batch reaching every source mode, every destination mode and
   both memory-to-memory extremes.

8. **Scope of adoption in R0361 is MOVE alone.** MOVEA and every other
   family stay exactly as they are. Adopting the layer elsewhere is a
   per-family decision for a later Release, with that family's own
   tests as the regression proof.

9. **The quarantined cell is not implemented as data (U1).**
   `MOVE.L (d16,PC),(xxx).L` is printed `32(5/2)`; research finding
   F-10 flagged it transcription-suspect at R0325, R0326 quarantined it
   and R0327 explicitly left it untouched. ADR-0014 Decision 5 forbids
   it carrying data without a page-image verification or a numbered
   convention. **This ADR adopts neither, and does not adopt the
   structurally-derived `32(6/2)`** — a structural argument is not a
   page image. That single dispatch row carries `publishes_timing = 0`,
   so the machine publishes `UNAVAILABLE` for it while every other MOVE
   row publishes `EXACT`; this is the disclosed-absence mechanism
   ADR-0014 built for exactly this case, and R0361 is recorded as
   having touched the cell without resolving it. The open transcription
   check stays open.

## Consequences

**Easier.** MOVE's matrix closes at 279/280 EXACT plus one disclosed
UNAVAILABLE. Every future family adopting the layer gets its memory
destinations for the cost of a row and a call. The A7 exception, the
alignment rule and the ordering rule exist once each.

**Harder.** A defect in the layer is systemic. This is the real cost,
accepted deliberately, and the mitigations are now stated accurately:
the 62 retired handlers' behavioural assertions run unchanged against
the new path (the six decode assertions of Decision 5 excepted and
enumerated); the three transcription cross-checks of Decision 7 cover
100% of cells rather than 22%; a 280-cell systematic sweep asserts
every cell executes, publishes and advances `pc` correctly; and
R0359's compiled binaries plus the static decode audit are re-run at
Gate 4.

**Performance, disclosed (§7.2, §24.3).** Placing the rows at the front
turns a measured 3.5× regression into an improvement for MOVE and
costs later families a bounded amount of scan depth. Recorded so it is
disclosed rather than discovered.

**Reading cost.** A reader looking for `MOVE.L (d16,An),-(An)` no
longer finds a function with that name. Paid for by Decision 5's
retention of the 62 documented public constants and by the **named
inventory** (U8) the Gate 1 specification carries: each retired
handler's finding mapped to where it now lives and to the test that
pins it — including, beyond the first issue's incomplete list, the
**masked-preserve idiom** (a partial-width write to `Dn` preserves the
upper bits) and the **widen-for-flags-only idiom** (N/Z derive from the
sign-extended operand, never from the stored register).

**Foreclosed.** The six redefined assertions (§24.2), and the
all-or-nothing convention for any family that later adopts the layer.
Option C remains reachable; Option A remains available per family.

## Hypotheses and conventions

- **H-EA1 (a HYPOTHESIS, corrected from the first issue).** Sequential
  per-operand evaluation with per-operand commit is a restatement of
  frozen behaviour for the 62 implemented forms and for
  `handle_move_l_pi_pi`/`handle_cmpm_l`. For the 218 new cells it is a
  **claim about MC68000 behaviour**: measured at Gate 2, only 1 of the
  42 source-side-effect-with-memory-destination cells and 1 of the 12
  dual-side-effect cells have any witness. Grounded in the MC68000
  Programmer's Reference Manual's operand-evaluation order (§4.3.1
  Authorized Technical Ground Truth). Gate 4 must assert at least
  `MOVE.L -(An),(An)`, `MOVE.L (An)+,-(An)`, `MOVE.L -(An),-(An)`
  (same register), and a destination-write failure with a consuming
  source at each of `(An)+` and `-(An)`.
- **H-EA2: RETIRED.** The canonical EA index is the 68000's own
  encoding order (Decision 7), so there is no hypothesis left to hold.

## Gate 2 outcome, and two corrections made to the reviews

Both reviews returned PASS WITH CONDITIONS; their union is applied
above. Two of their findings were checked and corrected rather than
adopted verbatim:

1. **Pass 1's additive invariant, as written, is wrong.** Its read term
   charges a memory destination as if it were read; run over the tables
   it reports **168 false violations of 216**. Corrected — the
   destination contributes only its own extension-word reads — the
   invariant reproduces 215 of 216 cells. Pass 2 derived an equivalent
   model independently and reports the same single anomaly.
2. **Pass 2's constant count is right and this ADR's Gate 1 evidence
   was wrong.** The evidence document reported 60 constants; the true
   figure is **62**, the earlier count having missed two definitions
   whose formatting is column-aligned. Re-run: 62/62, 0 mismatches.

**Gate 3 escalation, decided and recorded here** as `CLAUDE.md`
requires this Gate 2 to decide (U15): **escalate to
`gate-new-mechanism-implementation` (Opus) at maximum available
effort.** Both reviews recommend it independently, and the evidence is
the measurement: one code path serves 280 cells, of which 218 have no
test today, and the most likely latent defect (the PC-relative base
rule) is invisible to every test the release will run.

## Future Implications

A family with a read-modify-write destination (`ADD.L Dn,(An)`) needs
either a third layer operation or an `ea_read` whose computed address
is reusable by a following `ea_write` without re-evaluating the mode's
side effect. Deciding that here, with no family to test it against,
would be architecture without a case.

Two items are registered rather than resolved: the ADDX/ABCD
all-or-nothing divergence (Decision 4), and the fact that the dispatch
model cannot distinguish "illegal on hardware" from "not yet
implemented" — pre-existing, but R0361 makes MOVE the first family
where every remaining no-row encoding is genuinely illegal.
