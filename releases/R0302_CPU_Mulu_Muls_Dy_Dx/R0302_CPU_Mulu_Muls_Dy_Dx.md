# Release R0302
## CPU Arithmetic — MULU.W/MULS.W Dy,Dx

**Release ID:** R0302
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0302 implements `MULU.W` and `MULS.W`, scoped to the `Dy,Dx`
register-direct source form only. This is the first instruction
family in this codebase's own history whose result WIDENS beyond
either operand's own width (16-bit x 16-bit -> 32-bit). This is the
sixty-third Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Encoding derived from AND's/OR's own already-documented opmode
territory**: the `1100` top nibble is AND's own; opmode `011` (MULU)
and `111` (MULS) were already named — but deliberately left
unclaimed — in AND's own R0016 doc comment and independently
corroborated by `test_cpu_and.c`'s own pre-existing
`OPCODE_AND_OPMODE_011_SHAPE` regression constant, which had asserted
`0xC0C0` as "not yet implemented" since that Release. MASK `0xF1F8`,
MATCH `0xC0C0` (MULU.W) / `0xC1C0` (MULS.W) — the same `Dy,Dx` MASK
shape AND.L/W/B and EXG's own `Dx,Dy` form already established.

**The width-widening mechanism is genuinely new**: every prior
arithmetic instruction (ADD/SUB/CMP/ADDX/SUBX/NEG/NEGX/ABCD/SBCD)
computes a result at the SAME width as its operand(s). MULU.W/MULS.W
read two 16-bit values and store a 32-bit product — the FIRST
instruction in this project's history to do so. Because a 16-bit x
16-bit product can never exceed 32 bits (verified at both mnemonics'
own widest-magnitude operand pair: `0xFFFF x 0xFFFF` for MULU,
`0x8000 x 0x8000` for MULS), V and C are unconditionally cleared —
there is no boundary case to compute, unlike ADD/SUB/CMP's own
data-dependent overflow/carry formulas. X is not affected, matching
CMP's/EXG's own precedent for instructions that do not participate in
extended-precision arithmetic chains.

**DIVU/DIVS deliberately excluded from this Release**: division
introduces its own new mechanism (divide-by-zero and quotient-
overflow traps, vector 5) that multiplication has no equivalent of —
matching the NEG/NEGX and ADDX/ABCD split precedent of keeping
genuinely distinct mechanisms in separate Releases. DIVU.W's own
canary opcode (`0x80C0`, active since R0301) is deliberately
untouched by this Release.

**This Release performs the NINTH "own regression opcode now real"
correction** (R0018, R0280, R0294, R0295, R0296, R0297, R0301, and
now R0302): implementing MULU.W at `0xC0C0` makes
`test_cpu_and.c`'s own `OPCODE_AND_OPMODE_011_SHAPE` regression
constant — previously asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED` at
49 separate sites — describe a real, now-implemented instruction. All
49 sites share an identical setup (a fresh `am_cpu_init`-zeroed `cpu`,
so `D0 == 0` at execution time in every case), meaning `MULU.W D0,D0`
always computes `0 * 0 == 0` — a genuine value no-op, but a real
flags change since `Z` newly becomes set from the freshly-cleared
`sr`. All 49 sites are corrected in this same Release to assert the
real `MULU.W D0,D0` result instead.

---

# 3. Engineering Goal

Add two new opcode rows (`MULU.W`, `MULS.W`), scoped to `Dy,Dx` only,
and correct the 49 pre-existing sites in `test_cpu_and.c` whose own
canary opcode this Release makes real.

---

# 4. Scope

### Included

- 2 new opcode constant pairs (`AM_CPU_OPCODE_MULU_W_MASK`/`MATCH`,
  `AM_CPU_OPCODE_MULS_W_MASK`/`MATCH`)
- 2 new private handlers (`handle_mulu_w`, `handle_muls_w`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_mulu_muls.c` (34 checks)
- Correction of 49 sites in `test_cpu_and.c` whose own
  `OPCODE_AND_OPMODE_011_SHAPE` regression constant (`0xC0C0`) now
  describes a real, implemented instruction

### Excluded

- `MULU`/`MULS`'s own remaining eleven `<ea>` source forms — their
  real source is a general read-only twelve-form `<ea>`, deliberately
  deferred to a follow-up Release so the width-widening mechanism gets
  its own dedicated verification first, matching CHK's own
  Dn,Dn-then-memory-forms precedent (R0298 -> R0299)
- `DIVU`/`DIVS` — introduce their own new divide-by-zero/quotient-
  overflow trap mechanism, deliberately deferred; DIVU.W's own canary
  opcode (`0x80C0`) is untouched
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

R0016 (AND.L/OR.L) — the opmode-011/111 territory this Release's own
encoding derivation depends on directly. R0018/R0280/R0294/R0295/
R0296/R0297/R0301 — precedent for the "own regression opcode now
real" correction class this Release applies a ninth time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`MULU`/
  `MULS` named explicitly since R0301's own Section 15)
- Direct cross-check against AND.L/OR.L's own already-frozen opmode
  encoding and `test_cpu_and.c`'s own pre-existing
  `OPCODE_AND_OPMODE_011_SHAPE` regression constant
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MULU.W Dy,Dx` and `MULS.W Dy,Dx` correctly decoded and wired
- `tests/machine/test_cpu_mulu_muls.c` — 34 checks, all passing
- `test_cpu_and.c` corrected at all 49 sites to assert the real
  `MULU.W D0,D0` result
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 2 opcode constant pairs, inserted after
                     EXG's own block, before SBCD's own block)

src/machine/
    am_cpu.c        (add 2 handlers adjacent to handle_exg_da; 2
                     table rows; entry-count comment bump 1089 -> 1091)

tests/machine/
    test_cpu_mulu_muls.c   (NEW FILE, 34 checks)
    test_cpu_and.c         (49 sites corrected)

CMakeLists.txt   (new test_cpu_mulu_muls executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0302 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0302 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 34 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the corrected `test_cpu_and.c`;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms MULU.W treats its operands as unsigned and
  MULS.W treats them as signed, at each mnemonic's own widest-
  magnitude operand pair;
- a dedicated test confirms V and C are unconditionally cleared, even
  at each mnemonic's own widest-magnitude operand pair;
- a dedicated test confirms X is never affected;
- a dedicated test confirms only the low word of the destination
  register participates as an operand, and the full 32-bit product
  overwrites the entire register;
- misdecode regression tests confirm no collision with AND's own
  opcode or between MULU.W and MULS.W themselves;
- `test_cpu_and.c` continues to pass using the corrected `MULU.W
  D0,D0` result at all 49 sites.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_mulu_muls`'s own 34
checks, all passing. Given `cpu->d[1] = 0xFFFF` and `cpu->d[2] = 2`:
executing `MULU.W D2,D1` leaves `cpu->d[1] = 131070` (0xFFFF treated
as 65535 unsigned). Given the same register state: executing `MULS.W
D2,D1` leaves `cpu->d[1] = 0xFFFFFFFA` (-6, 0xFFFF treated as -1
signed).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_mulu_muls` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against AND.L/OR.L's
  own already-frozen opmode encoding and `test_cpu_and.c`'s own
  pre-existing regression constant)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — 34 checks
  passed; full `verify` target confirmed zero regressions across
  every other prior suite, including the 49-site correction in
  `test_cpu_and.c`
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MULU's/MULS's own remaining eleven `<ea>` source forms. DIVU/DIVS.
Address Error, Interrupts/autovectoring. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `MULU`/
`MULS`'s own remaining eleven source addressing forms (a likely
near-term follow-up, matching CHK's own Dn,Dn-then-memory-forms
precedent), `DIVU`/`DIVS` (Dn,Dn form, introducing the divide-by-zero/
quotient-overflow trap mechanism — DIVU.W's own opcode `0x80C0` is
the active canary, so implementing it will trigger a tenth canary
correction), MOVEM, MOVEP, Address Error (vector 3), Interrupts/
autovectoring (blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0302_CPU_Mulu_Muls_Dy_Dx/
    ├── R0302_CPU_Mulu_Muls_Dy_Dx.md
    ├── specs/
    │   ├── mulu_muls_semantics.md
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
