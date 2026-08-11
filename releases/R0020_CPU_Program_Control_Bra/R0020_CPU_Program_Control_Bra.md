# Release R0020
## CPU Program Control: BRA

**Release ID:** R0020
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0020 decodes and executes BRA (Branch Always) — the CPU Architecture
milestone's first Program Control instruction, and the first
genuinely new *mechanism* since EOR's own register-role reversal
(R0017): PC-relative branching. With ADD, SUB, CMP, AND, OR, and EOR
Dn,Dn now complete at every size (R0019), the register-direct
data-processing family is saturated, and this Release opens the
Program Control family instead.

It continues the Roadmap's CPU Architecture milestone, building on the
opcode dispatch mechanism (ADR-0007) and the CPU-to-Memory direct-call
pattern (ADR-0005) every prior Release has used, now exercised in a
genuinely new way: a handler that itself conditionally reads Memory,
and a pc update computed from a signed displacement rather than a
fixed per-instruction increment.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
whose MASK (`0xFF00`) fixes only BRA's own top byte, leaving the low
byte fully wildcarded so one handler still owns this one mnemonic's
full 256-opcode encoding space (both its byte- and word-displacement
sub-forms). **No new ADR is introduced** — the 15th consecutive
Release reaching this determination, reasoned freshly given this
Release's own two genuinely new facts:

1. **`handle_bra` is the first instruction handler to itself call
   `am_memory_read16`.** Every prior handler either ignored the
   `memory` parameter entirely or (never) needed a second read. This
   is a new *pattern* but not a new *architectural boundary*:
   ADR-0005's "CPU calls Memory directly, not through a Machine Bus"
   is about which **subsystem** talks to Memory, not a literal count
   of call sites inside CPU's own code. A handler is still CPU-
   subsystem code; it calling Memory's own public accessor directly is
   the same boundary ADR-0005 already drew, exercised from a second
   call site rather than only from `am_cpu_execute_instruction`
   itself. The `am_cpu_execute_instruction` doc comment's own prior
   phrasing ("still exactly one caller") is corrected in this Release
   to state this precisely, rather than left to imply something no
   longer quite accurate.
2. **`handle_bra` is the first handler whose post-execution `cpu->pc`
   is not `pc + a compile-time-known constant`.** This is instruction
   *semantics* (BRA's own documented effect: compute a target from a
   base and a displacement), not a change to `am_cpu_execute_instruction`'s
   own contract (it still "fetches, decodes, performs the documented
   effect, returns" - the *effect* a specific instruction performs on
   `cpu->pc` was never architecturally constrained to "add 2," that
   was simply true of every instruction implemented so far).

Neither fact moves ADR-0006 (execution stays a CPU-local primitive,
still not wired into `am_machine_step`) or state ownership (Manifest
Sec 15.6: `cpu->pc` remains CPU's own field, updated by CPU's own
code). See `docs/README.md` for the full reasoning.

`tests/machine/test_cpu_bra.c` is a **new file** (new mnemonic, new
instruction family), with the displacement-computation boundary values
(max/min byte, max/min word) given the same rigor ADD/SUB/CMP's own
V/C boundary matrices received, plus a dedicated test for the first
handler-level failure path (an out-of-range extension-word read).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that unconditionally
branches: reading an 8-bit signed displacement from the opcode's own
low byte, or (when that byte is exactly `0x00`) a 16-bit signed
displacement from a following extension word, and setting `cpu->pc` to
`(address of the opcode word + 2) + displacement` — touching no data
or address register and no condition code bit at all.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_BRA_MASK`/`MATCH` — public constants
- `handle_bra` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_bra.c`, a
  new file with 28 checks across 17 test functions, including
  byte/word displacement boundary coverage and the first
  handler-level-failure regression test in the project

### Excluded

- BSR (Branch to Subroutine — same PC-relative mechanism, but also
  pushes a return address onto the stack, a new mechanism of its own:
  memory *writes* from a handler, and A7/SP semantics not yet
  addressed anywhere in the project — deferred to its own future
  Release)
- The fourteen conditional Bcc variants (same PC-relative mechanism as
  BRA, but also require reading and evaluating CCR condition codes,
  and a genuinely different pc-advance rule when the branch is NOT
  taken — deferred to its own future Release, R0021)
- DBcc, Scc (related Program Control mnemonics sharing condition-code
  evaluation but with their own distinct encodings and effects)
- JMP, JSR, RTS, RTE (other Program Control mnemonics with their own
  addressing-mode and stack requirements)
- Any memory-addressing-mode form of anything — this Release's own
  extension-word read is BRA's own fixed encoding requirement, not a
  general effective-address mechanism
- Odd-`pc` (Address Error) checking — unchanged posture, now also
  reached via a computed rather than merely incremented `pc`
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0019 (frozen) — the dispatch table (ADR-0007) and the fully-saturated
register-direct Dn,Dn instruction set that made Program Control the
natural next family. R0004 (frozen) — `am_memory_read16`, reused
directly for BRA's own extension-word read, the same function
`am_cpu_execute_instruction` already used for the opcode fetch itself.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cross-checked directly (two independent sources) for BRA's exact
  opcode encoding, the displacement byte-vs-word-extension rule, and
  the precise base address the displacement is added to (confirmed:
  "the address of the instruction word plus two," regardless of
  displacement size)

---

# 7. Outputs

- One new table entry correctly decoding BRA, including both its
  byte- and word-displacement sub-forms, computing the correct branch
  target, touching no register or CCR bit, and correctly excluding
  BSR-shaped and Bcc-shaped opcodes
- `tests/machine/test_cpu_bra.c`: new file, 28 checks (1100 total
  across all sixteen suites)
- All fifteen prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- A precise correction to `am_cpu_execute_instruction`'s own doc
  comment, distinguishing "one caller subsystem" (ADR-0005's actual
  concern) from "one call site" (never actually guaranteed, now
  visibly not true)

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add BRA opcode constants; correct the "one caller"
                    phrasing in am_cpu_execute_instruction's doc comment)

src/machine/
    am_cpu.c      (add handle_bra, 1 table row)

tests/machine/
    test_cpu_bra.c   (new file, 28 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all fifteen pre-R0020 test files are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0020 is considered complete when:

- `aminds_machine` and all sixteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_bra` (28 checks) passes;
- all fifteen prior test suites continue to pass unchanged;
- `git diff --stat` on all fifteen pre-R0020 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the byte-displacement boundary values (`+127`, `-128`) and
  word-displacement boundary values (`+32767`, `-32768`) are all
  independently verified, not assumed correct by the formula alone;
- the extension-word-read failure path is confirmed to leave `cpu`
  completely unmodified, the same non-partial-update discipline every
  prior rejection path has honored.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0019's checks, `test_cpu_bra`'s 20-check suite, and
the static allocation check — all passing (1100 total). Given `BRA`
with displacement byte `0x10` at `pc = 0x00000010`, `pc` becomes
`0x00000022` (`base 0x12 + 16`) — not `0x00000012`, the fixed advance
every prior instruction produced. Given displacement byte `0x00` and
an extension word of `0x0100` at `pc = 0x00000040`, `pc` becomes
`0x00000142` — a target no byte-form displacement could reach.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_bra` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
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

As R0001-R0019: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

BSR (deferred, needs its own memory-write mechanism). The fourteen
conditional Bcc variants (deferred to R0021, need CCR condition
evaluation and a not-taken pc-advance rule). DBcc, Scc, JMP, JSR, RTS,
RTE. Any memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document, but strongly indicated: the fourteen
conditional Bcc variants (R0021), reusing this Release's own
PC-relative mechanism and adding CCR condition evaluation - the
natural "second wave" for the Program Control family, the same
pattern EOR.L→EOR.B/W and every arithmetic mnemonic's own `.L`-first
Releases established. BSR (with RTS) is a plausible alternative,
isolated separately since it introduces its own new mechanism (a
handler that writes to Memory, and the project's first real use of the
stack pointer). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0019:

```
releases/
└── R0020_CPU_Program_Control_Bra/
    ├── R0020_CPU_Program_Control_Bra.md   (this document)
    ├── specs/
    │   ├── bra_semantics.md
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
