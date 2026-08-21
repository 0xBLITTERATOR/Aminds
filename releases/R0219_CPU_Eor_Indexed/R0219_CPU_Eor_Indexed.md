# Release R0219
## CPU Eor: Indexed

**Release ID:** R0219
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0219 decodes and executes `EOR.L Dn,(d8,An,Xn)` — EOR's own FIFTH
addressing-mode mechanism, Indexed, its own only direction, mirroring
AND's own R0161 write-direction establishment pattern at this same
mechanism. EOR has no separate read-direction Indexed Release to also
implement, per its own established single-direction shape.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
`MATCH = 0xB1B0`, from EOR.L Dn,(An)'s own `0xB190` (R0211) via the
`+0x20` ea-mode step (`010` → `110`, four mode-field steps) — re-derived
fresh from EOR's own actual `0xB190` base value, cross-checked against
AND's own actual `AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (from
`0xC190`) for the arithmetic step shape.

**No new ADR is introduced.**

BRIEF-EXTENSION-WORD INDEX DECODE, confirmed by direct inspection of
AND's own `handle_and_l_dn_ix`: the extension word's own bit 15
selects An (1) or Dn (0) as the index register, bits 14-12 select the
register number, bit 11 selects long (1) or sign-extended-word (0)
index width, and the low byte is a signed 8-bit displacement. The
effective address is `base + index_value + disp8`. This Release
combines R0217's own THREE-fallible-operation extension-word-first
shape with this index-decode formula — no new fallible-operation count
(still three: extension word, destination read, destination write),
just a more complex address computation with no fallible steps of its
own.

CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. A7 aliasing
NOT APPLICABLE to the base role (Indexed has no auto-modify side
effect); APPLICABLE to the INDEX role when Xn=A7 — re-confirmed
independently for EOR's own reversed-role write-back direction, not
merely assumed to transfer from AND's own finding. `pc += 4` (opcode
word + one brief extension word).

`tests/machine/test_cpu_eor.c` is **extended in place** with 25 new
tests, mirroring AND's own R0161 test template (the write-direction
Indexed establishment) with EOR's own reversed roles substituted
throughout. Unlike AND's own template, this Release drops the
"does-not-misdecode-ix-dn-shape" and "does-not-misdecode-opmode-011-
shaped" checks (no EOR equivalent) and adds the CMPA-shaped/CMPM-
shaped regression checks EOR's own R0211-R0218 already established.
The `repeated_n_times_is_reproducible` test applies the R0217 lesson
directly (Indexed also has no auto-modify, so all loop iterations
target the same fixed address).

All 25 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a brief
extension word, decodes an index register (data or address, word or
long width) and an 8-bit displacement from it, computes a three-term
effective address (base + index + displacement), reads a 32-bit value
from that address, XORs it with a source data register, and writes the
result back — correctly advancing `pc` by 4 and leaving `cpu`
completely unmodified on any of the three possible read/write
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_IX_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_ix` — one new private handler, reusing
  `am_memory_read16`/`read32`/`write32`/`read_address_register`
  unchanged
- One new table row in `k_opcode_table` (now three hundred and
  seventy-seven entries)
- Host-Side Automated Validation: 25 new tests / 48 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(d8,An,Xn)` (the byte/word wave)
- Every other EOR addressing-mode mechanism (Absolute Short, Absolute
  Long)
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

R0211 (frozen) — the EOR.L Dn,(An) read-modify-write-at-`<ea>` shape
and MATCH-derivation base value. R0217 (frozen) — the three-fallible-
operation extension-word-first shape, extended by this Release with
the brief-extension-word index decode. R0161 (frozen, AND) — the
Indexed write-direction establishment pattern at the structural level,
including the index-decode formula. R0017 (frozen) — the pre-existing
`CMPA_L_SHAPE`/`CMPM_L_SHAPE` regression constants this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0161 `AND_L_DN_IX` block and
  `src/machine/am_cpu.c`'s own `handle_and_l_dn_ix` — the
  brief-extension-word index-decode template, confirmed by direct
  inspection this Release
- `tests/machine/test_cpu_and.c`'s own R0161 test block, including its
  own `ix_extension_word` helper — the direct structural template for
  this Release's own 25 new tests, adapted for EOR's reversed roles

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(d8,An,Xn)`,
  including A7 aliasing confirmed independently at both the base role
  and the index role (each in both privilege modes), address-register-
  as-index confirmed, and non-collision against `EOR.L Dn,Dn` (R0017),
  `EOR.L Dn,(An)` (R0211), the CMPA.L-shaped opcode, and the CMPM.L-
  shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 25 new tests / 48 new
  checks (683 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Indexed mechanism is now open at `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_ix, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_ix_opcode() and ix_extension_word()
                       helpers, 25 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0219 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0219 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (683 checks, including R0017's/R0018's/
  R0211's-R0218's own 635 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0219 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged;
- the base and index address registers are confirmed completely
  unchanged (no auto-modify);
- an address register used as the index is confirmed to work
  correctly;
- A7 aliasing is confirmed independently at the base role and the
  index role, each in both privilege modes;
- all THREE independent failure points are confirmed (extension-word
  read, destination read, destination write), with the shared-bounds-
  check finding explicitly recorded;
- non-collision against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)`
  (R0211), the CMPA.L-shaped opcode, and the CMPM.L-shaped opcode is
  confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D2=8`,
`D1=0xFF`, and the byte-equivalent long value `0x0F` stored at address
`0x10C` (0x100+8+4), memory at `0x10C` becomes `0xF0` (the old memory
value XORed with D1), the memory at `0x100` (A0 alone) is untouched,
and `pc` advances by exactly 4.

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

As R0001-R0218: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(d8,An,Xn)` (byte/word wave). Every other EOR addressing-
mode mechanism (Absolute Short, Absolute Long). Immediate-to-`<ea>`
and PC-relative forms — permanently out of scope. Every other non-
MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(d8,An,Xn)` — Indexed's own byte/word wave, expected to close EOR's
own Indexed mechanism entirely (a single Release, since EOR has no
write-direction mirror to split against). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0219_CPU_Eor_Indexed/
    ├── R0219_CPU_Eor_Indexed.md   (this document)
    ├── specs/
    │   ├── eor_dn_ix_semantics.md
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
