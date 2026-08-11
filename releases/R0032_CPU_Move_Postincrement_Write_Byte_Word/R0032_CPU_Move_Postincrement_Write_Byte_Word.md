# Release R0032
## CPU Move: Postincrement Write Byte/Word

**Release ID:** R0032
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0032 decodes and executes `MOVE.B Dn,(An)+` and `MOVE.W Dn,(An)+` —
R0030's own byte/word "second wave", completing the full
read/write × byte/word/long matrix for Postincrement addressing:

|          | Read (`(An)+,Dn`) | Write (`Dn,(An)+`) |
|----------|--------------------|----------------------|
| `.L`     | R0029              | R0030                |
| `.B`/`.W`| R0031              | **R0032**             |

After this Release, plain Address Register Indirect (R0025-R0028) and
Postincrement (R0029-R0032) both have every combination of size ×
direction complete.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0030's own
already-verified `.L` formula (`0x20C0`) - the same algebra R0031 used
for the read direction. `MASK = 0xF1F8`, `MATCH = 0x10C0` (byte),
`MATCH = 0x30C0` (word), both confirmed via Musashi's own explicitly-
named `move 8 pi d`/`move 16 pi d` rows. **No new ADR is introduced**
— the 27th consecutive Release reaching this determination.

**The A7 byte-size exception, reapplied on write-back**:
`handle_move_b_dn_pi` reuses R0031's own `postincrement_byte_amount`
completely unchanged, now on the DESTINATION register - the first
REUSE (not re-derivation) of that helper, directly confirming it was
built generally enough for exactly this. `handle_move_w_dn_pi`
hardcodes its own flat `+2`, exactly mirroring `handle_move_w_pi_dn`'s
own established style - word needs no exception at all, regardless of
which side (read or write) the postincrement happens on.

**This Release introduces no new mechanism of its own** - the same
"pure combination" shape R0028 and R0030 each already demonstrated for
their own matrix-completing combinations. It combines R0030's own
write-path discipline, R0028's own source-side narrowing (extract
Dn's own low byte/word), and R0031's own `postincrement_byte_amount`,
all reused unchanged.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0031+R0032 joint ownership), with the A7
exception given the same dedicated, contrast-based test coverage
R0031 established, now applied to the write-back side.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that extract a
source Dn's own low byte/word, resolve a destination address
register's own current value, write the value to Memory at that
address, and - only on a successful write - increment the address
register by the correct amount (1 or 2 for byte, with the A7
exception; 2 unconditionally for word).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_PI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_PI_MASK`/`MATCH` — public constants
- `handle_move_b_dn_pi` and `handle_move_w_dn_pi` — two new private
  handlers (reuse `read_address_register`, `write_address_register`,
  and `postincrement_byte_amount` unchanged; reuse `am_memory_write8`/
  `write16` unchanged, no new Memory primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 76 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  the A7 exception's own contrast-based coverage on the write-back
  side, in both privilege modes

### Excluded

- MOVE.L/B/W (An)+,(An)+ or any other memory-to-memory or reversed
  addressing combination
- Predecrement addressing (`-(An)`) — a related but distinct
  mechanism, with its OWN A7 exception on the decrement side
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

R0025 (frozen) — `read_address_register`. R0028 (frozen) — the
source-side narrowing idiom and the overall `.B`/`.W` field-role
assignment. R0029 (frozen) — `write_address_register`. R0030 (frozen)
— the write-path non-partial-update discipline this Release's own
formula is derived from. R0031 (frozen) — `postincrement_byte_amount`,
reused unchanged for the first time from a different call site.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`),
  explicitly-named rows `move 8 pi d` and `move 16 pi d`, confirmed to
  name this exact direction at both sizes
- Direct algebraic substitution of R0030's own already-verified
  `MOVE.L Dn,(An)+` formula (`0x20C0`) with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(An)+` and
  `MOVE.W Dn,(An)+`, including the A7-aliasing destination address
  read AND write-back (with the correct exception at byte size), the
  Memory store, and the MOVEA/plain-indirect non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 76 new checks (509
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The full read/write × byte/word/long matrix for Postincrement
  addressing now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_PI / MOVE_W_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_pi, handle_move_w_dn_pi, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_pi_opcode()/move_w_dn_pi_opcode()
                        helpers, 34 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0032 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0032 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (509 checks, including R0008's
  through R0031's own 433 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0032 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the A7 byte-size exception on write-back is verified explicitly**,
  in BOTH user mode and supervisor mode, contrasted against a non-A7
  register's own `+1` in a sibling test within the same suite;
- word-sized postincrement write of A7 is confirmed to advance by
  exactly 2, the same as any other register;
- a failed Memory write is confirmed to leave BOTH `cpu` and `memory`
  completely unmodified, INCLUDING the address register (not
  incremented on failure), at both sizes.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0031's checks, `test_cpu_move`'s extended 509-check
suite, and the static allocation check — all passing. Given
`MOVE.B D0,(A7)+` in user mode with `usp = 0x00000100` and
`D0 = 0x000000AB`, the byte `0xAB` is stored at address `0x100` and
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

As R0001-R0031: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L/B/W (An)+,(An)+ or any other memory-to-memory addressing.
Predecrement addressing (its OWN, different A7 exception on the
decrement side). Displacement, indexed, absolute, and PC-relative
addressing modes. JMP, JSR. Any other memory-addressing-mode form of
anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. With plain indirect and postincrement
both fully complete across every size and direction, natural
candidates: predecrement addressing (`-(An)`, its own distinct A7
exception on the decrement side - a fresh implementation, not a reuse
of `postincrement_byte_amount`); beginning a new instruction family's
own address-register-indirect support (e.g. ADD/SUB/CMP `<ea>,Dn`
forms, reusing `read_address_register` directly); or absolute/
displacement addressing. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0031:

```
releases/
└── R0032_CPU_Move_Postincrement_Write_Byte_Word/
    ├── R0032_CPU_Move_Postincrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_pi_semantics_bw.md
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
