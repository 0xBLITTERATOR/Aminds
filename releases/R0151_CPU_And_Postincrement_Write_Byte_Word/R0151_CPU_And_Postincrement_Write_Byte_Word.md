# Release R0151
## CPU And: Postincrement, Byte/Word, Write Direction

**Release ID:** R0151
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0151 decodes and executes `AND.B Dn,(An)+` and `AND.W Dn,(An)+` —
Postincrement's own byte/word wave, WRITE direction, completing the
mechanism ADD's own R0065 bundled into a single Release but which
AND's own fresh sub-streak has consistently split by direction at
every prior mechanism (R0146 read / R0147 write at Address Register
Indirect; R0150 read / R0151 write here). With this Release, AND's
own Postincrement mechanism is 100% complete at every size and
direction.

---

# 2. Architectural Rationale

From R0149's own `.L` write-direction `MATCH = 0xC198` (opmode `100`),
byte is opmode `100` and word is opmode `101` (`MATCH = 0xC118` /
`0xC158`) — the established mode-2-6 opmode step, cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_B_DN_PI_MATCH = 0xD118` /
`AM_CPU_OPCODE_ADD_W_DN_PI_MATCH = 0xD158`.

**No new ADR is introduced** — the eighth consecutive Release in
AND's own fresh sub-streak (28th overall since R0123's own ADR-0008).

**READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
ADD's own `handle_add_b_dn_pi`/`handle_add_w_dn_pi`**: combines R0147's
own byte/word write-direction narrow read-modify-write shape (Address
Register Indirect) with R0149's own `.L`-size read-modify-write-then-
increment ordering — read the old value at the pre-increment address,
compute the AND result, write it back to that SAME address, THEN
increment the address register (only after a successful write). The
byte-size A7 stack-alignment exception (`postincrement_byte_amount`)
applies identically to the WRITE direction, re-confirmed independently
here — not merely assumed to transfer from R0150's own READ-direction
finding. Word size has no such exception at either direction.

TWO fallible Memory operations per size, sharing one bounds check at
the same address (the "shared bounds check" finding first established
at R0145, re-confirmed at R0147/R0149). CCR reuses R0147's own
byte/word write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 41 new
tests. All 41 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read the old
byte/word value at the PRE-increment address held in the destination
address register, AND it with the low byte/word of the source data
register, write the result back to that same address, increment the
address register by the correct amount (respecting the A7 byte-size
exception), and set N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DN_PI_MASK`/`MATCH` — public constants
- `handle_and_b_dn_pi`, `handle_and_w_dn_pi` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  seventy-six entries)
- Host-Side Automated Validation: 41 new tests / 85 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Predecrement and every other AND addressing-mode mechanism beyond
  Postincrement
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

R0150 (frozen, AND.B/W (An)+,Dn) — the read-direction A7 exception
finding. R0149 (frozen, AND.L Dn,(An)+) — the `.L`-size read-modify-
write-then-increment ordering. R0147 (frozen, AND.B/W Dn,(An)) — the
narrow-width write-direction read-modify-write idiom. R0065 (frozen,
ADD) — the Postincrement byte/word write-direction shape, reused
directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_PI_MASK`/
  `MATCH`/`AM_CPU_OPCODE_ADD_W_DN_PI_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_add_b_dn_pi`/
  `handle_add_w_dn_pi` — the Postincrement byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(An)+` and
  `AND.W Dn,(An)+`, including correct `pc+=2` advancement, correct
  per-size increment amounts (including the A7 exception at byte
  size), and non-collision proofs against AND.B/W (An)+,Dn (R0150),
  AND.B/W Dn,(An) (R0147), AND.B/W Dn,Dn (R0019), the sibling
  byte/word row, and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 41 new tests / 85 new
  checks (550 total in this suite)
- AND's own Postincrement mechanism 100% complete at every size and
  direction — the SECOND of AND's own ten mechanisms to reach that
  full state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_PI / AND_W_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_pi, handle_and_w_dn_pi, 2 table
                    rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_pi_opcode()/and_w_dn_pi_opcode() helpers,
                       41 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0151 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0151 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (550 checks, including R0016's/R0019's/
  R0144-R0150's own 465 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0151 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role in both privilege
  modes at byte size (the `+2` exception explicitly re-confirmed for
  the write direction), and in supervisor mode at word size;
- BOTH fallible Memory operations per size are documented, with the
  shared-bounds-check finding explicitly recorded rather than silently
  assumed;
- non-collision is confirmed against AND.B/W (An)+,Dn (R0150), AND.B/W
  Dn,(An) (R0147), AND.B/W Dn,Dn (R0019), the sibling byte/word row,
  and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B D1,(A0)+` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
Memory[0x100]=0x0F, Memory[0x100] receives `0x0F`, `A0` becomes
`0x101`, and `pc` advances by exactly 2. Given `AND.B D1,(A7)+` in user
mode with `usp=0x100`, `usp` becomes `0x102` after the write (the A7
byte-size exception, re-confirmed for the write direction).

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

As R0001-R0150: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Predecrement and every other AND addressing-mode mechanism. OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Postincrement now 100% complete
at every size and direction, the natural candidate is AND's own THIRD
addressing-mode mechanism, Predecrement, mirroring ADD's own
R0066-R0068/SUB's own R0095-R0098 establishment pattern. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0151_CPU_And_Postincrement_Write_Byte_Word/
    ├── R0151_CPU_And_Postincrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_dn_pi_semantics_bw.md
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
