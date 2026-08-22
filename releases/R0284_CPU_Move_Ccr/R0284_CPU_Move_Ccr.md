# Release R0284
## CPU Move CCR: MOVE <ea>,CCR (all twelve addressing modes)

**Release ID:** R0284
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0284 implements `MOVE <ea>,CCR`, the first of the three remaining
`MOVE to/from SR/CCR` forms R0283's own Gate 0 research ordered:
`MOVE <ea>,CCR` first (unprivileged, general read-only source),
`MOVE <ea>,SR` second (kept adjacent so this Release's own freshly-
built source-`<ea>` pattern is reused immediately), `MOVE SR,<ea>`
last. This is the forty-fifth Release executed under the CPU
Architecture Release Optimization Protocol, and the sixth Release
touching R0279's own exception-architecture line of work (though
this specific Release is unprivileged — its own line of descent is
architectural, not privilege-related: it completes the family R0283
began splitting apart).

---

# 2. Architectural Rationale

**Unprivileged, confirmed by two independent sources**: CCR is
user-accessible on real MC68000 hardware. This is confirmed both
against the Motorola manual directly and against this codebase's own
already-frozen R0281 doc comment, whose own complete eight-instruction
privileged list does not include this form — a cross-check performed
before any code was written, not assumed.

**Fixed destination, full twelve-form source `<ea>`**: unlike a
write-only destination `<ea>` (CLR's own seven data-alterable forms),
a read-only source may legally be any addressing mode, including
An-direct, PC-relative, and immediate — the same twelve-form set
MOVEA's own R0261 source `<ea>` already established. The base opcode
(`0x44C0`) has NO free destination-register field at all (CCR is
fixed, not opcode-selected), unlike MOVEA's own shape, which has a
free bits-11-9 destination-An field.

**Encoding derived by direct cross-check against MOVEA's own already-
frozen constants**: each form's own `MATCH` is `0x44C0` plus the
identical per-mode offset ladder MOVEA's own R0261 doc comment already
established (AI=+0x10, PI=+0x18, PD=+0x20, DI=+0x28, IX=+0x30,
AW=+0x38, AL=+0x39, PCDI=+0x3A, PCIX=+0x3B, IMM=+0x3C), verified
bit-for-bit against MOVEA_W's own already-frozen AW/AL/PCDI/PCIX/IMM
`MATCH` values (`0x3078`/`0x3079`/`0x307A`/`0x307B`/`0x307C`) before
any new constant was written.

**Every handler is a direct copy-adaptation of its own same-suffixed
`handle_movea_w_*` counterpart**: identical addressing-mode decode
and extension-word/PC-advancement shape, with the "decode `reg_dst`,
`write_address_register`" destination step replaced by a fixed
low-byte-into-`sr` write, and the sign-extension step removed (CCR
has no sign, only the low byte is ever used). The value REPLACES CCR
directly — a straight load, distinct from ANDI's/ORI's/EORI's own
R0268 combine-with-current-CCR shape — confirmed by a dedicated
differentiator test.

---

# 3. Engineering Goal

Add twelve new opcode rows that read a word from any legal source
`<ea>` and load its own low byte directly into CCR (replacing, not
combining), preserving the upper system byte of `sr` exactly.

---

# 4. Scope

### Included

- 12 new opcode constant pairs (`AM_CPU_OPCODE_MOVE_CCR_{DN,AN,AI,PI,
  PD,DI,IX,AW,AL,PCDI,PCIX,IMM}_MASK`/`MATCH`)
- 12 new private handlers
- 12 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_move_ccr.c` (36 checks)

### Excluded

- `MOVE <ea>,SR`, `MOVE SR,<ea>` — each its own future Release (see
  Section 15)
- Any privilege enforcement — this form is unprivileged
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

R0261 (MOVEA.W) — the entire twelve-form source-`<ea>` decode
template reused verbatim, per-handler. R0268 (CCR-immediate forms) —
the low-byte-write-into-`sr`, system-byte-preserved idiom reused.

---

# 6. Inputs

- R0283's own Release Document, Section 15 ("Next Release") — names
  this exact scope and ordering
- Direct reading of all twelve `handle_movea_w_*` handlers as the
  copy-adaptation template
- A bit-level cross-check of the derived `MATCH` values against
  MOVEA_W's own already-frozen constants
- A proactive collision grep across the entire header/source/test
  tree for all twelve new `MATCH` values
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVE <ea>,CCR` correctly decoded and wired across all twelve
  addressing modes
- `tests/machine/test_cpu_move_ccr.c` — 36 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 12 opcode constant pairs)

src/machine/
    am_cpu.c        (add 12 handlers adjacent to MOVE USP, 12 table
                     rows, entry-count comment bump)

tests/machine/
    test_cpu_move_ccr.c    (NEW FILE, 36 checks)

CMakeLists.txt   (new test_cpu_move_ccr executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0284 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0284 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 36 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms CCR is REPLACED, not combined via any
  bitwise operator, distinguishing this from the CCR-immediate forms;
- a dedicated test confirms the upper system byte of `sr` is always
  preserved;
- a dedicated test confirms a fallible source read leaves `cpu`
  completely unchanged;
- a dedicated test confirms full isolation (no register or extra
  memory touched beyond the source);
- a dedicated adjacency test confirms no collision with the
  structurally-adjacent Dn-shaped form;
- one basic-correctness test for each of the remaining eleven
  addressing forms, confirming the correct effective address and PC
  advancement per form.

### Note: forty-fifth consecutive Release, one build-system bug caught and fixed

All 36 new checks passed on the first test run. One CMakeLists.txt
authoring bug was caught immediately on the first `verify` build: the
new echo string's own literal `<ea>` was interpreted by the shell as
input redirection, breaking the build with "cannot open ea: No such
file." Corrected to plain "ea" (no angle brackets) in the echo string
only — every doc comment and specification elsewhere in the codebase
continues to use `<ea>` freely, since only shell-interpreted `COMMAND
... echo` strings are affected. Re-verified clean immediately after.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_move_ccr`'s own 36 checks,
all passing. Given a memory word at `(A0)` holding `0xFF15` and
`cpu->sr = 0x0011` (X, C set) beforehand: executing `MOVE (A0),CCR`
leaves `cpu->sr`'s own low byte as `0x15` (X, Z, C) — REPLACING the
prior `0x11`, not combining with it — while the upper system byte
remains exactly whatever it was beforehand.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move_ccr` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct reuse of R0283's own Gate 0
  recommendation; direct reading of all twelve MOVEA_W handlers as
  the copy-adaptation template; a bit-level cross-check of derived
  MATCH values against already-frozen MOVEA_W constants; a proactive
  collision grep)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — one
  authoring-time CMake/shell escaping bug caught and fixed on first
  `verify` run, zero production-code rework required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`MOVE <ea>,SR`, `MOVE SR,<ea>` (each its own future Release). Any
privilege enforcement (this form is unprivileged). Address Error,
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
recommendation, restated here since it remains the natural next step:
**`MOVE <ea>,SR`** — the same twelve source-`<ea>` forms as this
Release, privileged (reusing `enforce_supervisor_or_raise_privilege_
violation`, R0281), full-16-bit write instead of low-byte-only, kept
adjacent to this Release specifically so the freshly-built source-
`<ea>` pattern is reused immediately rather than going stale. After
that, `MOVE SR,<ea>` (8 destination-`<ea>` forms matching CLR's own
established destination set, unprivileged, deliberately last since it
raises one open question — whether real MC68000 silicon performs
CLR's own documented discarded-read-before-write bus quirk for this
instruction's own memory destinations too — that Release's own Gate 0
should investigate specifically). Other standing candidates: Address
Error, Interrupts/autovectoring (ADR-0009's own two remaining
candidates), MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM,
`RESET`/`STOP` as real instructions.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0284_CPU_Move_Ccr/
    ├── R0284_CPU_Move_Ccr.md
    ├── specs/
    │   ├── move_ccr_semantics.md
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
