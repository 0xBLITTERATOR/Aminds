# Release R0008
## CPU Register-To-Register Move

**Release ID:** R0008
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0008 decodes and executes MOVE.L Dn,Dn — this project's first
two-operand instruction. Every instruction implemented so far (NOP,
MOVEQ, CLR.L, NOT.L, SWAP, EXT.W, EXT.L) has exactly one register
operand, either transformed in place or written from an
opcode-embedded immediate. MOVE.L Dn,Dn reads a value from one
register and writes it, unmodified, to a *different* register,
extracting two independent 3-bit register fields from a single opcode
for the first time.

It continues the Roadmap's CPU Architecture milestone, building on
R0007's EXT.W/EXT.L.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more row, one
more handler, mechanically the same "N+1th row" the table already
supports. "Two register fields instead of one" is a data-flow detail
inside one handler body — the same category as MOVEQ's immediate
extraction or EXT.W's flag-width subtlety, both resolved in specs, not
ADRs — not a boundary change per Manifest Sec 7.5. **No new ADR is
introduced by this Release.** Unlike R0007, there was no prior
speculation to reverse here; this determination was reasoned fresh and
confirmed with the project owner. See `docs/README.md`.

`.L`-only scope (both operands Dn-direct, long size) is confirmed, not
reopened by R0007's now-available partial-register-write idiom
(`handle_ext_w`'s masked store). `ext_semantics.md` is explicit that
idiom is not a reusable mechanism; MOVE.B/W Dn,Dn would need
partial-width handling on *two* registers at once (discard the
source's stale upper bits without leaking them into the copied value
or N/Z, while preserving the destination's stale upper bits) — a
genuinely new interaction shape, not a copy of EXT.W's single-register
case. Deferred as a well-motivated second wave, same pattern as
CLR/NOT/SWAP → EXT.W/EXT.L.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that correctly
copies a source register's value to a destination register — including
the two-register isolation property (source unchanged, only the
destination and CCR change) and the real MOVEA-adjacency hazard
(destination mode 001 must not be misdecoded as this Release's
Dn,Dn-only MOVE.L).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_DN_MASK`/`MATCH` — public constants
  documenting the encoding
- `handle_move_l_dn_dn` — one new private handler, reusing
  `set_nz_flags`
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `test_cpu_move.c` (29 checks)

### Excluded

- MOVE.B/MOVE.W Dn,Dn — deferred; would require two-sided
  partial-register handling, a distinct new complication from this
  Release's one new concept (two-operand decode)
- Any memory-addressing-mode form of MOVE (source or destination) —
  Dn-direct only on both sides
- MOVEA (destination mode 001) — a different mnemonic with opposite
  CCR behavior (no flags affected); correctly excluded by the mask,
  verified by a dedicated regression test
- `AM_CPU_SR_X` — no instruction in this Release touches it (6th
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

R0007 (frozen) — the dispatch table (ADR-0007), CCR masks, and
`set_nz_flags` helper this Release reuses without modification to the
mechanism itself.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0007's frozen state (dispatch table, EXT.W/EXT.L) as the concrete
  constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for MOVE's opcode
  encoding and documented effects — cross-checked this session against
  multiple independent references; one initial low-confidence web
  search result was explicitly discarded in favor of two agreeing
  direct-source fetches

---

# 7. Outputs

- One new table entry decoding MOVE.L Dn,Dn correctly, including
  two-register isolation and the MOVEA-adjacency exclusion
- A passing host-side test suite (`test_cpu_move.c`, 29 checks)
- All six prior test files (`test_cpu_instruction_cycle.c`,
  `test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
  `test_cpu_swap.c`, `test_cpu_ext.c`) requiring **zero source
  edits**, all still passing — full regression discipline restored
  (no adjacency conflict this time, unlike R0007's necessary
  `test_cpu_swap.c` update)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (new)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all six prior test files are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0008 is considered complete when:

- `aminds_machine` and all nine test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` passes;
- all seven prior test suites continue to pass unchanged;
- `git diff --stat` on all six prior test files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0007's checks, the new CPU Register-To-Register Move
test suite (29 individual `[PASS]`/`[FAIL]` lines, 274 total across
all ten suites), and the static allocation check — all passing. Given
`D0 = 0x12345678`, `MOVE.L D0,D1` deterministically sets `D1` to the
same value while leaving `D0` untouched — the first time Aminds moves
a value between two registers rather than transforming one register in
place.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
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

As R0001-R0007: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No MOVE.B/W Dn,Dn. No memory-addressing forms. No MOVEA. No
`AM_CPU_SR_X`. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Candidates include: MOVE.B/W Dn,Dn
(the deferred second wave); further CPU Architecture work (arithmetic,
branches, memory-addressing modes); or the deferred Raspberry Pi 4
Platform Bring-Up once the ordered hardware arrives. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0007:

```
releases/
└── R0008_CPU_Register_To_Register_Move/
    ├── R0008_CPU_Register_To_Register_Move.md   (this document)
    ├── specs/
    │   ├── move_semantics.md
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
