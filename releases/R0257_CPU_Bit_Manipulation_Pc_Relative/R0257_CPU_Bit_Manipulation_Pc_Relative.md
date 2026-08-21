# Release R0257
## CPU Bit Manipulation: BTST Dn,(d16,PC) / (d8,PC,Xn), BTST #<data>,(d16,PC) / (d8,PC,Xn)

**Release ID:** R0257
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0257 closes Bit Manipulation's own last remaining gap: `BTST`'s
PC-relative control addressing, `(d16,PC)` and `(d8,PC,Xn)`, for both
bit-number sources (register and immediate). `BCHG`/`BCLR`/`BSET` are
explicitly excluded — PC-relative addressing is read-only on real
hardware, and those three mnemonics always write back to their
destination, so they can never legally target it. **With this
freeze, Bit Manipulation is complete: both bit-number sources, every
data-alterable destination mode (Dn plus all seven Memory `<ea>`
submodes), and BTST's own PC-relative control addressing.** This is
the eighteenth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
No new addressing mechanism is introduced — this Release reuses
LEA's/PEA's own PC-relative base-address computation (R0241/R0242)
verbatim: `base = cpu->pc + 2u`, the address of the extension word
actually used for the displacement/index calculation, not the opcode
address.

**Why BTST alone.** Confirmed directly from Musashi's own `btst,8,r`/
`btst,8,s` reference handlers: both are generic templates
instantiated across every valid addressing mode, including
`(d16,PC)`/`(d8,PC,Xn)`. `BCHG`/`BCLR`/`BSET`'s own handlers, by
contrast, have no such instantiation for PC-relative modes at all —
consistent with the 68000's own restriction that PC-relative
addressing is read-only, and `BCHG`/`BCLR`/`BSET` require a genuine
write. This Release's scope is BTST-only, touching no other Bit
Manipulation mnemonic and no other mnemonic family.

**Encoding.** Mode field `111`, register field `010` (PCDI) / `011`
(PCIX) — the same mode/register split LEA's own `AM_CPU_OPCODE_LEA_
PCDI`/`LEA_PCIX` and PEA's own `PEA_PCDI`/`PEA_PCIX` constants
already established. Applied to BTST's own register-form Dn base
(`0x0100`) gives `MATCH = 0x013A`/`0x013B` with `MASK = 0xF1FF` (only
the bit-number source register, bits 11-9, wildcarded — there is no
address-register field to wildcard for a control addressing mode).
Applied to the immediate-form Dn base (`0x0800`) gives `MATCH =
0x083A`/`0x083B` with `MASK = 0xFFFF` (fully fixed — the immediate
form has no register field of its own at all).

**PC-relative base address, re-derived per source rather than
assumed.** The register form has no bit-number extension word (the
bit number comes from a Dn register), so its own base is the address
of the FIRST (and only) extension word: `cpu->pc + 2u`, `pc += 4`
total — identical to LEA's/PEA's own R0241/R0242 finding. The
immediate form's own bit-number extension word is read FIRST at
`cpu->pc + 2u` (the ordering R0255/R0256 already established), so its
own PC-relative base is the address of the SECOND extension word —
`cpu->pc + 4u` — not `cpu->pc + 2u`. This was explicitly re-derived
from Musashi's own `m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix` (`uint
old_pc = REG_PC;` captured at the point the ea macro is invoked,
which for `btst,8,s,.` is AFTER `OPER_I_8()` has already consumed the
immediate word and advanced `REG_PC` past it) BEFORE any code was
written, not assumed by analogy to the register form. `pc += 6` total
for both `IMM_PCDI` and `IMM_PCIX`.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0x013A`/`0x013B`/`0x083A`/
`0x083B`. Found ZERO existing constants or handlers at these values.

No new files — `tests/machine/test_cpu_btst.c` is EXTENDED IN PLACE.
`test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c` are untouched,
since none of those three mnemonics has a PC-relative form.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that test a
single bit (bit number from a Dn register, or from an immediate
extension word, modulo 8) in a byte located via PC-relative
Displacement or PC-relative Indexed addressing.

---

# 4. Scope

### Included

- Four new `AM_CPU_OPCODE_BTST_{PCDI,PCIX}_MASK`/`MATCH` and
  `AM_CPU_OPCODE_BTST_IMM_{PCDI,PCIX}_MASK`/`MATCH` constant pairs
- Four new private handlers: `handle_btst_pcdi`, `handle_btst_pcix`,
  `handle_btst_imm_pcdi`, `handle_btst_imm_pcix`
- Four new table rows in `k_opcode_table`
- `tests/machine/test_cpu_btst.c` extended in place — no new
  executables
- Host-Side Automated Validation: 25 new checks across 12 new tests
- **MILESTONE: Bit Manipulation is now complete in its entirety**

### Excluded

- `BCHG`/`BCLR`/`BSET`'s own PC-relative forms — do not exist on real
  hardware, since PC-relative addressing is read-only
- `.W`/`.L` sizes — not applicable to Bit Manipulation's own Memory
  form
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0241/R0242 (frozen) — LEA's/PEA's own PC-relative base-address
formula, reused verbatim. R0253-R0256 (frozen) — BTST's own Memory
`<ea>` addressing computations and the immediate form's own
bit-number-word-first ordering, both directly reused.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0256's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `btst,8,r`/`btst,8,s` and `m68ki_get_ea_pcdi`/
  `m68ki_get_ea_pcix` reference handlers, consulted directly both to
  confirm BTST-only scope and to re-derive the immediate form's own
  PC-relative base-address offset
- Francesco's own CPU Architecture Release Optimization Protocol,
  consulted directly to determine this Release's own scope (via a
  Gate 0 research subagent launched after R0256's freeze)

---

# 7. Outputs

- Four new table entries correctly decoding `BTST Dn,(d16,PC)` /
  `Dn,(d8,PC,Xn)` / `#<data>,(d16,PC)` / `#<data>,(d8,PC,Xn)`
- `tests/machine/test_cpu_btst.c` — extended, 25 new checks across 12
  new tests
- All other pre-R0257 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- **Bit Manipulation's own complete coverage: both bit-number
  sources, every data-alterable destination mode, and BTST's own
  PC-relative control addressing**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 4 opcode constant pairs)

src/machine/
    am_cpu.c      (add 4 handlers, 4 table rows)

tests/machine/
    test_cpu_btst.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `tests/machine/test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c`, and every other pre-R0257 test
file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0257 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 25 new checks in `test_cpu_btst` pass (151/151 total);
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0257 test file OTHER than
  `test_cpu_btst.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms PCDI's/PCIX's own base is the address of
  the extension word ACTUALLY used for the displacement/index
  calculation, not the opcode address — for the immediate form,
  specifically the SECOND extension word, not the first (which holds
  the bit number);
- a dedicated test confirms a real AL-shaped (register form) or
  register-form-shaped (immediate form) opcode still decodes through
  its own handler, not PCDI's/the immediate form's.

### Note: zero test-authoring bugs, eighteenth consecutive clean Release

All 25 new checks passed on the first build/test run, including the
immediate form's own base-address derivation — genuinely unverified
territory before this Release, re-derived from Musashi's own source
before any code was written rather than assumed.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_btst`'s own new total, all
passing. Given `PC` pointing at a `BTST #2,(d16,PC)` opcode with a
bit-number extension word of `2` and a displacement extension word of
`16`, the destination address is computed as the address of the
DISPLACEMENT word itself (not the opcode address, and not the
bit-number word's own address) plus `16` — confirming the immediate
form's own PC-relative base tracks its own second extension word, not
the register form's convention applied naively.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_btst` (see Section 9)
  and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  `btst,8,r`/`btst,8,s` and `m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix`
  reference handlers consulted directly, both to confirm BTST-only
  scope and to re-derive the immediate form's own base-address
  offset; scope determined per the Release Optimization Protocol,
  following a Gate 0 research subagent's own recommendation launched
  after R0256's freeze, independently re-verified before acting on
  it)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`BCHG`/`BCLR`/`BSET`'s own PC-relative forms (do not exist on real
hardware). `.W`/`.L` sizes. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. **With this freeze, Bit
Manipulation is complete in its entirety** — both bit-number sources,
every data-alterable destination mode, and BTST's own PC-relative
control addressing. Candidates for the next Release include: the
byte/word "second wave" for either Shift/Rotate count form,
MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0257_CPU_Bit_Manipulation_Pc_Relative/
    ├── R0257_CPU_Bit_Manipulation_Pc_Relative.md
    ├── specs/
    │   ├── bit_manipulation_pc_relative_semantics.md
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
