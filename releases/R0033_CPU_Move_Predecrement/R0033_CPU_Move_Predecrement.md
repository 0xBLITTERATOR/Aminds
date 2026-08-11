# Release R0033
## CPU Move: Predecrement

**Release ID:** R0033
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0033 decodes and executes `MOVE.L -(An),Dn` — the CPU Architecture
milestone's **first Address Register Indirect with Predecrement**
instruction. This is a genuinely new addressing mode, distinct from
Postincrement (R0029-R0032) despite reusing the same underlying
helpers: predecrement computes the new effective address by
subtracting the operand's own size from An FIRST, then uses that new
value for the Memory access — the exact mirror image of
postincrement's own access-then-increment order.

Deliberately scoped to `.L` only, read direction only, mirroring
R0025's and R0029's own "long first, new mechanism in isolation"
pattern.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) and R0025's own destination-Dn role assignment - only the
source mode value changes, to `100` (Address Register Indirect with
Predecrement). `MASK = 0xF1F8`, `MATCH = 0x2020`. **No new ADR is
introduced** — the 28th consecutive Release reaching this
determination, reasoned fresh despite this being a genuinely new
addressing mode (the same care R0025 and R0029 each applied when they
were themselves their own milestone's first instance of a new
mechanism).

**Decrement-before-access is the defining fact of this Release,
examined with real weight**: real MC68000 semantics compute the
effective address by decrementing An FIRST, then use that NEW value
for the actual Memory access. This is the opposite order from
postincrement (R0029), which always accesses at An's own CURRENT
value and updates An only afterward. Getting this order backwards
(using the OLD address, then decrementing) would be an easy, credible
mistake specifically because it superficially resembles postincrement's
own already-frozen shape - verified with a dedicated test using
DISTINCT poison values at the ORIGINAL and NEW (decremented) addresses,
mirroring R0029's own order-of-operations test design for the opposite
direction.

**No new correctness-critical helper is required at this size.**
`read_address_register` and `write_address_register` (R0025/R0029) are
both reused completely unchanged: `read_address_register` resolves
An's own CURRENT value; the new (decremented) address is computed
into a local; the read is attempted at the NEW address; only on
success are both the destination Dn and the address register (via
`write_address_register`, now holding the decremented value)
committed.

**The A7 byte-size exception is explicitly deferred, not
generalized**: predecrement has its own real hardware exception
symmetric to postincrement's own (A7 decrements by 2, not 1, for a
byte operand) — but this Release is `.L`-only, where the decrement is
uniformly 4 regardless of register. When the future byte-size
predecrement Release implements this, it will need a FRESH,
distinctly-named helper — explicitly NOT a reuse of R0031's own
`postincrement_byte_amount`, even though the two would compute an
identical magnitude, because calling a function named for the opposite
mechanism from a predecrement handler would read as a copy-paste error
at the call site, undermining the Manifest's own "no magic, explainable
behavior" principle (Sec 4.2) even where the value happens to be
correct.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0032+R0033 joint ownership), with dedicated
non-collision proofs against BOTH prior sibling rows (R0025's own
plain-indirect and R0029's own postincrement) — the first time this
project checks non-collision against two already-real sibling rows at
once, since predecrement is now a third distinct mode value sharing
the same destination-mode/mnemonic combination.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that resolves a
source address register's own CURRENT value, computes the new
(decremented) address, fetches a 32-bit value from Memory at that NEW
address, and - only on a successful read - stores the value into a
destination Dn AND commits the decremented address register value.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_PD_DN_MASK`/`MATCH` — public constants
- `handle_move_l_pd_dn` — one new private handler (reuses
  `read_address_register`/`write_address_register` unchanged; no new
  helper)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 35 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  dedicated decrement-before-access order proof and non-collision
  proofs against TWO prior sibling rows

### Excluded

- MOVE.B/W -(An),Dn (this instruction's own byte/word second wave -
  including the A7-specific byte-size -2 decrement exception,
  deferred, following the established `.L`-first pattern)
- MOVE.L Dn,-(An) (the reverse direction - destination via Memory
  write with predecrement, deferred, mirroring R0025→R0026's own
  pattern)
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
`read_address_register`, reused unchanged, and the plain-indirect
non-collision anchor. R0029 (frozen) — `write_address_register`,
reused unchanged, and the postincrement non-collision anchor, plus the
order-of-operations test-design precedent this Release mirrors in
reverse.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) - specifically the
  decrement-before-access effective-address computation for
  predecrement addressing, and the A7 stack-alignment exception
  (deferred to a future byte-size Release)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`): the
  general `move 32 d .` row's own legend (`A+-DXWLdxI`) confirms `-`
  (predecrement) as a legal source addressing choice; the mode value
  `100` itself is independently confirmed via Musashi's own
  explicitly-named `pd` family (`move 8/16/32 pd d/a/.`), which names
  the OPPOSITE direction (`MOVE.L Dn,-(An)`, a future Release's own
  territory) - the same citation-precision discipline R0027/R0029
  already established
- Direct algebraic derivation from R0008's own field layout,
  cross-checked bit-position by bit-position

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L -(An),Dn`, including
  the A7-aliasing address read AND write-back, the decrement-before-
  access ordering, the Memory fetch, and the AN-direct/plain-indirect/
  postincrement non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 35 new checks (544
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_pd_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_pd_opcode() helper, 17 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0033 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0033 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (544 checks, including R0008's
  through R0032's own 509 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0033 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **decrement-before-access is verified explicitly**: a test using
  distinct values at the original and new (decremented) addresses
  confirms the fetch happens at the NEW address, not the old one;
- a failed Memory read is confirmed to leave `cpu` completely
  unmodified INCLUDING the address register (not decremented on
  failure);
- BOTH R0025's own already-frozen `MOVE.L (An),Dn` (mode `010`) AND
  R0029's own already-frozen `MOVE.L (An)+,Dn` (mode `011`) are
  confirmed to still decode to their own real effects, unaffected by
  this Release's own new mode-`100` row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0032's checks, `test_cpu_move`'s extended 544-check
suite, and the static allocation check — all passing. Given
`MOVE.L -(A0),D1` with `A0 = 0x00000104` and the 32-bit value
`0xAAAAAAAA` stored at address `0x100`, `D1` becomes `0xAAAAAAAA` and
`A0` becomes `0x00000100`.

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

As R0001-R0032: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W -(An),Dn (including the A7 byte-size -2 exception). MOVE.L
Dn,-(An) (write direction). Displacement, indexed, absolute, and
PC-relative addressing modes. JMP, JSR. Any other memory-addressing-
mode form of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L Dn,-(An)`
(the reverse direction, isolating the memory-WRITE side of
predecrement, mirroring R0025→R0026's own pattern); `MOVE.B/W
-(An),Dn` (this instruction's own byte/word second wave, requiring the
A7 byte-size -2 exception to be handled correctly for the first time,
as its own fresh derivation); or beginning a new instruction family's
own address-register-indirect support. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0032:

```
releases/
└── R0033_CPU_Move_Predecrement/
    ├── R0033_CPU_Move_Predecrement.md   (this document)
    ├── specs/
    │   ├── move_pd_dn_semantics.md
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
