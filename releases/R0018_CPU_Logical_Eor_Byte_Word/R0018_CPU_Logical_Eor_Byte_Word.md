# Release R0018
## CPU Logical: EOR.B/W Dn,Dn

**Release ID:** R0018
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0018 decodes and executes EOR.B Dn,Dn and EOR.W Dn,Dn — the "second
wave" R0017 itself named, mirroring ADD/SUB/CMP's own `.L`-first,
`.B`/`.W`-second pattern (R0010→R0013, R0011→R0014, R0012→R0015). With
this Release, AND, OR, and EOR Dn,Dn reach the same
all-three-sizes-complete state ADD/SUB/CMP and MOVE already hold.

It also delivers the correction R0016 and R0017 both anticipated but
deliberately left undone: `tests/machine/test_cpu_cmp.c`'s own
regression opcode `0xB100` turns out to be EOR.B Dn,Dn's real
encoding, not a rejected shape.

It continues the Roadmap's CPU Architecture milestone's Logical
family, building on R0017.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
**No new ADR is introduced** — the 13th consecutive Release reaching
this determination. Combining two already-proven idioms — the
two-sided partial-width read/write shape (MOVE.B/W, R0009; reused by
ADD.B/W, SUB.B/W) and EOR.L's own reversed register roles (R0017) — is
a data-flow detail internal to two new handler functions, not a change
to any existing architectural boundary. See `docs/README.md`.

**The first CROSS-MNEMONIC occurrence of the "own regression opcode
now real" pattern.** Every prior occurrence (R0013/ADD.B-W,
R0014/SUB.B-W, R0015/CMP.B-W) corrected a Release's own prior test of
its **own** mnemonic's own file. Here, `test_cpu_cmp.c` — CMP's file —
has its own regression opcode (`0xB100`, `OPCODE_CMP_OPMODE_100_SHAPE`)
invalidated by a **different** mnemonic (EOR) becoming real. The two
only collide because they share the top nibble `1011` (`0xB`). This
was precisely predicted by R0016 (imprecisely, as "CMPM's territory")
and corrected in framing by R0017 (as "EOR.B's future territory, not
EOR.L's") — this Release makes the prediction concrete: `EOR D0,D0` at
byte width is always exactly zero, the same self-XOR-to-zero fact
`EOR.L D3,D3` established (R0017), now also visible from CMP's own
test file. See `docs/README.md` and
`specs/logical_eor_semantics_bw.md`.

`tests/machine/test_cpu_eor.c` is **extended in place**, not forked —
same mnemonic, joint R0017+R0018 ownership, mirroring
`test_cpu_add.c`'s and `test_cpu_sub.c`'s own precedent exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly XOR
a byte/word slice from one data register into another, **with the
`Dn`/`<ea>` register fields reversed from every non-EOR two-operand
instruction** (the same reversal EOR.L established, R0017) — combined
for the first time with the two-sided partial-width idiom (source's
stale upper bits discarded on read, destination's stale upper bits
preserved on write) — computing N/Z from the narrow result,
unconditionally clearing V/C, leaving X untouched — while correctly
excluding CMPM.B/W-shaped opcodes, and correcting `test_cpu_cmp.c`'s
own now-invalidated regression assumption about opcode `0xB100`.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_EOR_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_eor_b_dn_dn`, `handle_eor_w_dn_dn` — two new private
  handlers, combining the partial-width idiom with EOR's reversed
  roles
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_eor.c`
  extended in place (77 new checks, 118 total in this suite)
- The cross-mnemonic correction to `tests/machine/test_cpu_cmp.c`:
  `test_cmp_does_not_misdecode_opmode_100_shaped_opcode` updated to
  assert EOR.B's real self-XOR-to-zero effect instead of
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` (net +1 check, 119 total in that
  suite)

### Excluded

- ANDI/ORI/EORI (immediate forms)
- AND.B/W, OR.B/W — each mnemonic's own separately-deferred "second
  wave," not bundled here (R0016's own deferred scope)
- CMPM (a distinct mnemonic, correctly excluded but not implemented)
- Any memory-addressing-mode form of EOR — Dn-direct only, both sides
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0017 (frozen) — the dispatch table (ADR-0007), EOR.L's reversed-role
mechanism and its own Gate-0 research (ground-truth decode table,
direct EOR-page fetch), reused directly without re-derivation. R0013/
R0014 (frozen) — the two-sided partial-width idiom (source's stale
bits discarded on read, destination's stale bits preserved on write),
reused directly, applied here to the swapped fields.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0016's and R0017's own Gate-0 research as the concrete constraint
  this Release builds on - no new web search needed
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Two new table entries correctly decoding EOR.B Dn,Dn and EOR.W
  Dn,Dn, including the reversed register roles at narrow width, the
  two-sided partial-width read/write, the fixed V/C-clear CCR
  computation, and the CMPM.B/W exclusions
- `tests/machine/test_cpu_eor.c` extended with 77 new checks (118
  total in this suite, 918 across all fifteen suites)
- `tests/machine/test_cpu_cmp.c` corrected in place (net +1 check, 119
  total in that suite) — the session's first cross-mnemonic "own
  regression opcode now real" correction
- All thirteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_DN / EOR_W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_dn, handle_eor_w_dn_dn, 2 table rows)

tests/machine/
    test_cpu_eor.c   (extended: generalized eor_opcode(), new .B/.W
                       sections, one cross-size test, updated main())
    test_cpu_cmp.c   (corrected in place: OPCODE_CMP_OPMODE_100_SHAPE's
                       comment and test_cmp_does_not_misdecode_opmode_100_shaped_opcode's
                       body, now asserting EOR.B's real effect)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all thirteen other pre-R0018 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0018 is considered complete when:

- `aminds_machine` and all fifteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (118 checks) passes;
- every check in `test_cpu_cmp` (119 checks, including the corrected
  test) passes;
- all thirteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all thirteen other pre-R0018 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the role-reversal tests at both new sizes
  (`test_eor_b_writes_to_ea_register_not_dn_register`,
  `test_eor_w_writes_to_ea_register_not_dn_register`, and their
  `field_order_is_not_accidentally_symmetric` counterparts) are
  manually traced by hand during Gate 4, confirming they would fail
  (not silently pass) if `reg_src`/`reg_dst` were swapped in either
  handler;
- `test_cpu_cmp.c`'s corrected test asserts the real EOR.B effect
  (self-XOR-to-zero), not merely "no longer NOT_IMPLEMENTED."

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0017's checks, `test_cpu_eor`'s 118-check suite,
`test_cpu_cmp`'s corrected 119-check suite, and the static allocation
check — all passing (918 total). Given `EOR.B D1,D5` (`Dn=D1` source,
`<ea>=D5` destination) with `D1 = 0x0000005A` and `D5 = 0x123456A5`,
`D5` becomes `0x123456FF` and `D1` remains unchanged. Given the opcode
`0xB100` (`EOR.B D0,D0` in EOR's own field naming) with `D0` holding
any poison value, `D0`'s low byte becomes exactly zero and `Z` is set
— the same opcode `test_cpu_cmp.c` spent three Releases (R0012, R0016,
R0017) correctly rejecting, now correctly accepted for what it always
really was.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_eor` and
  `test_cpu_cmp` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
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

As R0001-R0017: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ANDI/ORI/EORI. AND.B/W and OR.B/W (each mnemonic's own separately
deferred second wave). CMPM. No memory-addressing forms of EOR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With ADD, SUB, CMP, and now EOR all
complete at every size, and AND/OR still `.L`-only (R0016's own
deferred byte/word forms), candidates include: AND.B/W and OR.B/W
(completing the Logical family at parity with Arithmetic); Bcc
(branch instructions, still not yet built); memory-addressing modes (a
genuinely larger architectural step); or the deferred Raspberry Pi 4
Platform Bring-Up once the ordered hardware arrives. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0017:

```
releases/
└── R0018_CPU_Logical_Eor_Byte_Word/
    ├── R0018_CPU_Logical_Eor_Byte_Word.md   (this document)
    ├── specs/
    │   ├── logical_eor_semantics_bw.md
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
