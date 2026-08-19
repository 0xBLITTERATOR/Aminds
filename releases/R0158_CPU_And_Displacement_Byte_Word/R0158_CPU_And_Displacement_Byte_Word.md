# Release R0158
## CPU And: Displacement, Byte/Word, Read Direction

**Release ID:** R0158
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0158 decodes and executes `AND.B (d16,An),Dn` and `AND.W (d16,An),Dn`
— Displacement's own byte/word wave, READ direction only, mirroring
ADD's own R0071 establishment pattern at this mechanism (byte/word
narrow reads combined with the extension-word-first address-
computation ordering).

---

# 2. Architectural Rationale

From R0156's own `.L` `MATCH = 0xC0A8` (opmode `010`), byte is opmode
`000` (`MATCH = 0xC028`) and word is opmode `001` (`MATCH = 0xC068`) —
the established mode-2-6 opmode step, cross-checked against ADD's own
actual `AM_CPU_OPCODE_ADD_B_DI_DN_MATCH = 0xD028` /
`AM_CPU_OPCODE_ADD_W_DI_DN_MATCH = 0xD068`.

**No new ADR is introduced** — the fifteenth consecutive Release in
AND's own fresh sub-streak (35th overall since R0123's own ADR-0008).

Combines R0146's own narrow-read, two-sided partial-width AND idiom
(destination upper bits preserved) with R0156's own extension-word-
first Displacement address-computation shape (displacement read
first, sign-extended, added to the base register; only THEN is the
source read). TWO fallible Memory operations per size (extension
word, effective address). NO A7 exception at either size — Displacement
has no auto-modify side effect at all, so NEITHER byte-size stack-
alignment exception (postincrement's or predecrement's) applies here,
re-confirmed explicitly per ADD's own R0071 finding.

**RELEASE GRANULARITY**: this Release covers the READ direction only
(all four byte/word forms were NOT bundled together, unlike ADD's own
R0071) — following AND's own established split-by-direction
convention (R0146/R0147, R0150/R0151, R0154/R0155), not ADD's own
bundling shortcut at this particular mechanism.

`tests/machine/test_cpu_and.c` is **extended in place** with 41 new
tests. CCR reuses R0146's own byte/word formula unchanged.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
displacement extension word, sign-extend it, add it to the source
address register to compute the effective address, read the byte/word
value there, AND it with the low byte/word of the destination data
register (destination's stale upper bits preserved), and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DI_DN_MASK`/`MATCH` — public constants
- `handle_and_b_di_dn`, `handle_and_w_di_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  eighty-six entries)
- Host-Side Automated Validation: 41 new tests / 78 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,(d16,An)` (the write-direction byte/word wave)
- Indexed and every other AND addressing-mode mechanism beyond
  Displacement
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

R0156 (frozen, AND.L (d16,An),Dn) — the `.L`-size extension-word-first
shape and CCR formula. R0146 (frozen, AND.B/W (An),Dn) — the narrow-
read, two-sided partial-width idiom. R0071 (frozen, ADD) — the
Displacement byte/word read-direction shape, including the "no A7
exception at all" finding, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DI_DN_MASK`/
  `MATCH`/`AM_CPU_OPCODE_ADD_W_DI_DN_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_add_b_di_dn`/
  `handle_add_w_di_dn` — the Displacement byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B (d16,An),Dn` and
  `AND.W (d16,An),Dn`, including correct `pc+=4` advancement, and
  non-collision proofs against AND.L (d16,An),Dn (R0156), AND.B/W
  (An),Dn (R0146), AND.B/W Dn,Dn (R0019), the sibling byte/word row,
  and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 41 new tests / 78 new
  checks (967 total in this suite)
- AND's own Displacement mechanism's own byte/word wave, READ
  direction, 100% complete — the write-direction byte/word wave
  remains outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DI_DN / AND_W_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_di_dn, handle_and_w_di_dn, 2 table
                    rows)

tests/machine/
    test_cpu_and.c   (and_b_di_opcode()/and_w_di_opcode() helpers, 41
                       new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0158 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0158 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (967 checks, including R0016's/R0019's/
  R0144-R0157's own 889 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0158 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role in both privilege modes at
  byte size, and in supervisor mode at word size;
- BOTH fallible Memory operations per size (extension word, effective
  address) are documented, with the "nothing commits until both
  succeed" finding explicitly recorded;
- non-collision is confirmed against AND.L (d16,An),Dn (R0156), AND.B/W
  (An),Dn (R0146), AND.B/W Dn,Dn (R0019), the sibling byte/word row,
  and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B (8,A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
Memory[0x108]=0x0F, `D1` becomes `0x0F` and `pc` advances by exactly
4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0157: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,(d16,An)` (write direction). Indexed and every other AND
addressing-mode mechanism. OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Displacement's own byte/word wave, write direction
(`AND.B/W Dn,(d16,An)`), mirroring ADD's own R0071 write-direction
counterpart (bundled there, but expected to split here per AND's own
established convention), before AND's own addressing-mode surface
moves on to Indexed. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0158_CPU_And_Displacement_Byte_Word/
    ├── R0158_CPU_And_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_di_dn_semantics_bw.md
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
