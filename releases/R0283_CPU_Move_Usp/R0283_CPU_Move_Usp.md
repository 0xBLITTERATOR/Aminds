# Release R0283
## CPU Move USP: MOVE An,USP, MOVE USP,An

**Release ID:** R0283
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0283 implements `MOVE An,USP` and `MOVE USP,An` — the smallest of
the five real MC68000 `MOVE to/from SR/CCR/USP` forms, confirmed via
Gate 0 research to require zero effective-address decoding (pure
register-to-register). The other four forms (`MOVE <ea>,CCR`,
`MOVE SR,<ea>`, `MOVE <ea>,SR`) each require general `<ea>` decoding
this codebase has never abstracted into a shared dispatcher —
deliberately deferred to their own future Releases, following this
project's own established "one mnemonic-shape per Release" discipline
(most recently: R0268/R0282 splitting the CCR-immediate and
SR-immediate forms despite a one-bit encoding difference). This is
the forty-fourth Release executed under the CPU Architecture Release
Optimization Protocol, and the fifth Release extending R0279's own
exception-architecture line of work.

---

# 2. Architectural Rationale

**Bundled as an exact-inverse pair**, mirroring BSR+RTS (R0022) and
ILLEGAL+RTE (R0279): `MOVE An,USP` and `MOVE USP,An` are structural
opposites of the same mechanism, and a round-trip test
(`test_move_an_usp_then_usp_an_round_trip`) confirms them as exact
inverses directly.

**`usp` is referenced directly, not through the current-mode alias**:
real hardware treats `usp` as a distinct, explicitly-named register
these instructions always target, regardless of the CURRENT
Supervisor state (which is guaranteed set anyway, since the privilege
check already passed by the time either handler's own body runs).
The `An` side, however, DOES go through this codebase's own existing
`read_address_register`/`write_address_register` (R0022/R0029), whose
own `reg==7` resolution already produces the correct real-hardware
semantics for this specific call site: since Supervisor is guaranteed
set, `reg==7` ("A7") correctly resolves to `cpu->ssp` — "the current
stack pointer while privileged." No new register-resolution logic was
needed; the existing alias already does the right thing here,
confirmed by a dedicated test per direction
(`test_move_{an_usp,usp_an}_a7_resolves_to_ssp`).

**Privileged, reusing R0281's own helper unmodified**: both handlers
call `enforce_supervisor_or_raise_privilege_violation` as their own
literal FIRST statement — the fifth and sixth call sites for that
helper, still entirely within `am_cpu.c`, so it remains file-local
`static` per R0282's own established reasoning.

**New test file, not an extension of an existing MOVE test file**:
`tests/machine/test_cpu_move_usp.c` mirrors RTE/TRAP's own
new-file-for-privileged-mechanism precedent, since this is a
genuinely distinct mnemonic shape (privileged, register-only, no
`<ea>`) from the general MOVE.B/W/L family already covered by
`test_cpu_move.c`.

---

# 3. Engineering Goal

Add two new opcode rows that check Supervisor first (raising
Privilege Violation via R0281's own helper if clear), then move a
value between an address register (resolved through the existing
A7-aliasing helpers) and `cpu->usp` directly, with `pc += 2`.

---

# 4. Scope

### Included

- 2 new opcode constant pairs (`AM_CPU_OPCODE_MOVE_AN_USP_MASK`/
  `MATCH`, `AM_CPU_OPCODE_MOVE_USP_AN_MASK`/`MATCH`)
- 2 new private handlers (`handle_move_an_usp`, `handle_move_usp_an`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_move_usp.c` (22 tests)

### Excluded

- `MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR` — each requires
  general effective-address decoding, deliberately deferred to their
  own future Releases (see Section 15)
- Privilege enforcement on any instruction other than the two here
  and RTE (R0281) — `MOVE <ea>,SR`, `RESET`-as-instruction, `STOP`
  remain unimplemented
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

R0022/R0029 (`read_address_register`/`write_address_register`, the
A7-aliasing helpers) — reused verbatim, zero modification. R0281
(Privilege Violation) — the `enforce_supervisor_or_raise_privilege_
violation` helper reused verbatim, zero modification.

---

# 6. Inputs

- R0282's own Release Document, Section 15 ("Next Release") — names
  `MOVE to/from SR/CCR/USP` as "privilege enforcement ready... via
  R0281's own helper once implemented"
- A dedicated Gate 0 background research pass: confirmed real
  MC68000 encodings and privilege status for all five MOVE-SR/CCR/USP
  forms (cross-checked against this codebase's own already-frozen
  R0281 doc comment, which independently corroborates the privileged-
  instruction list); confirmed no shared `<ea>`-dispatcher exists in
  this codebase (every addressing form is its own copy-adapted
  handler, per the MOVEA/CLR/NOT precedent); confirmed
  `read_address_register`/`write_address_register`'s own `reg==7`
  resolution is directly reusable and correct for this call site
  without new logic; recommended splitting the five-form family
  across multiple Releases, citing R0268/R0282's own CCR/SR split as
  precedent; a proactive collision grep for the `0x4E60`-`0x4E6F`
  range
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVE An,USP` and `MOVE USP,An` correctly decoded and wired, each
  enforcing Supervisor via R0281's own helper
- `tests/machine/test_cpu_move_usp.c` — 22 tests, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 2 opcode constant pairs)

src/machine/
    am_cpu.c        (add 2 handlers adjacent to the SR-immediate
                     handlers, 2 table rows, entry-count comment bump)

tests/machine/
    test_cpu_move_usp.c    (NEW FILE, 22 tests)

CMakeLists.txt   (new test_cpu_move_usp executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0283 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0283 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 22 new tests pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per direction confirms basic register-to-register
  correctness with `pc += 2`;
- a dedicated test per direction confirms `reg==7` (A7) correctly
  resolves to `ssp` via the existing alias helpers;
- a dedicated test per direction confirms Privilege Violation fires
  correctly when Supervisor is clear, with the target register/`usp`
  left completely untouched and the pushed pc equal to the
  instruction's own unadvanced address;
- a dedicated round-trip test confirms the pair are exact inverses;
- a dedicated determinism test per direction.

### Note: forty-fourth consecutive Release, clean on first run

All 22 new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_move_usp`'s own 22 tests,
all passing. Given `cpu->sr = Supervisor`, `cpu->a[3] = 0xCAFE00`,
and the opcode `MOVE A3,USP` at `pc`: executing it leaves
`cpu->usp = 0xCAFE00`, `cpu->a[3]` unchanged, `pc += 2`. Given
`cpu->sr = 0x0000` (Supervisor clear) and either opcode: executing it
raises Privilege Violation (vector 8) instead, leaving the target
register/`usp` completely untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move_usp` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass:
  encoding/privilege confirmation for all five MOVE-SR/CCR/USP forms,
  confirmation of the "no shared `<ea>` dispatcher" architectural
  fact, confirmation of direct helper reusability, a multi-Release
  split recommendation citing established precedent, and a proactive
  collision grep — all performed before any handler code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — a named, anticipated
  extension of ADR-0009's own primitive via R0281's own helper — see
  `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR` (each its own future
Release). Privilege enforcement on any instruction other than these
two and RTE. Address Error, Interrupts/autovectoring. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Gate 0 research for this
Release proposed a concrete ordered plan for the remaining four
`MOVE to/from SR/CCR` forms, citing R0261's own MOVEA precedent
(24-handler, both-sizes, 12-source-form single Release) as the sizing
reference: **R0284 — `MOVE <ea>,CCR`** (12 source-`<ea>` forms,
unprivileged, mechanically copy-adapted from the MOVEA family's own
source-`<ea>` template); **R0285 — `MOVE <ea>,SR`** (the same 12
source-`<ea>` forms, privileged, full-16-bit write, reusing R0281's
own helper — kept adjacent to R0284 so the freshly-built source-`<ea>`
pattern is reused immediately); **R0286 — `MOVE SR,<ea>`** (8
destination-`<ea>` forms matching CLR's own established destination
set, unprivileged, deliberately placed last since it raises one open
question the R0283 Gate 0 explicitly declined to resolve with
confidence: whether real MC68000 silicon performs CLR's own
documented discarded-read-before-write bus quirk for this
instruction's own memory destinations too — that Release's own Gate 0
should investigate this specifically rather than copy CLR's pattern
uncritically). Other standing candidates unrelated to this family:
Address Error, Interrupts/autovectoring (ADR-0009's own two remaining
candidates), MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM,
`RESET`/`STOP` as real instructions (also privileged, same R0281
helper applies).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0283_CPU_Move_Usp/
    ├── R0283_CPU_Move_Usp.md
    ├── specs/
    │   ├── move_usp_semantics.md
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
