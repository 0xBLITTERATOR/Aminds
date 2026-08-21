# Release R0223
## CPU Eor: Absolute Long

**Release ID:** R0223
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0223 decodes and executes `EOR.L Dn,(xxx).L` — EOR's own SEVENTH and
FINAL addressing-mode mechanism, Absolute Long, its own only
direction, mirroring AND's own R0169 write-direction establishment
pattern at this same mechanism. EOR has no separate read-direction
Absolute Long Release to also implement, per its own established
single-direction shape.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.

Same `0xF1FF` MASK shape as R0221/R0222 (mode 111's own low 3 bits
remain a fixed sub-mode selector). `MATCH = 0xB1B9`, from EOR.L
Dn,(xxx).W's own R0221 `MATCH = 0xB1B8` (sub-mode `000`) via a `+1`
step (Absolute Long is sub-mode `001`, flipping only the lowest bit) —
re-derived fresh from EOR's own actual `0xB1B8` base value,
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9` (from `0xC1B8`) for the
arithmetic step shape.

**No new ADR is introduced.**

*** RE-VERIFIED, NOT ASSUMED: THREE fallible Memory operations, not
two ***. Confirmed by direct inspection of AND's own
`handle_and_l_dn_al`: the 32-bit absolute address is read with a
SINGLE `am_memory_read32` call at `pc+2` (already big-endian,
most-significant-byte-first, matching the real MC68000's own
instruction-stream convention for a 32-bit value spanning two
consecutive extension words) — NO sign-extension, since the 32-bit
value read directly IS the address (unlike Absolute Short's own 16-bit
value). This is fallible operation #1 (address read), followed by the
destination read (#2) and destination write (#3) — THREE fallible
Memory operations total, identical count to every prior EOR
extension-word mechanism (R0217/R0219/R0221).

PC advancement: `pc += 6` (opcode word + FOUR bytes forming the 32-bit
absolute address) — a NEW advancement amount for EOR, never used
before in EOR's own history (every prior EOR mechanism used `pc += 2`
or `pc += 4`), but already established by AND's own R0169.

A7 ALIASING: NOT APPLICABLE, same by-construction reason as Absolute
Short (R0221-R0222) — no register operand at all.

CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged.

`tests/machine/test_cpu_eor.c` is **extended in place** with 22 new
tests, mirroring AND's own R0169 test template (the write-direction
Absolute Long establishment) with EOR's own reversed roles substituted
throughout. Unlike AND's own template, this Release drops the
"does-not-misdecode-al-dn-shape" and "does-not-misdecode-opmode-011-
shaped" checks (no EOR equivalent) and adds the CMPA-shaped/CMPM-
shaped regression checks EOR's own R0211-R0222 already established,
while keeping the "does-not-misdecode-dn-aw-shape" check against
EOR's own sibling Absolute Short mechanism (R0221), which IS
genuinely applicable to EOR too.

All 22 new tests passed on the first full build/test run — zero
test-authoring bugs.

**This Release closes EOR's own entire addressing-mode surface: all
SEVEN mechanisms (Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long)
are now open at `.L` size, with the byte/word wave for Absolute Long
remaining as the final step before EOR's own `<ea>` phase reaches
100% completion.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a single
32-bit absolute address directly at `pc+2` (no sign-extension), reads
a 32-bit value from that address, XORs it with a source data register,
and writes the result back — correctly advancing `pc` by 6 and leaving
`cpu` completely unmodified on any of the three possible read/write
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_AL_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_al` — one new private handler, reusing
  `am_memory_read32`/`write32` unchanged, with NO
  `read_address_register` call
- One new table row in `k_opcode_table` (now three hundred and
  eighty-three entries)
- Host-Side Automated Validation: 22 new tests / 41 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(xxx).L` (the byte/word wave — the LAST remaining EOR
  Release before its entire addressing-mode surface is 100% complete)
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
and CCR formula. R0221 (frozen) — the Absolute Short establishment,
this Release's own MASK/MATCH-derivation base value and adjacency
target. R0169 (frozen, AND) — the Absolute Long write-direction
establishment pattern at the structural level, including the single
32-bit no-sign-extension address computation and the `pc += 6`
finding. R0017 (frozen) — the pre-existing `CMPA_L_SHAPE`/
`CMPM_L_SHAPE` regression constants this Release's own non-collision
tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0168/R0169 `AND_L_AL_DN`/
  `AND_L_DN_AL` blocks and `src/machine/am_cpu.c`'s own
  `handle_and_l_dn_al` — the single-32-bit-read address-computation
  template, confirmed by direct inspection this Release
- `tests/machine/test_cpu_and.c`'s own R0169 test block — the direct
  structural template for this Release's own 22 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(xxx).L`, including
  the no-sign-extension confirmation (a high-bit byte value that is
  NOT sign-extended, unlike Absolute Short), the zero-address boundary
  case, and non-collision against `EOR.L Dn,(xxx).W` (R0221), `EOR.L
  Dn,(An)` (R0211), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode,
  and the CMPM.L-shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 22 new tests / 41 new
  checks (936 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Absolute Long mechanism is now open at `.L` size — the
  FINAL of EOR's own seven mechanisms to open

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_al, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_al_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0223 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0223 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (936 checks, including R0017's/R0018's/
  R0211's-R0222's own 895 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0223 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged;
- every A register is confirmed completely untouched — no register
  operand at all;
- NO sign-extension is confirmed (a high-bit-set low byte does NOT
  cause an out-of-range address, unlike Absolute Short's own finding);
- the zero-address boundary case is confirmed to work correctly;
- `pc += 6` is confirmed (a new advancement amount for EOR);
- all THREE independent failure points are confirmed (address-word
  read, destination read, destination write), with the shared-bounds-
  check finding explicitly recorded;
- non-collision against `EOR.L Dn,(xxx).W` (R0221), `EOR.L Dn,(An)`
  (R0211), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and the
  CMPM.L-shaped opcode is confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(0x00000100).L` at `pc=0x10` with `D1=0xFF`, and the
byte value `0x0F` stored at address `0x100`, memory at `0x100` becomes
`0xF0` (the old memory value XORed with D1), D1 itself is unchanged,
no address register is touched, and `pc` advances by exactly 6.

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

As R0001-R0222: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(xxx).L` (byte/word wave — EOR's own LAST remaining
Release before its entire addressing-mode surface is 100% complete).
Immediate-to-`<ea>` and PC-relative forms — permanently out of scope.
Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(xxx).L` — Absolute Long's own byte/word wave, expected to close
EOR's own Absolute Long mechanism entirely (a single Release, since
EOR has no write-direction mirror to split against) AND — with it —
EOR's own ENTIRE addressing-mode surface, reaching 100% completion at
seven mechanisms total. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0223_CPU_Eor_Absolute_Long/
    ├── R0223_CPU_Eor_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── eor_dn_al_semantics.md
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
