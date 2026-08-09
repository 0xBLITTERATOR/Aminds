# Release R0007
## CPU Sign Extension

**Release ID:** R0007
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0007 decodes and executes EXT.W and EXT.L — one Motorola mnemonic,
two related opcodes, sign-extending a data register's low byte to a
word or its low word to a long respectively. Each is one more row in
the existing opcode dispatch table (ADR-0007), with its own
single-purpose, non-branching handler, exactly as every instruction
since R0005 has been added.

It continues the Roadmap's CPU Architecture milestone, building on
R0006's CLR.L/NOT.L/SWAP.

---

# 2. Architectural Rationale

R0006's own Release Document (Section 15) speculated that EXT would
"likely warrant its own ADR for the multi-opcode-single-instruction
decode shape." **That framing is reconsidered and reversed in this
Release, after critical evaluation, and confirmed with the project
owner.** ADR-0007 already generalized the dispatch table to support
any number of rows, including multiple rows for one mnemonic — nothing
about the table's type, the dispatch loop, or the handler signature
changes whether EXT.W and EXT.L get their own rows (as CLR/NOT/SWAP
did individually). The one genuinely non-obvious thing about EXT —
that EXT.W's N/Z computation must reflect a 16-bit word result
distinct from the 32-bit value stored in the register — is an
instruction-semantics detail, the same category as MOVEQ's
sign-extension logic or CLR's fixed-flag behavior, both documented in
specs, not ADRs. **No new ADR is introduced by this Release.** See
`docs/README.md` for the full determination.

EXT.W and EXT.L are implemented together: unlike R0006's CLR/NOT
`.B`/`.W` deferral (which would have required building a new,
general-purpose partial-register-access mechanism ahead of need),
EXT.W's partial-register write is not a reusable mechanism — it is one
fixed, instruction-mandated 16-bit mask that is the instruction's own
defined behavior. Implementing only one of the pair would arbitrarily
split a single real mnemonic.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
decode and execute EXT.W and EXT.L — including EXT.W's defining
correctness property (the destination register's upper 16 bits
survive completely untouched, and condition codes reflect the 16-bit
result, not the post-store 32-bit register) — and correctly reject
every identified adjacent-opcode misdecode risk.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EXT_W_MASK`/`MATCH`, `AM_CPU_OPCODE_EXT_L_MASK`/`MATCH`
  — public constants documenting each form's real encoding
- `handle_ext_w`, `handle_ext_l` — two new private handlers, each
  single-purpose and non-branching, reusing the existing
  `set_nz_flags` helper
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: `test_cpu_ext.c` (one combined file
  for both forms — see Section 9)
- A necessary, intentional update to R0006's `test_cpu_swap.c` (see
  Section 9, "Deviation from standard zero-diff regression discipline")

### Excluded

- EXTB.L (byte→long): MC68020+ only, architecturally absent from the
  MC68000 this project targets — not a deferral
- Any memory-addressing-mode form (EXT is architecturally Dn-only on
  real hardware — this is not a scope restriction, it is the complete
  instruction)
- `AM_CPU_SR_X` — no instruction in this Release touches it (5th
  consecutive deferral)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0006 (frozen) — the dispatch table (ADR-0007), CCR masks, and
`set_nz_flags` helper this Release reuses without modification to the
mechanism itself.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0006's frozen state (dispatch table, CLR.L/NOT.L/SWAP) as the
  concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for EXT's opcode
  encodings and documented effects — CCR effects and execution time
  cross-checked via web search against the same references used for
  CLR/NOT/SWAP; exact opcode bit encodings carry the same
  high-confidence-but-not-single-source-re-fetched posture already
  disclosed for CLR/NOT/SWAP

---

# 7. Outputs

- Two new table entries decoding EXT.W and EXT.L correctly, including
  EXT.W's partial-register-write and narrower-flag-computation
  correctness properties
- A passing host-side test suite (`test_cpu_ext.c`, 44 checks)
- `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`
  and `test_cpu_not.c` requiring **zero source edits**, all four still
  passing — regression proof this Release doesn't disturb unrelated
  instructions
- `test_cpu_swap.c` **intentionally updated** (not zero-diff — see
  Section 9): its `test_swap_does_not_misdecode_ext_opcodes` asserted
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` for EXT's opcodes, which was true
  in R0006 and is no longer true now that EXT is genuinely decoded;
  the test now verifies SWAP's mask still doesn't over-match EXT's
  opcodes by checking the executed effect is EXT's, not SWAP's
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EXT_W/EXT_L opcode constants)

src/machine/
    am_cpu.c      (add handle_ext_w, handle_ext_l, 2 table rows)

tests/machine/
    test_cpu_ext.c    (new)
    test_cpu_swap.c   (intentionally modified, see Section 9)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `test_cpu_instruction_cycle.c`,
`test_cpu_moveq.c`, `test_cpu_clr.c` and `test_cpu_not.c` are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0007 is considered complete when:

- `aminds_machine` and all eight test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_ext` passes;
- `test_machine_skeleton`, `test_cpu_reset`, `test_cpu_instruction_cycle`,
  `test_cpu_moveq`, `test_cpu_clr`, `test_cpu_not` and `test_cpu_swap`
  continue to pass (unmodified for the first six; `test_cpu_swap`
  passes with its intentional update);
- `git diff --stat` on `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`,
  `test_cpu_clr.c` and `test_cpu_not.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty.

### Deviation from standard zero-diff regression discipline

Every Release since R0004 has verified prior test files via a
zero-`git diff` regression check, proving unrelated instructions'
behavior wasn't disturbed. **`test_cpu_swap.c` is a deliberate,
narrow exception**, not a relaxation of that discipline: R0006's
`test_swap_does_not_misdecode_ext_opcodes` encoded a
time-bound assumption — "EXT's opcodes are currently unimplemented" —
as part of proving SWAP's mask correctness at the time. Implementing
EXT for real (this Release's entire purpose) necessarily makes that
specific assumption false; the test is updated to prove the same
underlying property (SWAP's mask does not over-match EXT's opcodes)
against the new reality, by checking the *executed effect* is EXT's,
not SWAP's, rather than expecting rejection. This was not planned in
R0007's Gate 0 design and was discovered only when `test_cpu_swap.c`
started failing during Gate 4 validation — recorded here for
traceability (Manifest Sec 30.8) rather than silently folded into "no
regressions."

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0006's checks, the new CPU Sign Extension test suite
(44 individual `[PASS]`/`[FAIL]` lines), and the static allocation
check — all passing (245 total across all nine suites). Given a
register seeded with `0x12345678`, EXT.W deterministically produces
`0x12340078` (only the low word changes) and EXT.L produces
`0x00005678` (the full register, sign-extended from the low word) —
the first time Aminds correctly distinguishes "what changes" from
"what the flags reflect" within a single instruction.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_ext` (see Section 9)
  and the full regression suite (with `test_cpu_swap`'s intentional
  update), plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0006: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No EXTB.L. No memory-addressing forms. No `AM_CPU_SR_X`. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Further CPU Architecture work
(additional instructions — arithmetic, branches, memory-addressing
modes) or the deferred Raspberry Pi 4 Platform Bring-Up (once the
ordered hardware arrives) are both candidates; the choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0006:

```
releases/
└── R0007_CPU_Sign_Extension/
    ├── R0007_CPU_Sign_Extension.md   (this document)
    ├── specs/
    │   ├── ext_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
