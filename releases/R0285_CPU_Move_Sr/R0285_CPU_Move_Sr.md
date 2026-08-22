# Release R0285
## CPU Move SR: MOVE <ea>,SR (all twelve addressing modes)

**Release ID:** R0285
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0285 implements `MOVE <ea>,SR`, the second of the three-Release plan
R0283's own Gate 0 research proposed, kept directly adjacent to R0284
(`MOVE <ea>,CCR`) specifically so the freshly-built source-`<ea>`
pattern — and R0284's own encoding-derivation-by-cross-check method —
are reused immediately rather than going stale. This is the
forty-sixth Release executed under the CPU Architecture Release
Optimization Protocol, and the seventh Release extending R0281's own
privilege-check helper.

---

# 2. Architectural Rationale

**Encoding derived by direct cross-check against R0284's own already-
frozen constants**: base opcode `0100 0110 11 mmmrrr` = `0x46C0` —
bit 9 (`0x0200`) is the ONLY difference from `MOVE <ea>,CCR`'s own
`0x44C0` base, matching the real Motorola "to CCR" vs "to SR" opmode
selector bit. The identical per-mode offset ladder therefore applies
unchanged. Independently corroborated by this codebase's own already-
frozen CLR/NOT doc comment (R0264), which explicitly names
`0x46C0`-`0x46FF` as "real hardware's own MOVE-to-SR/reserved
territory" — a historical note confirming this territory, not an
actual prior use, verified via grep before any new constant was
written.

**Privileged, reusing R0281's own helper unmodified**: each handler
calls `enforce_supervisor_or_raise_privilege_violation` as its own
literal FIRST statement, before the source `<ea>` is decoded or read
at all — twelve new call sites, still entirely within `am_cpu.c`, so
the helper remains file-local `static` per R0282's own established
reasoning.

**The one genuine semantic difference from MOVE <ea>,CCR (R0284)**:
the FULL 16-bit `sr` is the destination, not just the low byte — the
source word REPLACES `sr` directly with no masking at all, the same
"full `sr` is the operand" shape ANDI's/ORI's/EORI's own R0282
SR-immediate forms already established, including the identical
self-demotion consequence (a source value with Supervisor clear
genuinely demotes the CPU out of Supervisor mode as part of the
instruction's own effect) — confirmed via a dedicated test.

**Every handler is a direct copy-adaptation of its own same-suffixed
`handle_move_ccr_*` counterpart (R0284)**: identical addressing-mode
decode and extension-word/PC-advancement shape, with the privilege
check prepended and the low-byte-into-`sr` write replaced by a
full-word replace.

---

# 3. Engineering Goal

Add twelve new opcode rows that check Supervisor first (raising
Privilege Violation via R0281's own helper if clear), then read a
word from any legal source `<ea>` and REPLACE `sr` with it entirely.

---

# 4. Scope

### Included

- 12 new opcode constant pairs (`AM_CPU_OPCODE_MOVE_SR_{DN,AN,AI,PI,
  PD,DI,IX,AW,AL,PCDI,PCIX,IMM}_MASK`/`MATCH`)
- 12 new private handlers
- 12 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_move_sr.c` (40 checks)

### Excluded

- `MOVE SR,<ea>` — its own future Release, deliberately last per
  R0283's own Gate 0 (see Section 15)
- Privilege enforcement on any instruction other than the ones already
  covered (RTE, ANDI/ORI/EORI #imm,SR, MOVE An,USP/USP,An, and now
  this form)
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

R0284 (`MOVE <ea>,CCR`) — the entire twelve-form source-`<ea>` decode
template reused verbatim, per-handler. R0281 (Privilege Violation) —
the `enforce_supervisor_or_raise_privilege_violation` helper reused
verbatim, zero modification.

---

# 6. Inputs

- R0283's own Release Document, Section 15 ("Next Release") — names
  this exact scope and ordering
- Direct reading of all twelve `handle_move_ccr_*` handlers as the
  copy-adaptation template
- A bit-level cross-check of the derived `MATCH` values against
  MOVE-CCR's own already-frozen constants, independently corroborated
  by R0264's own historical doc-comment note
- A proactive collision grep across the entire header/source/test
  tree for all twelve new `MATCH` values
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVE <ea>,SR` correctly decoded and wired across all twelve
  addressing modes, each enforcing Supervisor via R0281's own helper
- `tests/machine/test_cpu_move_sr.c` — 40 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 12 opcode constant pairs)

src/machine/
    am_cpu.c        (add 12 handlers adjacent to MOVE CCR, 12 table
                     rows, entry-count comment bump)

tests/machine/
    test_cpu_move_sr.c    (NEW FILE, 40 checks)

CMakeLists.txt   (new test_cpu_move_sr executable + verify target
                  wiring; COMMENT/echo wording updated, plain "ea"
                  used per R0284's own shell-escaping lesson)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0285 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0285 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 40 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the full 16-bit `sr` is the operand (Trace
  genuinely set, not just CCR bits);
- a dedicated test confirms a source value with Supervisor clear can
  genuinely demote the CPU out of Supervisor mode;
- a dedicated test confirms a fallible source read leaves `cpu`
  completely unchanged;
- a dedicated adjacency test confirms no collision with the CCR-
  shaped sibling (differing by exactly bit 9);
- a dedicated test per form confirms Privilege Violation fires
  correctly when Supervisor is clear, with the source `<ea>` never
  read and the pushed pc equal to the instruction's own unadvanced
  address;
- one basic-correctness test for each of the remaining eleven
  addressing forms.

### Note: forty-sixth consecutive Release, clean on first run

All 40 new checks passed on the first build/test run — R0284's own
CMakeLists.txt shell-escaping lesson (plain "ea" in echo strings, not
`<ea>`) was applied proactively this time, avoiding a repeat of that
build failure.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_move_sr`'s own 40 checks,
all passing. Given a memory word at `(A0)` holding
`Supervisor|0x0015` and `cpu->sr = Supervisor` beforehand: executing
`MOVE (A0),SR` leaves `cpu->sr = Supervisor|0x0015` exactly — the
FULL word, not just the low byte. Given `cpu->sr = 0x0000`
(Supervisor clear) and any of the twelve forms: executing it raises
Privilege Violation (vector 8) instead, leaving the source `<ea>`
completely unread.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move_sr` (see Section
  9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct reuse of R0283's own Gate 0
  recommendation and R0284's own already-frozen template; a bit-level
  cross-check of derived MATCH values against already-frozen MOVE-CCR
  constants; a proactive collision grep)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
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

`MOVE SR,<ea>` (its own future Release). Privilege enforcement on any
instruction other than what's already covered. Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Per R0283's own Gate 0
recommendation, restated here as the last step of that three-Release
plan: **`MOVE SR,<ea>`** — 8 destination-`<ea>` forms matching CLR's
own established destination set, unprivileged, deliberately placed
last since it raises one open question R0283's own Gate 0 explicitly
declined to resolve with confidence: whether real MC68000 silicon
performs CLR's own documented discarded-read-before-write bus quirk
for this instruction's own memory destinations too — that Release's
own Gate 0 should investigate this specifically rather than copy
CLR's pattern uncritically. Other standing candidates: Address Error,
Interrupts/autovectoring (ADR-0009's own two remaining candidates),
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, `RESET`/`STOP` as real
instructions.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0285_CPU_Move_Sr/
    ├── R0285_CPU_Move_Sr.md
    ├── specs/
    │   ├── move_sr_semantics.md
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
