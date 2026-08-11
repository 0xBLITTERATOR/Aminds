# Release R0025
## CPU Move: Address Register Indirect

**Release ID:** R0025
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0025 decodes and executes `MOVE.L (An),Dn` — the CPU Architecture
milestone's **first memory-addressing-mode instruction**. Every
instruction decoded before this Release (R0004-R0024, fifty-eight
mnemonics) operated purely on registers and, for the Program Control
family, on PC-relative branch targets and the stack. This Release is
the first time an instruction's own operand VALUE comes from an
arbitrary Memory address computed from a register, rather than
directly from a register or a fixed vector location.

It opens the Roadmap's CPU Architecture milestone's memory-addressing-
mode work, the prerequisite for JMP/JSR and every non-Dn,Dn form of
the instruction set still to come.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) exactly - only the source mode field now varies (`010`,
Address Register Indirect, instead of `000`, Data Register Direct).
`MASK = 0xF1F8`, the same shape used throughout the project for
"two register fields wildcarded, everything else fixed" instructions -
re-derived precisely for this field layout, not assumed from the
similar-looking prior masks. **No new ADR is introduced** — the 20th
consecutive Release reaching this determination.

**A new correctness-critical fact, examined explicitly**: `cpu->a[]`
holds only seven entries (A0-A6) - A7 is not a physical array slot,
it is resolved via `am_cpu_get_a7`/`am_cpu_set_a7` (R0022). This is
the first instruction whose own source register field (bits 2-0) can
select A7 for indirect addressing, and a naive `cpu->a[reg]` read
would be an out-of-bounds array access when `reg == 7` - undefined
behavior, not merely a logic error. A new private helper,
`read_address_register`, resolves this correctly and is designed to
be reused by every future addressing-mode instruction using an An
register field (postincrement, predecrement, displacement, indexed),
not re-derived each time.

**Effective-address resolution is confirmed, not assumed, to fit
ADR-0005's existing boundary.** The Memory read this Release performs
is CPU calling Memory's own public accessor (`am_memory_read32`)
directly - the identical pattern R0020's BRA and R0022's BSR/RTS
already established for handler-initiated Memory access. No new
architectural boundary is crossed; this Release's own novelty is
entirely in instruction semantics (a new addressing mode) and a new
correctness-critical helper (A7 resolution for register-indexed
address computation), neither of which changes CPU's own relationship
to Memory or to the dispatch table.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 joint ownership, the same mnemonic), with dedicated
coverage for the A7-aliasing risk in both user and supervisor mode -
the single fact most likely to be silently wrong if implemented
carelessly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that resolves an
address register's own current value (correctly handling A7), fetches
a 32-bit value from Memory at that address, and stores it into a
destination Dn — otherwise reusing MOVE.L Dn,Dn's own N/Z/V/C shape
exactly, with the address register itself left completely unmodified.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_AI_DN_MASK`/`MATCH` — public constants
- `read_address_register` — one new private shared helper (A7-aware
  address register read)
- `handle_move_l_ai_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 29 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dedicated user-mode/supervisor-mode A7 coverage

### Excluded

- MOVE.B/W (An),Dn (this mnemonic's own byte/word "second wave" -
  deferred, following the established `.L`-first pattern)
- MOVE.L Dn,(An) (the reverse direction - destination via Memory
  write, a distinct new mechanism of its own, deferred)
- MOVE.L An,Dn (Address Register DIRECT as source, mode `001` -
  a different, still-unimplemented addressing mode, explicitly
  excluded by this Release's own mask and proven by a dedicated
  regression test)
- Postincrement, predecrement, displacement, indexed, absolute, and
  PC-relative addressing modes - all deferred to their own future
  Releases, each reusing `read_address_register` where applicable
- JMP, JSR (need a general effective-address mechanism this Release
  only begins)
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — MOVE's own dest-reg/dest-mode/src-mode/src-reg field
layout and N/Z/V/C shape, reused directly. R0022 (frozen) —
`am_cpu_get_a7`, reused by the new `read_address_register` helper.
R0003 (frozen) — `am_memory_read32`, reused for the actual fetch.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Ground-truth-verified via the Musashi 68000 core's own opcode table
  (`move 8 ai d 0001...010000...`) and independently cross-checked
  against a well-known concrete opcode (`MOVE.L #imm,D0 = 0x203C`,
  decoding correctly under the same field layout), plus direct
  confirmation from this project's own already-frozen R0008 code and
  documentation (`am_cpu.h`'s own MOVE.L Dn,Dn comment already states
  the exact field layout this Release reuses)

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (An),Dn`, including
  the A7-aliasing address read, the Memory fetch, and the AN-direct
  (mode `001`) exclusion
- `tests/machine/test_cpu_move.c` extended with 29 new checks (125
  total in this suite, 1267 total across all twenty suites)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- A new, reusable `read_address_register` helper, ready for every
  future addressing-mode instruction that needs an An register's own
  value

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add read_address_register, handle_move_l_ai_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_ai_opcode() helper, 16 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all eighteen other pre-R0025 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0025 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (125 checks, including R0008's and
  R0009's own 96 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0025 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- `read_address_register`'s own A7 special case is verified in BOTH
  user mode (`usp`) and supervisor mode (`ssp`) - not assumed to
  generalize from testing only one;
- a failed Memory read is confirmed to leave `cpu` completely
  unmodified (full `memcmp`), and the address register itself is
  confirmed unmodified on a successful read (plain indirect
  addressing has no side effect, unlike postincrement/predecrement's
  own future forms).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0024's checks, `test_cpu_move`'s extended 125-check
suite, and the static allocation check — all passing (1267 total).
Given `MOVE.L (A0),D1` with `A0 = 0x00000100` and the 32-bit value
`0x12345678` stored at address `0x100`, `D1` becomes `0x12345678` and
`A0` remains `0x00000100`, unchanged.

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

As R0001-R0024: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (An),Dn. MOVE.L Dn,(An) (the reverse, memory-write
direction). MOVE.L An,Dn (Address Register Direct as source).
Postincrement, predecrement, displacement, indexed, absolute, and
PC-relative addressing modes. JMP, JSR. Any other memory-addressing-
mode form of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L Dn,(An)`
(the reverse direction, isolating the memory-WRITE side of this same
addressing mode); `MOVE.B/W (An),Dn` (this mnemonic's own byte/word
second wave); or continuing to build out the remaining addressing
modes (postincrement/predecrement, particularly useful since they are
prerequisites for many common code patterns). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0024:

```
releases/
└── R0025_CPU_Move_Address_Register_Indirect/
    ├── R0025_CPU_Move_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── move_ai_semantics.md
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
