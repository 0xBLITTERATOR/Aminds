# Release R0191
## CPU Or: Displacement, Byte/Word, Read Direction

**Release ID:** R0191
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0191 decodes and executes `OR.B (d16,An),Dn` and `OR.W (d16,An),Dn`
— Displacement's own byte/word wave, READ direction only, mirroring
AND's own R0158 establishment pattern at this mechanism (byte/word
narrow reads combined with the extension-word-first address-
computation ordering).

---

# 2. Architectural Rationale

From R0189's own `.L` `MATCH = 0x80A8` (opmode `010`), byte is opmode
`000` (`MATCH = 0x8028`) and word is opmode `001` (`MATCH = 0x8068`) —
the established mode-2-6 opmode step, cross-checked against AND's own
actual `AM_CPU_OPCODE_AND_B_DI_DN_MATCH = 0xC028` /
`AM_CPU_OPCODE_AND_W_DI_DN_MATCH = 0xC068`.

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

Combines R0179's own narrow-read, two-sided partial-width OR idiom
(destination upper bits preserved) with R0189's own extension-word-
first Displacement address-computation shape (displacement read
first, sign-extended, added to the base register; only THEN is the
source read). TWO fallible Memory operations per size (extension
word, effective address). NO A7 exception at either size — Displacement
has no auto-modify side effect at all, so NEITHER byte-size stack-
alignment exception (postincrement's or predecrement's) applies here.

**RELEASE GRANULARITY**: this Release covers the READ direction only
(all four byte/word forms were NOT bundled together) — following OR's
own established split-by-direction convention, mirroring AND's own
R0158 bundling of both sizes into one Release for this direction.

`tests/machine/test_cpu_or.c` is **extended in place** with 43 new
tests. CCR reuses R0179's own byte/word formula unchanged. All 43
passed on the first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
displacement extension word, sign-extend it, add it to the source
address register to compute the effective address, read the byte/word
value there, OR it with the low byte/word of the destination data
register (destination's stale upper bits preserved), and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_DI_DN_MASK`/`MATCH` — public constants
- `handle_or_b_di_dn`, `handle_or_w_di_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now three hundred and
  thirty-five entries)
- Host-Side Automated Validation: 43 new tests / 78 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W Dn,(d16,An)` (the write-direction byte/word wave)
- Indexed and every other OR addressing-mode mechanism beyond
  Displacement
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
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

R0189 (frozen, OR.L (d16,An),Dn) — the `.L`-size extension-word-first
shape and CCR formula. R0179 (frozen, OR.B/W (An),Dn) — the narrow-
read, two-sided partial-width idiom. R0158 (frozen, AND.B/W
(d16,An),Dn) — the Displacement byte/word read-direction shape,
including the "no A7 exception at all" finding, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_DI_DN_MASK`/
  `MATCH`/`AM_CPU_OPCODE_AND_W_DI_DN_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_and_b_di_dn`/
  `handle_and_w_di_dn` — the Displacement byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B (d16,An),Dn` and
  `OR.W (d16,An),Dn`, including correct `pc+=4` advancement, and
  non-collision proofs against OR.L (d16,An),Dn (R0189), OR.B/W
  (An),Dn (R0179), OR.B/W Dn,Dn (R0019), the sibling byte/word row,
  and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 43 new tests / 78 new
  checks (967 total in this suite)
- OR's own Displacement mechanism's own byte/word wave, READ
  direction, 100% complete — the write-direction byte/word wave
  remains outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_DI_DN / OR_W_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_di_dn, handle_or_w_di_dn, 2 table
                    rows)

tests/machine/
    test_cpu_or.c   (or_b_di_opcode()/or_w_di_opcode() helpers, 43
                      new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0191 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0191 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (967 checks, including R0016's/R0019's/
  R0177-R0190's own 889 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0191 test file shows zero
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
- non-collision is confirmed against OR.L (d16,An),Dn (R0189), OR.B/W
  (An),Dn (R0179), OR.B/W Dn,Dn (R0019), the sibling byte/word row,
  and DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.B (8,A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0xF0`, and
Memory[0x108]=0x0F, `D1` becomes `0xFF` and `pc` advances by exactly
4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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

As R0001-R0190: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W Dn,(d16,An)` (write direction). Indexed and every other OR
addressing-mode mechanism. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Displacement's own byte/word wave, write direction
(`OR.B/W Dn,(d16,An)`), mirroring AND's own R0159 write-direction
counterpart, expected to close OR's own Displacement mechanism
entirely — every size, both directions — before OR's own
addressing-mode surface moves on to Indexed. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0191_CPU_Or_Displacement_Byte_Word/
    ├── R0191_CPU_Or_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_di_dn_semantics_bw.md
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
