# Release R0211
## CPU Eor: Address Register Indirect

**Release ID:** R0211
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0211 decodes and executes `EOR.L Dn,(An)` — EOR's own FIRST
addressing-mode mechanism, Address Register Indirect, mirroring AND's
own R0144/OR's own R0177/ADD's own R0059/SUB's own R0087/CMP's own
R0124 establishment pattern for this same mechanism. This opens EOR's
own `<ea>` phase — the final mnemonic in the CMP/AND/OR/EOR family,
and the first Release in this phase since OR's own entire
addressing-mode surface completed at R0210.

Unlike every prior mnemonic's own `<ea>`-phase opening Release, this
one required genuine Gate 0 research before any code was written: EOR
has no forward form at all ("EOR Dn,<ea>" is its only syntax, already
established at R0017/R0018's own Dn,Dn work), and this Release is the
first time that reversed-role shape is extended beyond `Dn,Dn` to a
real effective address.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
`MATCH = 0xB190`, from EOR.L Dn,Dn's own `0xB180` (R0017) via the same
`+0x10` mode-000-to-mode-010 step every other mnemonic's own
Address-Register-Indirect Release used — re-derived fresh from EOR's
own actual base value, not assumed from AND's/OR's own numeric result.

**No new ADR is introduced.**

*** GENUINELY DIFFERENT STRUCTURAL SHAPE FROM EVERY OTHER MNEMONIC IN
THIS PROJECT, RE-CONFIRMED VIA DIRECT INSPECTION OF THE CACHED MUSASHI
SOURCE (`m68k_in.c`) BEFORE WRITING ANY CODE: *** unlike AND/OR/ADD/
SUB/CMP, which each use a DIFFERENT opmode value for `Dn,Dn` versus
their own `<ea>`-read direction versus their own `<ea>`-write
direction, EOR uses THE SAME OPMODE VALUE (`110` for `.L`, matching
R0017's own `Dn,Dn` opmode) for BOTH `Dn,Dn` (mode field fixed at
`000`) AND every `<ea>` form (mode field covering `010`-`111`) — the
two forms are distinguished PURELY BY THE MODE FIELD, not by a
different opmode. Confirmed directly from Musashi's own opcode table:
`eor 32 . .` (the `<ea>` form) shares the identical
`1011...110......` bit pattern with `eor 32 . d` (`Dn,Dn`) at the
opmode position, differing only in the mode/register bits.

*** THERE IS ONLY ONE DIRECTION, NOT TWO: THE `<ea>` FORM IS ALWAYS
READ-MODIFY-WRITE AT `<ea>`, WITH NO SEPARATE "READ `<ea>` INTO Dn"
DIRECTION AT ALL. *** Confirmed directly from Musashi's own
`eor_32_._.` handler: `ea = GET_EA_AY_32; res = DX ^
m68ki_read_32(ea); m68ki_write_32(ea, res);` — a structural mirror
image of AND's/OR's own WRITE direction (`<ea> = <ea> & Dn` /
`<ea> = <ea> | Dn`), not an independent new shape. EOR therefore needs
only ONE Release per mechanism where AND/OR each needed two (a
read-direction and a write-direction) — a structurally smaller
surface than AND's/OR's own, for the opposite underlying reason CMP's
surface was smaller (CMP never writes; EOR's `<ea>` form always
writes).

`handle_eor_l_dn_ai` reads the 32-bit value at the address held in the
destination address register (`read_address_register`, reused
unchanged), XORs it with the source data register, and writes the
result back to that same address. TWO fallible Memory operations
(destination read, destination write; no extension word at this
mechanism). CCR reuses EOR.L Dn,Dn's own R0017 formula unchanged (N/Z
from result, V/C unconditionally cleared, X never touched). A7
aliasing NOT APPLICABLE at Address Register Indirect (no auto-modify
side effect), but APPLICABLE at the destination role itself (reused
from AND's/OR's own equivalent finding), confirmed in both privilege
modes.

`tests/machine/test_cpu_eor.c` is **extended in place** with 20 new
tests, mirroring OR's own R0178 test template with EOR's own reversed
roles substituted throughout, plus two misdecode checks against this
file's own pre-existing `CMPA`/`CMPM`-shaped regression constants
(EOR's own established adjacency hazards, distinct from every other
mnemonic's DIVU-opmode-011 hazard).

All 20 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
value from the address held in a destination address register, XORs
it with a source data register, and writes the result back to that
same address — correctly advancing `pc` by 2 and leaving `cpu`
completely unmodified on either of the two possible read/write
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_AI_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_ai` — one new private handler, reusing
  `am_memory_read32`/`write32`/`read_address_register` unchanged
- One new table row in `k_opcode_table` (now three hundred and
  sixty-five entries)
- Host-Side Automated Validation: 20 new tests / 36 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(An)` (the byte/word wave)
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

R0017 (frozen) — the EOR.L Dn,Dn CCR formula and reversed-role field
assignment, reused and extended. R0144/R0177 (frozen, AND/OR) — the
Address Register Indirect read-modify-write template. R0059/R0087/
R0124 (frozen, ADD/SUB/CMP) — the establishment pattern for this same
mechanism at the structural level. R0012 (frozen, CMP) — the
already-established `CMPA`/`CMPM` regression constants this Release's
own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_AI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_ai` — the
  read-modify-write-at-`<ea>` template, confirmed by direct inspection
  this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the `eor 32
  . d` / `eor 32 . .` rows and their own handler bodies, inspected
  fresh this Release to confirm the role-reversal and single-direction
  structural findings before any code was written

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(An)`, including
  A7 aliasing confirmed in both privilege modes and non-collision
  against `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and the
  CMPM.L-shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 20 new tests / 36 new
  checks (154 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own `<ea>` phase is now OPEN — the final mnemonic in the
  CMP/AND/OR/EOR family to do so

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_ai, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_ai_opcode() helper, 20 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0211 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0211 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (154 checks, including R0017's/R0018's
  own 118 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0211 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged (EOR never
  writes to its own source);
- the address register is confirmed completely unchanged (no
  auto-modify);
- A7 aliasing is confirmed at the destination role, in both privilege
  modes;
- both independent failure points are confirmed (destination read,
  destination write), with the shared-bounds-check finding explicitly
  recorded;
- non-collision against `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped
  opcode, and the CMPM.L-shaped opcode is confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0x000000FF` stored at address `0x100`, memory at
`0x100` becomes `0xFF00FFFF` (the old memory value XORed with D1), D1
itself is unchanged, and `pc` advances by exactly 2.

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

As R0001-R0210: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(An)` (byte/word wave). Every other EOR addressing-mode
mechanism. Immediate-to-`<ea>` and PC-relative forms — permanently out
of scope. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(An)` — Address Register Indirect's own byte/word wave, mirroring
AND's own R0146/OR's own R0179 establishment pattern, expected to
close EOR's own Address Register Indirect mechanism entirely (a single
Release, since EOR has no write-direction mirror to split against).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0211_CPU_Eor_Address_Register_Indirect/
    ├── R0211_CPU_Eor_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── eor_dn_ai_semantics.md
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
