# Release R0303
## CPU Arithmetic — MULU.W/MULS.W all `<ea>` source forms

**Release ID:** R0303
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0303 extends `MULU.W`/`MULS.W` (R0302's own `Dy,Dx`-only scope) to
the remaining ten `<ea>` source addressing forms per mnemonic,
reaching the same eleven-form addressing-mode completeness CHK
already holds — the natural follow-up R0302's own doc comment named
explicitly. This is the sixty-fourth Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**The identical "prove the mechanism on Dn,Dn first, then extend to
every source form" precedent CHK's own R0298 -> R0299 pair already
established**, re-applied here rather than assumed to transfer
automatically.

**Encoding derived the same way CHK's own memory forms were**: each
submode's own MATCH is the `Dy,Dx` base MATCH plus `(mode << 3)` for
AI/PI/PD/DI/IX (mode values 2/3/4/5/6 respectively), or the mode-111
base (`+0x38`) plus the register sub-field (0/1/2/3/4) for AW/AL/
PCDI/PCIX/IMM. Verified against known real-hardware values before
implementation: `MULU.W (A0),D0 = 0xC0D0` (mode 010), `MULU.W
#imm,D0 = 0xC0FC` (mode 111, register 100), `MULS.W #imm,D0 =
0xC1FC`. An-direct (mode `001`) remains permanently excluded from
both mnemonics' own legal source set, matching CHK's own posture for
its own bounds operand.

**No new collision-hazard analysis required**: opmode `011`/`111` has
been MULU's/MULS's own exclusive, permanently unclaimed territory
within AND's own top nibble since R0016, regardless of which mode/
register bits follow it in the opcode's own low six bits — re-
confirmed directly against EXG's own three real rows (`0xC140`/
`0xC148`/`0xC188`, R0300), whose own effective opmode-position bits
(`101`/`101`/`110`) are each distinct from both `011` and `111`.

**Mechanism factored into two shared helpers**: `mulu_w_finish`/
`muls_w_finish` (file-local), the same "one proven mechanism, many
source forms" pattern `chk_check_bounds` (R0299) already established.
`handle_mulu_w`/`handle_muls_w` were refactored to call these helpers
— verified behavior-preserving by re-running R0302's own frozen
`test_cpu_mulu_muls` suite UNCHANGED before any new coverage was
added, the same "prove the refactor first, build on top of it second"
discipline R0299 established.

---

# 3. Engineering Goal

Add twenty new opcode rows (ten `<ea>` source forms x two mnemonics),
reusing the width-widening multiply mechanism R0302 already proved,
reaching addressing-mode completeness for both `MULU.W` and `MULS.W`.

---

# 4. Scope

### Included

- 20 new opcode constant pairs (`AM_CPU_OPCODE_MULU_W_AI_MASK`/
  `MATCH` through `AM_CPU_OPCODE_MULS_W_IMM_MASK`/`MATCH`)
- 20 new private handlers (`handle_mulu_w_ai` through
  `handle_muls_w_imm`)
- 2 new file-local shared helpers (`mulu_w_finish`, `muls_w_finish`)
- Refactor of `handle_mulu_w`/`handle_muls_w` to use the new helpers
- 20 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_mulu_muls.c` extended in place with 67 new
  checks across 21 new test functions (101 checks total)

### Excluded

- `DIVU`/`DIVS` — introduce their own new divide-by-zero/quotient-
  overflow trap mechanism, deliberately deferred; DIVU.W's own canary
  opcode (`0x80C0`) is untouched
- An-direct as a MULU/MULS source — permanently invalid, not merely
  deferred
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

R0302 (`MULU.W`/`MULS.W` `Dy,Dx`, the width-widening mechanism this
Release reuses unchanged). R0299 (`chk_check_bounds`'s own "one
mechanism, many source forms" factoring pattern, reapplied here as
`mulu_w_finish`/`muls_w_finish`). R0016 (AND's own opmode `011`/`111`
territory this Release's own encoding derivation depends on).

---

# 6. Inputs

- R0302's own doc comment, naming this extension explicitly as the
  natural next step
- Direct cross-check against CHK's own already-frozen memory-form
  encoding derivation (R0299) and handler structure
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MULU.W`/`MULS.W` correctly decoded and wired across all eleven
  valid source addressing forms
- `tests/machine/test_cpu_mulu_muls.c` — 101 checks total, all
  passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 20 opcode constant pairs, inserted
                     immediately after R0302's own Dy,Dx block)

src/machine/
    am_cpu.c        (add 2 shared helpers + 20 handlers adjacent to
                     handle_mulu_w/handle_muls_w; refactor those two
                     handlers to use the new helpers; 20 new table
                     rows; entry-count comment bump 1091 -> 1111)

tests/machine/
    test_cpu_mulu_muls.c   (extended in place, 67 new checks)

CMakeLists.txt   (verify target COMMENT/echo wording updated - no
                  new executable, test_cpu_mulu_muls extended not
                  forked)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0303 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0303 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- the refactored `handle_mulu_w`/`handle_muls_w` pass R0302's own
  unchanged 34-check suite before any new coverage is added;
- all 67 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the AI form's own read word
  is interpreted unsigned (MULU) or signed (MULS), matching the
  Dy,Dx form's own already-proven interpretation;
- a dedicated test confirms a Memory read failure on the AI form
  leaves `cpu` and `memory` completely unchanged;
- one basic correctness test per remaining addressing form (PI, PD,
  DI, IX, AW, AL, PCDI, PCIX, IMM) confirms the address computation
  and `pc` advancement, per mnemonic;
- misdecode regression tests confirm no collision between MULU's and
  MULS's own new memory-form rows, or against AND's own opcode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_mulu_muls`'s own 101
checks, all passing. Given `cpu->a[0] = 0x300`, memory at `0x300`
holding `0xFFFF`, and `cpu->d[1] = 2`: executing `MULU.W (A0),D1`
leaves `cpu->d[1] = 131070` (0xFFFF read from memory treated as
65535 unsigned). Given the same memory state and `cpu->d[1] = 5`:
executing `MULS.W (A0),D1` leaves `cpu->d[1] = 0xFFFFFFFB` (-5,
0xFFFF read from memory treated as -1 signed).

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

- Gate 0 — Release Planning (direct cross-check against CHK's own
  already-frozen memory-form encoding derivation and handler
  structure)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — the
  refactor was proven behavior-preserving first, then 67 new checks
  passed on the first run; full `verify` target confirmed zero
  regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

DIVU/DIVS. An-direct as a MULU/MULS source. Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `DIVU`/
`DIVS` (Dn,Dn form, introducing the divide-by-zero/quotient-overflow
trap mechanism — DIVU.W's own opcode `0x80C0` is the active canary,
so implementing it will trigger a tenth canary correction), MOVEM,
MOVEP, Address Error (vector 3), Interrupts/autovectoring (blocked
until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0303_CPU_Mulu_Muls_Ea_Forms/
    ├── R0303_CPU_Mulu_Muls_Ea_Forms.md
    ├── specs/
    │   ├── mulu_muls_ea_forms_semantics.md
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
