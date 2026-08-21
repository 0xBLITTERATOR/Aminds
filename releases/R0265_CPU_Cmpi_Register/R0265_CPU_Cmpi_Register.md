# Release R0265
## CPU Compare Immediate Register: CMPI.B/.W/.L Dn

**Release ID:** R0265
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0265 opens the immediate-group opcode nibble (top nibble `0000`) for
the FIRST time in this codebase's own history: `CMPI.B/.W/.L #imm,Dn`,
scoped Dn-only. This corrects a genuine ambiguity surfaced during a
Gate 0 research pass for what looked at first glance like a redundant
mnemonic: the codebase already implements `CMP.B/.W/.L #imm,Dn` — but
that is CMP's own GENERAL opcode with its EA field set to immediate
mode, a real and independently legal 68000 encoding, NOT CMPI's own
dedicated opcode. Both exist separately on real hardware. This is the
twenty-sixth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

CMPI's own opcode nibble (`0000`) has never been touched by any prior
Release — every mnemonic implemented so far (MOVE, ADD, SUB, CMP, AND,
OR, EOR, ADDQ, SUBQ, LEA, PEA, Bit Manipulation's own dynamic forms,
Shift/Rotate, TST, MOVEA, ADDA, SUBA, CMPA, CLR, NOT) lives under a
different top nibble. Bit Manipulation's own IMMEDIATE-bit-number
forms (BTST/BCHG/BCLR/BSET `#imm,<ea>`, R0254-R0257) DO live inside
top nibble `0000`, but at top byte `0x08` — a structurally adjacent
but distinct region from CMPI's own `0x0C`, confirmed non-colliding by
direct bit comparison before writing any code.

**Genuinely different from the already-implemented "CMP #imm,Dn"
shape**: `AM_CPU_OPCODE_CMP_{B,W,L}_IMM_DN` (R0015-era) is CMP's own
GENERAL opcode (top nibble `0xB`) with its own EA field set to
immediate addressing mode (mode=111, reg=100) — immediate IS a legal
source for CMP's own general opcode on real hardware, so this is a
genuine, independently-decoded encoding, not a placeholder or a bug.
CMPI is a WHOLLY SEPARATE, dedicated opcode (top nibble `0000`,
specifically byte `0x0C`) that real assemblers conventionally emit for
"CMP #imm,Dn" source syntax. This was verified directly, not assumed
from the similar surface effect — Gate 0 research initially raised the
question of whether CMPI might already be implemented under a
different name, and direct inspection of the encoding confirmed it
was not.

**Scoped conservatively, per the Release Optimization Protocol's own
"scope conservatively when genuinely new architecture is introduced"
clause**: only Dn-only, all three sizes, this Release. CMPI's own
memory `<ea>` destination forms (CMPI reads but never writes back,
so its own memory forms are structurally simpler than CLR's/NOT's own
just-closed gap — but still deferred), and the sibling immediate-group
mnemonics ADDI/SUBI/ANDI/ORI/EORI (each of which DOES write back to
its own destination, a genuinely different concern from CMPI's own
"never writes" shape) and ANDI/ORI/EORI to CCR/SR (a smaller,
self-contained mechanism with its own privilege considerations for the
SR variant) are all deliberately deferred to their own future
Releases, once this Release's own opcode-shape and immediate-fetch
groundwork is proven.

**CCR: identical to ordinary CMP's own established formula** — N/Z/V/C
set from `Dn - immediate`, X unaffected. Reused verbatim from
`handle_cmp_l_imm_dn`'s own formula, since CMPI's own real-hardware
flag behavior is identical to ordinary CMP's. The only genuinely new
thing this Release introduces is the opcode SHAPE (destination
register in bits 2-0, not bits 11-9, since CMPI has no separate
source-register field the way CMP's general opcode does) and its own
immediate-fetch sequencing — not a new flag formula.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for the `0x0C` opcode byte.
Found ZERO existing constants or handlers anywhere in this range.

**No pre-existing regression tests required updating** — a further
exhaustive grep across the entire test tree for all three of this
Release's own new MATCH values found zero collisions, continuing
R0264's own recently-established pattern of proactively verifying this
rather than assuming it.

---

# 3. Engineering Goal

Extend the opcode dispatch table with three handlers (1 mnemonic × 3
sizes, Dn-only) that fetch an immediate operand and compare it against
a data register, setting N/Z/V/C from the subtraction, never writing
the register back — reusing CMP's own already-proven flag formula and
immediate-fetch idiom verbatim, with a new opcode shape.

---

# 4. Scope

### Included

- 3 new `AM_CPU_OPCODE_CMPI_{B,W,L}_DN_MASK`/`MATCH` constant pairs
- 3 new private handlers
- 3 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_cmp.c` extended in place — 12 new tests

### Excluded

- CMPI's own memory `<ea>` destination forms — deferred to a future
  Release
- ADDI/SUBI/ANDI/ORI/EORI (the sibling immediate-group mnemonics,
  each of which writes back to its own destination — a genuinely
  different concern from CMPI's own never-writes shape)
- ANDI/ORI/EORI to CCR/SR (a smaller, self-contained mechanism with
  its own privilege considerations)
- CMPM (a structurally distinct, still-unscoped mnemonic)
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0015 (frozen) — CMP's own flag formula and immediate-fetch idiom,
reused verbatim. R0254-R0257 (frozen) — Bit Manipulation's own
immediate-bit-number forms, confirming top byte `0x08`'s own boundary
and non-collision with CMPI's own `0x0C`.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own investigation, which surfaced and
  resolved the "is CMPI already implemented under the CMP-immediate-
  EA name" ambiguity by direct encoding-level inspection before any
  code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 3 new table entries correctly decoding `CMPI.B/.W/.L #imm,Dn`
- `tests/machine/test_cpu_cmp.c` — 12 new tests, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 3 opcode constant pairs)

src/machine/
    am_cpu.c        (add 3 handlers, 3 table rows)

tests/machine/
    test_cpu_cmp.c     (12 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0265 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0265 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 12 new checks-worth of tests in `test_cpu_cmp` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_cmp.c` among test
  files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms CMPI's own opcode never collides with the
  already-implemented CMP-general-immediate-EA shape, using an
  operand pair where the two would be observably distinguishable;
- a dedicated test confirms CMPI reuses CMP's own already-established
  V-flag boundary verbatim;
- a dedicated test confirms Dn is never written back.

### Note: twenty-sixth consecutive Release, clean on first run

All 12 new checks-worth of tests in `test_cpu_cmp` passed on the first
build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_cmp`'s own extended
totals, all passing. Given `D3 = 0x1234000A` and `CMPI.B #5,D3`
executed, `D3` remains completely unchanged (including its own upper
24 bits), `pc` advances by exactly 4, and Z is clear (10 - 5 = 5,
nonzero) — the same "compute for flags only, never store" discipline
`handle_cmp_l_dn_dn`'s own spec already established, now reached
through a wholly different opcode encoding.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  investigation, which surfaced and resolved the "is this already
  implemented under a different name" ambiguity by direct
  encoding-level inspection, a proactive collision-check grep across
  both the source tree and the entire test tree, all performed before
  any code was written)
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

CMPI's own memory `<ea>` forms. ADDI/SUBI/ANDI/ORI/EORI. ANDI/ORI/EORI
to CCR/SR. CMPM. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ADDI/SUBI/ANDI/ORI/
EORI Dn-only (batching aggressively behind CMPI's own now-proven
immediate-group opcode-shape pattern, each adding its own genuinely
new write-back concern), CMPI's own memory `<ea>` forms, ANDI/ORI/EORI
to CCR/SR (a small, self-contained mechanism), Shift/Rotate's own
Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's
own still-open Memory `<ea>` forms, or — the comprehensive status
assessment's own single highest-significance finding — beginning
general exception/interrupt architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0265_CPU_Cmpi_Register/
    ├── R0265_CPU_Cmpi_Register.md
    ├── specs/
    │   ├── cmpi_semantics.md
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
