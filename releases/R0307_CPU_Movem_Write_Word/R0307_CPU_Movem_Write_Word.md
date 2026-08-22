# Release R0307
## CPU MOVEM.W register-list,`<ea>` (register-to-memory, word size)

**Release ID:** R0307
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0307 implements `MOVEM.W register-list,<ea>` — the register-to-
memory (write) direction, word size only, across six addressing
forms. This is the write-direction counterpart to R0306's own read
direction, and the Release this codebase's own "prove the mechanism
first, then extend to the genuinely distinct sub-case" discipline
exists to serve: predecrement's own REVERSED register-list bit order.
This is the sixty-eighth Release executed under the CPU Release
Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding derived by the identical formula R0306 already proved,
with one genuinely different finding stated explicitly rather than
assumed**: the write direction's own general base (`0x4880`, mode
`000`) is the EXACT SAME bit pattern as EXT.W's own real opcode — not
merely structurally excluded the way the read direction's own
distinct base (`0x4C80`) was (which never collided with anything).
This distinction is worth stating precisely: both directions'
mode-`000` slots are permanently EXT.W's own, but for two different
underlying reasons (the read direction's own base literally never
overlapped; the write direction's own base IS the identical bit
pattern). PD's own MATCH (`0x48A0`) was verified byte-for-byte
against Musashi's own explicit fixed-pattern table row before the
general derivation rule was trusted for the rest.

**PI/PCDI/PCIX/IMM confirmed absent, not assumed**: Musashi's own
opcode table has no corresponding write-direction row for any of
these — postincrement is not a legal MOVEM write destination (the
"wrong direction of travel," mirroring the read direction's own PD
exclusion), and PC-relative/immediate are never legal write
destinations for any instruction in this codebase.

**The genuinely distinct sub-mechanism this Release exists to
prove**: predecrement's own REVERSED register-list bit order (bit 0 =
A7, ..., bit 15 = D0) combined with decrement-before-write ordering —
both confirmed directly against Musashi's own `movem, .., re, pd`
handler before any code was written, and re-confirmed via a
standalone debug program before the test file itself was authored. An
earlier debug attempt used the wrong bit-index expectation and caught
its own setup error (A7's default User-mode aliasing) before any test
assertion was committed.

**A subtle correctness question resolved by construction, not by
special-casing**: if the addressing register itself is included in
its own predecrement list, the value written is its own ORIGINAL
pre-instruction value, not a partially-decremented one — verified
directly against Musashi's own code structure (the register file
entry is read fresh each iteration; only the LOCAL `ea` variable is
decremented during the loop, with the real register committed only
after the entire loop completes). This codebase's own implementation
achieves the identical, correct result naturally, simply by reading
the register file directly each iteration and deferring the address-
register commit to the very end — no special-case code was needed,
and this was verified with a dedicated test rather than assumed safe.

---

# 3. Engineering Goal

Add six new opcode rows (`MOVEM.W register-list,<ea>`, register-to-
memory direction, word size), proving predecrement's own genuinely
distinct sub-mechanism and completing MOVEM.W's own full addressing
surface at word size.

---

# 4. Scope

### Included

- 6 new opcode constant pairs (`AM_CPU_OPCODE_MOVEM_W_RE_AI_MASK`/
  `MATCH` through `AM_CPU_OPCODE_MOVEM_W_RE_AL_MASK`/`MATCH`)
- 2 new file-local shared helpers (`movem_w_read_register`,
  `movem_w_re_transfer`) plus 1 predecrement-specific helper
  (`movem_w_re_pd_transfer`)
- 6 new private handlers (`handle_movem_w_re_ai` through
  `handle_movem_w_re_al`)
- 6 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_movem_write.c` (39 checks)

### Excluded

- `MOVEM.L` (both directions) — extends the identical mechanism to
  32-bit transfers, no new mechanism of its own (confirmed by direct
  inspection of Musashi's own `movem, 32, re, ...` handlers,
  structurally identical to the word-size ones), deliberately
  deferred, matching R0306's own scoping
- `PI`, `PCDI`, `PCIX`, `IMM` as write-direction forms — confirmed
  permanently invalid, not merely deferred
- `MOVEP` — an entirely unrelated mnemonic, not bundled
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

R0306 (`MOVEM.W <ea>,register-list`, the read-direction mechanism
this Release mirrors and directly contrasts against). `read_address_
register`/`write_address_register` (R0022/R0025/R0029, reused for An
access including A7-aliasing correctness). Musashi (the approved
secondary cross-check reference), consulted directly for this
Release's own encoding and semantics before any constant was written.

---

# 6. Inputs

- R0306's own doc comment, naming the write direction explicitly as
  the natural next step
- Musashi's own cached opcode table and `M68KMAKE_OP(movem, .., re,
  ...)` handler source, consulted directly at Gate 0
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVEM.W register-list,<ea>` correctly decoded and wired across six
  addressing forms (AI, PD, DI, IX, AW, AL)
- `tests/machine/test_cpu_movem_write.c` — 39 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 6 opcode constant pairs, inserted after
                     R0306's own MOVEM_W_ER_PCIX block, before SBCD's
                     own block)

src/machine/
    am_cpu.c        (add 3 shared helpers + 6 handlers adjacent to
                     handle_movem_w_er_pcix; 6 table rows; entry-count
                     comment bump 1141 -> 1147)

tests/machine/
    test_cpu_movem_write.c   (NEW FILE, 39 checks)

CMakeLists.txt   (new test_cpu_movem_write executable + verify target
                  wiring)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0307 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0307 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 39 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the ascending-order forms' own register-
  list bit order and low-word truncation on write;
- a dedicated test confirms MOVEM never touches the CCR, even writing
  a zero value;
- a dedicated test confirms the disclosed non-atomic failure policy
  for the write direction (writes already committed before a mid-loop
  failure remain committed);
- a dedicated test confirms predecrement's own REVERSED register-list
  bit order directly, by inspecting which value lands at which
  address;
- a dedicated test confirms predecrement decrements BEFORE each
  write, not after;
- a dedicated test confirms the addressing-register-included-in-its-
  own-list case writes the register's own ORIGINAL value;
- a dedicated test confirms predecrement's own `An` commit happens
  only after the entire transfer succeeds;
- one basic correctness test per remaining ascending-order form (DI,
  IX, AW, AL) confirms address computation and `pc` advancement;
- misdecode regression tests confirm no collision with EXT.W's own
  real opcode or the read direction's own rows.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_movem_write`'s own 39
checks, all passing. Given `cpu->a[0] = 0x200`, `cpu->d[0] = 0xAAAA`,
Supervisor mode with `cpu->ssp = 0xBBBB`, and a register-list mask
selecting D0 (bit 15) and A7 (bit 0): executing `MOVEM.W D0/A7,-(A0)`
writes `0xBBBB` at `0x1FE` (A7, processed first per the reversed
order) and `0xAAAA` at `0x1FC` (D0, processed second), leaving
`cpu->a[0] = 0x1FC`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_movem_write` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Musashi's own opcode table and write-
  direction handler source consulted directly; PD's own MATCH
  verified byte-for-byte)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — the
  predecrement mechanism was sanity-checked via two standalone debug
  program runs (the first catching its own setup error) before the
  full test file was written; all 39 checks passed on the first test
  run; full `verify` target confirmed zero regressions across every
  other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVEM.L (both directions). PI/PCDI/PCIX/IMM as write-direction forms.
MOVEP. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `MOVEM.L`
(both directions — the last remaining MOVEM scope gap, now fully
de-risked given both directions' own mechanisms are proven at word
size), `MOVEP` (a separate, unrelated mechanism), Address Error
(vector 3), Interrupts/autovectoring (blocked until the Machine
Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0307_CPU_Movem_Write_Word/
    ├── R0307_CPU_Movem_Write_Word.md
    ├── specs/
    │   ├── movem_write_word_semantics.md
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
