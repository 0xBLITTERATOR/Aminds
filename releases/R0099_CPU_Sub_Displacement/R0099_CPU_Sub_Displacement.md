# Release R0099
## CPU Sub: Displacement

**Release ID:** R0099
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0099 decodes and executes `SUB.L (d16,An),Dn` — the FOURTH of SUB's
own ten addressing-mode mechanisms (Displacement), mirroring ADD's own
R0069 establishment pattern (itself mirroring MOVE's own R0037).
Deliberately scoped to `.L` only, read direction only.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far; only the
effective-address mode field changes, from `010` (plain indirect,
R0087) to `101` (displacement). `MATCH = 0x90A8` (from `0x9090`, the
identical `+0x18` ea-mode step ADD's own R0069 used deriving `0xD0A8`
from `0xD090`).

**No new ADR is introduced** — the 98th consecutive Release reaching
this determination.

*** THE FIRST SUB MECHANISM WITH AN EXTENSION WORD ***: every SUB
mechanism so far (plain indirect, postincrement, predecrement) had NO
extension word. Displacement introduces a 16-bit signed extension word
fetched at `pc+2`, immediately following the opcode word — the first
time `pc` advances by 4 instead of 2 for any SUB Release.

EFFECTIVE ADDRESS reused UNCHANGED from MOVE's own R0037/ADD's own
R0069 formula: `read_address_register(An) + sign_extend(displacement)`.

`tests/machine/test_cpu_sub.c` is **extended in place** with 26 new
tests.

One test-authoring bug was found and fixed during Gate 4 (see
`tests/README.md`) — a copy-adaptation mistake, not a defect in the
handler.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that fetches a 16-bit signed displacement extension word,
adds it to a base address register, reads a 32-bit value from the
resulting effective address, and subtracts it from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DI_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_di_dn` — one new private handler
- One new table row in `k_opcode_table` (now one hundred and
  ninety-eight entries)
- Host-Side Automated Validation: 26 new tests / 52 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,(d16,An)` (the write-direction mirror)
- `SUB.B/W (d16,An),Dn` / `SUB.B/W Dn,(d16,An)` (the byte/word wave)
- Every other SUB addressing-mode mechanism beyond Displacement
  (Indexed, Absolute Short, Absolute Long, PC-relative Displacement,
  PC-relative Indexed, Immediate)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0087 (frozen) — the SUB.L CCR formula. R0037 (frozen, MOVE) — the
Displacement address-computation machinery, reused directly. R0069
(frozen, ADD) — the identical `+0x18` ea-mode MATCH derivation and the
two-sequential-fallible-read precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`D` confirms
  `(d16,An)` as a legal source class)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (d16,An),Dn`,
  including correct `pc+=4` advancement, sign-extension of the
  displacement, and a non-collision proof against SUB.L (An),Dn, SUB.L
  (An)+,Dn, SUB.L -(An),Dn, SUB.L Dn,Dn, and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 26 new tests / 52 new
  checks (922 total in this suite)
- SUB's own Displacement mechanism established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_di_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_di_opcode() helper, 26 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0099 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0099 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (922 checks, including R0011's/
  R0014's/R0087's-R0098's own 870 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0099 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- both positive and negative (sign-extended) displacements are
  confirmed to compute the correct effective address;
- zero displacement is confirmed to behave identically to R0087's own
  plain indirect at the value level, while still requiring the
  extension-word fetch;
- both fallible reads (extension word, effective address) are
  confirmed independently: on either failure, `cpu` is completely
  unchanged and `pc` is NOT advanced;
- full A7/usp/ssp aliasing is confirmed in both privilege modes, with
  no auto-modify side effect on the base register;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  (An)+,Dn (R0091), SUB.L -(An),Dn (R0095), SUB.L Dn,Dn (R0011), and
  SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (8,A0),D1` at `pc=0x10` with `A0=0x100`, `D1=20`, and
Memory[0x108..0x10B]=8, `D1` becomes `12`, `A0` stays `0x100`, and `pc`
advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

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

As R0001-R0098: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,(d16,An)` (write direction). `SUB.B/W (d16,An),Dn` /
`SUB.B/W Dn,(d16,An)` (byte/word wave). Every other SUB
addressing-mode mechanism beyond Displacement. CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.L Dn,(d16,An)` (the write-direction mirror, mirroring ADD's own
R0070). The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0099_CPU_Sub_Displacement/
    ├── R0099_CPU_Sub_Displacement.md   (this document)
    ├── specs/
    │   ├── sub_di_dn_semantics.md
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
