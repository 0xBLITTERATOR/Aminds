# Release R0057
## CPU Move: Immediate

**Release ID:** R0057
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0057 decodes and executes `MOVE.L #imm,Dn` — the project's TENTH and
FINAL MOVE addressing-mode mechanism, Immediate addressing (MC68000
mode 111, register-field sub-selector 100). Unlike every prior
addressing mode, there is no effective address to compute at all: the
extension words themselves ARE the operand's own value, verified via
Musashi's own `OPER_I_32()`/`m68ki_read_imm_32()`, which never calls
any `m68ki_get_ea_*` function.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing the same `0xF1FF` MASK shape every mode-111 sub-form has used
since R0045. `AM_CPU_OPCODE_MOVE_L_IMM_DN_MATCH = 0x203C`, by direct
extrapolation of the one-per-step sequence already confirmed at every
prior sub-selector (R0045's `0x2038`, R0049's `0x2039`, R0053's
`0x203A`, R0055's `0x203B`).

**No new ADR is introduced** — the 52nd consecutive Release reaching
this determination, despite the genuinely new single-fallible-
operation handler shape. Full reasoning in `docs/README.md`.

`am_memory_read32` (R0004) is reused unchanged — a single call at
`cpu->pc + 2` reads the full 32-bit immediate value directly. No
`read_address_register` call at all — this is the first MOVE handler
with no register operand of ANY role, not even an index.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0056+R0057 joint ownership), with 22 new tests
including the project's largest and final non-collision proof (against
all nine already-real mode-010-through-111 sibling rows).

One test-authoring bug was caught and fixed during Gate 4 (not a
production bug): a misdecode-regression test against R0055's own
sibling opcode initially used a zero index/displacement, causing a
self-overlap between the effective-address read and the extension-word
read — see `specs/validation_strategy.md` for detail.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size) that
reads a 32-bit immediate value directly from the two extension words
following the opcode, stores it into a destination Dn — correctly
advancing `pc` by 6 and leaving `cpu` completely unmodified on the
single possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK`/`MATCH` — public constants,
  reusing the established `0xF1FF` mode-111 MASK shape
- `handle_move_l_imm_dn` — one new private handler, reusing
  `am_memory_read32` unchanged, with only ONE fallible Memory
  operation
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 22 new tests / 43 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.L Dn,#imm` — **permanently out of scope**, and not even
  semantically well-formed (an immediate value has no address to
  write back to at all)
- `MOVE.B/W #imm,Dn` (byte/word waves) — deferred to R0058, the LAST
  Release needed to close MOVE's own entire addressing-mode surface
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read32`. R0025/R0029/R0033/R0037/R0041
(frozen) — five of the nine sibling rows checked in this Release's
own non-collision proof. R0045/R0049/R0053/R0055 (frozen) — the four
already-real mode-111 sub-forms, the remaining four sibling rows, and
the `0xF1FF` MASK shape / low-3-bit substitution pattern reused
unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 32 d ." catch-all row's own legend (uppercase `I` = immediate)
- Musashi's own CPU core source (`m68kcpu.h`) — `OPER_I_32()`,
  `m68ki_read_imm_32()`, and `m68ki_read_imm_8()`, fetched directly to
  resolve the "no effective address" and "byte immediate width" facts

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L #imm,Dn`, including
  correct `pc+=6` advancement and a nine-sibling non-collision proof —
  the project's largest and final
- `tests/machine/test_cpu_move.c` extended with 22 new tests / 43 new
  checks (2130 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- MOVE's own addressing-mode coverage now complete at `.L` size for
  ALL TEN mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_imm_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_imm_opcode() helper,
                        22 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0057 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0057 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (2130 checks, including R0008's
  through R0056's own 2087 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0057 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the single fallible operation (the immediate read itself) is
  confirmed to leave `cpu` completely unmodified on failure, with no
  separate effective-address-read failure category, since none
  applies;
- full isolation is confirmed across all seven A registers, since this
  addressing mode has no register operand of any role;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, R0037's own already-frozen `MOVE.L (d16,An),Dn`,
  R0041's own already-frozen `MOVE.L (d8,An,Xn),Dn`, R0045's own
  already-frozen `MOVE.L (xxx).W,Dn`, R0049's own already-frozen
  `MOVE.L (xxx).L,Dn`, R0053's own already-frozen
  `MOVE.L (d16,PC),Dn`, and R0055's own already-frozen
  `MOVE.L (d8,PC,Xn),Dn` are ALL NINE confirmed to still decode to
  their own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0056's checks, `test_cpu_move`'s extended 2130-check
suite, and the static allocation check — all passing. Given
`MOVE.L #$12345678,D1` at `pc=0x10`, `D1` becomes `0x12345678` and
`pc` advances by exactly 6.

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

As R0001-R0056: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,#imm — permanently out of scope, and not even semantically
well-formed (real MC68000 hardware has no address to write an
immediate value back to). MOVE.B/W #imm,Dn (byte/word waves). JMP,
JSR. Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`MOVE.B/W #imm,Dn` (Immediate's own byte/word wave, R0058) — the LAST
Release needed to close MOVE's own entire addressing-mode surface,
since a byte-sized immediate has its own genuinely new fact (Musashi's
own `m68ki_read_imm_8` reads a full 16-bit word and masks to the low
byte, unlike every other byte-sized handler's own direct 8-bit read).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0056:

```
releases/
└── R0057_CPU_Move_Immediate/
    ├── R0057_CPU_Move_Immediate.md   (this document)
    ├── specs/
    │   ├── move_imm_dn_semantics.md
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
