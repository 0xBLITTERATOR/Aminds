# Release R0183
## CPU Or: Postincrement, Byte/Word, Read Direction

**Release ID:** R0183
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0183 decodes and executes `OR.B (An)+,Dn` and `OR.W (An)+,Dn` —
Postincrement's own byte/word wave, READ direction only, mirroring
AND's own R0150 establishment pattern at this mechanism (byte/word
narrow reads combined with the read-then-increment ordering, including
the A7 byte-size stack-alignment exception).

---

# 2. Architectural Rationale

From R0181's own `.L` `MATCH = 0x8098` (opmode `010`), byte is opmode
`000` (`MATCH = 0x8018`) and word is opmode `001` (`MATCH = 0x8058`) —
the established mode-2-6 opmode step, cross-checked against AND's own
actual `AM_CPU_OPCODE_AND_B_PI_DN_MATCH = 0xC018` /
`AM_CPU_OPCODE_AND_W_PI_DN_MATCH = 0xC058`.

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

Combines R0179's own narrow-read, two-sided partial-width OR idiom
(destination upper bits preserved) with R0181's own read-then-increment
Postincrement ordering, INCLUDING the byte-size A7 stack-alignment
exception (`postincrement_byte_amount`: `+2` for A7, `+1` for every
other register) — re-verified fresh for OR by direct inspection of
AND's own `handle_and_b_pi_dn`, not merely assumed to transfer because
AND already reused it. Word size has no such exception: every
register, A7 included, advances by exactly 2.

**RELEASE GRANULARITY**: this Release covers the READ direction only,
following OR's own established split-by-direction convention at
Address Register Indirect (R0179 read/write already split) and
Postincrement's own `.L` size (R0181 read, R0182 write) — mirroring
AND's own R0150/R0151 split at this exact mechanism.

`tests/machine/test_cpu_or.c` is **extended in place** with 41 new
tests. ONE fallible Memory operation per size. CCR reuses R0179's own
byte/word formula unchanged. All 41 passed on the first full
build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read the old
byte/word value at the PRE-increment address held in the source
address register, OR it with the low byte/word of the destination
data register (destination's stale upper bits preserved), increment
the address register by the correct amount (respecting the A7
byte-size exception), and set N/Z (V/C unconditionally cleared, X
untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_PI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_PI_DN_MASK`/`MATCH` — public constants
- `handle_or_b_pi_dn`, `handle_or_w_pi_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now three hundred and
  twenty-three entries)
- Host-Side Automated Validation: 41 new tests / 78 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W Dn,(An)+` (the write-direction byte/word wave)
- Predecrement and every other OR addressing-mode mechanism beyond
  Postincrement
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

R0181 (frozen, OR.L (An)+,Dn) — the `.L`-size read-then-increment
shape and CCR formula. R0179 (frozen, OR.B/W (An),Dn) — the narrow-
read, two-sided partial-width idiom. R0150 (frozen, AND.B/W
(An)+,Dn) — the Postincrement byte/word read-direction shape,
including the A7 stack-alignment exception, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_PI_DN_MASK`/
  `MATCH`/`AM_CPU_OPCODE_AND_W_PI_DN_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_and_b_pi_dn`/
  `handle_and_w_pi_dn` — the Postincrement byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B (An)+,Dn` and
  `OR.W (An)+,Dn`, including correct `pc+=2` advancement, correct
  per-size increment amounts (including the A7 exception at byte
  size), and non-collision proofs against OR.L (An)+,Dn (R0181),
  OR.B/W (An),Dn (R0179), OR.B/W Dn,Dn (R0019), the sibling byte/word
  row, and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 41 new tests / 78 new
  checks (465 total in this suite)
- OR's own Postincrement mechanism's own byte/word wave, READ
  direction, 100% complete — the write-direction byte/word wave
  remains outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_PI_DN / OR_W_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_pi_dn, handle_or_w_pi_dn, 2 table
                    rows)

tests/machine/
    test_cpu_or.c   (or_b_pi_opcode()/or_w_pi_opcode() helpers, 41
                      new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0183 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0183 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (465 checks, including R0016's/R0019's/
  R0177-R0182's own 387 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0183 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role in both privilege modes at
  byte size (the `+2` exception explicitly re-confirmed against an
  ordinary register's own `+1`), and in supervisor mode at word size;
- the ONE fallible Memory operation per size is documented, with the
  read-before-increment ordering explicitly proven, not silently
  assumed;
- non-collision is confirmed against OR.L (An)+,Dn (R0181), OR.B/W
  (An),Dn (R0179), OR.B/W Dn,Dn (R0019), the sibling byte/word row,
  and DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.B (A0)+,D1` at `pc=0x10` with `A0=0x100`, `D1=0xF0`, and
Memory[0x100]=0x0F, `D1` becomes `0xFF`, `A0` becomes `0x101`, and `pc`
advances by exactly 2. Given `OR.W (A7)+,D1` in supervisor mode with
`ssp=0x200` and Memory[0x200..0x201]=0x0F0F, `ssp` becomes `0x202`
(the ordinary word-size increment, no exception distinction).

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

As R0001-R0182: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W Dn,(An)+` (write direction). Predecrement and every other OR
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
Postincrement's own byte/word wave, write direction
(`OR.B/W Dn,(An)+`), mirroring AND's own R0151 write-direction
counterpart, expected to close OR's own Postincrement mechanism
entirely — every size, both directions — before OR's own
addressing-mode surface moves on to Predecrement. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0183_CPU_Or_Postincrement_Byte_Word/
    ├── R0183_CPU_Or_Postincrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_pi_dn_semantics_bw.md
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
