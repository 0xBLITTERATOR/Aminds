# Release R0216
## CPU Eor: Predecrement — Byte/Word

**Release ID:** R0216
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0216 decodes and executes `EOR.B Dn,-(An)` and `EOR.W Dn,-(An)` —
the byte/word wave completing EOR's own THIRD addressing-mode
mechanism, Predecrement, opened at R0215's own `.L` form. Mirroring
AND's own R0153/OR's own R0187 write-direction establishment pattern,
this single Release closes Predecrement for EOR ENTIRELY (versus
AND's/OR's own four Releases apiece at this mechanism), and introduces
the A7 stack-alignment `-2` exception at byte size for the FIRST TIME
in EOR's own Predecrement history — `.L`'s own natural decrement of 4
(R0215) and `.W`'s own natural decrement of 2 (this Release) are both
already even, so the exception was structurally invisible until byte
size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_PD_MATCH = 0xB120` and
`AM_CPU_OPCODE_EOR_W_DN_PD_MATCH = 0xB160`, derived from R0212's own
`EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the same
`+0x10` ea-mode step R0215 used at `.L`, re-derived fresh from EOR's
own actual base values.
`AM_CPU_OPCODE_EOR_B_DN_PD_MASK`/`AM_CPU_OPCODE_EOR_W_DN_PD_MASK` are
both `0xF1F8` — identical shape to R0215's own mask.

**No new ADR is introduced.**

This Release combines two already-proven idioms: R0215's own
decrement-then-read-modify-write shape, and AND's/OR's own
narrow-width write-direction idiom. `handle_eor_b_dn_pd`/
`handle_eor_w_dn_pd` compute the decremented address FIRST, read the
narrow value at that new address, XOR it with the low-order byte/word
of the source data register, write the result back to that same
address, and only then commit the decrement to the address register —
reusing `predecrement_byte_amount` unchanged for the byte handler's
own A7 stack-alignment exception (returns 2 when the target register
is A7, 1 otherwise, per R0033's own established naming discipline of a
SEPARATE function from `postincrement_byte_amount`), the word handler
using a plain unconditional `-2`.

`tests/machine/test_cpu_eor.c` is **extended in place** with 46 new
tests (23 byte + 23 word, mirroring AND's own R0153 test template with
EOR's own reversed roles and adjacency hazards substituted throughout
— dropping AND's own "does-not-misdecode-pd-dn-shape" and
"does-not-misdecode-opmode-011-shaped" checks, which have no EOR
equivalent, and adding EOR's own established `does_not_misdecode_
l_dn_pd_shape`/`dn_ai_shape`/`dn_dn_shape`/`cmpa_shaped`/`cmpm_shaped`
checks instead).

All 46 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that compute the
decremented address FIRST, read an 8-bit or 16-bit value from that new
address, XOR it with the corresponding low-order bits of a source data
register, write the result back to that same new address, and only
then commit the decrement to the address register (by 1/2 normally, or
by the A7-corrected 2 at byte size when the target is A7) — correctly
advancing `pc` by 2 and leaving `cpu` completely unmodified on either
of the two possible read/write failures, at either size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_PD_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_PD_MASK`/`MATCH` — public constants
- `handle_eor_b_dn_pd`, `handle_eor_w_dn_pd` — two new private
  handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, `read_address_register`/
  `write_address_register`, and `predecrement_byte_amount` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  seventy-three entries)
- Host-Side Automated Validation: 46 new tests / 90 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- Every other EOR addressing-mode mechanism (Displacement, Indexed,
  Absolute Short, Absolute Long)
- Immediate-to-`<ea>` and PC-relative forms — **permanently out of
  scope for EOR**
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

R0215 (frozen) — the EOR.L Dn,-(An) decrement-then-read-modify-write
shape and MATCH-derivation base value, extended via opmode
substitution. R0212 (frozen) — the EOR.B/W Dn,(An) MATCH base values
this Release's own byte/word matches are derived from. R0153/R0187
(frozen, AND/OR) — the Predecrement byte/word write-direction
establishment pattern at the structural level, including the
`predecrement_byte_amount` A7 exception. R0017/R0018 (frozen) — the
pre-existing `CMPA_L_SHAPE`/`CMPM_B_SHAPE`/`CMPM_W_SHAPE` regression
constants this Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0215 `EOR_L_DN_PD` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_pd` — the
  decrement-then-read-modify-write template extended by this Release
- `include/aminds/am_cpu.h`'s own R0153/R0187 `AND`/`OR` byte/word
  Predecrement write-direction blocks — the narrow-width partial-write
  idiom template, including the `predecrement_byte_amount` A7
  exception
- `tests/machine/test_cpu_and.c`'s own R0153 test block — the direct
  structural template for this Release's own 46 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,-(An)` and
  `EOR.W Dn,-(An)`, including the A7 stack-alignment exception
  confirmed at byte size in both privilege modes, and non-collision
  against `EOR.L Dn,-(An)` (R0215), `EOR.B/W Dn,(An)` (R0212),
  `EOR.B/W Dn,Dn` (R0018), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 46 new tests / 90 new
  checks (500 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Predecrement mechanism is now CLOSED ENTIRELY — in just
  two Releases (R0215-R0216), versus AND's/OR's own four apiece

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_PD, EOR_W_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_pd, handle_eor_w_dn_pd, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_pd_opcode()/eor_w_dn_pd_opcode() helpers,
                       46 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0216 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0216 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (500 checks, including R0017's/R0018's/
  R0211's-R0215's own 410 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0216 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes;
- the address register is confirmed decremented by exactly 1 (byte,
  non-A7) or 2 (word) AFTER the write, and NOT decremented on a read
  failure;
- the A7 stack-alignment exception is confirmed at byte size in both
  privilege modes (decrements by 2, not 1);
- the byte-direction write is confirmed not to clobber the bytes
  immediately adjacent to the target address, including the ORIGINAL
  pre-decrement address;
- both independent failure points are confirmed at both sizes
  (destination read, destination write), with the shared-bounds-check
  finding explicitly recorded at each size;
- non-collision against `EOR.L Dn,-(An)` (R0215), `EOR.B/W Dn,(An)`
  (R0212), `EOR.B/W Dn,Dn` (R0018), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes is confirmed.

---

# 10. Observable Result

Given `EOR.B D1,-(A7)` at `pc=0x10` in user mode with `usp=0x102`,
`D1=0xFF`, and the byte value `0x0F` stored at address `0x100`, memory
at `0x100` becomes `0xF0` (the old memory byte XORed with D1's own low
byte), and `usp` becomes `0x100` — decremented by 2, not the naive 1,
keeping the stack pointer word-aligned. `EOR.W Dn,-(An)` behaves
identically at 16-bit width, with no A7 correction needed (its own
natural decrement of 2 is already even).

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

As R0001-R0215: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other EOR addressing-mode mechanism (Displacement, Indexed,
Absolute Short, Absolute Long). Immediate-to-`<ea>` and PC-relative
forms — permanently out of scope. Every other non-MOVE/non-ADD/
non-SUB/non-CMP/non-AND/non-OR instruction family's own addressing-
mode support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.L
Dn,(d16,An)` — Displacement's own establishment, the next of EOR's own
four remaining addressing-mode mechanisms, mirroring AND's own R0154/
OR's own R0188 establishment pattern for this same mechanism. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0216_CPU_Eor_Predecrement_Byte_Word/
    ├── R0216_CPU_Eor_Predecrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_pd_semantics_bw.md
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
