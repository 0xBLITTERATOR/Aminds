# Release R0124
## CPU Cmp: Address Register Indirect

**Release ID:** R0124
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0124 decodes and executes `CMP.L (An),Dn` — the FIRST Release of the
CPU Architecture milestone's own next major phase (CMP/AND/OR/EOR's
own `<ea>` support), opened immediately after SUB's own entire
addressing-mode surface reached 100% completion (R0122) and R0123's
own bare-metal bring-up resolved the milestone's own named autonomy
stop condition. This begins CMP's own `<ea>` support beyond its own
current Dn,Dn-only state (R0012/R0015), mirroring ADD's own R0059/
SUB's own R0087 establishment pattern.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own plain Address Register Indirect address-computation
machinery (`read_address_register` + `am_memory_read32`, already
independently re-confirmed reusable across a mnemonic boundary at
ADD's own R0059 and SUB's own R0087), combined with CMP.L Dn,Dn's own
R0012 CCR formula (compute-for-flags-only, X never touched) unchanged.

**No new ADR is introduced** for the dispatch mechanism itself — though
R0123 immediately prior did require one (ADR-0008), so this is the
FIRST Release of a fresh consecutive-no-new-ADR count, not a
continuation of the old streak.

**THE KEY STRUCTURAL FACT, independently re-verified via direct
inspection of the cached Musashi opcode-table source (`m68k_in.c`)
rather than assumed by analogy with ADD/SUB**: CMP has NO write
direction at ANY mechanism, EVER. Every `M68KMAKE_OP(cmp, ...)` row
uses direction `.` (compute into flags only) — there is no `re` row
for CMP at any size, confirmed by grepping the entire cached source for
every `cmp` opcode row (8 total: 3 sizes × `d`/`a`/`.` mode groupings,
none named `re`). By contrast, AND's and OR's own `re` rows were
independently confirmed THIS Release too, for forward planning: both
are read-modify-write (`res = DX & m68ki_read_32(ea); ...
m68ki_write_32(ea, res);` for AND; the identical shape with `|` for
OR) — matching ADD's/SUB's own pattern, not CMP's. This means CMP's
own entire addressing-mode surface will need only ONE Release per
mechanism/size-grouping (no write-direction counterpart ever), roughly
half of ADD's/SUB's own total Release count for equivalent coverage —
a genuinely different, smaller shape for this phase of the milestone.

`handle_cmp_l_ai_dn` reuses SUB's own R0087 handler shape exactly
(same `read_address_register`/`am_memory_read32` call, same V/C
formula), with CMP's own two defining differences, both already
established by `handle_cmp_l_dn_dn` (R0012) and re-confirmed unchanged
here via direct inspection of Musashi's own `cmp, 32, ., .` handler
body: the computed result is NEVER STORED anywhere (not to Dn, not to
memory), and X is NEVER TOUCHED (Musashi's own handler sets only
N/Z/V/C, confirmed by reading the actual function body, not assumed).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 20 new
tests. All 20 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's own
only direction) that reads a 32-bit value from the address held in an
address register, computes destination-minus-source purely to set
N/Z/V/C, and stores the result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_AI_DN_MASK`/`MATCH` — public constants, reusing
  the established `0xF1F8` mask shape
- `handle_cmp_l_ai_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  thirty-five entries)
- Host-Side Automated Validation: 20 new tests / 39 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist on real hardware for CMP,
  at any mechanism — see Section 2)
- `CMP.B/W (An),Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond plain Address
  Register Indirect
- AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB instruction family's own
  addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (R0123's own
  `src/hal/rpi4/` is untouched by this Release)

---

# 5. Dependencies

R0012 (frozen) — CMP.L Dn,Dn's own CCR formula (compute-for-flags-only,
X never touched). R0025 (frozen, MOVE) — the plain Address Register
Indirect address-computation machinery, reused directly. R0059 (frozen,
ADD)/R0087 (frozen, SUB) — the precedent for reusing this machinery
across a mnemonic boundary, and the identical `+0x10` ea-mode MATCH
derivation step.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — every
  `M68KMAKE_OP(cmp, ...)` row (confirming no write-direction row exists
  for CMP at any size) and the `cmp, 32, ., .` handler body (confirming
  X is never touched); also `and, 32, re, .` and `or, 32, re, .`
  (confirming AND/OR's own future write directions are read-modify-write,
  forward-planning fact for a later Release)

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (An),Dn`, including
  correct `pc+=2` advancement and a non-collision proof against
  CMP.L/B/W Dn,Dn and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 20 new tests / 39 new
  checks (155 total in this suite)
- CMP's own `<ea>` support opened — Address Register Indirect
  established at `.L` size, CMP's own only direction
- The permanent "CMP has no write direction, ever" structural fact,
  independently confirmed, carried forward for the rest of CMP's own
  addressing-mode surface

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_ai_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (extended: cmp_l_ai_opcode() helper, 20 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0124 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0124 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (155 checks, including R0012's/R0015's
  own 116 unchanged) passes;
- all other prior test suites continue to pass unchanged (8111 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0124 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the computed comparison is confirmed NEVER stored anywhere (not to
  Dn, not to the address register);
- X is confirmed NEVER touched, in both the set-stays-set and
  clear-stays-clear directions;
- full A7/usp/ssp aliasing is confirmed in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed, reusing the exact literals from CMP.L Dn,Dn's own R0012
  tests;
- non-collision is confirmed against CMP.L Dn,Dn (R0012) and CMPA.L's
  own opmode-111 shape.

---

# 10. Observable Result

Given `CMP.L (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=12`, and
Memory[0x100..0x103]=7, `D1` remains `12` (unchanged), `Z` is clear
(12 ≠ 7), and `pc` advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`. (R0123 established that this layer is
  reachable for platform bring-up work; it remains not applicable to
  ordinary CPU `<ea>` Releases like this one, which touch no
  platform-specific code at all.)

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

As R0001-R0123: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP at any mechanism).
`CMP.B/W (An),Dn`. Every other CMP addressing-mode mechanism. AND/OR/
EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (An),Dn` (the byte/word wave, CMP's own only direction at
Address Register Indirect, mirroring ADD's own R0061/SUB's own R0089
read-direction pattern bundled into one Release since there is no write
direction to split against). The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0124_CPU_Cmp_Address_Register_Indirect/
    ├── R0124_CPU_Cmp_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── cmp_ai_dn_semantics.md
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
