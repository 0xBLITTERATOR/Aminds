# Release R0286
## CPU Move SR Destination: MOVE SR,<ea> (all eight destination forms)

**Release ID:** R0286
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0286 implements `MOVE SR,<ea>`, the third and final step of the
three-Release plan R0283's own Gate 0 research proposed for the
remaining `MOVE to/from SR/CCR` forms. **With this Release, the
entire five-form `MOVE to/from SR/CCR/USP` family (`MOVE An,USP`,
`MOVE USP,An` — R0283; `MOVE <ea>,CCR` — R0284; `MOVE <ea>,SR` —
R0285; `MOVE SR,<ea>` — this Release) is now 100% complete.** This is
the forty-seventh Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding identified as the fourth slot of an already-partially-
confirmed four-instruction family**: this codebase's own already-
frozen CLR/NOT doc comment (R0264) establishes the real Motorola
opmode row `0100 00oo SSmmmrrr` this opcode lives in — top bytes
`NEGX=0x40` (never implemented), `CLR=0x42`, `NEG=0x44` (repurposed
by R0284's own `MOVE <ea>,CCR`), `NOT=0x46` (repurposed by R0285's
own `MOVE <ea>,SR`). R0284 already confirmed the `0x44` `SS=11` slot;
R0285 already confirmed the `0x46` slot. By the identical pattern,
NEGX's own `SS=11` slot (`0x40C0`-`0x40FF`) is `MOVE SR,<ea>` — the
fourth and final member of this same four-slot family, completing the
set R0284/R0285 already partially confirmed.

**Destination set is 8 forms, not 12**: unlike the read-only source
forms `MOVE <ea>,CCR`/`MOVE <ea>,SR` used (all twelve addressing
modes, since a read-only source may legally be anything), `MOVE
SR,<ea>` WRITES to `<ea>` — so the legal destinations are restricted
to the data-alterable set: Dn plus the seven memory forms (AI, PI,
PD, DI, IX, AW, AL). An-direct, immediate, and PC-relative are all
illegal write destinations. This matches CLR's own already-
established R0264 destination set exactly, used as the direct
structural template.

**Unprivileged, confirmed against the complete privileged list**:
`enforce_supervisor_or_raise_privilege_violation`'s own doc comment
(R0281) lists the real MC68000's complete eight-instruction
privileged set. "MOVE from SR" (this instruction) is absent from it —
on real hardware this form only becomes privileged starting with the
MC68010, out of scope for this project's own base-MC68000 target
(Manifest Sec 4.3.1). No privilege check of any kind in any of the
eight new handlers.

**The one open question this family's own Gate 0 line explicitly
flagged, now resolved**: R0283's own Gate 0 declined to resolve with
confidence whether `MOVE SR,<ea>`'s memory destinations share CLR's
own documented discarded-read-before-write bus quirk. A dedicated
Gate 0 research pass for this Release concluded NO: CLR's own quirk
arises specifically from sharing read-modify-write microcode with
NEGX/NEG/NOT (all three of which functionally NEED the read to
compute their own result; CLR alone discards it because its result
happens to be a data-independent constant) — all four occupying the
SAME opcode row this Release's own `SS=11` slot also lives in, but
`SS=11` is precisely the escape hatch routing the decoder to a
COMPLETELY DIFFERENT instruction with its own dedicated data-transfer
sequencer entry point. MOVE-class instructions have their own single-
read-then-single-write data path, and this instruction's own
destination write value (`cpu->sr`) never depends on any read of the
destination. Implemented as a **clean write, no discarded read**,
with the full reasoning recorded explicitly in the doc comment per
this project's own R0264 precedent of stating an architectural
decision's own reasoning openly rather than silently picking a side.

**Handler naming disambiguates direction**: R0285 already defined
`handle_move_sr_dn`/`_an`/`_ai`/etc. for the SOURCE direction (`MOVE
Dn,SR`). This Release's own handlers use a `_dest_` infix
(`handle_move_sr_dest_dn`, etc.) to avoid a silent naming collision.

---

# 3. Engineering Goal

Add eight new opcode rows that write the full 16-bit `cpu->sr` to any
legal data-alterable destination — Dn (upper 16 bits preserved) or
one of seven memory forms (clean write) — with no CCR effect and no
privilege check.

---

# 4. Scope

### Included

- 8 new opcode constant pairs (`AM_CPU_OPCODE_MOVE_SR_DEST_{DN,AI,PI,
  PD,DI,IX,AW,AL}_MASK`/`MATCH`)
- 8 new private handlers (`handle_move_sr_dest_*`)
- 8 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_move_sr.c` extended in place with a new
  "MOVE SR,<ea> (destination forms, R0286)" section (13 tests)

### Excluded

- Any privilege enforcement — this form is unprivileged
- A discarded read before write — resolved as a clean write, see
  Section 2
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

R0264 (CLR) — the entire eight-form destination-`<ea>` decode
template and mode-offset ladder reused verbatim, minus the discarded
read (resolved differently, see Section 2). R0284/R0285 (`MOVE
<ea>,CCR`/`MOVE <ea>,SR`) — the encoding-derivation-by-cross-check
method reused a third time.

---

# 6. Inputs

- R0283's own Release Document, Section 15 ("Next Release") — names
  this exact scope as the final step
- A dedicated Gate 0 background research pass specifically tasked
  with resolving the discarded-read-before-write open question: read
  CLR's own R0264 doc comment in full, reasoned through the
  microcode-sharing explanation for CLR's own quirk, and concluded
  MOVE-class instructions do not share it; also confirmed the
  encoding (via the four-slot family cross-check), the 8-form
  destination set, the unprivileged status, and performed a
  proactive collision grep
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVE SR,<ea>` correctly decoded and wired across all eight
  destination forms
- 13 new tests in `test_cpu_move_sr.c`, all passing
- **The entire five-form `MOVE to/from SR/CCR/USP` family is now
  100% complete**
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 8 opcode constant pairs)

src/machine/
    am_cpu.c        (add 8 handlers adjacent to MOVE SR source forms,
                     8 table rows, entry-count comment bump)

tests/machine/
    test_cpu_move_sr.c    (13 new tests, EXTENDED IN PLACE)
```

No `CMakeLists.txt` changes — no new executables. `src/machine/
am_machine.c`, `include/aminds/am_machine.h`, `include/aminds/
am_status.h`, `include/aminds/am_memory.h` / `src/machine/
am_memory.c`, `docs/adr/` (no new ADR), and every other pre-R0286
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0286 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 13 new tests pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the full 16-bit `sr` lands at the
  destination, including system-byte bits;
- a dedicated test confirms the instruction executes normally (does
  NOT raise Privilege Violation) with Supervisor clear, contrasting
  directly with `MOVE <ea>,SR`'s own privileged behavior in the same
  file;
- a dedicated test confirms `sr` itself is completely unaffected (no
  CCR effect);
- a dedicated test confirms `Dn`'s own upper 16 bits are preserved;
- a dedicated test confirms a fallible destination write leaves `cpu`
  completely unchanged;
- a dedicated adjacency test confirms no collision with the CLR-
  shaped sibling;
- one basic-correctness test for each of the remaining seven
  destination forms.

### Note: forty-seventh consecutive Release, clean on first run, family closure

All 13 new tests passed on the first build/test run. With this
Release's own freeze, the entire five-form `MOVE to/from SR/CCR/USP`
family (opened at R0283) is closed — no batching decision needed, per
this project's own established practice of stating explicitly when a
family-closing Release has no remaining sibling to weigh against
(mirroring R0273's and R0278's own precedent).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_move_sr`'s own 13 new
tests, all passing. Given `cpu->sr = Supervisor|Trace|0x15` and the
opcode `MOVE SR,(A0)` with `A0=0x300`: executing it leaves memory at
`0x300` holding `Supervisor|Trace|0x15` exactly — the full word — and
`cpu->sr` itself completely unchanged. Given `cpu->sr = 0x0000`
(Supervisor clear): executing the same instruction still succeeds
normally, writing `0x0000` to the destination — no Privilege
Violation, unlike `MOVE <ea>,SR`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move_sr` (see Section
  9, extended in place) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research pass
  specifically tasked with resolving the discarded-read-before-write
  open question R0283's own Gate 0 had explicitly flagged and
  declined to answer, plus encoding/destination-set/privilege
  confirmation and a proactive collision grep)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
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

Any privilege enforcement (this form is unprivileged). A discarded
read before write (resolved as a clean write). Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. **With the entire `MOVE
to/from SR/CCR/USP` family now closed**, ADR-0009's own Future
Implications section names two remaining candidates for extending
`am_cpu_raise_exception` itself: Address Error (vector 3 — a
materially larger Release touching every fallible Memory-access
handler) and Interrupts/autovectoring (blocked until the Machine
Timing milestone). Other standing candidates: MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD (note: NBCD's own opcode, `0x4800`, is still
referenced as a canary-opcode replacement in two test files), CMPM,
`RESET`/`STOP` as real instructions (also privileged, ready to reuse
R0281's own helper), MOVEM/MOVEP/EXG, ADDX/SUBX, NEG/NEGX, JMP/JSR/
LINK/UNLK, TAS, RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0286_CPU_Move_Sr_Destination/
    ├── R0286_CPU_Move_Sr_Destination.md
    ├── specs/
    │   ├── move_sr_destination_semantics.md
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
