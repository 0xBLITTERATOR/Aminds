# Release R0006
## CPU Register-Direct Instructions

**Release ID:** R0006
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0006 decodes and executes three more MC68000 instructions — CLR.L,
NOT.L, SWAP — each reading and transforming a data register as its
actual operand, rather than only writing to it as MOVEQ does. All
three share MOVEQ's exact CCR shape (V/C always cleared, X unaffected)
and an identical decode/handler shape (one opcode, one 3-bit register
field as the only variable bit, a full 32-bit result), making each
"one table row + one static handler" exactly as ADR-0007's "Future
Implications" anticipated.

It continues the Roadmap's CPU Architecture milestone, building on
R0005's dispatch table and MOVEQ.

---

# 2. Architectural Rationale

R0005's own Release Document (Section 15) named this exact next step:
a "second wave" of MOVEQ-shaped, register-only, simple-flag
instructions (CLR, NOT, EXT, SWAP). This Release deliberately includes
only three of the four, after critical evaluation surfaced two real
differences in EXT: it is architecturally two related opcodes, not
one, and EXT.W's condition-code computation must reflect a 16-bit word
result distinct from the full 32-bit register value it stores (the
upper 16 bits of the register are left as stale, unrelated prior
data). Bundling EXT in would introduce two new mechanisms at once
(shared multi-row handler, CCR computation on a value distinct from
what's stored) — deferred to a future Release (tentatively R0007).

CLR and NOT are `.L`-only (long, full 32-bit register): `am_cpu_t.d[]`
is `uint32_t[8]` with no existing mechanism for reading/writing a
byte/word slice of a register while preserving the rest. Building that
now for `.B`/`.W` ahead of any instruction that needs it would repeat
the "capability ahead of need" pattern already declined for
`am_cpu_get_a7`/`set_a7` (R0005) and `AM_CPU_SR_X` (R0003-R0005) —
Manifest §4.6, applied consistently. Full reasoning in
`specs/register_only_l_only_scope.md`.

No new ADR is introduced: all three instructions are exact instances
of the shape ADR-0007 already pre-authorized. See `docs/README.md`.

---

# 3. Engineering Goal

Extend the opcode dispatch table with three handlers that correctly
decode and execute CLR.L, NOT.L and SWAP, correctly and provably leave
NOP's and MOVEQ's behavior unchanged (zero edits to both existing test
files), and correctly reject every identified adjacent/collision
opcode risk (size variants, memory-destination forms, SWAP/EXT opcode
proximity).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CLR_L_MASK`/`MATCH`, `AM_CPU_OPCODE_NOT_L_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SWAP_MASK`/`MATCH` — public constants documenting
  each instruction's real encoding
- `handle_clr_l`, `handle_not_l`, `handle_swap` — three new private
  handlers in `am_cpu.c`, reusing the existing `set_nz_flags` helper
- Three new table rows in `k_opcode_table`
- Host-Side Automated Validation: `test_cpu_clr.c`, `test_cpu_not.c`,
  `test_cpu_swap.c` (new files, one per instruction)

### Excluded

- EXT.W/EXT.L — deferred to a future Release (see Section 2)
- CLR.B/CLR.W, NOT.B/NOT.W — deferred; no partial-register-access
  mechanism exists or is built by this Release
- Any memory-addressing-mode form of CLR or NOT (both are
  architecturally more general on real hardware; this Release is
  Dn-direct only)
- CLR's real MC68000 memory-destination "phantom read" bus-cycle
  nuance — named as an explicit out-of-scope gap, inherited by a
  future memory-addressing Release
- `AM_CPU_SR_X` — no instruction in this Release touches it
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0005 (frozen) — the dispatch table (ADR-0007) and CCR masks this
Release extends without modification to the mechanism itself.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0005's frozen state (dispatch table, MOVEQ, ADR-0007) as the
  concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for CLR/NOT/SWAP's
  opcode encodings and documented effects — CCR effects cross-checked
  via web search against a published MC68000 CCR-effects reference;
  exact opcode bit encodings carry high confidence from established
  knowledge and internal cross-checks (the CLR/NOT byte-word-long
  progression), not a clean single-source live re-fetch this session —
  flagged explicitly per instruction in `specs/*_semantics.md`

---

# 7. Outputs

- Three new table entries decoding CLR.L, NOT.L and SWAP correctly
- Three passing host-side test suites demonstrating correct register
  targeting, correct CCR effects (including CLR's fixed, data-
  independent N/Z outcome vs NOT.L/SWAP's genuinely data-dependent
  ones), X and system-byte non-interference, determinism,
  repeatability, non-partial-update on rejection, and correct
  rejection of every identified adjacent-opcode misdecode risk
- `test_cpu_instruction_cycle.c` and `test_cpu_moveq.c` requiring
  **zero source edits**, both suites still passing — the regression
  proof this Release doesn't disturb NOP or MOVEQ
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CLR_L/NOT_L/SWAP opcode constants)

src/machine/
    am_cpu.c      (add handle_clr_l, handle_not_l, handle_swap, 3 table rows)

tests/machine/
    test_cpu_clr.c    (new)
    test_cpu_not.c    (new)
    test_cpu_swap.c   (new)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are explicitly NOT in this list — none of
the three instructions touch memory or introduce a new failure mode.

---

# 9. Acceptance Criteria

R0006 is considered complete when:

- `aminds_machine` and all seven test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_clr`, `test_cpu_not` and `test_cpu_swap`
  passes;
- `test_machine_skeleton`, `test_cpu_reset`, `test_cpu_instruction_cycle`
  and `test_cpu_moveq` continue to pass unchanged (no regression);
- `git diff --stat` on `test_cpu_instruction_cycle.c` and
  `test_cpu_moveq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0005's checks, three new test suites (83 individual
`[PASS]`/`[FAIL]` lines: 29 for CLR.L, 29 for NOT.L, 25 for SWAP —
203 total across all suites), and the static allocation check — all
passing. Given a memory image seeded with CLR.L D0 / NOT.L D1 / SWAP
D2 in sequence, the CPU deterministically zeroes D0, bitwise-
complements D1, and exchanges D2's two halves — the first time Aminds
executes instructions that read a register's existing value as their
operand, not just write to or ignore it.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_clr`, `test_cpu_not`,
  `test_cpu_swap` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR this Release — see
  `docs/README.md` for why ADR-0007 already covers this shape)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0005: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No EXT.W/EXT.L. No CLR.B/W, NOT.B/W. No memory-addressing forms of
CLR/NOT. No `AM_CPU_SR_X`. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. EXT.W/EXT.L (deferred here, with its
own real complexity — a shared two-row handler and CCR computation on
a value distinct from what's stored) is a well-motivated candidate,
likely warranting its own ADR for the multi-opcode-single-instruction
decode shape. The deferred Raspberry Pi 4 Platform Bring-Up remains an
alternative. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0005:

```
releases/
└── R0006_CPU_Register_Direct_Instructions/
    ├── R0006_CPU_Register_Direct_Instructions.md   (this document)
    ├── specs/
    │   ├── cpu_register_direct_addressing.md
    │   ├── clr_semantics.md
    │   ├── not_semantics.md
    │   ├── swap_semantics.md
    │   ├── register_only_l_only_scope.md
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
