# Release R0294
## CPU Arithmetic: NBCD, Dn AND all seven data-alterable memory forms

**Release ID:** R0294
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0294 implements `NBCD` across Dn and all seven data-alterable `<ea>`
memory forms — the deferred single-operand sibling of R0293's own
ABCD/SBCD, and the LAST member of the entire "extend" family
(ADDX/SUBX, ABCD/SBCD, NEGX, NBCD) to be implemented. This is the
fifty-fifth Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Encoding**: occupies opmode `00` in the `0100 1000 oo mmmrrr` row
SWAP (`01`, R0006) and EXT.W/EXT.L (`10`/`11`, R0007) already share —
confirmed genuinely unclaimed by direct inspection of `AM_CPU_OPCODE_
EXT_W_MASK`'s own doc comment, which already documents SWAP=`01`/
EXT.W=`10`/EXT.L=`11` and leaves `00` unassigned. Unlike SWAP/EXT
(register-direct only), NBCD extends across the full seven-form
data-alterable memory ladder, the same `+0x10`-per-mode shape CLR/
NEG/NOT/NEGX already established — confirmed collision-free by a
proactive grep before any code was written. NBCD is always byte-sized
(packed BCD), like ABCD/SBCD — no size field exists.

**Semantics**: `result = 0 -BCD operand -BCD X`, R0293's own SBCD
two-nibble decimal-correction algorithm applied with the minuend
fixed at 0 — the identical "subtraction from a fixed zero minuend"
relationship NEGX (R0291) has to SUBX, now completing the same
pattern for the BCD side of the extend family. CCR resolution is
identical to ABCD/SBCD (Z sticky via `set_negx_nz_flags`; N from the
result's own sign bit; V unconditionally cleared — this codebase's
own documented resolution of the Motorola manual's "Undefined" status
for both fields, established by R0293).

**This Release required correcting NBCD's own opcode (`0x4800`) out
of two pre-existing test files**, where it had served as the
"legally-defined-but-undecoded" canary opcode since R0280 (moved
there when R0280 made TRAP #0 real) — `test_cpu_instruction_cycle.c`
and `test_cpu_exception.c`, both explicitly flagged in
`CPU_MILESTONE_STATE.md` since R0280 anticipating exactly this
correction. Replaced with `TAS.B Dn` (`0x4AC0`), confirmed via direct
inspection of `AM_CPU_OPCODE_TST_*`'s own doc comment (which already
documents TAS's own untouched `0x4AC0`-`0x4AFF` range) and a
proactive grep to still be genuinely unimplemented — the third
correction of this "own regression opcode now real" class this
codebase has applied (R0018, R0280, R0287).

---

# 3. Engineering Goal

Add eight new opcode rows (`NBCD` × Dn + seven data-alterable memory
forms) computing packed BCD negation with a documented resolution of
the Motorola manual's "Undefined" N/V status, and correct the two
pre-existing test files whose own canary opcode this Release makes
real.

---

# 4. Scope

### Included

- 8 new opcode constant pairs (`AM_CPU_OPCODE_NBCD_MASK`/`MATCH`
  through `AM_CPU_OPCODE_NBCD_AL_MASK`/`MATCH`)
- 8 new private handlers
- 8 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_nbcd.c` (40 checks)
- Correction of `TEST_OPCODE_UNIMPLEMENTED`/the equivalent literal in
  `test_cpu_instruction_cycle.c` and `test_cpu_exception.c`, moving
  the canary opcode from NBCD (`0x4800`) to TAS.B Dn (`0x4AC0`)

### Excluded

- `TAS` — the mnemonic this Release's own canary-opcode correction
  moved TO, deliberately still unimplemented; its own future Release
  will need to move the canary opcode a fourth time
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

R0293 (ABCD/SBCD) — the decimal-correction algorithm and N/V
resolution reused verbatim with the minuend fixed at 0. R0291 (NEGX)
— `set_negx_nz_flags` reused verbatim; the exact "single-operand
extend instruction, minuend fixed at 0" relationship pattern. R0264
(CLR/NOT memory forms) — the seven-form clean-write memory template
reused verbatim. R0006/R0007 (SWAP/EXT) — confirms the opmode `00`
slot in their own shared top byte is genuinely unclaimed. R0018/
R0280/R0287 — precedent for the "own regression opcode now real"
correction class this Release applies a third time.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`NBCD`
  named explicitly as R0293's own deliberately-deferred sibling, with
  the canary-opcode correction already anticipated since R0280)
- Direct cross-check against SWAP's/EXT's own already-frozen opcode
  constants and R0293's own SBCD algorithm
- Direct cross-check against TST's/TAS's own already-documented
  unclaimed opcode range, to select the new canary value
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `NBCD` correctly decoded and wired across Dn and all seven
  data-alterable memory forms
- `tests/machine/test_cpu_nbcd.c` — 40 checks, all passing
- Two pre-existing test files corrected to use a genuinely
  unimplemented canary opcode (TAS.B Dn) instead of NBCD's own now-real
  opcode
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 8 opcode constant pairs, inserted after
                     ABCD/SBCD's own block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add 8 handlers adjacent to ABCD/SBCD's own
                     handlers; 8 table rows; entry-count comment bump
                     1055 -> 1063)

tests/machine/
    test_cpu_nbcd.c                  (NEW FILE, 40 checks)
    test_cpu_instruction_cycle.c     (canary opcode corrected)
    test_cpu_exception.c             (canary opcode corrected)

CMakeLists.txt   (new test_cpu_nbcd executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0294 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0294 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 40 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the true no-op case (`operand=0`, `X=0`);
- a dedicated test confirms X is consumed as a genuine decimal input;
- dedicated tests confirm the sticky-Z rule in both directions;
- a dedicated regression test confirms NBCD does NOT collide with
  SWAP/EXT.W/EXT.L (the load-bearing opmode-`00` check) or ABCD/SBCD;
- dedicated tests confirm all seven memory addressing forms;
- a dedicated test confirms a fallible destination read leaves `cpu`
  and `memory` completely unchanged;
- `test_cpu_instruction_cycle.c` and `test_cpu_exception.c` both
  continue to pass using the corrected TAS.B Dn canary opcode.

### Note: fifty-fifth consecutive Release, third canary-opcode correction, extend family now 100% complete

The canary-opcode correction (R0018, R0280, R0287, now R0294) is a
recurring but well-understood pattern in this codebase - anticipated
explicitly since R0280, not discovered as a surprise. With NBCD's own
freeze, the entire "extend" family (ADDX/SUBX/ABCD/SBCD/NEGX/NBCD) is
now 100% complete. All 40 checks passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_nbcd`'s own 40 checks,
all passing. Given `cpu->d[3] = 0x42` (BCD 42), `X=0`: executing
`NBCD D3` leaves `cpu->d[3] = 0x58` (BCD 58, decimal -42 mod 100 =
58), `C=1`, `X=1`. Given `cpu->d[3] = 0x00`, `X=0`: executing `NBCD
D3` leaves `cpu->d[3] = 0x00` unchanged, `C=0`, `X=0` — the only true
no-op case.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_nbcd` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against SWAP's/EXT's
  own already-frozen opcode constants and R0293's own SBCD algorithm;
  the canary-opcode correction target was selected by direct
  inspection of TST's/TAS's own already-documented unclaimed range)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 40
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite, including the two
  corrected canary-opcode test files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TAS. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. **The entire "extend" family
(ADDX/SUBX/ABCD/SBCD/NEGX/NBCD) is now 100% COMPLETE.** Standing
candidates: `TAS` (its own future Release will need to move the
canary-opcode a fourth time), MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as
real instructions (privileged, ready to reuse R0281's own helper),
MOVEM/MOVEP/EXG, RTR/TRAPV/CHK, Address Error (vector 3), Interrupts/
autovectoring (blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0294_CPU_Nbcd_Byte/
    ├── R0294_CPU_Nbcd_Byte.md
    ├── specs/
    │   ├── nbcd_semantics.md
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
