# Release R0220
## CPU Eor: Indexed — Byte/Word

**Release ID:** R0220
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0220 decodes and executes `EOR.B Dn,(d8,An,Xn)` and
`EOR.W Dn,(d8,An,Xn)` — the byte/word wave completing EOR's own FIFTH
addressing-mode mechanism, Indexed, opened at R0219's own `.L` form.
Mirroring AND's own R0163 write-direction establishment pattern, this
single Release closes Indexed for EOR ENTIRELY (versus AND's/OR's own
four Releases apiece at this mechanism).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_IX_MATCH = 0xB130` and
`AM_CPU_OPCODE_EOR_W_DN_IX_MATCH = 0xB170`, derived from R0212's own
`EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the same
`+0x20` ea-mode step R0219 used at `.L`, re-derived fresh and
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_IX_MATCH = 0xC130`/
`AM_CPU_OPCODE_AND_W_DN_IX_MATCH = 0xC170` (R0163) for the arithmetic
step shape.
`AM_CPU_OPCODE_EOR_B_DN_IX_MASK`/`AM_CPU_OPCODE_EOR_W_DN_IX_MASK` are
both `0xF1F8` — identical shape to R0219's own mask.

**No new ADR is introduced.**

This Release combines two already-proven idioms: R0219's own
brief-extension-word index-decode shape, and AND's/OR's own
narrow-width write-direction idiom. `handle_eor_b_dn_ix`/
`handle_eor_w_dn_ix` read the brief extension word, decode the index
register/width/displacement, compute the three-term effective address,
read the narrow value there, XOR it with the low-order byte/word of
the source data register, and write the result back. NO A7 exception
at either size, at either role (base or index) — Indexed has no
auto-modify side effect at all, the same finding R0219's own `.L` size
established.

`tests/machine/test_cpu_eor.c` is **extended in place** with 49 new
tests (26 byte + 23 word, mirroring AND's own R0163 test template with
EOR's own reversed roles and adjacency hazards substituted throughout
— dropping AND's own "does-not-misdecode-opmode-011-shaped" check,
which has no EOR equivalent, and adding EOR's own established CMPA-
shaped/CMPM-shaped regression checks instead). Both
`repeated_n_times_is_reproducible` tests apply the R0217/R0219 lesson
directly (Indexed has no auto-modify, so all loop iterations target
the same fixed address).

All 49 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a brief
extension word, decode an index register and 8-bit displacement,
compute a three-term effective address, read an 8-bit or 16-bit value
from that address, XOR it with the corresponding low-order bits of a
source data register, and write the result back — correctly advancing
`pc` by 4 and leaving `cpu` completely unmodified on any of the three
possible read/write failures, at either size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_IX_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_IX_MASK`/`MATCH` — public constants
- `handle_eor_b_dn_ix`, `handle_eor_w_dn_ix` — two new private
  handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, `read_address_register` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  seventy-nine entries)
- Host-Side Automated Validation: 49 new tests / 95 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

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

R0219 (frozen) — the EOR.L Dn,(d8,An,Xn) three-fallible-operation
brief-extension-word shape and MATCH-derivation base value, extended
via opmode substitution. R0212 (frozen) — the EOR.B/W Dn,(An) MATCH
base values this Release's own byte/word matches are derived from.
R0163 (frozen, AND) — the Indexed byte/word write-direction
establishment pattern. R0017/R0018 (frozen) — the pre-existing
`CMPA_L_SHAPE`/`CMPM_B_SHAPE`/`CMPM_W_SHAPE` regression constants this
Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0219 `EOR_L_DN_IX` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_ix` — the
  brief-extension-word index-decode template extended by this Release
- `include/aminds/am_cpu.h`'s own R0163 `AND` byte/word Indexed
  write-direction block — the narrow-width partial-write idiom
  template
- `tests/machine/test_cpu_and.c`'s own R0163 test block — the direct
  structural template for this Release's own 49 new tests, adapted for
  EOR's reversed roles and single-direction shape, with the
  fixed-address lesson from R0217/R0219 applied directly

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,(d8,An,Xn)` and
  `EOR.W Dn,(d8,An,Xn)`, including A7 aliasing confirmed independently
  at both roles across both privilege modes, and non-collision against
  `EOR.L Dn,(d8,An,Xn)` (R0219), `EOR.L Dn,(An)`/`EOR.B/W Dn,(An)`
  (R0211/R0212), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and
  the CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 49 new tests / 95 new
  checks (778 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Indexed mechanism is now CLOSED ENTIRELY — in just two
  Releases (R0219-R0220), versus AND's/OR's own four apiece

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_IX, EOR_W_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_ix, handle_eor_w_dn_ix, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_ix_opcode()/eor_w_dn_ix_opcode() helpers,
                       49 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0220 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0220 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (778 checks, including R0017's/R0018's/
  R0211's-R0219's own 683 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0220 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes;
- both the base and index address registers are confirmed completely
  unchanged at both sizes (no auto-modify);
- an address register used as the index is confirmed to work at byte
  size;
- A7 aliasing is confirmed independently at both the base role and the
  index role, across both privilege modes;
- all THREE independent failure points are confirmed at both sizes
  (extension-word read, destination read, destination write), with
  the shared-bounds-check finding explicitly recorded;
- non-collision against `EOR.L Dn,(d8,An,Xn)` (R0219), `EOR.L Dn,(An)`
  (R0211), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes is confirmed.

---

# 10. Observable Result

Given `EOR.B D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D2=8`,
`D1=0xFF`, and the byte value `0x0F` stored at address `0x10C`
(0x100+8+4), memory at `0x10C` becomes `0xF0` (the old memory byte
XORed with D1's own low byte), the memory at `0x100` (A0 alone) is
untouched, and `pc` advances by exactly 4. `EOR.W Dn,(d8,An,Xn)`
behaves identically at 16-bit width.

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

As R0001-R0219: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other EOR addressing-mode mechanism (Absolute Short, Absolute
Long). Immediate-to-`<ea>` and PC-relative forms — permanently out of
scope. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.L
Dn,(xxx).W` — Absolute Short's own establishment, the next of EOR's
own two remaining addressing-mode mechanisms, mirroring AND's own/OR's
own establishment pattern for this same mechanism. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0220_CPU_Eor_Indexed_Byte_Word/
    ├── R0220_CPU_Eor_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_ix_semantics_bw.md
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
