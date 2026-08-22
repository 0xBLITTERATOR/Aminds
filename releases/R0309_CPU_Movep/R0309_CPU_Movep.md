# Release R0309
## CPU MOVEP.W/.L, both directions

**Release ID:** R0309
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0309 implements `MOVEP.W`/`MOVEP.L`, both directions — an entirely
unrelated mnemonic from `MOVEM` despite the naming similarity: a
BYTE-INTERLEAVED transfer between a data register and Memory, where
each byte occupies its own separate 16-bit-spaced Memory location.
This is the seventieth Release executed under the CPU Release
Optimization Protocol, and closes out the last named "not yet
started" mnemonic this codebase's own milestone tracking has carried
since early in the CPU Architecture milestone.

---

# 2. Architectural Rationale

**A verified-not-guessed encoding**: cross-checked directly against
Musashi's own compact opcode table before any constant was written,
the same discipline R0304's/R0306's own explicit lessons established.
The four MASK/MATCH pairs were derived programmatically, bit-by-bit,
from Musashi's own table strings, then re-verified by hand — fixed
top nibble `0000`, `Dx` in bits 11-9, a fixed marker bit at bit 8, a
2-bit opmode field at bits 7-6 encoding direction and size together
(`00`=read/word, `01`=read/long, `10`=write/word, `11`=write/long),
fixed `001` at bits 5-3, `Ay` in bits 2-0. MASK `0xF1F8` for all four
forms.

**No new addressing-mode mechanism**: MOVEP always uses exactly ONE
addressing mode, `(d16,Ay)` — the same Address Register Indirect with
Displacement mechanism this codebase has already proven many times
over (R0037 and every DI-form handler since). `pc` always advances by
`+4` (opcode word + one displacement extension word) for both sizes —
unlike MOVEM, there is no register-list mask, so no second extension
word exists at any point.

**The genuinely new mechanism**: byte-interleaved transfer. `.W`
moves two bytes (high byte at `ea`, low byte at `ea+2`); `.L` moves
four bytes (most-significant-first, at `ea`/`ea+2`/`ea+4`/`ea+6`) —
confirmed byte-for-byte against Musashi's own `movep, .., re/er, .`
handlers, not assumed from the word-size shape. The read direction's
own `.W` form PRESERVES the destination register's own upper word
(matching MOVE.W's own R0009 partial-width idiom); `.L` replaces the
entire register, since all 32 bits are supplied. MOVEP never touches
the CCR.

**A genuine first for this codebase**: this is the first CPU handler
in this codebase's own history to call `am_memory_write8` directly —
every prior byte-sized write handler wrote a byte as part of a wider
partial-width register update (`cpu->d[reg] = (cpu->d[reg] & mask) |
byte`), never a standalone byte-granular Memory write. `am_memory_
write8`'s own doc comment in `am_memory.h` (which stated "not called
by any CPU handler" since R0027) is corrected by this Release to name
MOVEP as its first real caller.

**A self-caught test-setup arithmetic mistake**: the first draft of
the mid-transfer-failure test placed the addressing register directly
at the intended boundary address while forgetting the test's own
non-zero displacement extension word was still in effect, shifting
the actual effective address away from the intended boundary. Caught
on the first test run (a single check failed exactly where expected)
and corrected by zeroing the displacement for that specific test.

---

# 3. Engineering Goal

Add four new opcode rows (`MOVEP.W`/`MOVEP.L`, both directions),
proving the byte-interleaved transfer mechanism and closing out the
last remaining named "not yet started" mnemonic in this codebase's
own milestone tracking.

---

# 4. Scope

### Included

- 4 new opcode constant pairs (`AM_CPU_OPCODE_MOVEP_W_ER_MASK`/
  `MATCH` through `AM_CPU_OPCODE_MOVEP_L_RE_MASK`/`MATCH`)
- 4 new private handlers (`handle_movep_w_er`, `handle_movep_l_er`,
  `handle_movep_w_re`, `handle_movep_l_re`)
- 4 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_movep.c` (33 checks)
- Correction of `am_memory_write8`'s own stale doc comment in
  `am_memory.h`

### Excluded

- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind
- Custom Chips / real peripheral emulation of any kind — MOVEP's own
  historical purpose (talking to 8-bit-wide peripheral chips) is
  acknowledged in the doc comment but remains entirely out of scope

---

# 5. Dependencies

`read_address_register` (R0022, reused unchanged for the `(d16,Ay)`
addressing computation). `am_memory_read8`/`write8` (R0027, the write
side reused for the first time by a real CPU handler). Musashi (the
approved secondary cross-check reference), consulted directly for
this Release's own encoding and semantics before any constant was
written.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own longstanding tracking list, naming
  MOVEP as the sole remaining "not yet started" mnemonic
- Musashi's own cached opcode table and `M68KMAKE_OP(movep, ...)`
  handler source, consulted directly at Gate 0
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVEP.W`/`MOVEP.L`, both directions, correctly decoded and wired
- `tests/machine/test_cpu_movep.c` — 33 checks, all passing
- `am_memory_write8`'s own doc comment corrected
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 4 opcode constant pairs, inserted after
                     R0308's own MOVEM_L_RE_AL block, before SBCD's
                     own block)
    am_memory.h     (am_memory_write8's own doc comment corrected)

src/machine/
    am_cpu.c        (add 4 handlers adjacent to handle_movem_l_re_al;
                     4 table rows; entry-count comment bump
                     1161 -> 1165)

tests/machine/
    test_cpu_movep.c   (NEW FILE, 33 checks)

CMakeLists.txt   (new test_cpu_movep executable + verify target
                  wiring)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `src/machine/am_memory.c`,
`docs/adr/` (no new ADR), and every other pre-R0309 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0309 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 33 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `src/machine/am_memory.c` is empty;
- a dedicated test confirms the two/four interleaved bytes assemble
  correctly, most-significant-first, for both sizes and both
  directions;
- a dedicated test confirms the read direction's own `.W` form
  preserves the destination register's own upper word, while `.L`
  replaces the entire register;
- a dedicated test confirms signed-displacement handling;
- a dedicated test confirms the disclosed non-atomic mid-transfer
  failure policy (a byte already committed before a later failure
  remains committed);
- a dedicated test confirms MOVEP never touches the CCR;
- misdecode regression tests confirm no collision between the four
  MOVEP forms themselves or against ORI.B's own opcode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_movep`'s own 33 checks,
all passing. Given `cpu->a[0] = 0x100`, memory holding `0x12` at
`0x110` and `0x34` at `0x112`, and a zero displacement of `+16`:
executing `MOVEP.W (d16,A0),D1` leaves the low word of `cpu->d[1] =
0x1234`, with `cpu->d[1]`'s own upper word unchanged.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_movep` (see Section
  9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Musashi's own opcode table and handler
  source consulted directly; encoding derived programmatically and
  re-verified by hand)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — both
  mechanisms sanity-checked via a standalone debug program before the
  full test file was written; one test-setup arithmetic mistake
  caught on the first test run and corrected; full `verify` target
  confirmed zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Address Error, Interrupts/autovectoring. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work. No Custom Chips / real peripheral emulation.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: Address
Error (vector 3, a materially larger Release touching every fallible
Memory-access handler), Interrupts/autovectoring (blocked until the
Machine Timing milestone). With this Release, every named mnemonic
this codebase's own milestone tracking has carried is now at least
minimally addressed — remaining scope is exception architecture and
timing-blocked work only.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0309_CPU_Movep/
    ├── R0309_CPU_Movep.md
    ├── specs/
    │   ├── movep_semantics.md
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
