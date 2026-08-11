# Release R0027
## CPU Move: Address Register Indirect, Byte/Word

**Release ID:** R0027
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0027 decodes and executes `MOVE.B (An),Dn` and `MOVE.W (An),Dn` —
R0025's own byte/word "second wave", completing plain Address
Register Indirect addressing's own READ side at every MOVE size
(byte, word, long), the same `.L`-first/`.B`-`W`-second pattern
`MOVE Dn,Dn` (R0008/R0009) and every arithmetic mnemonic
(ADD/SUB/CMP) already established.

It also introduces `am_memory_read8`/`am_memory_write8` — the
project's first byte-granular Memory primitive. Every prior Memory
access (opcode/extension-word fetch, `MOVE.L (An),Dn`/`Dn,(An)`) has
been 16- or 32-bit; `MOVE.B (An),Dn` genuinely needs to fetch a single
byte.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) and R0025's own destination-Dn/source-An-indirect role
assignment exactly - only the size nibble (bits 15-12) changes,
exactly mirroring how MOVE.B/W Dn,Dn (R0009) related to MOVE.L Dn,Dn
(R0008). `MASK = 0xF1F8` at both sizes, derived by substituting the
byte (`0001`) and word (`0011`) size markers into R0025's own
already-verified formula - the same bit-layout algebra R0025 itself
used, not a fresh derivation. **No new ADR is introduced** — the 22nd
consecutive Release reaching this determination.

**Ground-truth note, examined carefully during Gate 0 research**:
Musashi's own opcode-table generator groups MOVE rows by DESTINATION
addressing class first; when the destination is Dn direct (this
Release's own case), it only names two specific source-restricted rows
("d d" = Dn,Dn, R0009's own; "d a" = An direct source, R0025's own
excluded "MOVE.L An,Dn" case) and folds every OTHER source addressing
mode - including Address Register Indirect - into one general "d ."
catch-all handler that decodes the actual source mode at runtime.
There is no separately-named Musashi row for "(An),Dn" specifically at
any size. This project's own per-opcode dispatch table is deliberately
more granular than Musashi's own handler-generation grouping (one row
per exact opcode pattern, per ADR-0007, not one row per handler-
generation family). The `010` source-mode value used here was
confirmed to be a legal instance living inside that general "d ." row,
cross-checked against R0025's own already-frozen `MOVE.L (An),Dn`
encoding (`0x2010`) and R0026's own already-frozen `MOVE.L Dn,(An)`
encoding (`0x2080`, which Musashi DOES name explicitly as "ai d" - the
mirror-image direction of this Release's own instruction). See
`docs/README.md` for the full account of this research finding.

**`read_address_register` (R0025) is reused unchanged** at both sizes
- both handlers resolve the source address register's own value,
including the A7 alias, through the exact same helper R0025's own
`MOVE.L (An),Dn` already uses. No modification was needed.

**`am_memory_read8`/`am_memory_write8` are new Memory primitives**,
the first genuinely new addition to `am_memory.h`/`.c`'s own public
interface since `am_memory_read16`/`write16` (R0004). This is examined
explicitly as a candidate architectural decision: the addition mirrors
`am_memory_read16`/`write16`'s own already-established shape exactly
(same bounds-check style, same signature convention, narrower width) -
ADR-0005's "CPU calls Memory directly" boundary is unaffected, this is
purely a new access GRANULARITY, not a new caller/callee relationship
or a new subsystem interaction. `am_memory_write8` is added alongside
`am_memory_read8` for the same reason `am_memory_write16` exists
("test-seeding symmetry", per its own doc comment) - `MOVE.B (An),Dn`'s
own tests need a legitimate way to place a single byte value at an
arbitrary address without reaching into `memory->data` directly (State
Ownership Principle, Manifest Sec 15.6). Neither primitive is added
speculatively: both are concretely needed by this Release's own tests
and handler.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025+R0026+R0027 joint ownership, the same mnemonic).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that resolve the
source address register's own current value (correctly handling A7,
reusing `read_address_register`), fetch a byte/word value from Memory
at that address, and write it into only the destination Dn's own
low byte/word - otherwise reusing MOVE.B/W Dn,Dn's own N/Z/V/C shape
exactly, with the address register itself left completely unmodified
and the destination's own upper bits preserved.

---

# 4. Scope

### Included

- `am_memory_read8`/`am_memory_write8` — two new public Memory
  primitives (`am_memory.h`/`.c`)
- `AM_CPU_OPCODE_MOVE_B_AI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_AI_DN_MASK`/`MATCH` — public constants
- `handle_move_b_ai_dn` and `handle_move_w_ai_dn` — two new private
  handlers (reuse `read_address_register` unchanged)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 60 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- MOVE.B/W Dn,(An) (this addressing mode's own byte/word "second
  wave" on the WRITE side - a distinct future Release, mirroring
  R0026's own long-only write)
- MOVE.L (An),(An), MOVE.B/W (An),(An) (memory-to-memory addressing)
- MOVE.B/W An,Dn (Address Register Direct as source - a different,
  still-unimplemented addressing mode, explicitly excluded by both
  masks and proven by dedicated regression tests)
- Postincrement, predecrement, displacement, indexed, absolute, and
  PC-relative addressing modes - all deferred to their own future
  Releases, each reusing `read_address_register` where applicable
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`, or
  `am_status.h` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — MOVE's own dest-reg/dest-mode/src-mode/src-reg field
layout. R0009 (frozen) — the two-sided partial-width write idiom
(preserve destination's stale upper bits) and the widen-for-flags-only
idiom, both reused directly for the narrow-width N/Z computation.
R0025 (frozen) — `read_address_register`, reused unchanged, and the
overall `.L` field-role assignment this Release's byte/word forms
mirror. R0004 (frozen) — `am_memory_read16`, reused directly for
`MOVE.W (An),Dn`.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`),
  cross-checked at the "d ." general-row level (dest=Dn direct, source
  mode wildcarded) and against the mirror-image, explicitly-named
  "ai d" row for R0026's own already-frozen `MOVE.L Dn,(An)` - see
  `docs/README.md` for the full derivation
- Direct algebraic substitution of R0025's own already-verified
  `MOVE.L (An),Dn` formula (`0x2010`) with the byte (`0001`) and word
  (`0011`) size markers, cross-checked against the known concrete
  byte-size opcode `MOVE.B (A0),D0 = 0x1010`

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (An),Dn` and
  `MOVE.W (An),Dn`, including the A7-aliasing address read, the
  byte/word Memory fetch, the partial-width destination write, and the
  An-direct (mode `001`) exclusion at both sizes
- Two new public Memory primitives, `am_memory_read8`/`write8`
- `tests/machine/test_cpu_move.c` extended with 60 new checks (220
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_memory.h   (add am_memory_read8/write8 declarations)
    am_cpu.h      (add MOVE_B_AI_DN / MOVE_W_AI_DN opcode constants)

src/machine/
    am_memory.c   (add am_memory_read8/write8)
    am_cpu.c      (add handle_move_b_ai_dn, handle_move_w_ai_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_ai_opcode()/move_w_ai_opcode()
                        helpers, two new misdecode-regression
                        constants, 34 new test functions, updated
                        main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and all eighteen other pre-R0027 test
files are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0027 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (220 checks, including R0008's,
  R0009's, R0025's, and R0026's own 160 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0027 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  and `include/aminds/am_status.h` is empty;
- `read_address_register`'s own reuse at both sizes is verified in
  BOTH user mode (`usp`) and supervisor mode (`ssp`);
- `am_memory_read8`/`write8`'s own bounds-checking is confirmed to
  match `am_memory_read16`/`write16`'s own established shape (single-
  byte range check, no endianness composition needed);
- a failed Memory read is confirmed to leave `cpu` completely
  unmodified (full `memcmp`) at both sizes, and the destination's own
  upper bits are confirmed preserved on a successful read at both
  sizes (the two-sided partial-width write idiom, R0009's own).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0026's checks, `test_cpu_move`'s extended 220-check
suite, and the static allocation check — all passing. Given
`MOVE.B (A0),D1` with `A0 = 0x00000100`, `D1 = 0x9ABCDEFF`, and the
byte `0x11` stored at address `0x100`, `D1` becomes `0x9ABCDE11`
(only the low byte changes) and `A0` remains `0x00000100`, unchanged.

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

As R0001-R0026: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(An) (write side of this addressing mode, byte/word).
MOVE.L/B/W (An),(An) (memory-to-memory). MOVE.B/W An,Dn (Address
Register Direct as source). Postincrement, predecrement, displacement,
indexed, absolute, and PC-relative addressing modes. JMP, JSR. Any
other memory-addressing-mode form of anything. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(An)` (the write side of this addressing mode at byte/word,
completing the full read/write × byte/word/long matrix for plain
Address Register Indirect); postincrement/predecrement addressing
(both directly extend `read_address_register`'s own reuse design); or
beginning a new instruction family entirely. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0026:

```
releases/
└── R0027_CPU_Move_Address_Register_Indirect_Byte_Word/
    ├── R0027_CPU_Move_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_ai_dn_semantics_bw.md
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
