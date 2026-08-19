# Release R0162
## CPU And: Indexed, Byte/Word, Read Direction

**Release ID:** R0162
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0162 decodes and executes `AND.B (d8,An,Xn),Dn` and
`AND.W (d8,An,Xn),Dn` — Indexed's own byte/word wave, READ direction
only, mirroring ADD's own R0074/SUB's own R0107-R0108 pattern at this
mechanism.

---

# 2. Architectural Rationale

From R0160's own `.L` `MATCH = 0xC0B0`, byte is opmode `000`
(`MATCH = 0xC030`) and word is opmode `001` (`MATCH = 0xC070`) — the
same opmode-step substitution used at every prior AND byte/word wave
this segment (R0146, R0150, R0154, R0158).

**No new ADR is introduced** — the nineteenth consecutive Release in
AND's own fresh sub-streak (39th overall since R0123's own ADR-0008).

Combines R0146's own narrow-read two-sided partial-width idiom with
R0160's own brief-extension-word index-decode formula, confirmed by
direct inspection of ADD's own `handle_add_b_ix_dn`. NO A7 exception
at either size or role — Indexed has no auto-modify side effect at
all, re-confirmed per ADD's own R0074 finding that neither byte-size
stack-alignment exception applies here, for either the base or the
index.

CCR reuses AND's own forward-role, fixed-V/C-clear, X-untouched
formula unchanged.

Per AND's own established split-by-direction Release-granularity
convention (re-confirmed fresh this Release, not assumed), this
Release covers the READ direction only; the WRITE direction is
expected to follow at R0163.

`tests/machine/test_cpu_and.c` is **extended in place** with 43 new
tests. All 43 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a brief
index extension word, decode the index register/type/size and the
8-bit displacement, compute the effective address as base + index +
displacement, read the byte/word value there, AND it with the
destination data register's own low byte/word (upper bits preserved),
and set N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_IX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_IX_DN_MASK`/`MATCH` — public constants
- `handle_and_b_ix_dn`, `handle_and_w_ix_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  ninety-two entries)
- Host-Side Automated Validation: 43 new tests / 76 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,(d8,An,Xn)` (the byte/word wave, WRITE direction)
- Every other AND addressing-mode mechanism beyond Indexed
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

R0160 (frozen, AND.L (d8,An,Xn),Dn) — the index-decode formula and A7
finding. R0146 (frozen, AND.B/W (An),Dn) — the two-sided partial-width
idiom. R0074 (frozen, ADD)/R0107-R0108 (frozen, SUB) — the Indexed
byte/word read-direction shape and the "no A7 exception at any size"
finding, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_IX_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_IX_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_ix_dn`/
  `handle_add_w_ix_dn` — the Indexed byte/word read-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B (d8,An,Xn),Dn` and
  `AND.W (d8,An,Xn),Dn`, including correct `pc+=4` advancement, and
  non-collision proofs against AND.L (d8,An,Xn),Dn (R0160), AND.B/W
  (An),Dn (R0146), AND.B/W Dn,Dn (R0019), each other, and MULU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 43 new tests / 76 new
  checks (1220 total in this suite)
- AND's own Indexed mechanism's own byte/word wave 100% complete in
  the READ direction — the WRITE direction still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_IX_DN / AND_W_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_ix_dn, handle_and_w_ix_dn, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_ix_opcode()/and_w_ix_opcode() helpers,
                       43 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0162 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0162 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1220 checks, including R0016's/
  R0019's/R0144-R0161's own 1144 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0162 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of any A7 byte-size stack-alignment exception is explicitly
  confirmed at both roles and both sizes;
- non-collision is confirmed against AND.L (d8,An,Xn),Dn (R0160),
  AND.B/W (An),Dn (R0146), AND.B/W Dn,Dn (R0019), each other, and
  MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B (0,A0,D0.L),D1` at `pc=0x10` with `A0=0x100`, `D0=0`,
`D1=0xFF`, and Memory[0x100]=0x0F, `D1` becomes `0x0000000F` (upper 24
bits preserved), and `pc` advances by exactly 4.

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

As R0001-R0161: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,(d8,An,Xn)` (byte/word wave, WRITE direction). Every other
AND addressing-mode mechanism. OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Indexed's own byte/word READ
direction now complete, the natural candidate is Indexed's own
byte/word WRITE direction (`AND.B/W Dn,(d8,An,Xn)`), completing
Indexed at every size and direction — the FIFTH of AND's own ten
mechanisms to reach that full state. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0162_CPU_And_Indexed_Byte_Word/
    ├── R0162_CPU_And_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_ix_dn_semantics_bw.md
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
