# Release R0287
## CPU Compare Memory: CMPM.B/.W/.L (Ay)+,(Ax)+

**Release ID:** R0287
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0287 implements `CMPM.B/.W/.L (Ay)+,(Ax)+` (Compare Memory to
Memory) — structurally distinct from `CMPA` despite the similar
name: CMPM has exactly ONE addressing shape, architecturally fixed
(always both operands postincrement-addressed), so all three sizes
fit in one small, self-contained Release with no addressing-mode
fan-out the way CLR/TST/CMPI have. This is the forty-eighth Release
executed under the CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

**Lives within EOR's own opmode range, disambiguated by a mode-field
value EOR itself can never reach**: CMPM shares top nibble `0xB` and
opmode values `4`/`5`/`6` with EOR, but is discriminated by the `<ea>`
mode field (bits 5-3) fixed at `001` ("An-direct") — a mode value
EOR's own destination field can never legally take (EOR's destination
must be data-alterable, and An-direct is excluded from that set).
Motorola repurposed this otherwise-unreachable mode value as CMPM's
own discriminator. Confirmed via bit-level derivation AND
independently corroborated by two regression canaries already living
in this codebase's own history: `test_cpu_eor.c`'s own
`OPCODE_CMPM_{B,W,L}_SHAPE` constants and `test_cpu_cmp.c`'s own
discussion of this same boundary — both written in earlier Releases
specifically anticipating this exact collision risk before CMPM
itself ever existed.

**Reuses CMP's own exact flag formula verbatim**: `Ax_value -
Ay_value` (destination minus source, the same direction CMP/CMPA
already use) for flags only — the result is never stored, the same
"compute but never write back" shape CMP/CMPA already established.
X is explicitly not touched, the defining CMP-family (not ADD/SUB-
family) distinction those handlers already establish.

**The first instruction in this codebase to perform two independent
fallible memory reads, each with its own address-register side
effect, within a single instruction execution**: every existing MOVE
handler anchors one side to Dn; CMPA's own postincrement handlers
postincrement only the source. CMPM postincrements BOTH Ay (source,
read first) and Ax (destination, read second) unconditionally,
regardless of the compare result — each commits independently
immediately after its own successful read, the same "commit only
after success" idiom every postincrement handler in this codebase
already honors, meaning a failed destination read correctly leaves
the source's own postincrement standing by construction, not as a
partial-failure bug to guard against.

**The same-register case, tested directly, not merely reasoned
about**: `CMPM.W (A3)+,(A3)+` is legal on real hardware and has a
well-defined but easy-to-get-wrong sequential effect — the
destination read genuinely observes the source read's own
already-incremented address, and the register ends up advanced by
TWICE the operand size. A dedicated test confirms this exact
behavior with hand-verified values.

**Necessitated a real cross-file regression correction**: 24
pre-existing sites in `test_cpu_eor.c` previously asserted CMPM-shaped
opcodes returned `AM_ERROR_OPCODE_NOT_IMPLEMENTED` through EOR's own
dispatch. Now that CMPM is real, each is corrected to assert the
opcode decodes to its own genuine CMPM effect (confirmed via "no Dn
register touched," since CMPM never writes to any Dn register while
EOR always does) — the same "own regression opcode now real"
correction pattern this codebase already established at R0018 and
R0263.

---

# 3. Engineering Goal

Add three new opcode rows (one per size) that read Ay's operand
(postincrementing Ay on success), read Ax's operand (postincrementing
Ax on success), and set N/Z/V/C from `Ax - Ay` using CMP's own exact
formula, with X unaffected and no write-back.

---

# 4. Scope

### Included

- 3 new opcode constant pairs (`AM_CPU_OPCODE_CMPM_{B,W,L}_MASK`/
  `MATCH`)
- 3 new private handlers (`handle_cmpm_b`, `handle_cmpm_w`,
  `handle_cmpm_l`)
- 3 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_cmpm.c` (15 tests, including
  the dedicated same-register test)
- Correction of 24 pre-existing `test_cpu_eor.c` regression sites

### Excluded

- Any addressing mode other than postincrement/postincrement —
  structurally nonexistent on real hardware, not a choice this
  Release is making
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`handle_cmp_{b,w,l}_dn_dn` (R0012) — the exact N/Z/V/C formula reused
verbatim. `read_address_register`/`write_address_register` (R0022/
R0029) and `postincrement_byte_amount` (R0031) — the A7-aware
postincrement idiom reused verbatim for both address registers
independently.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (CMPM named
  explicitly, "structurally distinct from CMPA, its own fixed
  predecrement-both-operands shape" — corrected during this Release's
  own Gate 0 to postincrement/postincrement, not predecrement)
- A dedicated Gate 0 background research pass: bit-level encoding
  derivation cross-checked against two independent pre-existing
  regression canaries; direct reading of CMP's own flag formula and
  CMPA's own postincrement idiom; confirmation of the postincrement
  ordering and partial-failure behavior by reasoning through the
  established "commit only after success" idiom; identification of
  the 24-site `test_cpu_eor.c` correction requirement via a proactive
  grep before any handler code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `CMPM.B/.W/.L (Ay)+,(Ax)+` correctly decoded and wired
- `tests/machine/test_cpu_cmpm.c` — 15 tests, all passing
- 24 `test_cpu_eor.c` sites corrected and re-verified passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 3 opcode constant pairs)

src/machine/
    am_cpu.c        (add 3 handlers adjacent to the CMPA family,
                     3 table rows, entry-count comment bump)

tests/machine/
    test_cpu_cmpm.c    (NEW FILE, 15 tests)
    test_cpu_eor.c     (24 pre-existing sites corrected)

CMakeLists.txt   (new test_cpu_cmpm executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0287 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0287 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 15 new tests pass;
- all 24 corrected `test_cpu_eor.c` sites continue to pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms neither memory operand is ever written
  (compute-only, no write-back);
- a dedicated test confirms BOTH address registers postincrement
  unconditionally, by the correct per-size amount, with the A7-
  stays-word-aligned exception confirmed for the byte form;
- a dedicated test confirms X is unaffected even when C is set by the
  same operation;
- a dedicated test confirms a destination-read failure leaves the
  source's own already-committed postincrement standing, not rolled
  back;
- a dedicated test confirms no Dn register is ever touched;
- a dedicated test with hand-verified values confirms the
  same-register case (`CMPM.W (A3)+,(A3)+`) produces the correct
  sequential double-postincrement and destination-observes-source's-
  own-side-effect behavior;
- adjacency tests confirm no collision with the EOR-shaped and
  CMPA-shaped siblings.

### Note: forty-eighth consecutive Release, clean on first run

All 15 new tests, and all 24 corrected `test_cpu_eor.c` assertions,
passed on the first build/test run — the correction requirement was
identified during Gate 0 via a proactive grep, not discovered by a
failing `verify` run afterward.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_cmpm`'s own 15 tests, all
passing, and `test_cpu_eor`'s own 24 corrected assertions, all
passing. Given `A0=0x300` (mem[0x300]=5), `A1=0x310` (mem[0x310]=3),
and the opcode `CMPM.L (A1)+,(A0)+`: executing it leaves `A0=0x304`,
`A1=0x314`, `Z=0`/`N=0`/`C=0`/`V=0` (5-3=2), and memory completely
unchanged. Given the same register for both operands
(`CMPM.W (A3)+,(A3)+`, `A3=0x300`, mem[0x300]=7, mem[0x302]=11):
executing it leaves `A3=0x304` (advanced by twice the operand size)
and the compare result is `11-7=4` (the destination genuinely
observed the source's own already-incremented address).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmpm` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass:
  bit-level encoding cross-check against two independent pre-existing
  regression canaries, direct reading of CMP's own flag formula and
  CMPA's own postincrement idiom, and identification of the 24-site
  `test_cpu_eor.c` correction requirement via a proactive grep — all
  performed before any handler code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, the 24-site correction was planned, not reactive
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any addressing mode other than postincrement/postincrement
(structurally nonexistent). Address Error, Interrupts/autovectoring.
Odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates for extending
`am_cpu_raise_exception` itself: Address Error (vector 3 — a
materially larger Release touching every fallible Memory-access
handler) and Interrupts/autovectoring (blocked until the Machine
Timing milestone). Other standing candidates: MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD (note: NBCD's own opcode, `0x4800`, is still
referenced as a canary-opcode replacement in two test files),
`RESET`/`STOP` as real instructions (privileged, ready to reuse
R0281's own helper), MOVEM/MOVEP/EXG, ADDX/SUBX, NEG/NEGX, JMP/JSR/
LINK/UNLK, TAS, RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0287_CPU_Compare_Memory/
    ├── R0287_CPU_Compare_Memory.md
    ├── specs/
    │   ├── cmpm_semantics.md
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
