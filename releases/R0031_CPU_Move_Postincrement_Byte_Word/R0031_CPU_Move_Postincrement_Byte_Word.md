# Release R0031
## CPU Move: Postincrement Byte/Word

**Release ID:** R0031
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0031 decodes and executes `MOVE.B (An)+,Dn` and `MOVE.W (An)+,Dn` —
R0029's own byte/word "second wave", completing Postincrement
addressing's own read side at every MOVE size.

This Release also implements, for the first time, **the real MC68000
A7 byte-size postincrement exception**: on real hardware, the stack
pointer (A7) must always remain even (word-aligned), so a byte-sized
postincrement of A7 advances it by 2, not 1. This fact was explicitly
identified and deliberately deferred - not silently ignored - in both
R0029's and R0030's own specification documents, since neither of
those Releases was byte-sized. R0031 is where the deferred work
finally lands.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0029's own
already-verified `.L` formula - the same algebra R0027 used for plain
indirect's own byte/word second wave. `MASK = 0xF1F8` at both sizes,
`MATCH = 0x1018` (byte), `MATCH = 0x3018` (word). **No new ADR is
introduced** — the 26th consecutive Release reaching this
determination.

**The A7 byte-size exception, examined with real weight, not treated
as an incidental detail**: `postincrement_byte_amount(reg)` is a new
private helper returning 2 for `reg == 7` and 1 otherwise. This is
NOT a new addressing-mode mechanism (postincrement itself was already
established by R0029/R0030) and does not touch `read_address_
register`/`write_address_register`'s own signatures - it is a small,
targeted computation used only by `handle_move_b_pi_dn`'s own
increment-amount calculation. `handle_move_w_pi_dn` needs no
equivalent: word's own increment (2) is already even for every
register, identical to what A7's own byte-size exception produces -
so no exception exists to implement at word size, and the word handler
hardcodes a flat `+2` directly rather than calling through a helper
with no actual conditional in it.

Both handlers combine R0029's own read-path/postincrement discipline
with R0027's own two-sided partial-width write idiom (preserve
destination's stale upper bits) - the same "byte/word second wave"
combination R0027 itself already proved for plain indirect's own read
side.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0030+R0031 joint ownership), with the A7
exception given dedicated, explicit test coverage at byte size in
BOTH user and supervisor mode, each test asserting the exact `+2`
increment and explicitly contrasting it against a non-A7 register's
own `+1` in a sibling test.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that fetch a
byte/word value from Memory at a source address register's own
current value, write it into only the destination Dn's own low bits,
and increment the source address register afterward - correctly
implementing the real A7 byte-size exception at byte width, and a
flat, unconditional +2 at word width.

---

# 4. Scope

### Included

- `postincrement_byte_amount` — one new private shared helper (the A7
  byte-size exception's own computation)
- `AM_CPU_OPCODE_MOVE_B_PI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PI_DN_MASK`/`MATCH` — public constants
- `handle_move_b_pi_dn` and `handle_move_w_pi_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 68 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dedicated A7-exception coverage at byte size in both privilege
  modes, explicitly contrasted against a non-A7 register

### Excluded

- MOVE.B/W Dn,(An)+ (the write direction of postincrement's own
  byte/word second wave - including the SAME A7 exception applying
  on the write-back side, deferred to a future Release)
- Predecrement addressing (`-(An)`) — a related but distinct
  mechanism, with its OWN A7 exception on the decrement side, not yet
  addressed at all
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

R0009 (frozen) — the two-sided partial-width write idiom. R0025
(frozen) — `read_address_register`. R0027 (frozen) — the byte/word
substitution algebra and `am_memory_read8`, both reused directly.
R0029 (frozen) — `write_address_register` and the overall
postincrement read-path discipline this Release's byte/word forms
mirror.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) - specifically the A7
  stack-alignment behavior for byte-sized postincrement/predecrement,
  a well-documented real hardware fact
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`):
  the general `move 8 d .`/`move 16 d .` rows' own legend
  (`A+-DXWLdxI`) confirms `+` (postincrement) as a legal source
  addressing choice at both sizes; neither size has a specifically-
  named row for this direction, the same situation R0029's own `.L`
  form already found
- Direct algebraic substitution of R0029's own already-verified `.L`
  formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (An)+,Dn` and
  `MOVE.W (An)+,Dn`, including the correct A7 byte-size exception, the
  partial-width destination write, and the AN-direct/plain-indirect
  non-collision proofs at both sizes
- A new, reusable `postincrement_byte_amount` helper, ready for the
  future predecrement Release's own byte-size A7 exception (which is
  a DIFFERENT computation - decrementing by 2 - but the same shape of
  problem)
- `tests/machine/test_cpu_move.c` extended with 68 new checks (433
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_PI_DN / MOVE_W_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add postincrement_byte_amount, handle_move_b_pi_dn,
                    handle_move_w_pi_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_pi_opcode()/move_w_pi_opcode()
                        helpers, 34 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0031 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0031 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (433 checks, including R0008's
  through R0030's own 365 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0031 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the A7 byte-size exception is verified explicitly**: a byte-sized
  postincrement of A7 is confirmed to advance by exactly 2 (not 1) in
  BOTH user mode (`usp`) and supervisor mode (`ssp`), with a sibling
  test on a non-A7 register (e.g. A3) confirming the normal +1
  behavior for direct contrast;
- word-sized postincrement of A7 is confirmed to advance by exactly 2
  (the same as any other register - no exception exists at this
  width, confirmed rather than assumed);
- destination's stale upper bits are confirmed preserved at both
  sizes (two-sided partial-width write).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0030's checks, `test_cpu_move`'s extended 433-check
suite, and the static allocation check — all passing. Given
`MOVE.B (A7)+,D0` in user mode with `usp = 0x00000100` and the byte
`0x5A` stored at address `0x100`, `D0`'s low byte becomes `0x5A` and
`usp` becomes `0x00000102` (not `0x00000101`).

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

As R0001-R0030: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(An)+ (write direction, byte/word - including the SAME A7
exception on write-back). Predecrement addressing (its OWN, different
A7 exception on the decrement side). Displacement, indexed, absolute,
and PC-relative addressing modes. JMP, JSR. Any other memory-
addressing-mode form of anything. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(An)+` (postincrement's own write-side byte/word second wave -
where the SAME A7 exception must be reapplied on the write-back
increment); predecrement addressing (`-(An)`, its own distinct A7
decrement exception); or beginning a new instruction family's own
address-register-indirect support. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0030:

```
releases/
└── R0031_CPU_Move_Postincrement_Byte_Word/
    ├── R0031_CPU_Move_Postincrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_pi_dn_semantics_bw.md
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
