# Release R0166
## CPU And: Absolute Short, Byte/Word, Read Direction

**Release ID:** R0166
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0166 decodes and executes `AND.B (xxx).W,Dn` and `AND.W (xxx).W,Dn`
— Absolute Short's own byte/word wave, READ direction only, mirroring
ADD's own R0077 establishment pattern.

---

# 2. Architectural Rationale

From R0164's own `.L` `MATCH = 0xC0B8`, byte is opmode `000`
(`MATCH = 0xC038`) and word is opmode `001` (`MATCH = 0xC078`) — the
established opmode step, cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_AW_DN_MATCH = 0xD038` /
`AM_CPU_OPCODE_ADD_W_AW_DN_MATCH = 0xD078`. `MASK = 0xF1FF` for both
(identical to R0164's own mask, unchanged).

**No new ADR is introduced** — the twenty-third consecutive Release in
AND's own fresh sub-streak (43rd overall since R0123's own ADR-0008).

Combines R0146's own narrow-read two-sided partial-width idiom with
R0164's own no-base-register address computation, confirmed by direct
inspection of ADD's own `handle_add_b_aw_dn`. A7 aliasing NOT
APPLICABLE at either size — Absolute Short has no register operand at
all, the same construction reason established at R0164.

Per AND's own established split-by-direction Release-granularity
convention, this Release covers the READ direction only, both byte and
word sizes bundled into one Release since there is no further sub-case
(no A7 exception, no auto-modify) to warrant splitting further.

`tests/machine/test_cpu_and.c` is **extended in place** with 38 new
tests. **ONE test-authoring bug was caught and fixed during Gate 4**
(a stale "out of range" address copied from the `.L`-direction test
without re-deriving it for byte width — see `specs/validation_strategy.md`).
All 67 checks passed after the fix.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
absolute-address extension word, sign-extend it to a 32-bit address,
read the byte/word value there, AND it with the destination data
register's own low byte/word (upper bits preserved), and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_AW_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_AW_DN_MASK`/`MATCH` — public constants
- `handle_and_b_aw_dn`, `handle_and_w_aw_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  ninety-eight entries)
- Host-Side Automated Validation: 38 new tests / 67 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,(xxx).W` (the byte/word wave, WRITE direction)
- Every other AND addressing-mode mechanism beyond Absolute Short
  (Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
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

R0164 (frozen, AND.L (xxx).W,Dn) — the address-computation shape and
A7 finding. R0146 (frozen, AND.B/W (An),Dn) — the two-sided partial-
width idiom. R0077 (frozen, ADD) — the Absolute Short byte/word read-
direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_AW_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_AW_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_aw_dn`/
  `handle_add_w_aw_dn` — the Absolute Short byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B (xxx).W,Dn` and
  `AND.W (xxx).W,Dn`, including correct `pc+=4` advancement,
  sign-extension of high addresses, and non-collision proofs against
  AND.L (xxx).W,Dn (R0164), AND.B/W (An),Dn (R0146), AND.B/W Dn,Dn
  (R0019), each other, and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 38 new tests / 67 new
  checks (1452 total in this suite)
- AND's own Absolute Short mechanism's own byte/word wave 100%
  complete in the READ direction — the WRITE direction still
  outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_AW_DN / AND_W_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_aw_dn, handle_and_w_aw_dn, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_aw_opcode()/and_w_aw_opcode() helpers,
                       38 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0166 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0166 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1452 checks, including R0016's/
  R0019's/R0144-R0165's own 1385 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0166 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing is explicitly confirmed NOT APPLICABLE at both sizes;
- non-collision is confirmed against AND.L (xxx).W,Dn (R0164), AND.B/W
  (An),Dn (R0146), AND.B/W Dn,Dn (R0019), each other, and MULU.W's own
  opmode-011 shape.

---

# 10. Observable Result

Given `AND.B (0x0100).W,D1` at `pc=0x10` with `D1=0xFF` and
Memory[0x100]=0x0F, `D1` becomes `0x0000000F` (upper 24 bits
preserved), and `pc` advances by exactly 4.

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
  Target Not Applicable to this Release; one test-authoring bug caught
  and fixed here — see `specs/validation_strategy.md`)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0165: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,(xxx).W` (byte/word wave, WRITE direction). Every other
AND addressing-mode mechanism. OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Short's own byte/word
READ direction now complete, the natural candidate is Absolute
Short's own byte/word WRITE direction (`AND.B/W Dn,(xxx).W`),
completing Absolute Short at every size and direction — the SIXTH of
AND's own ten mechanisms to reach that full state. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0166_CPU_And_Absolute_Short_Byte_Word/
    ├── R0166_CPU_And_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_aw_dn_semantics_bw.md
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
