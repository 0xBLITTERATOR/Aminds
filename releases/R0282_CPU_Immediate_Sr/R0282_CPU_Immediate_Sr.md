# Release R0282
## CPU Immediate SR: ANDI/ORI/EORI #imm,SR

**Release ID:** R0282
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0282 closes a deferral R0268's own doc comment explicitly recorded:
`ANDI #imm,SR`, `ORI #imm,SR`, and `EORI #imm,SR` (the full
status-register immediate-logical forms, writing all 16 bits of `sr`
including the privileged system byte, not just the CCR low byte) were
excluded from R0268 for lack of privilege-checking machinery. R0281
closed that gap by introducing `enforce_supervisor_or_raise_privilege_
violation`; this Release implements the SR forms themselves, reusing
that helper as the "second privileged instruction" (times three) its
own doc comment anticipated. This is the forty-third Release executed
under the CPU Architecture Release Optimization Protocol, and the
fourth Release touching R0279's own exception-architecture line of
work (the first to add a purely-decode extension rather than
exception-mechanism logic itself).

---

# 2. Architectural Rationale

**Encoding derived by direct cross-check, not by re-deriving from
scratch**: the CCR and SR forms differ in exactly ONE bit — bit 6,
the size field's high bit — confirmed by comparing the Motorola
manual's own SR encodings directly against this codebase's own
already-frozen CCR `MATCH` values (`0x003C`/`0x023C`/`0x0A3C` →
`0x007C`/`0x027C`/`0x0A7C`). Both CCR and SR forms share `MASK=0xFFFF`
(fully exact-match, no free bits at all), so no table-insertion-order
adjacency hazard is possible between them regardless of which is
checked first in `k_opcode_table`.

**The one genuine semantic difference from the CCR forms**: the SR
forms operate on the FULL 16-bit `sr`, not just the low byte — the
16-bit immediate extension word is used in its entirety (no
byte-truncation), and the combined value becomes the new `sr`
directly, covering Trace, Supervisor, and the interrupt priority mask
as live operands. `ANDI #imm,SR` can therefore demote the CPU out of
Supervisor mode as part of its own single effect — real, documented
MC68000 behavior, confirmed via a dedicated test
(`test_andi_sr_can_demote_itself_out_of_supervisor_mode`) rather than
special-cased or rejected by the handler.

**Privilege check integration, reusing R0281's own helper verbatim**:
each handler calls `enforce_supervisor_or_raise_privilege_violation`
as its own literal FIRST statement, before the immediate extension
word is ever read — the same fault-class ordering `handle_rte`
already established, confirmed by a dedicated test per mnemonic
proving the immediate is never read and the pushed pc is the
instruction's own unadvanced address.

**A deliberate deviation from the Gate 0 research's own suggestion**:
the research recommended promoting `enforce_supervisor_or_raise_
privilege_violation` from file-local `static` to a shared `am_cpu.h`
declaration. This Release keeps it file-local instead — all four call
sites (`handle_rte` plus the three new handlers) live in the same
translation unit (`src/machine/am_cpu.c`), so a header declaration
would add public API surface with no actual external caller,
contradicting this project's own "no speculative abstraction"
discipline. The three new handlers are placed adjacent to the
privilege-check helper and RTE/TRAP (rather than physically next to
the CCR handlers earlier in the file) specifically to avoid needing a
forward declaration — a pattern this codebase has never used anywhere.

**No addressing-mode dimension**: confirmed via Gate 0 research that
SR is always a register-implicit destination on real MC68000
hardware — no `<ea>`-addressed memory form exists for these three
mnemonics, ever. This Release is exactly three straightforward
handlers, no Dn-vs-seven-ea-forms complexity.

---

# 3. Engineering Goal

Add three new opcode rows (`ORI`/`ANDI`/`EORI #imm,SR`) that check
Supervisor first (raising Privilege Violation via R0281's own helper
if clear), then read a 16-bit immediate extension word, bitwise-
combine it with the full `cpu->sr`, and write the result back as the
new `sr`, with `pc += 4`.

---

# 4. Scope

### Included

- 3 new opcode constant pairs (`AM_CPU_OPCODE_{ORI,ANDI,EORI}_W_SR_
  MASK`/`MATCH`)
- 3 new private handlers (`handle_ori_w_sr`, `handle_andi_w_sr`,
  `handle_eori_w_sr`)
- 3 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_ori.c`, `test_cpu_andi.c`, `test_cpu_eori.c`
  each extended in place with a new `#imm,SR (R0282)` section

### Excluded

- Any memory-form destination for ANDI/ORI/EORI #imm,SR — structurally
  nonexistent, SR is always register-implicit
- Privilege enforcement on any OTHER instruction — the other four
  real privileged instructions (`MOVE to SR`, `RESET`-as-instruction,
  `STOP`, `MOVE USP`) remain entirely unimplemented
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

R0268 (`ANDI/ORI/EORI #imm,CCR`) — the immediate-fetch idiom and
fixed-destination opcode shape reused verbatim, minus the byte-
truncation step. R0281 (Privilege Violation) — the
`enforce_supervisor_or_raise_privilege_violation` helper reused
verbatim as-is, unmodified.

---

# 6. Inputs

- R0268's own doc comment (explicitly names this exact deferral and
  its own reason)
- R0281's own doc comment for the privilege-check helper (explicitly
  names "ANDI/ORI/EORI #imm,SR" as an anticipated second-caller
  extension point)
- A dedicated Gate 0 background research pass: direct reading of the
  CCR forms' own opcode constants/handlers/tests; bit-level encoding
  derivation cross-checked against those already-frozen constants;
  confirmation of the full-16-bit-operand semantic difference and the
  self-demotion behavioral consequence; confirmation of zero
  addressing-mode dimension; a proactive collision grep for all three
  new MATCH values across the entire header/source/test tree
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `ANDI #imm,SR`, `ORI #imm,SR`, `EORI #imm,SR` correctly decoded and
  wired, each enforcing Supervisor via R0281's own helper
- 22 new tests across three files (8 ORI, 8 ANDI, 6 EORI), all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 3 opcode constant pairs, doc comment updates
                     to the R0268 deferral note and the R0281 helper
                     note)

src/machine/
    am_cpu.c        (add 3 handlers adjacent to RTE/TRAP, 3 table
                     rows, entry-count comment bump)

tests/machine/
    test_cpu_ori.c    (8 new tests, EXTENDED IN PLACE)
    test_cpu_andi.c   (8 new tests, EXTENDED IN PLACE - includes the
                       self-demotion test)
    test_cpu_eori.c   (7 new tests, EXTENDED IN PLACE)
```

No `CMakeLists.txt` changes — no new executables. `src/machine/
am_machine.c`, `include/aminds/am_machine.h`, `include/aminds/
am_status.h`, `include/aminds/am_memory.h` / `src/machine/
am_memory.c`, `docs/adr/` (no new ADR), and every other pre-R0282 test
file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0282 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 22 new tests pass (across the three extended files);
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the full 16-bit `sr` is the
  operand (Trace toggled/set/cleared, not just CCR bits);
- a dedicated test confirms `ANDI #imm,SR` can demote the CPU out of
  Supervisor mode as part of its own effect, without being rejected;
- a dedicated test per mnemonic confirms Privilege Violation fires
  correctly when Supervisor is clear, with the pushed pc equal to the
  instruction's own unadvanced address;
- a dedicated test confirms the immediate extension word is never
  read when the violation fires;
- a dedicated adjacency test per mnemonic confirms no collision with
  the sibling CCR-shaped opcode (differing by exactly bit 6) or the
  structurally-adjacent SR-shaped sibling mnemonic.

### Note: forty-third consecutive Release, clean on first run

All 22 new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus the three extended suites' own new
tests, all passing. Given `cpu->sr = Supervisor|0x11` and the opcode
`ANDI #imm,SR` with immediate `Supervisor|0x13` at `pc`: executing it
leaves `cpu->sr = Supervisor|0x11` (bitwise AND). Given the same
starting `sr` and immediate `~Supervisor`: executing it leaves
`cpu->sr` with Supervisor cleared — the CPU has genuinely demoted
itself to User mode. Given `cpu->sr = 0x0000` (Supervisor clear) and
any of the three SR-immediate opcodes: executing it raises Privilege
Violation (vector 8) instead, leaving `sr`/the immediate word
completely unread.

---

# 11. Validation

- **Host-Side Automated Validation:** the three extended suites (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass:
  direct code reading, bit-level encoding cross-check against
  already-frozen CCR constants, semantic-difference confirmation, and
  a proactive collision grep — all performed before any handler code
  was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — a named, anticipated
  extension of ADR-0009's own primitive via R0281's own helper — see
  `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any memory-form destination for these three mnemonics (structurally
nonexistent). Privilege enforcement on `MOVE to SR`, `RESET`-as-
instruction, `STOP`, `MOVE USP` (none implemented yet). Address
Error, Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates: Address Error
(vector 3 — a materially larger Release touching every fallible
Memory-access handler) and Interrupts/autovectoring (blocked until
the Machine Timing milestone). Other standing candidates: MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD (note: NBCD's own opcode, `0x4800`, is
still referenced as a canary-opcode replacement in two test files),
CMPM, `MOVE to/from SR/CCR/USP` (privilege enforcement ready for
these via R0281's own helper once implemented), and `RESET`/`STOP`
as real instructions (also privileged, same helper applies).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0282_CPU_Immediate_Sr/
    ├── R0282_CPU_Immediate_Sr.md
    ├── specs/
    │   ├── immediate_sr_semantics.md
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
