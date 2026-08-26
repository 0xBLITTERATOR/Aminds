# ADR-0021 — An undecoded opcode raises Illegal Instruction

- **Status:** **Proposed** (2026-08-26). Awaiting Gate 2 and
  Francesco's ratification.
- **Date:** 2026-08-26
- **Release:** R0402
- **Amends:** the scoping decision recorded in R0279 §2 (a frozen
  release document, not itself edited — §36.2); **ADR-0009**'s Decision
  and Consequences; **ADR-0018**'s Decisions 1 and 5. *(Extended at
  Gate 2, condition 8: ADR-0009 states the new row is reachable "not
  via the fallback path at all" and that the legal-but-undecoded
  contract is "completely unchanged"; ADR-0018 Decision 1 says
  uncovered opcodes "reach NOT_IMPLEMENTED" and Decision 5 describes
  the restore-hole failure shape in those terms. All three are
  falsified by this decision, and are annotated reciprocally.)*
- **Supersedes:** nothing.

## Context

`am_cpu_execute_instruction` ends:

```c
row = g_dispatch_index[opcode];
if (row == 0u) {
    return AM_ERROR_OPCODE_NOT_IMPLEMENTED; /* cpu untouched, pc not advanced */
}
```

**11,512 of 65,536 opcodes take that path** — re-measured for this
release, matching the figure the prompt supplied. On real hardware every
one of them takes **vector 4, Illegal Instruction**. Here the machine
refuses to step.

### R0279 chose this, and was right to

R0279 §2, verbatim:

> `AM_ERROR_OPCODE_NOT_IMPLEMENTED` (R0004) has an explicit, already-
> documented "legal but undecoded" contract that dozens of frozen
> regression tests assert on. A naive "any unmatched opcode raises
> Illegal Instruction" scope would have silently broken that contract.
> This Release avoids that by construction.

At R0279 the model decoded a few hundred opcodes. *Undecoded*
overwhelmingly meant **not built yet**, and trapping would have hidden
real absence behind a plausible exception. That is the correct call for
that state of the model.

### What changed

**R0387 closed the last family gap.** All 127 corpus families decode,
with zero refusals across 317,500 cases. And R0387's own S-4 stated the
opposite position as normative: *"every opcode this model does not
decode today is one it is supposed to decode in the end."*

*Undecoded* no longer means *not built yet*.

### What was never done

The R0279 scoping choice was never promoted to a **tracked debt**. It
is absent from the active state file's §4 debts, from §5.2, and from
the CPU milestone's Known Architectural Gaps Registry. Manifest §24.3
requires every known limitation to carry explanation, impact and
resolution path. This one carried none — which is why it survived 123
releases without being revisited.

### Evidence that the 11,512 are illegal encodings

The one failure mode where proceeding would be **actively harmful** is
a *legal* encoding among them: trapping it would convert a decode gap
into a plausible-looking exception and hide it.

- **The corpus check is necessary and NOT sufficient, and the first
  draft wrongly called it decisive** (Gate 2, condition 9). Every
  distinct opcode the reference corpus exercises — **41,766** — is
  covered, zero uncovered. But 54,024 − 41,766 = **12,258 covered
  opcodes the corpus never exercises**, and it says nothing whatever
  about the 11,512. A sampling oracle silent on 23% of what it does
  cover cannot establish anything by silence about a disjoint set.
- **What IS decisive is the structural classification, which Gate 2
  completed.** All **11,512** carry a named rule — there is no residue.
  The largest groups: 2,256 use `<ea>` 7/5–7/7, which is no addressing
  mode; 1,952 are MOVEQ with bit 8 set; 1,098 are MOVE to a
  non-alterable destination; 976 are the unassigned `0100 rrr 1 0x`
  space; 488 are MOVE.b with an `An` destination. **Zero legal MC68000
  encodings are among them.**
- **The classifier was itself validated**, and twice corrected, by the
  corpus: it initially misjudged `0x083C` (`BTST #imm,#imm`, whose
  static form's `<ea>` set caps at `0x3B` while the dynamic form
  reaches `0x3C`) and `0x4E74` (`RTD`, 68010). It calls **0 of the
  corpus's 41,766 opcodes illegal**, which is what makes it usable as a
  lower bound.
- **Structural corroboration:** 7,512 of the 11,512 are classified by
  five explicit rules — MOVEQ's bit 8, `ea` mode 7 reg ≥ 5, MOVE's
  destination restrictions, a size field of `11`, and write-direction
  into a non-alterable `ea`. The 4,000 residue is dominated by line 4,
  the miscellaneous line, and a sample (`0008`–`000F` = `ORI.B` with an
  `An` destination) shows it is **further rules not yet encoded, not
  counterexamples**.
- **MCL68** runs to `ALL_DONE` as a real program.

## Decision

1. **An opcode with no dispatch row raises Illegal Instruction, vector
   4**, through the existing `am_cpu_raise_exception` primitive
   (ADR-0009). No new mechanism.

2. **The frame is ILLEGAL's own**: six bytes, the **faulting
   instruction's own unadvanced PC**, and the pre-exception SR — the
   group-2 shape `handle_illegal` already produces for `0x4AFC` and
   R0387 chose for Line A and Line F. SR becomes
   `(old_sr | SUPERVISOR) & ~TRACE`.

3. **The entry cost is whatever `handle_illegal` publishes**, unchanged
   and not re-derived: vector 4's Table 8-14 row, 34(4/3), which is
   **tabulated rather than a convention** — so nothing is inherited
   that would need a label (R0387 S-3 applies but has nothing to bite
   on here).

4. **`0x4AFC` keeps its own dispatch row.** First-match-wins reaches it
   before the fallback, so the row is not redundant in effect; and an
   opcode the ISA *reserves* as always-illegal having an explicit,
   documented row is **documentation, not duplication**. Line A and
   Line F likewise keep their rows and their own vectors (10, 11).

5. **`AM_ERROR_OPCODE_NOT_IMPLEMENTED` survives as a public contract,
   and the distinction it carried is LOST AT THE CALL SITE.**

   *Rewritten at Gate 2, conditions 5 and 6.* The first draft claimed
   the distinction was "preserved by a different mechanism" — a counted
   assertion on malformed dispatch rows — while this ADR's own
   Consequences section said the distinction was lost. **Both could not
   be true, and the Consequences section was the correct one.**

   The counter is dropped. It was wrong three ways: it would have added
   a third file-scope mutable object to `am_cpu.c` without the §16.3
   defence ADR-0018 Decision 8 established as the standard for the
   first two; ADR-0018 Decision 10 forbids exposing the builder's
   internals for inspection, and `test_cpu_dispatch_index.c` binds
   itself to that explicitly; and it duplicates
   `test_the_table_is_well_formed_and_disjoint`, which has asserted
   `stray_match_rows == 0` since **R0365** by independently re-deriving
   it from `k_opcode_table` — strictly better evidence than the
   builder's own count of its own skips.

   It also guarded the wrong door. **Zero malformed rows have occurred
   in four hundred releases; decode gaps have occurred repeatedly**,
   and every one of them was a well-formed row covering the wrong set,
   or a family nobody wrote a row for. The counter catches neither.

   **What actually happens to the distinction: it moves from the
   dispatcher's return value to the instruments.** Four programs derive
   "is this opcode decoded?" from the status this decision removes —
   `amcheck`, `am68k_vectors.c`, `mcl68_run.c` and
   `test_cpu_move_matrix.c`. They are not migration collateral. **They
   are where the guarantee now lives**, which is why repairing them is
   Decision 7 and in scope for this release rather than a follow-up.

6. **The four instruments are repaired in THIS release, by one shared
   mechanism.** *Added at Gate 2, conditions 1–4, and it is the
   condition the verdict turned on: the reviewer's judgement was that
   deferring them flips the answer to "not yet", because the project
   would be trading a working, loud safety mechanism for a promise.*

   The mechanism: **seed vector 4 with a recognisable sentinel address
   and detect entry by where the PC landed.** For the reference-vector
   runner and MCL68 this is decisive by construction — both execute
   only legal encodings, so **any** vector-4 entry is a decode gap. For
   `test_cpu_move_matrix.c`'s source-parse cross-check it is decisive
   less the finite set of opcodes that legitimately own a vector-4
   row, which is exactly `{0x4AFC}` and is ISA-reserved, so it is a
   constant that cannot rot.

7. **The reference scan in `test_cpu_dispatch_index.c` gains the same
   fallback**, so full-opcode-space identity between the two engines is
   preserved rather than quietly redefined.

## The four design questions, answered

**(a) Does the enum survive?** Yes — Decision 5, with the
machine-fault/model-defect distinction moved to a counted, asserted
mechanism rather than left to a status nothing produces.

**(b) What happens to the derived-sentinel tests?** R0387 S-4 requires
a test needing an undecoded opcode to **derive it from the dispatcher**.
After this change no opcode is rejected, so those derivations find
nothing — and the tests **fail**, exactly as R0387 wrote them to:
*"when this check one day FAILS because the 68000 model decodes all
65,536 opcodes, this test has outlived its subject and should be
deleted, not repaired."*

**The first draft applied that to both tests. Gate 2 showed it is right
about one and wrong about the other** (condition 7), and the wrong half
is the one that matters.

- `test_cpu_timing_exposure.c`'s
  `test_an_undecoded_opcode_leaves_the_cpu_untouched` — **delete it,
  nothing is lost.** Two of its four assertions are the premise, which
  is gone; the other two assert ADR-0014 Decision 3's invariant, and
  the sibling test twelve lines below asserts the same invariant
  through an injected memory failure, a path that survives.
- `test_machine_timed_bus.c`'s
  `test_a_failed_step_keeps_granted_time_and_is_deterministic` —
  **restructure it; deleting it would delete real coverage.** Its
  subject is **not** an undecoded opcode. It is the acceptance test for
  **ADR-0015 Decision 6**, which does not expire, and it asserts
  properties nothing else in the tree asserts — that a grant which
  happened cannot be uncharged, and that failure is deterministic on
  retry. The undecoded opcode was merely the cheapest way to reach a
  failing execution with a grant already charged. It moves to an
  **injected accessor failure**, and `memfault.h` is already included
  in that file.

**And one thing migrates rather than dies.** S-4's normative rule does
not expire; its *source* changes. "Ask the dispatcher for a rejection"
becomes "ask the table for a row-less opcode" — which
`test_cpu_dispatch_index.c` already does. **S-4's wording is amended
accordingly** (condition 11), in the active state file's copy of it as
well.

**(c) Timing publication.** The fallback is not a table row, so the
dispatcher's `publishes_timing` backstop is not consulted;
`am_cpu_raise_exception` publishes EXACT 34(4/3) directly. The
execution now returns `AM_OK` where it used to fail, so
`am_machine_step`'s remainder charging engages — and it engages on a
published EXACT cell, which is precisely what ADR-0015 Decision 5
requires. Verified by test rather than argued.

**(d) Does any oracle observe this?** **No, and that is disclosed
rather than glossed.** The reference corpus contains only legal
encodings — that is what makes it useful for everything else, and
useless here. MCL68 executes a real program and never executes an
illegal opcode deliberately. So the acceptance evidence is a
**purpose-built test written alongside the change by the same session**,
which is the weakest validation posture in this campaign. A large PASS
count does not change that, and the release document says so.

## Alternatives considered

- **(A) Leave it.** Rejected, but it is a real option and Gate 2 may
  take it (§31.8: a rejected release is preferable to an invalid frozen
  one). The cost of leaving it: the machine halts where hardware
  survives, and the migration cost grows with every release that adds
  an assertion on the old contract.
- **(B) Trap, but keep returning the old status as well** — impossible;
  a function returns one status.
- **(C) Trap only for opcodes proven illegal, keep refusing the rest.**
  Rejected: it requires a legality oracle this project does not have,
  and it would reintroduce exactly the two-sources-of-truth problem the
  dispatch index exists to remove.
- **(D) Delete `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.** Rejected — Decision
  5. It would erase a distinction the project has maintained
  deliberately, in exchange for tidiness.

## Consequences

- **A behaviour validated across 396 frozen releases changes.** Manifest
  §24.2 controlled evolution: the old contract, why it was right, what
  changed, and what is lost are all recorded above.
- **What is lost:** the ability to distinguish, at the call site, "this
  opcode is not implemented in Aminds" from "this opcode is illegal on
  a 68000". After this release the model gives one answer, which is
  what hardware gives.

  **The first draft added: *"A developer wanting the old answer reads
  the dispatch index directly, which is what `amcheck` does."* That was
  false, and Gate 2 caught it (finding F-1, BLOCKING).** `amcheck` asks
  the *dispatcher*, one opcode at a time — its own comment says so —
  and the dispatch index cannot be read anyway, because ADR-0018
  Decision 10 forbids exposing it. Left uncorrected, `amcheck` would
  have printed `65536 of 65536 decoded, 0 not decoded`: a computed,
  silently wrong number, in the release immediately after the one whose
  entire subject was numbers that go silently stale.

  **`am_cpu_execute_instruction` becomes TOTAL over the opcode space** —
  measured on the Gate 2 prototype, 0 of 65,536 opcodes return a
  non-`AM_OK` status. That is a new property of a core primitive, and
  it is what makes Decision 6 inevitable rather than incidental.
- Guest software that probes CPU capability by executing an instruction
  and catching the trap now works. Breakpoint-by-illegal-opcode works.
- **Historical Boot:** if Exec populates vectors 10 and 11 — an open
  question already registered — it very probably populates 4, and the
  present behaviour would turn a survivable trap into a halted machine.

## Registered here, deliberately not fixed here

Gate 2 surfaced four items that belong in the §24.3 register rather
than in this release (condition 10). Each carries explanation, impact
and a resolution path.

- **16 opcodes are OVER-decoded**: `44C8`–`44CF` (`MOVE An,CCR`) and
  `46C8`–`46CF` (`MOVE An,SR`). Both are illegal on the MC68000 —
  `MOVE to CCR`/`to SR` take **data** addressing modes, which exclude
  `An` — and the corpus's own family files confirm it by skipping
  exactly those blocks. Cause is documented in the header: each
  `MOVE to CCR` handler is a copy-adaptation of its `handle_movea_w_*`
  counterpart, and `MOVEA.W` legitimately takes `An`, so the
  restriction was never applied. **Impact:** 16 encodings execute where
  hardware traps — the opposite direction from this ADR, and therefore
  untouched by it. **Path:** its own release; §6.5 keeps it out of
  this one. *This also means the covered/uncovered boundary does not
  track the ISA exactly, and this ADR's evidence section must not imply
  it does.*
- **X-C8 is labelled `CONVENTION` in the register and published
  `EXACT` in code.** Adjacent, not in scope: this ADR's Decision 3
  concerns vector 4, which Table 8-14 genuinely tabulates. **Path:**
  the register's own correction.
- **The R0366 restore-hole's failure shape gets worse.** Today an
  unbuilt index means *every opcode reports `NOT_IMPLEMENTED`* — loud.
  After this change it means *every opcode raises vector 4* — a machine
  that appears to run, trapping forever. Unreachable today (guarded),
  but ADR-0018 Decision 5's registered §24.3 text needs updating when
  it is annotated.
- **The odd-SSP double fault.** `am_cpu_raise_exception` pushes to an
  odd SSP and completes; there is no double-bus-fault/halt behaviour.
  Pre-existing and unchanged, but this ADR routes 11,512 more encodings
  into that path.

## Future implications

- The exception **priority arbiter** (registered Debt 1) becomes more
  visible: an illegal instruction is now one more exception source that
  can coincide with a trace or an interrupt.
- If a legal encoding is ever found among the 11,512, it is a **decode
  gap** and its release adds a row; the fallback then correctly stops
  claiming it. Nothing about this ADR forecloses that.
