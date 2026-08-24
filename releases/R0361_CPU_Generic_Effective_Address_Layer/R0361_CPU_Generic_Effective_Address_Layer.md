# Release R0361
## CPU Architecture — The Generic Effective-Address Layer

**Release ID:** R0361 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Milestone:** CPU Architecture (reopened for the MOVE-matrix
completion registered by R0360 §5) · **Manifest** 1.3 · **Roadmap** 1.3
**Authority:** ADR-0017 (Accepted subject to ratification). Francesco
approved the approach in writing on 2026-08-24 ("Procedi con la scelta
B") and, after both Gate 2 verdicts and the amended ADR were reported
to him, authorised the release through to freeze under the
"Accepted subject to ratification" pattern.
**Gate 3 model:** ESCALATED — `gate-new-mechanism-implementation`
(Opus) at maximum available effort, decided and recorded by this
release's own Gate 2 as `CLAUDE.md` requires. Both reviews recommended
it independently. Main-session fallback only on confirmed
unavailability, recorded per rule 14.

# 1. One concept

The 68000 defines an operand once, orthogonally: a mode/register pair
evaluated the same way whoever reads or writes it. This release
expresses that definition once, in two file-local operations, and
rebuilds MOVE on top of it — closing the matrix from 62 of 280 cells
to 279 EXACT plus one disclosed UNAVAILABLE.

# 2. Why it exists

R0359 ran the project's first real compiled binaries and found 46
undecoded instructions; R0360 closed eleven of them and *registered*
the rest rather than pretending the matrix was complete. Measuring the
remainder gave 218 missing cells, concentrated in MOVE's
memory-destination quadrant — the quadrant hand-written per-mnemonic
tests never reach and compiled code uses constantly.

# 3. Gate trail

**Gate 0** — dependency analysis: 62 handlers, 24 MOVEA, 1,176 rows,
the 38/17/7 alignment split, the measured 280-cell matrix. Escalation
finding: genuinely new mechanism (an addressing-mode decode divorced
from the mnemonic), so ADR + Gate 2 required.
**Gate 1** — `specs/effective_address_layer.md` (the layer contract,
normative), `specs/move_matrix_semantics.md` (MOVE over the layer, the
migration list, the documentation inventory), and
`docs/timing_tables_evidence.md` (the two timing tables, mechanically
parsed and triple-cross-checked).
**Gate 2** — two independent reviews, the second run blind (launched
in parallel), both PASS WITH CONDITIONS; 15 merged conditions applied
to ADR-0017; both reviews archived verbatim in `docs/`.
**Gate 3** — the escalated subagent, against the binding specs.
**Gate 4** — full `verify`; the 280-cell systematic sweep; zero-diff;
R0359's two compiled binaries re-executed and the static decode audit
re-run (the coverage instrument no internal test substitutes for).
**Gate 5** — frozen 2026-08-24. Target: N/A (host-side CPU model).

# 3b. Gate 4 results, verified independently

Run in the orchestrating session from a clean build directory, not
accepted from Gate 3's report: 0 warnings; `verify` 119/119 with
**25,336 checks passing and 0 failing**; an independent full
65,536-opcode scan finding **0 opcodes matched by more than one row**
across 1,394 rows; 280 rows on the generic handler with exactly one
ungated; **0** MOVEA encodings captured; the three timing cross-checks
at 62/62, 24/24 and 215/216-with-the-expected-exception; and R0359's
two compiled binaries — not rebuilt — byte-identical to golden at
identical step and colour-clock counts, with 0 undecoded instructions.

Gate 3 also reported the regression evidence that justified retiring
the handlers at all: run against the untouched corpus before any test
was migrated, **exactly 12 checks failed in exactly the six functions
Gate 2 predicted**, and no seventh assertion expired.

# 3c. Deviations recorded (rule 14 and §7.2)

1. Gate 3's model was the escalated Opus subagent, as decided at
   Gate 2 — no fallback needed, the first invocation completed.
2. The 62 now-unused `k_timing_move_*` timing constants were retired
   with their handlers (the specs were silent; `-Werror` forbids
   unused constants). Their 186 numbers survive as cross-check (a).
   The 62 PUBLIC opcode constants are retained as required.
3. The disjointness assertion parses the table out of the sources
   rather than adding public introspection API, and proves the parse
   faithful over all 65,536 opcodes. Adding an accessor would be new
   architectural surface a Gate 3 may not introduce unilaterally.
4. `ea_write` implements destination mode 001 because the layer spec
   defines it, though no MOVE row can reach it (that encoding is
   MOVEA); disclosed in its doc comment as deliberately unreachable.
5. One spec mis-citation found by Gate 3 and corrected at Gate 4:
   `(xxx).W` sign extension originates in **R0045**, not R0053 (which
   introduced the same for the PC-relative displacement).
6. One test-authoring bug found and fixed by Gate 3 itself (a wrong
   expected pc in the new quarantined-cell test) — a defect in the
   test, not the layer, recorded rather than silently corrected.

# 4. What Gate 2 changed, worth recording here

Two of the reviews' own findings were checked rather than adopted:
pass 1's proposed timing invariant charges a memory destination as a
read and reports 168 false violations, so it was corrected before
adoption; pass 2's constant count (62, not the 60 this release's own
first evidence issue claimed) was confirmed and the evidence corrected.

The single most consequential fix is that the ADR's first issue
contradicted itself on whether the layer commits register side effects
or hands them back pending — two designs that produce two different
CPUs, and only one of which preserves R0360's frozen assertions.

# 5. Disclosed and registered, not resolved

- `MOVE.L (d16,PC),(xxx).L` stays under its ADR-0014 quarantine: that
  row publishes UNAVAILABLE, no value is adopted, the open
  transcription check stays open.
- The ADDX/ABCD family's opposite side-effect convention is registered
  as §24.3 debt; R0361 does not touch it.
- The dispatch model still cannot distinguish "illegal on hardware"
  from "not yet implemented"; R0361 makes MOVE the first family where
  every remaining no-row encoding is genuinely illegal.
