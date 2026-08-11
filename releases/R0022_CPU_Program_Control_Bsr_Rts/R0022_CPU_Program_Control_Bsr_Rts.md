# Release R0022
## CPU Program Control: BSR, RTS (subroutine call/return)

**Release ID:** R0022
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0022 decodes and executes BSR (Branch to Subroutine) and RTS (Return
from Subroutine) — the project's first real stack-pointer-based
instructions, and the first handler-initiated Memory *write* (every
prior handler-initiated Memory access — R0020's BRA, R0021's fourteen
Bcc conditions — was a read). It also introduces the public
`am_cpu_get_a7`/`am_cpu_set_a7` accessors, deliberately deferred since
R0004 with the explicit note "added by the Release that decodes
instructions and genuinely needs them" — this is that Release.

It continues the Roadmap's CPU Architecture milestone's Program
Control family, building on R0020 and R0021.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows
(`BSR` reusing BRA's own `0xFF00`-shaped mask; `RTS` a fixed
single-word opcode, `mask 0xFFFF`, the same exact-match shape NOP
already established in R0004). **No new ADR is introduced** — the
17th consecutive Release reaching this determination, reasoned freshly
given this Release's own three genuinely new facts:

1. **The first handler-initiated Memory WRITE.** `am_memory_write32`'s
   own doc comment, written in R0003, already anticipated exactly this
   moment: "callers outside this module (tests, and **later real store
   instructions**) can place values into memory." ADR-0005's own
   boundary (CPU calls Memory directly, not through a Machine Bus) is
   about which *subsystem* accesses Memory, not about read vs. write -
   the same reasoning R0020 already applied to justify a
   handler-initiated *read*. No new ADR; a `docs/README.md` note makes
   this explicit rather than silently assumed.
2. **`am_cpu_get_a7`/`am_cpu_set_a7` are added as public functions.**
   This resolves a *register-file aliasing* fact (A7 = usp or ssp,
   selected by the Supervisor bit) intrinsic to the already-public
   `am_cpu_t` model - the same category of fact `am_cpu_dump_state`
   already exposes for the rest of the register file, not a new
   architectural boundary. State ownership (Manifest Sec 15.6) is
   unchanged: `usp`/`ssp` remain CPU's own fields.
3. **The first "commit only after two independent operations both
   succeed" ordering.** BSR must compute a branch target, resolve A7,
   *and* successfully push before touching any `cpu` field; RTS must
   successfully pop before touching any `cpu` field. Both are examined
   explicitly in `specs/bsr_rts_semantics.md` to confirm the
   non-partial-update discipline (established since R0004's own
   rejection path) holds even with this extra sequencing step.

`tests/machine/test_cpu_bsr_rts.c` is a **new file** covering BSR,
RTS, and the new `am_cpu_get_a7`/`set_a7` accessors together (two
mnemonics sharing one new mechanism, the same bundling logic R0016 and
R0021 already established), including the project's first true
call/return round-trip test.

**The third, fourth, and fifth "own regression opcode now real"
corrections this session**, made in one Release: `0x6100` (BSR's own
real opcode) was a proactively-created regression constant in *both*
`test_cpu_bra.c` (R0020) and `test_cpu_bcc.c` (R0021); `0x4E75` (RTS's
own real opcode) was `test_cpu_instruction_cycle.c`'s own "legally
defined but undecoded" example opcode, used since that file's creation
in **R0004** - eighteen Releases ago, the longest span any correction
this session has reached back across. All three are corrected in
place, following the established pattern precisely - see
`docs/README.md`.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers implementing a
matched call/return pair: BSR computes a branch target exactly as BRA
does, pushes the address of the instruction following itself onto the
currently-active stack (A7) as a 32-bit value, and branches; RTS pops
that address back into `pc`. Both leave `cpu` completely unmodified on
any Memory-access failure, and touch no data or address register, no
CCR bit, and only the currently-active stack pointer.

---

# 4. Scope

### Included

- `am_cpu_get_a7`, `am_cpu_set_a7` — two new public functions
- `AM_CPU_OPCODE_BSR_MASK`/`MATCH`, `AM_CPU_OPCODE_RTS_MASK`/`MATCH`
  — public constants
- `handle_bsr`, `handle_rts` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_bsr_rts.c`,
  a new file with 61 checks, including dedicated `am_cpu_get_a7`/
  `set_a7` coverage and a full BSR-then-RTS round-trip test
- The three planned corrections: `test_cpu_bra.c`'s and
  `test_cpu_bcc.c`'s own `0x6100` (BSR) regression tests, and
  `test_cpu_instruction_cycle.c`'s own `0x4E75` (RTS) example opcode

### Excluded

- DBcc, Scc (related Program Control mnemonics, distinct encodings)
- JMP, JSR (unconditional jumps/calls using full effective-address
  modes, not PC-relative displacement - a different mechanism)
- RTE, RTD (RTE needs privileged/exception-frame semantics not yet
  modeled; RTD is 68010+, out of scope for MC68000)
- Any memory-addressing-mode form of anything
- Odd-`pc`/odd-stack-address (Address Error) checking — unchanged
  posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0020 (frozen) — the PC-relative branch mechanism BSR reuses. R0003
(frozen) — `am_memory_write32`, whose own doc comment already
anticipated this Release's own use. R0004 (frozen) — the deferred
A7-accessor note this Release resolves.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cross-checked directly (multiple independent sources) for BSR's
  encoding (identical shape to BRA/Bcc), RTS's exact opcode (`0x4E75`),
  and the precise rule for what address BSR pushes ("the address of
  the opcode following the BSR," matching Bcc's own not-taken formula
  exactly)

---

# 7. Outputs

- Two new table entries correctly decoding BSR and RTS, including the
  stack push/pop, the user/supervisor A7 selection, and the
  non-partial-update failure discipline
- Two new public accessor functions with their own dedicated tests
- `tests/machine/test_cpu_bsr_rts.c`: new file, 61 checks (1190 total
  across all eighteen suites)
- Three files corrected in place (`test_cpu_bra.c`, `test_cpu_bcc.c`,
  `test_cpu_instruction_cycle.c`), each for a distinct, documented
  reason
- All fourteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add am_cpu_get_a7/set_a7 declarations, BSR/RTS
                    opcode constants)

src/machine/
    am_cpu.c      (add am_cpu_get_a7/set_a7, handle_bsr, handle_rts,
                    2 table rows)

tests/machine/
    test_cpu_bsr_rts.c            (new file, 61 checks)
    test_cpu_bra.c                (corrected: 0x6100 is BSR's own
                                    real opcode now)
    test_cpu_bcc.c                (same correction)
    test_cpu_instruction_cycle.c  (corrected: RTS's own opcode is real
                                    now; swapped its "legally defined
                                    but undecoded" example to TRAP #0)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all fourteen other pre-R0022 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0022 is considered complete when:

- `aminds_machine` and all eighteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_bsr_rts` (61 checks) passes, including the
  full BSR-then-RTS round-trip test confirming both `pc` and the
  active stack pointer are exactly restored;
- all fourteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all fourteen other pre-R0022 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- both BSR's and RTS's failure paths (a push/pop to an out-of-range
  address) are confirmed to leave `cpu` completely unmodified (full
  `memcmp`, not just a `pc`-unchanged check);
- both the user-mode (`usp`) and supervisor-mode (`ssp`) A7 selection
  paths are independently verified for `am_cpu_get_a7`, `am_cpu_set_a7`,
  BSR, and RTS - not assumed to generalize from testing only one mode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0021's checks, `test_cpu_bsr_rts`'s 61-check suite,
the three corrected suites, and the static allocation check — all
passing (1190 total). Given `BSR` with displacement byte `0x20` at
`pc = 0x00000010` and `usp = 0x00000200`, executing it leaves
`pc = 0x00000032` and `usp = 0x000001FC`, with `0x00000012` (the
address just past the BSR instruction) stored at address `0x1FC`.
Executing `RTS` immediately afterward (with `pc` now at the
subroutine's own entry) restores `pc = 0x00000012` and
`usp = 0x00000200` — exactly the state before the call.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_bsr_rts` (see Section
  9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0021: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

DBcc, Scc. JMP, JSR (full effective-address modes, a different
mechanism). RTE, RTD. Any memory-addressing-mode form of anything. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With BRA, all fourteen conditional
Bcc, and now BSR/RTS complete, the Program Control family's
PC-relative branching mechanism is fully saturated. Candidates: DBcc/
Scc (share condition evaluation with Bcc but have their own distinct
decrement-and-branch or set-byte effects); or memory-addressing modes
(a genuinely larger architectural step - full effective-address
computation, likely needing a new ADR, and the prerequisite for JMP/
JSR and every non-Dn,Dn instruction form). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0021:

```
releases/
└── R0022_CPU_Program_Control_Bsr_Rts/
    ├── R0022_CPU_Program_Control_Bsr_Rts.md   (this document)
    ├── specs/
    │   ├── bsr_rts_semantics.md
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
