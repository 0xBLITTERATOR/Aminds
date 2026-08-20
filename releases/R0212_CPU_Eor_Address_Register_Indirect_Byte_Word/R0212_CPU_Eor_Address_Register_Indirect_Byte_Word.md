# Release R0212
## CPU Eor: Address Register Indirect — Byte/Word

**Release ID:** R0212
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0212 decodes and executes `EOR.B Dn,(An)` and `EOR.W Dn,(An)` — the
byte/word wave completing EOR's own FIRST addressing-mode mechanism,
Address Register Indirect, opened at R0211's own `.L` form. Mirroring
AND's own R0146/OR's own R0179 establishment pattern for this same
byte/word wave, but — unlike AND/OR, which each needed a further pair
of Releases to also cover the WRITE direction at this mechanism — this
single Release closes Address Register Indirect for EOR ENTIRELY.
EOR has no separate write-direction Release to split against, since
its `<ea>` form is always read-modify-write (confirmed at R0211's own
Gate 0 via direct Musashi source inspection).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_AI_MATCH = 0xB110` and
`AM_CPU_OPCODE_EOR_W_DN_AI_MATCH = 0xB150`, derived from R0211's own
`EOR_L_DN_AI_MATCH = 0xB190` via the same opmode substitution every
other mnemonic's own byte/word wave used at this mechanism: byte
opmode `100` (`-0x80` from `.L`'s own `110`), word opmode `101`
(`-0x40` from `.L`'s own `110`), re-derived fresh from EOR's own actual
base value. `AM_CPU_OPCODE_EOR_B_DN_AI_MASK`/`AM_CPU_OPCODE_EOR_W_DN_AI_MASK`
are both `0xF1F8` — identical shape to R0211's own mask.

**No new ADR is introduced.**

This Release combines two already-proven idioms rather than
introducing a new one: R0211's own read-modify-write-at-`<ea>` shape
(EOR's own defining single-direction structure), and AND's/OR's own
narrow-width partial-write idiom (`am_memory_read8`/`write8` or
`read16`/`write16`, sign-extension into `set_nz_flags` at the narrow
width, upper bytes of the destination memory location untouched by
construction since only the addressed byte/word is read and written).
`handle_eor_b_dn_ai`/`handle_eor_w_dn_ai` read the narrow value at the
address held in the destination address register, XOR it with the
low-order byte/word of the source data register, and write the result
back to that same address. TWO fallible Memory operations per size
(destination read, destination write; no extension word at this
mechanism, exactly as R0211's own `.L` form). CCR reuses EOR.B/W
Dn,Dn's own R0018 formula unchanged (N/Z from the narrow result, V/C
unconditionally cleared, X never touched). A7 aliasing confirmed at
the destination role in both privilege modes (user mode exercised for
the byte direction, supervisor mode for the word direction, per this
project's own established split-testing practice).

`tests/machine/test_cpu_eor.c` is **extended in place** with 40 new
tests (20 byte + 20 word, mirroring OR's own R0180 test template with
EOR's own reversed roles substituted throughout — including OR's own
practice of splitting the A7-alias check per privilege mode across the
byte/word pair, and adding a write-failure/shared-bounds-check test at
each new size, matching R0211's own `.L`-size precedent), plus a
`does_not_misdecode_b_dn_ai_shape` check for the word direction
(checking against this Release's own new byte-direction sibling row)
and `does_not_misdecode_l_dn_ai_shape` checks for both sizes (checking
against R0211's own pre-existing row).

All 40 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read an 8-bit
or 16-bit value from the address held in a destination address
register, XOR it with the corresponding low-order bits of a source
data register, and write the result back to that same address —
correctly advancing `pc` by 2 and leaving `cpu` completely unmodified
on either of the two possible read/write failures, at either size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_eor_b_dn_ai`, `handle_eor_w_dn_ai` — two new private
  handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, and `read_address_register` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  sixty-seven entries)
- Host-Side Automated Validation: 40 new tests / 78 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- Every other EOR addressing-mode mechanism (Postincrement,
  Predecrement, Displacement, Indexed, Absolute Short, Absolute Long)
- Immediate-to-`<ea>` and PC-relative forms — **permanently out of
  scope for EOR**: real MC68000 hardware does not permit PC-relative
  addressing or immediate values as a destination `<ea>` for any
  instruction, and EOR's `<ea>` is always the destination
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
  instruction family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0211 (frozen) — the EOR.L Dn,(An) read-modify-write-at-`<ea>` shape
and MATCH-derivation base value, extended via opmode substitution.
R0018 (frozen) — the EOR.B/W Dn,Dn CCR formula, reused unchanged at
this mechanism. R0146/R0179 (frozen, AND/OR) — the Address Register
Indirect byte/word establishment pattern at the structural level.
R0017 (frozen) — the pre-existing `CMPA_L_SHAPE`/`CMPM_B_SHAPE`/
`CMPM_W_SHAPE` regression constants this Release's own non-collision
tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0211 `EOR_L_DN_AI` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_ai` — the
  read-modify-write-at-`<ea>` template extended by this Release
- `include/aminds/am_cpu.h`'s own R0146/R0179 `AND`/`OR` byte/word
  Address Register Indirect blocks — the narrow-width partial-write
  idiom template
- `tests/machine/test_cpu_or.c`'s own R0180 test block — the direct
  structural template for this Release's own 40 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,(An)` and
  `EOR.W Dn,(An)`, including A7 aliasing confirmed across both
  privilege modes and non-collision against `EOR.L Dn,(An)` (R0211),
  `EOR.B/W Dn,Dn` (R0018), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 40 new tests / 78 new
  checks (232 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Address Register Indirect mechanism is now CLOSED
  ENTIRELY — in just two Releases (R0211-R0212), versus AND's/OR's own
  four apiece

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_AI, EOR_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_ai, handle_eor_w_dn_ai, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_ai_opcode()/eor_w_dn_ai_opcode() helpers,
                       40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0212 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0212 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (232 checks, including R0017's/R0018's/
  R0211's own 154 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0212 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes
  (EOR never writes to its own source);
- the address register is confirmed completely unchanged at both sizes
  (no auto-modify);
- the byte-direction write is confirmed not to clobber the bytes
  immediately adjacent to the target address;
- A7 aliasing is confirmed at the destination role, split across both
  privilege modes (user mode via the byte direction, supervisor mode
  via the word direction);
- both independent failure points are confirmed at both sizes
  (destination read, destination write), with the shared-bounds-check
  finding explicitly recorded at each size;
- non-collision against `EOR.L Dn,(An)` (R0211), `EOR.B/W Dn,Dn`
  (R0018), the CMPA.L-shaped opcode, and the CMPM.B/W-shaped opcodes is
  confirmed.

---

# 10. Observable Result

Given `EOR.B D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=0xF0`, and the
byte value `0x0F` stored at address `0x100`, memory at `0x100` becomes
`0xFF` (the old memory byte XORed with D1's own low byte), D1 itself is
unchanged, the bytes immediately before and after address `0x100` are
untouched, and `pc` advances by exactly 2. `EOR.W Dn,(An)` behaves
identically at 16-bit width.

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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0211: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other EOR addressing-mode mechanism (Postincrement, Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long). Immediate-to-
`<ea>` and PC-relative forms — permanently out of scope. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.L
Dn,(An)+` — Postincrement's own establishment, the next of EOR's own
six remaining addressing-mode mechanisms, mirroring AND's own R0147/
OR's own R0181 establishment pattern for this same mechanism. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0212_CPU_Eor_Address_Register_Indirect_Byte_Word/
    ├── R0212_CPU_Eor_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_ai_semantics_bw.md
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
