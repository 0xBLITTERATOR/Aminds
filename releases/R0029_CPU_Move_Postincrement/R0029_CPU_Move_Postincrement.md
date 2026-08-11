# Release R0029
## CPU Move: Postincrement

**Release ID:** R0029
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0029 decodes and executes `MOVE.L (An)+,Dn` — the CPU Architecture
milestone's **first Address Register Indirect with Postincrement**
instruction. Every addressing-mode instruction before this
(R0025-R0028) used plain indirect addressing, where the address
register itself is never modified. This Release introduces a
genuinely new mechanism: the address register is incremented by the
operand's own size (4 bytes, for `.L`) as a defining SIDE EFFECT of
the instruction itself, immediately after a successful access.

Deliberately scoped to `.L` only, read direction only, mirroring
R0025's own "long first" pattern for a brand-new addressing mode.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) and R0025's own destination-Dn role assignment exactly - only
the source mode value changes, from `010` (plain indirect) to `011`
(indirect with postincrement). `MASK = 0xF1F8`, `MATCH = 0x2018`,
derived by incrementing R0025's own already-verified match (`0x2010`)
by exactly `0x0008` - the raw bit-value of a one-step increment in the
3-bit source-mode field. **No new ADR is introduced** — the 24th
consecutive Release reaching this determination, reasoned fresh
despite this being a genuinely new addressing mode (the same care
R0025 itself applied when it was the milestone's first memory-
addressing instruction).

**A new correctness-critical fact, examined explicitly**: this is the
**first instruction that writes a new value back into an opcode-
selected address register**. Every prior addressing-mode instruction
(R0025-R0028) only ever READ an An register's own value via
`read_address_register`; R0022's BSR/RTS always wrote specifically to
A7 via `am_cpu_set_a7` directly, never to an opcode-decoded register.
A naive `cpu->a[reg] = new_value` write would be an out-of-bounds
array write when `reg == 7` - the write-side mirror of R0025's own
read-side risk. A new private helper, `write_address_register`,
resolves this the same way `read_address_register` resolves reads,
and is built for the same kind of reuse: every future addressing mode
that modifies its own An (predecrement, and any future auto-indexing
form) will reuse it rather than re-deriving the A7 write-back case
each time.

**Order of operations is the defining fact of this instruction,
verified explicitly, not assumed**: the address used for the Memory
read is An's value BEFORE any increment; the register is incremented
by 4 ONLY AFTER a successful read. On a failed read, `cpu` is left
completely unmodified - the address register is explicitly NOT
incremented, matching this project's own established non-partial-
update discipline (compute into locals, commit only on success).

**Deliberately deferred, documented explicitly rather than silently
generalized**: on real MC68000 hardware, when the address register
being postincremented is A7 AND the operand size is BYTE, the
increment is 2 instead of 1 (keeping the stack pointer word-aligned -
a well-known hardware quirk). This Release is `.L`-only, where the
increment is uniformly 4 regardless of register - the byte-size A7
exception does not yet apply and must be handled explicitly when
`MOVE.B (An)+,Dn` is eventually implemented.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025+R0026+R0027+R0028+R0029 joint ownership), including a
dedicated test proving R0025's own already-frozen `MOVE.L (An),Dn`
(mode `010`) continues to decode correctly and unaffected by this
Release's own new mode-`011` row - the project's first "two sibling
addressing-mode rows coexist correctly" proof.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that resolves a
source address register's own CURRENT value, fetches a 32-bit value
from Memory at that address, and - only on a successful read - stores
the value into a destination Dn AND increments the source address
register by 4, using a new write-back helper that correctly handles
the A7 alias.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_PI_DN_MASK`/`MATCH` — public constants
- `write_address_register` — one new private shared helper (A7-aware
  address register write-back), the write-side mirror of
  `read_address_register`
- `handle_move_l_pi_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 33 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  dedicated non-collision proof against R0025's own real opcode

### Excluded

- MOVE.B/W (An)+,Dn (this instruction's own byte/word second wave -
  including the A7-specific byte-size +2 increment exception,
  deferred, following the established `.L`-first pattern)
- MOVE.L Dn,(An)+ (the reverse direction - destination via Memory
  write with postincrement, deferred)
- Predecrement addressing (`-(An)`) — a related but distinct
  mechanism (decrements BEFORE the access, not after)
- Displacement, indexed, absolute, and PC-relative addressing modes
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — MOVE's own field layout. R0025 (frozen) —
`read_address_register`, reused unchanged, and the formula this
Release's own match is derived from. R0022 (frozen) — `am_cpu_set_a7`,
reused by the new `write_address_register` helper.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`): the
  general `move 32 d .` row's own legend (`A+-DXWLdxI`) explicitly
  lists `+` (postincrement) as a legal source addressing choice when
  the destination is Dn direct, confirming this instruction's own
  legality; the specifically-named `move 32 pi d` row was confirmed
  (per R0027's own established citation discipline) to name the
  OPPOSITE direction (`MOVE.L Dn,(An)+`), not this one
- Direct algebraic substitution of R0025's own already-verified
  `MOVE.L (An),Dn` formula (`0x2010`) with the postincrement mode
  value, cross-checked bit-position by bit-position

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (An)+,Dn`, including
  the A7-aliasing address read AND write-back, the Memory fetch, the
  post-read increment, and the AN-direct (mode `001`) exclusion
- A new, reusable `write_address_register` helper, ready for every
  future addressing-mode instruction that needs to modify its own An
- `tests/machine/test_cpu_move.c` extended with 33 new checks (327
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add write_address_register, handle_move_l_pi_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_pi_opcode() helper, 16 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0029 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0029 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (327 checks, including R0008's,
  R0009's, R0025's, R0026's, R0027's, and R0028's own 294 unchanged)
  passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0029 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `write_address_register`'s own `reg == 7` branch is hand-traced to
  confirm no out-of-bounds `cpu->a[7]` access under any input, and its
  correct reuse of `am_cpu_set_a7` is verified in BOTH user mode
  (`usp`) and supervisor mode (`ssp`);
- the address used for the Memory read is confirmed to be the PRE-
  increment value (not the post-increment one), via a test that
  distinguishes the two with different poisoned values at each
  address;
- a failed Memory read is confirmed to leave `cpu` completely
  unmodified INCLUDING the address register (not incremented on
  failure);
- R0025's own already-frozen `MOVE.L (An),Dn` (mode `010`) is
  confirmed to still decode to its own real effect, unaffected by this
  Release's own new mode-`011` row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0028's checks, `test_cpu_move`'s extended 327-check
suite, and the static allocation check — all passing. Given
`MOVE.L (A0)+,D1` with `A0 = 0x00000100` and the 32-bit value
`0xAAAAAAAA` stored at address `0x100`, `D1` becomes `0xAAAAAAAA` and
`A0` becomes `0x00000104`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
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

As R0001-R0028: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (An)+,Dn (including the A7 byte-size +2 exception). MOVE.L
Dn,(An)+ (write direction). Predecrement addressing. Displacement,
indexed, absolute, and PC-relative addressing modes. JMP, JSR. Any
other memory-addressing-mode form of anything. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L Dn,(An)+`
(the reverse direction, isolating the memory-WRITE side of
postincrement, mirroring R0025→R0026's own pattern); `MOVE.B/W
(An)+,Dn` (this instruction's own byte/word second wave, requiring the
A7 byte-size +2 exception to be handled correctly for the first time);
or predecrement addressing (`-(An)`, a related but distinct mechanism,
also reusing `write_address_register`). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0028:

```
releases/
└── R0029_CPU_Move_Postincrement/
    ├── R0029_CPU_Move_Postincrement.md   (this document)
    ├── specs/
    │   ├── move_pi_dn_semantics.md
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
