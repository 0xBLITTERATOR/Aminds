# Release R0289
## CPU Program Control: LINK An,#<displacement>, UNLK An

**Release ID:** R0289
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0289 implements `LINK An,#<displacement>` and `UNLK An` — the
natural next step of R0288's own Program Control family. JMP/JSR
compute a general `<ea>`; LINK/UNLK instead build and tear down a
stack frame using a fixed displacement, a genuinely different
mechanism, deliberately not bundled with JMP/JSR for that reason.
Bundled with EACH OTHER following the same "complementary pair in one
Release" precedent BSR+RTS (R0022), ILLEGAL+RTE (R0279), and JMP+JSR
(R0288) already established. This is the fiftieth Release executed
under the CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

**Occupies a genuinely untouched gap**: `0x4E50`-`0x4E5F`, between
TRAP's own `0x4E40`-`0x4E4F` (R0280) and MOVE USP's own `0x4E60`-
`0x4E6F` (R0283) — confirmed collision-free via a proactive grep
before any code was written.

**Unprivileged**: unlike MOVE USP (which references `usp` directly,
bypassing the current-mode alias — the specific reason it requires
Supervisor mode on real hardware), LINK/UNLK only ever touch "the
current stack" via the ordinary `am_cpu_get_a7`/`set_a7` alias, the
same mechanism BSR/PEA/JSR already use unprivileged.

**LINK's own four ordered steps, with one implementation bug caught
and fixed before commit**: (1) push An's own current value onto the
stack; (2) COMMIT that push's own stack-pointer decrement into the
real A7 unconditionally — the same universal step BSR/PEA/JSR already
perform for every push, regardless of which register is being linked;
(3) separately write An to become the frame pointer (harmlessly
redundant when An is A7, since it re-writes the exact value step (2)
already committed to the same underlying storage); (4) further adjust
A7 by the displacement to reserve frame space. An earlier draft
omitted step (2) for the non-A7 case — meaning step (4)'s own
displacement adjustment would have read a stale, pre-push A7 value.
This was caught and fixed by directly hand-tracing the `LINK A7`
special case (which surfaces the bug immediately, since steps (2) and
(3) then target the same storage) before any test was run, not left
for a failing test to discover.

**UNLK's own step order deliberately does NOT mirror LINK's own steps
byte-for-byte**: the fallible pop is attempted BEFORE any state
mutation (reading from An's own current value as a plain local
address), and only on success are A7 and An updated together —
avoiding a partial-update hazard the naive "collapse the stack first,
then pop" description would introduce. A second genuine implementation
bug was caught and fixed here: an initial version set A7 directly to
An's own restored value, silently overwriting (rather than building
on top of) an earlier, separately-computed adjustment — producing the
wrong final stack pointer specifically for `UNLK A7` (where An and A7
are the same storage). Confirmed via a standalone debug harness and
fixed to re-read the CURRENT A7 (correctly reflecting the just-
completed write) before applying the final `+4` advance.

**A real, hand-verified hardware property, documented rather than
tested as a false round trip**: `LINK A7,#<displacement>` followed
immediately by `UNLK A7` does NOT restore the original stack pointer
— even with displacement `0` — because An and the stack pointer are
the same physical register when An is A7, so UNLK's own final `+4`
step compounds on top of whatever the pop step just wrote there. This
was confirmed directly via a standalone debug harness (starting
`usp=0x300`, ending `usp=0x304` after `LINK A7,#0; UNLK A7`) before
writing any test, and the test file records this explicitly rather
than asserting a false round trip for the A7 case.

---

# 3. Engineering Goal

Add two new opcode rows that push/establish (LINK) or collapse/pop
(UNLK) a stack frame using the ordinary current-mode A7 alias,
correctly handling the self-referential `An == A7` special case in
both directions.

---

# 4. Scope

### Included

- 2 new opcode constant pairs (`AM_CPU_OPCODE_LINK_MASK`/`MATCH`,
  `AM_CPU_OPCODE_UNLK_MASK`/`MATCH`)
- 2 new private handlers (`handle_link`, `handle_unlk`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_link_unlk.c` (26 checks,
  including both A7 special-case tests and a non-A7 round trip)

### Excluded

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

R0022 (BSR/RTS) — the `am_cpu_get_a7`/`set_a7` push/pop alias
mechanism reused verbatim. R0021 (PEA) — the single-value-push
template LINK's own push step follows. R0022/R0029 (`read_address_
register`/`write_address_register`) — the An-register access idiom,
including its own existing `reg==7` resolution, reused verbatim.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`LINK`/
  `UNLK` named explicitly as R0288's own natural next step)
- A dedicated Gate 0 background research pass: bit-level encoding
  derivation and collision check; direct reading of BSR's/PEA's own
  handler bodies as templates; a detailed, step-by-step derivation of
  LINK's own three-step (later corrected to four-step) semantics and
  UNLK's own two-step semantics, including explicit reasoning about
  the `An == A7` self-referential special case and the fallible-pop-
  before-mutation ordering UNLK specifically requires
- Two implementation bugs caught via direct hand-tracing and a
  standalone debug harness, both before any test was written, fixed
  before commit
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `LINK An,#<displacement>` and `UNLK An` correctly decoded and wired
- `tests/machine/test_cpu_link_unlk.c` — 26 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 2 opcode constant pairs)

src/machine/
    am_cpu.c        (add 2 handlers adjacent to MOVE USP's own
                     handlers, 2 table rows, entry-count comment bump)

tests/machine/
    test_cpu_link_unlk.c    (NEW FILE, 26 checks)

CMakeLists.txt   (new test_cpu_link_unlk executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0289 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0289 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 26 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms LINK's own basic effect (push, frame
  pointer, displacement reservation) for a non-A7 register;
- a dedicated test confirms LINK's own `An == A7` special case
  (pushed value is the OLD A7, final A7 reflects both the push AND
  the displacement adjustment applied sequentially to the same
  storage);
- a dedicated test confirms a fallible displacement read or push
  leaves `cpu` completely unchanged;
- a dedicated test confirms UNLK's own basic effect for a non-A7
  register;
- a dedicated test confirms UNLK's own `An == A7` special case (final
  A7 is the restored value PLUS 4, not the restored value alone);
- a dedicated test confirms a fallible pop leaves `cpu` completely
  unchanged, with the pop attempted before any mutation;
- a dedicated LINK-then-UNLK round-trip test (non-A7 register)
  confirms the pair are exact inverses;
- the `LINK A7`/`UNLK A7` non-round-trip property is documented, not
  falsely asserted as a round trip.

### Note: fiftieth consecutive Release, two implementation bugs caught before any test ran

Both implementation bugs (LINK's own missing unconditional A7 commit;
UNLK's own overwrite-instead-of-build-on-top-of ordering) were caught
via direct hand-tracing and a standalone debug harness during
implementation itself — before the test file was even written. All 26
checks in the resulting test file passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_link_unlk`'s own 26
checks, all passing. Given `cpu->a[3] = 0x1000`, `cpu->usp = 0x300`,
and the opcode `LINK A3,#-8`: executing it leaves `cpu->a[3] =
0x2FC` (the frame pointer), `cpu->usp = 0x2F4` (further reserved by
the displacement), and memory at `0x2FC` holding `0x1000` (A3's own
old value). Executing `UNLK A3` from that state restores
`cpu->a[3] = 0x1000` and `cpu->usp = 0x300` exactly.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_link_unlk` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass:
  bit-level encoding derivation and collision check, direct reading
  of BSR's/PEA's own handler bodies, a detailed step-by-step semantic
  derivation for both mnemonics including the `An == A7` special
  case in both directions, and the fallible-pop-before-mutation
  ordering UNLK specifically requires)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — two
  implementation bugs caught and fixed via direct hand-tracing and a
  standalone debug harness BEFORE the test file was written; all 26
  checks passed on the first test run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Address Error, Interrupts/autovectoring. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates for extending
`am_cpu_raise_exception` itself: Address Error (vector 3 — a
materially larger Release touching every fallible Memory-access
handler) and Interrupts/autovectoring (blocked until the Machine
Timing milestone). Other standing candidates: MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, `RESET`/`STOP` as real instructions (privileged,
ready to reuse R0281's own helper), MOVEM/MOVEP/EXG, ADDX/SUBX,
NEG/NEGX, TAS, RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0289_CPU_Program_Control_Link_Unlk/
    ├── R0289_CPU_Program_Control_Link_Unlk.md
    ├── specs/
    │   ├── link_unlk_semantics.md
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
