# R0343 — Technical Specification: Table 8-7 Shift/Rotate Timing Data

Release: R0343_CPU_Instruction_Timing_Shift_Rotate
Authority: ADR-0014 (Accepted, R0326) — no new decision. Decision 1
("EXACT = the documented cell **or formula**") and Decision 4
("count- and mask-dependent forms use the documented formulas, `6+2n`
… with `n` supplied by the handler, which alone knows it") between
them pre-authorise everything this Release does.

## 1. Objective

Attach EXACT timing data to the 103 remaining shift/rotate dispatch
rows, closing Table 8-7.

## 2. Exact scope: 103 of 104 rows

All handlers matching
`handle_(asl|asr|lsl|lsr|rol|ror|roxl|roxr)_[bwl](_dn|_dn_r|_(ai|pi|pd|di|ix|aw|al))?`.

| Family | Count |
|---|---|
| Quick-immediate register (`_[bwl]_dn`) | 24 |
| Register-count register (`_[bwl]_dn_r`) | 24 |
| Memory, word only (`_w_<mode>`) | 56 |
| **Total present** | **104** |
| Less R0326's proof-set form `handle_lsl_w_dn` | −1 |
| **This Release** | **103** |

## 3. Table 8-7 as printed

| Instruction | Size | Register | Memory |
|---|---|---|---|
| ASR, ASL / LSR, LSL / ROR, ROL / ROXR, ROXL | Byte, Word | 6+2n(1/0) | 8(1/1)+ |
| | Long | 8+2n(1/0) | — |

One row, eight mnemonics. Per ADR-0014 Decision 4 ("data
representation mirrors the source's own shape") this Release stores
**one** set of constants for all eight, not eight identical copies —
unlike Table 8-6, which prints a separate row per mnemonic and was
therefore given per-mnemonic constants at R0338.

## 4. Composition

```
register:  n = base + 2*count      r = 1   w = 0
           base = 6 (Byte, Word) | 8 (Long)
           count = the RAW 6-bit count (see Sec 5)

memory:    base = (8, 1, 1)        # word only
           ea   = Table8-1[mode]["Byte,Word"]
           n = base.n + ea.n; r = base.r + ea.r; w = 1
```

No memory form exists for Byte or Long: Table 8-7 prints "—" for the
Long memory form, and this model has no byte or long memory-shift
handler either. A memory shift on the MC68000 is always exactly one
bit, on a word — confirmed against every one of the 56 memory
handlers (each shifts by literal `1`).

## 5. `n` is the RAW count, never the effective one

Every register-count handler masks the count register to six bits
(`cpu->d[reg] & 0x3F`, range 0–63) and then takes one of two
`cpu->pc +=` paths. **The early-return path is not uniformly a
zero-count path:**

| Mnemonics | Early-return guard | Meaning |
|---|---|---|
| ASL/ASR/LSL/LSR | `count == 0` | genuinely zero |
| ROL/ROR | `orig_shift == 0` | genuinely zero |
| ROXL/ROXR | `shift == 0`, `shift = orig_shift % 9 / 17 / 33` | **zero *net effect*, non-zero count** |

`ROXL.B D1,D0` with `D1 = 9` therefore performs no net rotation, takes
the early return, and still costs `6 + 2·9 = 24` clocks — the hardware
performs nine real rotate steps. Publishing the base on that path
would be wrong by 18 clocks.

**Implementation rule:** the publish call on *both* paths passes the
raw masked count (`count` or `orig_shift`), never the reduced `shift`.

## 6. The memory cells, double-entry verified

| Mode | Table 8-1 EA (Word) | Published |
|---|---|---|
| (An) | 4(1/0) | 12(2/1) |
| (An)+ | 4(1/0) | 12(2/1) |
| −(An) | 6(1/0) | 14(2/1) |
| (d16,An) | 8(2/0) | 16(3/1) |
| (d8,An,Xn) | 10(2/0) | 18(3/1) |
| (xxx).W | 8(2/0) | 16(3/1) |
| (xxx).L | 12(3/0) | 20(4/1) |

Leg 1: hand-typed Table 8-1 + the `8(1/1)` base. Leg 2: re-derived by
parsing R0338's own already-verified `k_timing_clr_w_*` constants,
which share the identical base. Both legs matched byte-for-byte.

## 7. Structural additions, and what was deliberately not touched

One macro (`AM_CPU_TIMING_SHIFT_REGISTER_BASE_LONG 8u`) extending
R0326's own family, and one file-local static helper
(`timing_publish_shift_register`) beside the existing
`timing_publish_cell`. The helper exists because 71 register call
sites would otherwise each carry a copy of the same multi-line
expression; it introduces no new type, no header change and no new CPU
state.

`handle_lsl_w_dn` — R0326's proof-set form — keeps its original inline
publication and is **not** refactored through the helper (Manifest
Sec 6.5, Smallest Correct Change). Its row was already gated `1u` and
already correct; touching it would be incidental refactoring inside a
feature Release.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 3 Excluded list.
