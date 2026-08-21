# Release R0215
## CPU Eor: Predecrement

**Release ID:** R0215
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0215 decodes and executes `EOR.L Dn,-(An)` — EOR's own THIRD
addressing-mode mechanism, Predecrement, its own only direction,
mirroring AND's own R0152/OR's own R0186 write-direction establishment
pattern at this same mechanism. EOR has no separate read-direction
Predecrement Release to also implement, per its own established
single-direction shape.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
`MATCH = 0xB1A0`, from EOR.L Dn,(An)'s own `0xB190` (R0211) via the
same `+0x10` ea-mode step (`010` → `100`) AND's own R0145→R0149
(`0xC190` → `0xC1A0`) and OR's own R0178→R0186 (`0x8190` → `0x81A0`)
each used at this identical mechanism — re-derived fresh from EOR's
own actual `0xB190` base value.

**No new ADR is introduced.**

DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
AND's own `handle_and_l_dn_pd`: compute `new_address = An - 4` FIRST,
read the old value at `new_address`, compute the EOR result, write it
back to that SAME `new_address`, THEN commit `An = new_address` — only
after a successful write. This is a direct combination of R0211's own
read-modify-write-at-`<ea>` shape with AND's/OR's own
decrement-before-access ordering — no new structural finding this
Release, as expected given the pattern already confirmed at
Postincrement (R0213).

TWO fallible Memory operations (destination read, destination write;
no extension word at this mechanism). CCR reuses EOR.L Dn,(An)'s own
R0211 formula unchanged. A7 exception NOT APPLICABLE at `.L` size (the
`-2` A7 stack-alignment exception only matters for byte-size
Predecrement, reused from AND's/OR's own equivalent finding) — but A7
aliasing to usp/ssp IS confirmed at the destination role, in both
privilege modes, with the correct pre-access decrement observed on the
alias itself.

`tests/machine/test_cpu_eor.c` is **extended in place** with 22 new
tests, mirroring AND's own R0152 test template (the write-direction
Predecrement establishment) with EOR's own reversed roles substituted
throughout. Unlike AND's own template, this Release drops the
"does-not-misdecode-pd-dn-shape" and "does-not-misdecode-opmode-011-
shaped-opcode" checks (no EOR equivalent) and adds
`does_not_misdecode_dn_pi_shape` (against R0213, the immediately prior
mechanism) plus the CMPA-shaped/CMPM-shaped regression checks EOR's
own R0211-R0214 already established.

All 22 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that computes the
decremented address FIRST, reads a 32-bit value from that new address,
XORs it with a source data register, writes the result back to that
same new address, and only then commits the decrement to the address
register — correctly advancing `pc` by 2 and leaving `cpu` completely
unmodified on either of the two possible read/write failures (with the
address register specifically confirmed NOT decremented on a read
failure, and the ORIGINAL pre-decrement address confirmed untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_PD_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_pd` — one new private handler, reusing
  `am_memory_read32`/`write32`/`read_address_register`/
  `write_address_register` unchanged
- One new table row in `k_opcode_table` (now three hundred and
  seventy-one entries)
- Host-Side Automated Validation: 22 new tests / 46 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,-(An)` (the byte/word wave, including the A7
  stack-alignment `-2` exception which only becomes observable at byte
  size)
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

R0211 (frozen) — the EOR.L Dn,(An) read-modify-write-at-`<ea>` shape
and MATCH-derivation base value, extended via opmode substitution.
R0152/R0186 (frozen, AND/OR) — the Predecrement write-direction
establishment pattern at the structural level, including the
decrement-before-access ordering. R0213 (frozen) — the immediately
prior mechanism (Postincrement), this Release's own additional
non-collision check target. R0017 (frozen) — the pre-existing
`CMPA_L_SHAPE`/`CMPM_L_SHAPE` regression constants this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0152/R0186 `AND_L_DN_PD`/`OR_L_DN_PD`
  blocks and `src/machine/am_cpu.c`'s own `handle_and_l_dn_pd` — the
  decrement-before-access template, confirmed by direct inspection
  this Release
- `tests/machine/test_cpu_and.c`'s own R0152 test block — the direct
  structural template for this Release's own 22 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,-(An)`, including
  A7 aliasing confirmed in both privilege modes (with the correct
  pre-access decrement observed on the alias) and non-collision
  against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)` (R0211), `EOR.L
  Dn,(An)+` (R0213), the CMPA.L-shaped opcode, and the CMPM.L-shaped
  opcode
- `tests/machine/test_cpu_eor.c` extended with 22 new tests / 46 new
  checks (410 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Predecrement mechanism is now open at `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_pd, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_pd_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0215 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0215 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (410 checks, including R0017's/R0018's/
  R0211's-R0214's own 364 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0215 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged;
- the address register is confirmed decremented by exactly 4, and the
  ORIGINAL pre-decrement address confirmed untouched (only the NEW
  address is read/written);
- A7 aliasing is confirmed at the destination role, in both privilege
  modes, with the correct pre-access decrement observed on the alias;
- both independent failure points are confirmed (destination read,
  destination write), with the shared-bounds-check finding explicitly
  recorded, and the address register confirmed NOT decremented on a
  read failure;
- non-collision against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)`
  (R0211), `EOR.L Dn,(An)+` (R0213), the CMPA.L-shaped opcode, and the
  CMPM.L-shaped opcode is confirmed.

---

# 10. Observable Result

Given `EOR.L D1,-(A0)` at `pc=0x10` with `A0=0x104`, `D1=0xFF00FF00`,
and the long value `0xFFFF0000` stored at address `0x100` (with a
poison value at the ORIGINAL address `0x104`), memory at `0x100`
becomes `0x00FFFF00` (the old memory value XORed with D1), the poison
at `0x104` is untouched, D1 itself is unchanged, A0 becomes `0x100`
(decremented by 4 BEFORE the access), and `pc` advances by exactly 2.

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

As R0001-R0214: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,-(An)` (byte/word wave, including the A7 stack-alignment
exception). Every other EOR addressing-mode mechanism (Displacement,
Indexed, Absolute Short, Absolute Long). Immediate-to-`<ea>` and
PC-relative forms — permanently out of scope. Every other non-MOVE/
non-ADD/non-SUB/non-CMP/non-AND/non-OR instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,-(An)` — Predecrement's own byte/word wave, mirroring AND's own
R0153/OR's own R0187 establishment pattern, expected to close EOR's
own Predecrement mechanism entirely (a single Release) and to
introduce the A7 stack-alignment `-2` exception at byte size for the
first time in EOR's own Predecrement history. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0215_CPU_Eor_Predecrement/
    ├── R0215_CPU_Eor_Predecrement.md   (this document)
    ├── specs/
    │   ├── eor_dn_pd_semantics.md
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
