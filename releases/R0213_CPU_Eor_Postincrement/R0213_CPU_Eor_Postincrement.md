# Release R0213
## CPU Eor: Postincrement

**Release ID:** R0213
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0213 decodes and executes `EOR.L Dn,(An)+` — EOR's own SECOND
addressing-mode mechanism, Postincrement, its own only direction,
mirroring AND's own R0149/OR's own R0182 write-direction establishment
pattern at this same mechanism. This closes EOR's own Address Register
Indirect mechanism's immediate successor in a single Release, since
EOR has no separate read-direction Postincrement Release to also
implement (confirmed at R0211's own Gate 0: EOR's `<ea>` form is
always read-modify-write).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
`MATCH = 0xB198`, from EOR.L Dn,(An)'s own `0xB190` (R0211) via the
same `+0x08` ea-mode step (`010` → `011`) AND's own R0145→R0149
(`0xC190` → `0xC198`) and OR's own R0178→R0182 (`0x8190` → `0x8198`)
each used at this identical mechanism — re-derived fresh from EOR's
own actual `0xB190` base value, not assumed from AND's/OR's own
numeric result.

**No new ADR is introduced.**

READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
AND's own `handle_and_l_dn_pi`: read the old value at the
PRE-increment address, compute the EOR result, write it back to that
SAME pre-increment address, THEN increment the address register by 4
— only after a successful write. If the read or the write fails, the
address register remains completely untouched. This is a direct
combination of R0211's own read-modify-write-at-`<ea>` shape with
AND's/OR's own auto-increment-after-write ordering — no new structural
finding this Release, exactly as anticipated at R0211's own Gate 0.

TWO fallible Memory operations (destination read, destination write;
no extension word at this mechanism). CCR reuses EOR.L Dn,(An)'s own
R0211 formula unchanged (N/Z from result, V/C unconditionally cleared,
X never touched). A7 exception NOT APPLICABLE at `.L` size (the
`+2`/`-2` A7 stack-alignment exception only matters for byte-size
Postincrement/Predecrement, reused from AND's/OR's own equivalent
finding) — but A7 aliasing to usp/ssp IS confirmed at the destination
role, in both privilege modes, with the correct post-write increment
observed on the alias itself.

`tests/machine/test_cpu_eor.c` is **extended in place** with 21 new
tests, mirroring AND's own R0149 test template (the write-direction
Postincrement establishment) with EOR's own reversed roles substituted
throughout. Unlike AND's own template, this Release drops the
"does-not-misdecode-pi-dn-shape" check (EOR has no read-direction
Postincrement sibling to collide against) and instead adds
`does_not_misdecode_dn_dn_shape` (against R0017), plus the
CMPA-shaped/CMPM-shaped regression checks EOR's own R0211/R0212
already established — EOR's own adjacency-hazard set, not AND's.

All 21 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
value from the PRE-increment address held in a destination address
register, XORs it with a source data register, writes the result back
to that same address, and only then increments the address register
by 4 — correctly advancing `pc` by 2 and leaving `cpu` completely
unmodified on either of the two possible read/write failures (with the
address register specifically confirmed NOT incremented on a read
failure).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_PI_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_pi` — one new private handler, reusing
  `am_memory_read32`/`write32`/`read_address_register`/
  `write_address_register` unchanged
- One new table row in `k_opcode_table` (now three hundred and
  sixty-eight entries)
- Host-Side Automated Validation: 21 new tests / 41 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(An)+` (the byte/word wave, including the A7
  stack-alignment `+2` exception which only becomes observable at
  byte size)
- Every other EOR addressing-mode mechanism (Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long)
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
R0149/R0182 (frozen, AND/OR) — the Postincrement write-direction
establishment pattern at the structural level, including the
read-modify-write-then-increment ordering. R0017 (frozen) — the
pre-existing `CMPA_L_SHAPE`/`CMPM_L_SHAPE` regression constants this
Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0149/R0182 `AND_L_DN_PI`/`OR_L_DN_PI`
  blocks and `src/machine/am_cpu.c`'s own `handle_and_l_dn_pi` — the
  read-modify-write-then-increment template, confirmed by direct
  inspection this Release
- `tests/machine/test_cpu_and.c`'s own R0149 test block — the direct
  structural template for this Release's own 21 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(An)+`, including
  A7 aliasing confirmed in both privilege modes (with the correct
  post-write increment observed on the alias) and non-collision
  against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)` (R0211), the CMPA.L-
  shaped opcode, and the CMPM.L-shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 21 new tests / 41 new
  checks (274 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Postincrement mechanism is now open at `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_pi, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_pi_opcode() helper, 21 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0213 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0213 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (274 checks, including R0017's/R0018's/
  R0211's/R0212's own 232 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0213 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged (EOR never
  writes to its own source);
- the address register is confirmed incremented by exactly 4, AFTER
  the write, and NOT incremented on a read failure;
- A7 aliasing is confirmed at the destination role, in both privilege
  modes, with the correct post-write increment observed on the alias;
- both independent failure points are confirmed (destination read,
  destination write), with the shared-bounds-check finding explicitly
  recorded;
- non-collision against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)`
  (R0211), the CMPA.L-shaped opcode, and the CMPM.L-shaped opcode is
  confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(A0)+` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0xFFFF0000` stored at address `0x100`, memory at
`0x100` becomes `0x00FFFF00` (the old memory value XORed with D1), D1
itself is unchanged, A0 becomes `0x104` (incremented by 4 AFTER the
write), and `pc` advances by exactly 2.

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

As R0001-R0212: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(An)+` (byte/word wave, including the A7 stack-alignment
exception). Every other EOR addressing-mode mechanism (Predecrement,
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

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(An)+` — Postincrement's own byte/word wave, mirroring AND's own
R0150/OR's own R0183 establishment pattern, expected to close EOR's
own Postincrement mechanism entirely (a single Release, since EOR has
no write-direction mirror to split against) and to introduce the A7
stack-alignment `+2` exception at byte size for the first time in
EOR's own history. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0213_CPU_Eor_Postincrement/
    ├── R0213_CPU_Eor_Postincrement.md   (this document)
    ├── specs/
    │   ├── eor_dn_pi_semantics.md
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
