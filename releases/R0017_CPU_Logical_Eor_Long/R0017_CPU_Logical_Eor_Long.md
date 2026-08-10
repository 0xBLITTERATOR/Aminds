# Release R0017
## CPU Logical: EOR.L Dn,Dn

**Release ID:** R0017
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0017 decodes and executes EOR.L Dn,Dn — the mnemonic R0016
deliberately deferred after Gate-0 research found it has no forward
form and reverses the source/destination register roles relative to
every other two-operand instruction (MOVE/ADD/SUB/CMP/AND/OR). R0016's
own Release Document named this as the strongly-indicated next step.

EOR.L Dn,Dn is implemented alone, not bundled with EOR.B/W - the same
solo-first pattern ADD.L/SUB.L/CMP.L each followed for introducing
their own new mechanism, deferring the size-form "second wave."

It continues the Roadmap's CPU Architecture milestone's Logical
family, building on R0016's AND.L/OR.L.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
**No new ADR is introduced** — the 12th consecutive Release reaching
this determination, the most novel-feeling one in that streak since
EOR inverts a register-role convention every prior two-operand handler
followed. Reading `Dn`/`<ea>` fields in a different role order is a
per-instruction data-flow detail, not a change to any existing
architectural boundary (ADR-0005, ADR-0006, or state ownership - all
re-verified unaffected). See `docs/README.md`.

**A correction to R0016's own framing, made precisely rather than
executed blindly**: R0016 anticipated this Release would need to
update `test_cpu_cmp.c`'s regression test at opcode `0xB100`.
Re-examined now that scope is precise: `0xB100` is opmode `100`
(byte) - EOR.B's own future territory, not EOR.L's (opmode `110`,
this Release's actual scope). **This Release does NOT touch
`test_cpu_cmp.c`** - confirmed via `git diff`, not assumed. The
correction remains real but belongs to a future EOR.B Release. See
`docs/README.md`.

`tests/machine/test_cpu_eor.c` is a **new file** (new mnemonic), with
the register-role-reversal risk given the two most prominent tests in
the file - placed first, designed to fail if the roles were
implemented backwards.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly XORs
one data register into another, **with the destination and source
register fields reversed from every prior two-operand instruction** -
computing N/Z from the result, unconditionally clearing V/C, leaving
X untouched - while correctly excluding CMPA.L and CMPM.L.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_DN_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_dn` — one new private handler, with `reg_src`/
  `reg_dst` deliberately named and commented to make the role
  reversal unmissable
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_eor.c`, a
  new file with 39 checks, led by two tests specifically targeting the
  role-reversal risk

### Excluded

- EOR.B/W — a natural "second wave" for a future Release (which will
  also need to correct `test_cpu_cmp.c`'s `0xB100` regression - see
  Section 2)
- ANDI/ORI/EORI (immediate forms)
- CMPM (a distinct mnemonic, correctly excluded but not implemented)
- Any memory-addressing-mode form of EOR — Dn-direct only, both sides
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0016 (frozen) — the dispatch table (ADR-0007), the fixed-CCR-shape
pattern (AND.L/OR.L), and the Gate-0 research (ground-truth decode
table, direct EOR-page fetch) that surfaced EOR's own asymmetry,
reused directly without re-derivation.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0016's frozen state and its own Gate-0 research as the concrete
  constraint this Release builds on - no new web search needed
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- One new table entry correctly decoding EOR.L Dn,Dn, including the
  reversed register roles, the fixed V/C-clear CCR computation, and
  the CMPA.L/CMPM.L exclusions
- `tests/machine/test_cpu_eor.c`: new file, 39 checks (819 total
  across all fifteen suites)
- All fourteen prior test files (including `test_cpu_cmp.c`,
  confirmed not merely assumed) requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- A precise correction of R0016's own framing about which future
  Release needs to fix `test_cpu_cmp.c`'s `0xB100` regression

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_dn, 1 table row)

tests/machine/
    test_cpu_eor.c   (new file, 39 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all fourteen pre-R0017 test files
(including `test_cpu_cmp.c`) are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0017 is considered complete when:

- `aminds_machine` and all fifteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (39 checks) passes;
- all fourteen prior test suites continue to pass unchanged, including
  `test_cpu_cmp.c`'s own `0xB100` regression (still correctly
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - this Release does not implement
  EOR.B);
- `git diff --stat` on all fourteen pre-R0017 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- `test_eor_writes_to_ea_register_not_dn_register` and
  `test_eor_field_order_is_not_accidentally_symmetric` are manually
  traced by hand during Gate 4, confirming they would fail (not
  silently pass) if `reg_src`/`reg_dst` were swapped in the handler.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0016's checks, `test_cpu_eor`'s 39-check suite, and
the static allocation check — all passing (819 total). Given
`EOR D1,D5` (`Dn=D1` source, `<ea>=D5` destination) with
`D1 = 0x0000FFFF` and `D5 = 0x12345678`, `D5` becomes `0x1234A987` and
`D1` remains `0x0000FFFF` unchanged — the first time Aminds
demonstrates that the "destination" field of a two-operand instruction
is not always bits 11-9.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_eor` (see Section 9)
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

As R0001-R0016: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

EOR.B/W (deferred, including the `test_cpu_cmp.c` correction). ANDI/
ORI/EORI. CMPM. No memory-addressing forms of EOR. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With EOR.L complete, the Logical
family (AND/OR/EOR) is at parity with ADD/SUB/CMP's own R0010-R0012
state (all three mnemonics at `.L` only). Candidates: EOR.B/W (this
Release's own "second wave," which will also correct
`test_cpu_cmp.c`'s `0xB100` regression); AND.B/W and OR.B/W (R0016's
own deferred byte/word forms); or the deferred Raspberry Pi 4 Platform
Bring-Up once the ordered hardware arrives. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0016:

```
releases/
└── R0017_CPU_Logical_Eor_Long/
    ├── R0017_CPU_Logical_Eor_Long.md   (this document)
    ├── specs/
    │   ├── logical_eor_semantics.md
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
