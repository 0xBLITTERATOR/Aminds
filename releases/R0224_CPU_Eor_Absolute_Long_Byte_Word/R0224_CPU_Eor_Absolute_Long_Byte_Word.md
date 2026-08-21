# Release R0224
## CPU Eor: Absolute Long — Byte/Word

**Release ID:** R0224
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0224 decodes and executes `EOR.B Dn,(xxx).L` and `EOR.W Dn,(xxx).L` —
the byte/word wave completing EOR's own SEVENTH and FINAL addressing-
mode mechanism, Absolute Long, opened at R0223's own `.L` form.
Mirroring AND's own R0171 write-direction establishment pattern, this
single Release closes Absolute Long for EOR ENTIRELY (versus AND's/
OR's own four Releases apiece at this mechanism).

**THIS RELEASE CLOSES EOR'S OWN ENTIRE ADDRESSING-MODE SURFACE**: all
SEVEN mechanisms (Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long)
are now complete at every size EOR supports — the SIXTH of the CPU
Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
entirely, after MOVE (R0025-R0058), ADD (R0059-R0086), SUB
(R0087-R0122), AND (R0144-R0176), and OR (R0177-R0210). EOR's own
`<ea>` phase ran R0211-R0224 (14 Releases total), closing at SEVEN
mechanisms rather than the TEN every other data-manipulation mnemonic
needed, since PC-relative and Immediate forms are permanently out of
scope for EOR as a destination — a structural reason specific to EOR,
confirmed via genuine Gate 0 Musashi research at R0211's own opening
and correctly predicted to hold throughout the entire phase.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_AL_MATCH = 0xB139` and
`AM_CPU_OPCODE_EOR_W_DN_AL_MATCH = 0xB179`, derived from R0222's own
`EOR_B_DN_AW_MATCH = 0xB138`/`EOR_W_DN_AW_MATCH = 0xB178` via the same
`+1` sub-mode step R0223 used at `.L`, re-derived fresh and cross-
checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139`/
`AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179` (R0171) for the arithmetic
step shape. Same `0xF1FF` MASK shape as R0221-R0223.

**No new ADR is introduced.**

This Release combines two already-proven idioms: R0223's own single-
32-bit-read no-sign-extension address computation, and AND's/OR's own
narrow-width write-direction idiom. `handle_eor_b_dn_al`/
`handle_eor_w_dn_al` read the single 32-bit absolute address directly
at `pc+2` (no sign-extension, no register read at all, at either
size), read the narrow value there, XOR it with the low-order
byte/word of the source data register, and write the result back. NO
A7 exception at either size, by construction — no register operand
exists at all. NO sign-extension at either size — re-confirmed for the
narrow sizes too, not assumed to transfer automatically. `pc += 6` at
both sizes — the SAME new advancement amount R0223 introduced, not
reverting to `+= 4`.

`tests/machine/test_cpu_eor.c` is **extended in place** with 42 new
tests (21 byte + 21 word, mirroring AND's own R0171 test template with
EOR's own reversed roles and adjacency hazards substituted throughout
— dropping AND's own "does-not-misdecode-al-dn-shape" and
"does-not-misdecode-opmode-011-shaped" checks, which have no EOR
equivalent, and adding EOR's own established CMPA-shaped/CMPM-shaped
regression checks instead, while keeping the genuine sibling-mechanism
adjacency checks against R0221's/R0222's own Absolute Short and R0223's
own `.L` Absolute Long).

All 42 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a single
32-bit absolute address directly at `pc+2` (no sign-extension, no
register read at all), read an 8-bit or 16-bit value from that
address, XOR it with the corresponding low-order bits of a source data
register, and write the result back — correctly advancing `pc` by 6
and leaving `cpu` completely unmodified on any of the three possible
read/write failures, at either size. This completes EOR's own entire
addressing-mode surface.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_AL_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_AL_MASK`/`MATCH` — public constants
  (`MASK = 0xF1FF` at both sizes)
- `handle_eor_b_dn_al`, `handle_eor_w_dn_al` — two new private
  handlers, reusing `am_memory_read32`/`read8`/`write8`/`read16`/
  `write16` unchanged, with NO `read_address_register` call at either
  size
- Two new table rows in `k_opcode_table` (now three hundred and
  eighty-five entries)
- Host-Side Automated Validation: 42 new tests / 76 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
  instruction family's own addressing-mode support
- Immediate-to-`<ea>` and PC-relative forms — **permanently out of
  scope for EOR** (already fully accounted for; EOR's own `<ea>`
  surface is now complete at seven mechanisms)
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)
- The milestone's own true full scope beyond CMP/AND/OR/EOR remains
  entirely unscoped: shifts/rotates, bit manipulation, MULU/MULS/DIVU/
  DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP, ADDQ/SUBQ, the immediate-to-
  `<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception
  handling beyond RESET

---

# 5. Dependencies

R0223 (frozen) — the EOR.L Dn,(xxx).L single-32-bit-read no-sign-
extension address computation and MATCH-derivation base value,
extended via opmode substitution. R0221/R0222 (frozen) — the Absolute
Short mechanism, this Release's own additional sibling-mechanism
non-collision target. R0171 (frozen, AND) — the Absolute Long
byte/word write-direction establishment pattern. R0017/R0018 (frozen)
— the pre-existing `CMPA_L_SHAPE`/`CMPM_B_SHAPE`/`CMPM_W_SHAPE`
regression constants this Release's own non-collision tests check
against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0223 `EOR_L_DN_AL` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_al` — the single-32-
  bit-read template extended by this Release
- `include/aminds/am_cpu.h`'s own R0171 `AND` byte/word Absolute Long
  write-direction block — the narrow-width partial-write idiom
  template
- `tests/machine/test_cpu_and.c`'s own R0171 test block — the direct
  structural template for this Release's own 42 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,(xxx).L` and
  `EOR.W Dn,(xxx).L`, including no-sign-extension confirmed at both
  sizes, and non-collision against `EOR.L Dn,(xxx).L` (R0223), `EOR.L
  Dn,(xxx).W` (R0221), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped
  opcode, and the CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 42 new tests / 76 new
  checks (1012 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- **EOR's own entire addressing-mode surface is now 100% COMPLETE —
  the SIXTH of the CPU Architecture milestone's own multi-mnemonic
  `<ea>` surfaces to close entirely**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_AL, EOR_W_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_al, handle_eor_w_dn_al, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_al_opcode()/eor_w_dn_al_opcode() helpers,
                       42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0224 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0224 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (1012 checks, including R0017's/
  R0018's/R0211's-R0223's own 936 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0224 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes;
- every A register is confirmed completely untouched at both sizes —
  no register operand at all;
- NO sign-extension is confirmed at both sizes;
- `pc += 6` is confirmed at both sizes;
- all THREE independent failure points are confirmed at both sizes
  (address-word read, destination read, destination write), with the
  shared-bounds-check finding explicitly recorded;
- non-collision against `EOR.L Dn,(xxx).L` (R0223), `EOR.L Dn,(xxx).W`
  (R0221), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes is confirmed;
- **EOR's own entire addressing-mode surface is confirmed 100%
  complete at all seven mechanisms.**

---

# 10. Observable Result

Given `EOR.B D1,(0x00000100).L` at `pc=0x10` with `D1=0xFF`, and the
byte value `0x0F` stored at address `0x100`, memory at `0x100` becomes
`0xF0` (the old memory byte XORed with D1's own low byte), D1 itself
is unchanged, no address register is touched, and `pc` advances by
exactly 6. `EOR.W Dn,(xxx).L` behaves identically at 16-bit width.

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

As R0001-R0223: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
instruction family's own addressing-mode support. Immediate-to-`<ea>`
and PC-relative forms — permanently out of scope for EOR, now fully
accounted for. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work. The milestone's own true full scope beyond
CMP/AND/OR/EOR remains entirely unscoped: shifts/rotates, bit
manipulation, MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP,
ADDQ/SUBQ, the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/
TRAPV/CHK, RTE, and exception handling beyond RESET.

---

# 15. Next Release

Not prescribed by this document. EOR's own entire addressing-mode
surface is now 100% complete. The next Release's own Research and
Release Planning must choose the next unstarted instruction family
from the milestone's own remaining unscoped scope (shifts/rotates, bit
manipulation, MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP,
ADDQ/SUBQ, the immediate-to-`<ea>` forms, TRAP/TRAPV/CHK, RTE, or
further exception handling) — none of these have received any Gate 0
research yet.

---

# 16. Release Directory Structure

```
releases/
└── R0224_CPU_Eor_Absolute_Long_Byte_Word/
    ├── R0224_CPU_Eor_Absolute_Long_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_al_semantics_bw.md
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
