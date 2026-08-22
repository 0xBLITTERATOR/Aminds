# Release R0306
## CPU MOVEM.W `<ea>`,register-list (memory-to-register, word size)

**Release ID:** R0306
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0306 implements `MOVEM.W <ea>,register-list` — the memory-to-
register direction, word size only, across eight addressing forms.
This is this codebase's own FIRST genuinely new mechanism since
DIVU's/DIVS's own R0304 trap-vs-abort split: an instruction that
transfers a VARIABLE NUMBER of registers (0 to 16) in one execution,
selected by a 16-bit register-list mask. This is the sixty-seventh
Release executed under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**A verified-not-guessed encoding, learning directly from R0304's own
lesson**: cross-checked directly against Musashi's own opcode table
and `M68KMAKE_OP(movem, 16, er, ...)` handlers (the approved secondary
reference) before writing any constant. Two entries were verified
byte-for-byte against Musashi's own explicit fixed-pattern table rows
before trusting the general derivation rule for the rest: `MOVEM.W
<ea>,list (pcdi) = 0x4CBA` and `(pcix) = 0x4CBB`, both confirmed
exact matches. This directly resolves the open question R0304's own
doc comment left explicit: an earlier attempt within this same
session to recall MOVEM's own base opcode (`0x4880`) from memory was
already caught and discarded (it belonged to EXT.W); this Release
confirms structurally that mode `000` (Dn-direct) genuinely lies
outside MOVEM's own legal `<ea>` set, so no collision ever existed —
MOVEM's own usable range starts at mode `010` (`0x4C90`).

**A different MASK/MATCH shape than CHK/MULU/DIVU**: MOVEM has no
destination-register field of its own (bits 11-9 are part of a fixed
10-bit prefix, not a wildcarded `Dx`), so its encoding follows PEA's/
JMP's own established shape (`0xFFF8` for AI/PI/DI/IX, `0xFFFF` for
AW/AL/PCDI/PCIX) rather than CHK's/MULU's/DIVU's own `0xF1F8`/
`0xF1FF` shape.

**PD deliberately excluded, for a genuinely different reason than
CHK's/MULU's/DIVU's own An-direct exclusion**: predecrement is not a
legal `<ea>` for the READ direction at all on real hardware —
confirmed directly via Musashi's own opcode table, which has no
`movem 16 er pd` row (only `movem 16 re pd`, the write direction).

**Two-extension-word ordering, a genuine first**: the register-list
mask is read as the FIRST extension word (`pc+2`), before any `<ea>`-
specific extension word (which moves to `pc+4`). Every prior
addressing-mode extension in this codebase placed its own single
extension word immediately after the opcode. PCDI's/PCIX's own PC-
relative base is therefore `pc+4` (the address of the ea's own
extension word), not `pc+2` — verified directly against Musashi's own
`m68ki_get_ea_pcdi`, which captures `REG_PC` only after the register-
list word has already advanced it internally.

**A genuinely new atomicity question, resolved and disclosed
explicitly**: every prior instruction in this codebase leaves `cpu`
completely unchanged on any failure. MOVEM can perform up to sixteen
separate fallible reads in one execution, and on real MC68000
hardware a failure partway through does NOT roll back registers
already loaded — the instruction is genuinely non-atomic at the
per-register level. This Release makes the same choice, disclosed
explicitly: registers transferred before a mid-loop failure remain
transferred. `pc` and postincrement's own `An` update remain fully
atomic (committed only on full success), matching Musashi's own
`AY = ea;` placement after its own transfer loop, not per-iteration.

**A second shell-quoting bug of the same class R0284 already
documented**: the first `verify` attempt failed with a shell syntax
error from an unescaped literal parenthesis in this Release's own new
`COMMAND ... echo` string — the same class of bug R0284's own `<ea>`
lesson already flagged (any literal shell metacharacter in a
shell-executed `COMMAND` string breaks it), just a different specific
character this time. Fixed by removing the parentheses from the echo
text, following every other echo string in this file's own
established convention of plain, metacharacter-free text.

---

# 3. Engineering Goal

Add eight new opcode rows (`MOVEM.W <ea>,register-list`, memory-to-
register direction, word size), proving the register-list decode and
multi-register transfer loop mechanism before extending to long size
and the write direction in future Releases.

---

# 4. Scope

### Included

- 8 new opcode constant pairs (`AM_CPU_OPCODE_MOVEM_W_ER_AI_MASK`/
  `MATCH` through `AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MASK`/`MATCH`)
- 2 new file-local shared helpers (`movem_w_write_register`,
  `movem_w_er_transfer`)
- 8 new private handlers (`handle_movem_w_er_ai` through
  `handle_movem_w_er_pcix`)
- 8 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_movem.c` (40 checks)

### Excluded

- `MOVEM.L` — extends the identical mechanism to 32-bit transfers, no
  new mechanism of its own (confirmed by direct inspection of
  Musashi's own `movem, 32, er, ...` handlers, structurally identical
  to the word-size ones), deliberately deferred
- The WRITE direction (register-to-memory) — introduces
  predecrement's own REVERSED register-list bit order as a genuinely
  distinct sub-mechanism (`REG_DA[15-i]` in Musashi's own `re, pd`
  handlers), deliberately deferred to its own future Release
- `MOVEM.W (An)+,...` reading past the predecrement form — not
  applicable to this Release's own read-direction scope
- `MOVEP` — an entirely unrelated mnemonic (byte-interleaved I/O-port
  transfer, no register-list mechanism), not bundled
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

`read_address_register`/`write_address_register` (R0022/R0025/R0029,
reused for An access including A7-aliasing correctness). The
extension-word-decode idioms every prior addressing-mode extension in
this codebase established (DI/IX/AW/AL/PCDI/PCIX), reused unchanged
with a `+2` offset for the register-list word ahead of them. Musashi
(the approved secondary cross-check reference, Manifest's own Emu68/
Musashi policy), consulted directly for this Release's own encoding
and semantics before any constant was written.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`MOVEM`
  named explicitly, with R0304's own explicit warning against
  guessing its encoding from memory)
- Musashi's own cached opcode table and `M68KMAKE_OP(movem, ...)`
  handler source, consulted directly at Gate 0
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVEM.W <ea>,register-list` correctly decoded and wired across
  eight addressing forms (AI, PI, DI, IX, AW, AL, PCDI, PCIX)
- `tests/machine/test_cpu_movem.c` — 40 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 8 opcode constant pairs, inserted after
                     R0305's own DIVS.W IMM block, before SBCD's own
                     block)

src/machine/
    am_cpu.c        (add 2 shared helpers + 8 handlers adjacent to
                     handle_divs_w_imm; 8 table rows; entry-count
                     comment bump 1133 -> 1141)

tests/machine/
    test_cpu_movem.c   (NEW FILE, 40 checks)

CMakeLists.txt   (new test_cpu_movem executable + verify target
                  wiring; COMMENT/echo wording updated - corrected
                  once for a shell-quoting bug, see Section 2)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0306 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0306 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 40 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the register-list bit order (D0..D7 then
  A0..A7) directly, using a multi-register transfer where the order
  is observable;
- a dedicated test confirms each transferred word is sign-extended to
  the full 32-bit register width;
- a dedicated test confirms an empty register list is a genuine
  no-op across every register;
- a dedicated test confirms MOVEM never touches the CCR, even when
  loading a value that would otherwise set Z;
- a dedicated test confirms a mid-loop Memory read failure leaves
  registers already transferred loaded, `pc` unchanged, and the
  source addressing register unchanged;
- a dedicated test confirms postincrement's own `An` update commits
  only after every selected register has been successfully
  transferred, advancing by exactly `2 * (count of transferred
  registers)`;
- one basic correctness test per remaining addressing form (DI, IX,
  AW, AL, PCDI, PCIX) confirms the address computation (including the
  `pc+4` PC-relative base for PCDI/PCIX specifically) and `pc`
  advancement;
- misdecode regression tests confirm no collision with EXT.W's own
  real opcode (`0x4880`) or PEA's own opcode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_movem`'s own 40 checks,
all passing. Given `cpu->a[0] = 0x100`, memory holding `0x1111` at
`0x100` and `0xFFFF` at `0x102`, and a register-list mask selecting
D0 and D2: executing `MOVEM.W (A0),D0/D2` leaves `cpu->d[0] =
0x00001111` and `cpu->d[2] = 0xFFFFFFFF` (sign-extended), with `A0`
itself unchanged.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_movem` (see Section
  9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Musashi's own opcode table and handler
  source consulted directly; two entries verified byte-for-byte
  before trusting the general derivation rule)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — the
  mechanism was sanity-checked via a standalone debug program before
  the full test file was written (learning directly from R0305's own
  address-range-bug lesson); all 40 checks passed on the first test
  run; a shell-quoting bug in `CMakeLists.txt` was caught and fixed on
  the first full `verify` attempt; full `verify` target confirmed
  zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVEM.L. The write (register-to-memory) direction, including
predecrement's own reversed bit order. MOVEP. Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: MOVEM's
own remaining scope (long size, the write direction with its own
predecrement bit-order quirk — each a natural, now de-risked follow-
up given this Release's own verified encoding and mechanism), MOVEP
(a separate, unrelated mechanism), Address Error (vector 3),
Interrupts/autovectoring (blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0306_CPU_Movem_Read_Word/
    ├── R0306_CPU_Movem_Read_Word.md
    ├── specs/
    │   ├── movem_read_word_semantics.md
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
