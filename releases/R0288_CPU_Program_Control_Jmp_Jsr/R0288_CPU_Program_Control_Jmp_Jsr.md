# Release R0288
## CPU Program Control: JMP <ea>, JSR <ea> (all seven control-addressing forms each)

**Release ID:** R0288
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0288 implements `JMP <ea>` and `JSR <ea>` — both "control address"
instructions that compute an effective address and do something with
it, never reading or writing the addressed location's own data, the
same shape `LEA` (writes into An) and `PEA` (pushes the address)
already established (R0021). Bundled together following the same
"complementary pair in one Release" precedent BSR+RTS (R0022) and
ILLEGAL+RTE (R0279) already set: JSR's own "push then jump" is the
direct complementary half of RTS's own already-implemented "pop then
jump," even though RTS itself predates this Release and is not part
of it. This is the forty-ninth Release executed under the CPU
Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

**Reuses LEA's/PEA's own identical seven-form control-addressing-mode
set**: AI, DI, IX, AW, AL, PCDI, PCIX. Dn-direct, An-direct,
postincrement, predecrement, and immediate are all architecturally
excluded — the same "you cannot compute the effective address of a
register or an immediate value" reasoning LEA's/PEA's own R0021 doc
comment already states.

**Encoding derived by direct cross-check against PEA's own already-
frozen constants**: JSR (base `0x4E80`) and JMP (base `0x4EC0`), each
plus the identical per-mode offset ladder LEA's/PEA's own already-
frozen constants establish. JSR/JMP share PEA's own shape (no
destination-register field), not LEA's own (which has one), so PEA's
own constants were the correct cross-check target.

**JMP: `pc` is set DIRECTLY, a replacement not an addition**: LEA's
own handlers compute the identical address but always finish with
`cpu->pc += N`, since LEA writes the address into An, not into pc
itself. This codebase's own branch handlers (`handle_bra`/
`handle_bsr`/`resolve_conditional_branch`) already establish the
"assign `cpu->pc` directly, do not add" shape — JMP is the first
instruction to combine THAT pc-update shape with LEA's own
`<ea>`-computation ladder (rather than a PC-relative displacement).
Each `handle_jmp_*` is its own same-suffixed `handle_lea_*`
counterpart with the `write_address_register` call removed and the
trailing `cpu->pc += N` replaced by `cpu->pc = address;`.

**JSR: pushes the return address via the ordinary current-mode alias,
not the exception primitive's own explicit-ssp targeting**: JSR
pushes `cpu->pc + N` (this instruction's own full length, matching
each form's own `handle_lea_*`/`handle_pea_*` counterpart's own `N`)
via `am_cpu_get_a7`/`am_cpu_set_a7` — the same mechanism BSR/PEA
already use. This is deliberately NOT `am_cpu_raise_exception`'s own
explicit-ssp targeting: JSR is an ordinary subroutine call, not an
exception, and conflating the two would be a real bug, not a style
choice. Each `handle_jsr_*` is its own same-suffixed `handle_pea_*`
counterpart with the pushed value changed from the computed `<ea>` to
the return address, and the trailing `cpu->pc += N` replaced by
`cpu->pc = address;`.

**A JSR-then-RTS round-trip test, even though RTS predates this
Release**: confirms JSR's own push and RTS's own pop are exact
inverses, the same pairing verification BSR+RTS's own R0022 test
already established for the complementary BSR/RTS pair.

**Two authoring-time test-data bugs caught and fixed on the first
test run**: an `ssp` value of `0x500` (1280 decimal) exceeded
Memory's own 1024-byte range in six of the JSR basic-correctness
tests, and the round-trip test's own subroutine target address
(`0x400`, exactly at Memory's own 1024-byte boundary) was actually
dereferenced by the second `am_cpu_execute_instruction` call (unlike
every other test in this file, where a JMP/JSR target is merely
assigned to `pc` and never subsequently fetched from) — both
corrected before freeze, the same class of off-address-planning bug
this project's own history has encountered before (R0279's own
`0x00000400` fetch-address correction).

---

# 3. Engineering Goal

Add fourteen new opcode rows (seven per mnemonic) that compute an
effective address using LEA's own proven decode ladder, and either
assign it directly to `pc` (JMP) or push the correct per-form return
address via the ordinary A7 alias before assigning it to `pc` (JSR).

---

# 4. Scope

### Included

- 14 new opcode constant pairs (`AM_CPU_OPCODE_{JSR,JMP}_{AI,DI,IX,
  AW,AL,PCDI,PCIX}_MASK`/`MATCH`)
- 14 new private handlers
- 14 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_jmp_jsr.c` (51 checks,
  including a JSR-then-RTS round-trip test)

### Excluded

- `LINK`/`UNLK` — distinct stack-frame instructions with a different
  shape, deliberately left for their own future Release
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0021 (`LEA`/`PEA`) — the entire seven-form control-addressing decode
ladder reused verbatim, per-handler. R0022 (`BSR`/`RTS`) — the
"assign `cpu->pc` directly" pc-update shape and the `am_cpu_get_a7`/
`set_a7` push mechanism reused verbatim.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`JMP/JSR/
  LINK/UNLK` named explicitly)
- A dedicated Gate 0 background research pass: bit-level encoding
  derivation cross-checked against LEA's/PEA's own already-frozen
  constants; direct reading of LEA's, PEA's, and BSR's own handler
  bodies as the templates; confirmation of the pc-replacement-not-
  addition mechanism and the ordinary-A7-alias-not-exception-
  primitive push mechanism, each reasoned through explicitly; a
  proactive collision grep across the full `0x4E80`-`0x4EFF` range
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `JMP <ea>` and `JSR <ea>` correctly decoded and wired across all
  seven control-addressing forms each
- `tests/machine/test_cpu_jmp_jsr.c` — 51 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 14 opcode constant pairs)

src/machine/
    am_cpu.c        (add 14 handlers adjacent to PEA's own last
                     handler, 14 table rows, entry-count comment bump)

tests/machine/
    test_cpu_jmp_jsr.c    (NEW FILE, 51 checks)

CMakeLists.txt   (new test_cpu_jmp_jsr executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0288 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0288 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 51 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms JMP sets `pc` directly (a replacement),
  not by addition;
- a dedicated test confirms JSR pushes the correct per-form return
  address (`pc` plus the instruction's own full length, including any
  extension words);
- a dedicated test confirms JSR uses the ordinary current-mode A7
  alias (`usp` in User mode, `ssp` in Supervisor mode), not
  `am_cpu_raise_exception`'s own explicit-ssp targeting;
- a dedicated test confirms a fallible push leaves `cpu` completely
  unchanged;
- a dedicated JSR-then-RTS round-trip test confirms the pair are
  exact inverses;
- one basic-correctness test for each of the remaining six forms per
  mnemonic.

### Note: forty-ninth consecutive Release, two authoring-time test-data bugs caught and fixed

All 51 checks passed after two corrections: an out-of-range `ssp`
value (`0x500`) in six JSR tests, and the round-trip test's own
subroutine target address (`0x400`, exactly at Memory's own
1024-byte boundary) being genuinely dereferenced on the second
instruction fetch, unlike every other JMP/JSR-target address in this
file. Both were caught by the first test run and corrected — no
production-code rework was required.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_jmp_jsr`'s own 51 checks,
all passing. Given `cpu->pc = 0x100`, `cpu->a[0] = 0x400`, and the
opcode `JSR (A0)` at `0x100`: executing it leaves `cpu->pc = 0x400`
and pushes `0x102` (the address after this 2-byte instruction) onto
the current stack. Executing `RTS` from that state restores
`cpu->pc = 0x102` exactly and fully unwinds the stack.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_jmp_jsr` (see Section
  9) and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass:
  bit-level encoding cross-check against LEA's/PEA's own already-
  frozen constants, direct reading of LEA/PEA/BSR's own handler
  bodies, explicit reasoning about the pc-replacement and A7-alias
  mechanisms, and a proactive collision grep — all performed before
  any handler code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — two
  authoring-time test-data bugs caught and fixed on the first test
  run, zero production-code rework required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`LINK`/`UNLK` (its own future Release). Address Error, Interrupts/
autovectoring. Odd-address checking. No change to `am_machine_step`/
`am_machine.c`/`am_machine.h`. No DMA, bus arbitration, or cycle
timing beyond what already exists. No historical Amiga memory map.
No Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates for extending
`am_cpu_raise_exception` itself: Address Error (vector 3 — a
materially larger Release touching every fallible Memory-access
handler) and Interrupts/autovectoring (blocked until the Machine
Timing milestone). Other standing candidates: `LINK`/`UNLK` (the
natural next step of this same Release's own Program Control family),
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, `RESET`/`STOP` as real
instructions (privileged, ready to reuse R0281's own helper),
MOVEM/MOVEP/EXG, ADDX/SUBX, NEG/NEGX, TAS, RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0288_CPU_Program_Control_Jmp_Jsr/
    ├── R0288_CPU_Program_Control_Jmp_Jsr.md
    ├── specs/
    │   ├── jmp_jsr_semantics.md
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
