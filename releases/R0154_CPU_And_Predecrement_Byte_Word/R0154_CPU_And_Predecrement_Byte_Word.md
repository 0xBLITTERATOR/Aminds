# Release R0154
## CPU And: Predecrement, Byte/Word, Read Direction

**Release ID:** R0154
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0154 decodes and executes `AND.B -(An),Dn` and `AND.W -(An),Dn` —
Predecrement's own byte/word wave, READ direction only, mirroring
ADD's own R0068 establishment pattern at this mechanism (byte/word
narrow reads combined with the decrement-then-read ordering, including
the A7 byte-size stack-alignment exception).

---

# 2. Architectural Rationale

From R0152's own `.L` `MATCH = 0xC0A0` (opmode `010`), byte is opmode
`000` (`MATCH = 0xC020`) and word is opmode `001` (`MATCH = 0xC060`) —
the established mode-2-6 opmode step, cross-checked against ADD's own
actual `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH = 0xD020` /
`AM_CPU_OPCODE_ADD_W_PD_DN_MATCH = 0xD060`.

**No new ADR is introduced** — the eleventh consecutive Release in
AND's own fresh sub-streak (31st overall since R0123's own ADR-0008).

Combines R0146's own narrow-read, two-sided partial-width AND idiom
(destination upper bits preserved) with R0152's own decrement-then-
read Predecrement ordering, INCLUDING the byte-size A7 stack-alignment
exception (`predecrement_byte_amount`: `-2` for A7, `-1` for every
other register) — the FIRST Release to actually exercise this
exception for AND, since R0152 opened Predecrement at `.L` size only,
where the exception does not apply. Word size has no such exception:
every register, A7 included, decrements by exactly 2.

**RELEASE GRANULARITY**: this Release covers the READ direction only
(both directions were NOT bundled together, unlike ADD's own R0068) —
following AND's own established split-by-direction convention
(R0146/R0147, R0150/R0151), not ADD's own bundling shortcut at this
particular mechanism.

`tests/machine/test_cpu_and.c` is **extended in place** with 41 new
tests. ONE fallible Memory operation per size. CCR reuses R0146's own
byte/word formula unchanged.

**TWO test-authoring bugs found and fixed**: the
`repeated_n_times_is_reproducible` tests for both byte and word only
pre-set memory at the FINAL address a four-instruction predecrement
sequence reaches, not every address visited along the way — caught by
2 failing checks on the actual first build/test run, fixed by
pre-writing every visited address. See
`specs/validation_strategy.md` for full detail.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that decrement the
address register held in the source register by the correct amount
(respecting the A7 byte-size exception), read the byte/word value at
the new address, AND it with the low byte/word of the destination data
register (destination's stale upper bits preserved), and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_PD_DN_MASK`/`MATCH` — public constants
- `handle_and_b_pd_dn`, `handle_and_w_pd_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and eighty
  entries)
- Host-Side Automated Validation: 41 new tests / 79 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,-(An)` (the write-direction byte/word wave)
- Displacement and every other AND addressing-mode mechanism beyond
  Predecrement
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

R0152 (frozen, AND.L -(An),Dn) — the `.L`-size decrement-then-read
shape and CCR formula. R0146 (frozen, AND.B/W (An),Dn) — the narrow-
read, two-sided partial-width idiom. R0068 (frozen, ADD) — the
Predecrement byte/word read-direction shape, including the A7
stack-alignment exception, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_PD_DN_MASK`/
  `MATCH`/`AM_CPU_OPCODE_ADD_W_PD_DN_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_add_b_pd_dn`/
  `handle_add_w_pd_dn` — the Predecrement byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B -(An),Dn` and
  `AND.W -(An),Dn`, including correct `pc+=2` advancement, correct
  per-size decrement amounts (including the A7 exception at byte
  size), and non-collision proofs against AND.L -(An),Dn (R0152),
  AND.B/W (An),Dn (R0146), AND.B/W (An)+,Dn (R0150), AND.B/W Dn,Dn
  (R0019), the sibling byte/word row, and MULU.W's own opmode-011
  shape
- `tests/machine/test_cpu_and.c` extended with 41 new tests / 79 new
  checks (714 total in this suite)
- AND's own Predecrement mechanism's own byte/word wave, READ
  direction, 100% complete — the write-direction byte/word wave
  remains outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_PD_DN / AND_W_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_pd_dn, handle_and_w_pd_dn, 2 table
                    rows)

tests/machine/
    test_cpu_and.c   (and_b_pd_opcode()/and_w_pd_opcode() helpers, 41
                       new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0154 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0154 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (714 checks, including R0016's/R0019's/
  R0144-R0153's own 635 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0154 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role in both privilege modes at
  byte size (the `-2` exception explicitly re-confirmed against an
  ordinary register's own `-1`), and in supervisor mode at word size;
- the ONE fallible Memory operation per size is documented, with the
  decrement-before-read ordering explicitly proven, not silently
  assumed;
- non-collision is confirmed against AND.L -(An),Dn (R0152), AND.B/W
  (An),Dn (R0146), AND.B/W (An)+,Dn (R0150), AND.B/W Dn,Dn (R0019),
  the sibling byte/word row, and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B -(A0),D1` at `pc=0x10` with `A0=0x101`, `D1=0xFF`, and
Memory[0x100]=0x0F, `A0` becomes `0x100`, `D1` becomes `0x0F`, and `pc`
advances by exactly 2. Given `AND.W -(A7),D1` in user mode with
`usp=0x102` and Memory[0x100..0x101]=0x0F0F, `usp` becomes `0x100`
(the ordinary word-size decrement, no exception distinction).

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

As R0001-R0153: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,-(An)` (write direction). Displacement and every other AND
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
Predecrement's own byte/word wave, write direction
(`AND.B/W Dn,-(An)`), mirroring ADD's own R0068 write-direction
counterpart (bundled there, but expected to split here per AND's own
established convention), before AND's own addressing-mode surface
moves on to Displacement. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0154_CPU_And_Predecrement_Byte_Word/
    ├── R0154_CPU_And_Predecrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_pd_dn_semantics_bw.md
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
