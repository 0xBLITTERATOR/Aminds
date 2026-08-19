# Release R0172
## CPU And: PC-Relative Displacement

**Release ID:** R0172
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0172 decodes and executes `AND.L (d16,PC),Dn` — the EIGHTH AND
addressing-mode mechanism, Program Counter Indirect with Displacement,
MC68000 mode 111 with register-field sub-selector `010`. Mirrors
MOVE's own R0053 and ADD's own R0081 establishment pattern. Establishes
the mechanism first (and, per real MC68000 hardware, ONLY — this
mechanism has no write direction) at `.L` size, read direction.

The effective address is `(cpu->pc + 2) + sign-extend(16-bit
displacement)` — reusing R0156's own Displacement arithmetic idiom
with the program counter itself substituted for an address register.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
`MATCH = 0xC0BA`, derived by continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, and AND (`0xC0B8`→
`0xC0B9`) mnemonic boundaries, cross-checked against the cached
Musashi opcode-table source's own `and 32 er .` catch-all row
(lowercase `d` confirms PC-relative displacement as a legal source
class).

**No new ADR is introduced** — the twenty-ninth consecutive Release in
AND's own fresh sub-streak (49th overall since R0123's own ADR-0008).
Full reasoning in `docs/README.md`.

The PC-relative base — the address OF THE EXTENSION WORD ITSELF
(`cpu->pc + 2`) — is reused directly from MOVE's own R0053/ADD's own
R0081 finding, itself verified against Musashi's own
`m68ki_get_ea_pcdi` C implementation. No fresh Musashi inspection was
needed for this specific fact, since it is a property of PC-relative
addressing in general, not of any one mnemonic.

Also confirmed during Gate 0, and documented explicitly rather than
silently deferred: this mechanism has NO write direction on real
MC68000 hardware, re-verified fresh (not assumed) via direct inspection
of ADD's own R0081 finding and its own citation of Musashi's own opcode
table — no `and ... pcdi d`-shaped destination row exists anywhere.
Every AND addressing-mode mechanism so far (R0144-R0171) eventually
received a write-direction mirror Release; this is the FIRST AND
mechanism to permanently break that pattern.

`tests/machine/test_cpu_and.c` is **extended in place**, with 20 new
tests, including AND's own first non-collision proof against all four
of its own prior mode-111 siblings plus `Dn,Dn`.

Zero test-authoring bugs. The R0081 lesson (opcode word placement must
match a non-default `cpu.pc` in the negative-displacement test) was
applied from the outset — `test_and_l_pcdi_dn_adds_negative_displacement`
placed its opcode/extension words at `0x210`/`0x212` to match
`cpu.pc = 0x00000210`, avoiding the exact bug ADD's own R0081 caught at
Gate 4.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
displacement extension word, computes the effective address as
`(pc+2) + sign-extend(displacement)`, fetches a long value from that
address, ANDs it with a destination Dn — correctly advancing `pc` by 4
and leaving `cpu` completely unmodified on either of the two possible
read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_and_l_pcdi_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged (no new helper, no new Memory
  primitive, no `read_address_register` call)
- One new table row in `k_opcode_table` (now three hundred and seven
  entries)
- Host-Side Automated Validation: 20 new tests / 37 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked), including a
  dedicated test proving the base is exactly `pc+2`, and a five-sibling
  non-collision proof

### Excluded

- `AND.L Dn,(d16,PC)` — **permanently out of scope**: real MC68000
  hardware does not permit PC-relative addressing as a destination
  `<ea>` for any instruction (re-confirmed via ADD's own R0081 finding
  and Musashi's own opcode table, checked for the absence of any such
  row)
- `AND.B/W (d16,PC),Dn` (the byte/word read waves)
- `AND.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism)
- Immediate addressing (mode 111/100, the tenth mechanism)
- Every other addressing mode for AND (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long)
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0016 (frozen) — the AND.L CCR formula. R0053 (frozen, MOVE) / R0081
(frozen, ADD) — the PC-relative base formula (`pc+2`) and the "no write
direction exists" finding, both reused directly. R0144/R0156/R0164/
R0168 (frozen, AND) — the four sibling rows this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Program Counter
  Indirect with Displacement addressing mode
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pcdi_dn` — the
  PC-relative Displacement template, confirmed by direct inspection
  this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the legend
  defining `d` as PC-relative displacement, and the absence of any
  `pcdi`-destination AND row

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (d16,PC),Dn`, including
  correct `pc+2`-relative address computation, correct `pc+=4`
  advancement, and a five-sibling non-collision proof
- `tests/machine/test_cpu_and.c` extended with 20 new tests / 37 new
  checks (1777 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Explicit documentation that this mechanism has no write direction, by
  real hardware construction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_pcdi_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_pcdi_opcode() helper, 20 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0172 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0172 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1777 checks, including R0016's/
  R0019's/R0144-R0171's own 1740 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0172 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- **the PC-relative base is confirmed to be EXACTLY `pc+2`**, not `pc`
  and not `pc+4`, via a dedicated self-overlap test;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- no register operand at all is confirmed — every A register, including
  A7 (usp/ssp), is left completely untouched;
- V/C are confirmed unconditionally cleared, with poisoned starting
  flags; X is confirmed never touched, in both starting states;
- R0144's own already-frozen `AND.L (An),Dn`, R0156's own already-frozen
  `AND.L (d16,An),Dn`, R0164's own already-frozen `AND.L (xxx).W,Dn`,
  R0168's own already-frozen `AND.L (xxx).L,Dn`, `AND.L Dn,Dn` (R0016),
  and MULU.W's own opmode-011 shape are ALL confirmed to still decode
  to their own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Given `AND.L (16,PC),D1` at `pc=0x10` with `D1=0xFF00FF00` and the long
value `0xFFFF0000` stored at address `0x22` (`pc+2+16`), `D1` becomes
`0xFF000000` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0171: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L Dn,(d16,PC)` — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). `AND.B/W
(d16,PC),Dn` (byte/word waves). `AND.L (d8,PC,Xn),Dn` (PC-relative
Indexed). Immediate addressing. Every other addressing mode for AND.
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/
non-CMP instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `AND.B/W
(d16,PC),Dn` (the byte/word read wave); `AND.L (d8,PC,Xn),Dn`
(PC-relative Indexed, the ninth mechanism, reusing R0160's own Indexed
arithmetic with `pc+2` substituted for `An` — expected, per this
Release's own finding, to also have no write direction, sharing PC-
relative Displacement's own hardware restriction, to be re-verified not
assumed); or beginning Immediate addressing (mode 111/100, the tenth
mechanism, likely the simplest remaining, since the source bytes ARE
the extension word(s) themselves). The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0172_CPU_And_Pc_Relative_Displacement/
    ├── R0172_CPU_And_Pc_Relative_Displacement.md   (this document)
    ├── specs/
    │   ├── and_pcdi_dn_semantics.md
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
