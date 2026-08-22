# Release R0300
## CPU EXG Dx,Dy / Ax,Ay / Dx,Ay

**Release ID:** R0300
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0300 implements `EXG` across all three register-pair forms
(`Dx,Dy`, `Ax,Ay`, `Dx,Ay`). This is the sixty-first Release executed
under the CPU Release Optimization Protocol — the three-hundredth
Release overall in this project's own numbering.

---

# 2. Architectural Rationale

**Encoding**: shares ABCD's own top nibble (`1100`) but occupies a
genuinely different, wider opmode field: `1100 xxx 1 ooooo yyy`, a
fixed FIVE-bit opmode (bits 7-3) selecting which of the three forms
applies — `01000`=`Dx,Dy` (`0xC140`), `01001`=`Ax,Ay` (`0xC148`),
`10001`=`Dx,Ay` (`0xC188`).

**No adjacency hazard against AND's own opmode-based reverse forms**,
verified by the identical bit-field reasoning R0292's own ADDX/ADD
non-collision check and R0293's own ABCD/AND non-collision check
already established: in AND's own 3-bit-opmode terms, all three EXG
forms fall into AND's own "reverse" (memory-destination) opmode
territory, but EXG's own fixed mode-field bits correspond to Dn-direct
or An-direct in AND's own `<ea>` terms — both permanently excluded
from AND's own memory-alterable destination set.

**Semantics**: a genuine swap of the two full 32-bit register values.
`Dx,Ay` is the ONLY MC68000 instruction that ever writes a 32-bit
data-register-shaped value directly into an address register, or vice
versa, without going through any addressing-mode computation at all.
EXG affects NO CCR bits whatsoever — not even the "unconditional
clear" shape CLR/NOT/NEGX's own memory forms use.

**No fallible operation anywhere**: the second instruction in this
project's own history (after LEA's own AI form, R0241) where a
successful decode can be GUARANTEED never to fail.

---

# 3. Engineering Goal

Add three new opcode rows (`EXG` × `Dx,Dy`/`Ax,Ay`/`Dx,Ay`)
implementing a genuine, unconditional register swap.

---

# 4. Scope

### Included

- 3 new opcode constant pairs (`AM_CPU_OPCODE_EXG_DD_MASK`/`MATCH`,
  `_AA_`, `_DA_`)
- 3 new private handlers (`handle_exg_dd`, `handle_exg_aa`,
  `handle_exg_da`)
- 3 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_exg.c` (24 checks)

### Excluded

- MOVEM, MOVEP — the remaining named candidates in this same "misc"
  cluster, each its own separate mnemonic-introduction Gate 0
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0022/R0029 (`read_address_register`/`write_address_register`) — the
A7-aliasing accessors reused verbatim for `Ax,Ay`'s and `Dx,Ay`'s own
An-side operand. R0292/R0293 (ADDX/ADD, ABCD/AND) — the bit-field
non-collision reasoning against AND's own opmode-based reverse forms,
applied a third time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`EXG` named
  explicitly, part of the MOVEM/MOVEP/EXG cluster)
- Direct cross-check against ABCD's own already-frozen opcode
  constants and AND's own opmode/mode-field structure
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `EXG` correctly decoded and wired across all three register-pair
  forms
- `tests/machine/test_cpu_exg.c` — 24 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 3 opcode constant pairs, inserted after
                     ABCD's own block, before SBCD's own block)

src/machine/
    am_cpu.c        (add 3 handlers adjacent to handle_sbcd_pd; 3
                     table rows; entry-count comment bump
                     1084 -> 1087)

tests/machine/
    test_cpu_exg.c    (NEW FILE, 24 checks)

CMakeLists.txt   (new test_cpu_exg executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0300 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0300 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 24 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the same-register case is a true no-op;
- a dedicated test confirms EXG affects NO CCR bits whatsoever;
- dedicated tests confirm A7's own current-mode alias is correctly
  read AND written through both `Ax,Ay` (with `Ay=A7`) and `Dx,Ay`
  (with `Ay=A7`), in both User and Supervisor mode;
- a dedicated regression test confirms no collision with AND's own
  opcode (the load-bearing check) or between EXG's own three forms.

### Note: sixty-first consecutive Release, third instance of a proven non-collision argument

The AND-opmode non-collision reasoning (fixed mode-field bits landing
on a permanently-excluded `<ea>` mode) has now been applied
successfully three times (ADDX/ADD, ABCD/AND, now EXG/AND), each time
re-verified rather than assumed from the prior instance. All 24 checks
passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_exg`'s own 24 checks, all
passing. Given `cpu->d[1] = 0x11111111`, `cpu->d[2] = 0x22222222`:
executing `EXG D1,D2` leaves `cpu->d[1] = 0x22222222`,
`cpu->d[2] = 0x11111111`, with `sr` completely untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_exg` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against ABCD's own
  already-frozen opcode constants and AND's own opmode/mode-field
  structure, applying the already-proven non-collision reasoning a
  third time)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 24
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVEM, MOVEP. Address Error, Interrupts/autovectoring. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: MOVEM,
MOVEP, MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real instructions
(privileged, ready to reuse R0281's own helper), Address Error
(vector 3), Interrupts/autovectoring (blocked until the Machine
Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0300_CPU_Exg/
    ├── R0300_CPU_Exg.md
    ├── specs/
    │   ├── exg_semantics.md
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
