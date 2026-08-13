# Release R0081
## CPU Add: PC-Relative Displacement

**Release ID:** R0081
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0081 decodes and executes `ADD.L (d16,PC),Dn` — the EIGHTH ADD
addressing-mode mechanism, Program Counter Indirect with Displacement,
MC68000 mode 111 with register-field sub-selector `010`. Mirrors
MOVE's own R0053 establishment pattern. Establishes the mechanism
first (and, per real MC68000 hardware, ONLY — this mechanism has no
write direction) at `.L` size, read direction.

The effective address is `(cpu->pc + 2) + sign-extend(16-bit
displacement)` — reusing R0069's own Displacement arithmetic idiom
with the program counter itself substituted for an address register.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
`MATCH = 0xD0BA`, derived by continuing the sub-mode-increments-by-1
arithmetic already confirmed at both the MOVE (`0x2038`→`0x2039`→
`0x203A`) and ADD (`0xD0B8`→`0xD0B9`) mnemonic boundaries, cross-
checked against the cached Musashi opcode-table source's own
`add 32 er .` catch-all row (lowercase `d` confirms PC-relative
displacement as a legal source class).

**No new ADR is introduced** — the 80th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The PC-relative base — the address OF THE EXTENSION WORD ITSELF
(`cpu->pc + 2`) — is reused directly from MOVE's own R0053 finding,
itself verified there against Musashi's own `m68ki_get_ea_pcdi` C
implementation. No fresh Musashi inspection was needed for this
specific fact, since it is a property of PC-relative addressing in
general, not of any one mnemonic.

Also confirmed during Gate 0, and documented explicitly rather than
silently deferred: this mechanism has NO write direction on real
MC68000 hardware, reusing MOVE's own R0053 finding — Musashi's own
opcode table contains no `add ... pcdi d`-shaped destination row
anywhere. Every ADD addressing-mode mechanism so far (R0059-R0080)
eventually received a write-direction mirror Release; this is the
FIRST ADD mechanism to permanently break that pattern.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0081 joint ownership), with 20 new tests, including this
project's own ADD-side first eight-sibling non-collision proof.

One test-authoring bug was caught and fixed during Gate 4 (see Section
9's own note).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
displacement extension word, computes the effective address as
`(pc+2) + sign-extend(displacement)`, fetches a long value from that
address, adds it to a destination Dn — correctly advancing `pc` by 4
and leaving `cpu` completely unmodified on either of the two possible
read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_add_l_pcdi_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged (no new helper, no new Memory
  primitive, no `read_address_register` call)
- One new table row in `k_opcode_table` (now one hundred and
  seventy-one entries)
- Host-Side Automated Validation: 20 new tests / 36 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked), including
  a dedicated test proving the base is exactly `pc+2`, and an
  eight-sibling non-collision proof

### Excluded

- `ADD.L Dn,(d16,PC)` — **permanently out of scope**: real MC68000
  hardware does not permit PC-relative addressing as a destination
  `<ea>` for any instruction (confirmed via Musashi's own opcode
  table, checked for the absence of any such row)
- `ADD.B/W (d16,PC),Dn` (the byte/word read waves)
- `ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism)
- Immediate addressing (mode 111/100)
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long)
- SUB/CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE instruction family's own addressing-mode
  support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0010 (frozen) — the ADD.L CCR formula. R0053 (frozen, MOVE) — the
PC-relative base formula (`pc+2`) and the "no write direction exists"
finding, both reused directly. R0059/R0063/R0066/R0069/R0072/R0075/
R0078 (frozen) — the seven sibling rows this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Program Counter
  Indirect with Displacement addressing mode
- The cached Musashi opcode-table source (`m68k_in.c`) — the legend
  defining `d` as PC-relative displacement, and the absence of any
  `pcdi`-destination ADD row

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (d16,PC),Dn`,
  including correct `pc+2`-relative address computation, correct
  `pc+=4` advancement, and an eight-sibling non-collision proof
- `tests/machine/test_cpu_add.c` extended with 20 new tests / 36 new
  checks (1857 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Explicit documentation that this mechanism has no write direction,
  by real hardware construction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_pcdi_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_pcdi_opcode() helper, 20 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0081 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1857 checks, including R0010's/
  R0013's/R0059's-R0080's own 1821 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0081 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the PC-relative base is confirmed to be EXACTLY `pc+2`**, not
  `pc` and not `pc+4`, via a dedicated test;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- no register operand at all is confirmed — every A register,
  including A7 (usp/ssp), is left completely untouched;
- a full four-quadrant V/C boundary matrix is confirmed;
- R0059's own already-frozen `ADD.L (An),Dn`, R0069's own already-
  frozen `ADD.L (d16,An),Dn`, R0075's own already-frozen `ADD.L
  (xxx).W,Dn`, R0078's own already-frozen `ADD.L (xxx).L,Dn`, `ADD.L
  Dn,Dn` (R0010), and ADDA.L's own opmode-111 shape are ALL confirmed
  to still decode to their own real effects, unaffected by this
  Release's own new row.

**Errors and fixes (Gate 4):** one failing check was caught on the
first `verify` run — `test_add_l_pcdi_dn_adds_negative_displacement`
wrote its own opcode word at address `0x10` but set `cpu.pc =
0x00000210`, so the CPU never actually found the opcode at the address
it was told to execute from. Fixed by moving the opcode word (and its
own extension word) to `0x210`/`0x212`, matching `cpu.pc`. WORTH
REMEMBERING: whenever a test uses a non-default `cpu.pc` (needed here
to keep the negative-displacement target address within Memory's own
1024-byte range), the opcode word's own placement address must be
updated to match, not left at the file's usual `0x10` convention.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0080's checks, `test_cpu_add`'s extended 1857-check
suite, and the static allocation check — all passing. Given
`ADD.L (16,PC),D1` at `pc=0x10` with `D1` holding `10` and the long
value `20` stored at address `0x22` (`pc+2+16`), `D1` becomes `30` and
`pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_add` (see Section 9)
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

As R0001-R0080: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(d16,PC)` — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). `ADD.B/W
(d16,PC),Dn` (byte/word waves). `ADD.L (d8,PC,Xn),Dn` (PC-relative
Indexed). Immediate addressing. Every other addressing mode for ADD.
SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `ADD.B/W
(d16,PC),Dn` (the byte/word read wave, mirroring R0061's own pattern);
`ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism,
reusing R0072's own Indexed arithmetic with `pc+2` substituted for
`An`); or beginning Immediate addressing (mode 111/100, likely the
simplest remaining addressing-mode Release, since the source bytes ARE
the extension word(s) themselves — no address computation or Memory
read for the source side at all). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0080:

```
releases/
└── R0081_CPU_Add_PC_Relative_Displacement/
    ├── R0081_CPU_Add_PC_Relative_Displacement.md   (this document)
    ├── specs/
    │   ├── add_pcdi_dn_semantics.md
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
