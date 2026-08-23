# R0344 — Technical Specification: Table 8-8 Bit Manipulation Timing Data

Release: R0344_CPU_Instruction_Timing_Bit_Manipulation
Authority: ADR-0014 (Accepted, R0326) — no new decision. Decision 5
assigns "the starred Table 8-8 long forms" to Class **M**, published as
`MAXIMUM`; everything unstarred is `EXACT` under Decision 1.

## 1. Objective

Attach timing data to all 68 BCHG/BCLR/BSET/BTST dispatch rows,
closing Table 8-8.

## 2. Exact scope: the 68 rows

| Mnemonic | Register (Long) | Memory (Byte) | Total |
|---|---|---|---|
| BCHG | `dn_dn`, `imm_dn` | 7 modes x {dynamic, static} | 16 |
| BCLR | `dn_dn`, `imm_dn` | 7 modes x {dynamic, static} | 16 |
| BSET | `dn_dn`, `imm_dn` | 7 modes x {dynamic, static} | 16 |
| BTST | `dn_dn`, `imm_dn` | 9 modes x {dynamic, static} | 20 |
| | | | **68** |

"Dynamic" = bit number in a data register; "Static" = bit number in an
immediate extension word. BTST's two extra modes are `pcdi`/`pcix`,
legal for BTST alone because BTST alone never writes its destination.

## 3. The star mapping, cell by cell

Only six cells are starred — the Long **register** forms of BCHG, BCLR
and BSET:

| Form | Value | Kind |
|---|---|---|
| BCHG `dn_dn` | 8(1/0)* | MAXIMUM |
| BCHG `imm_dn` | 12(2/0)* | MAXIMUM |
| BCLR `dn_dn` | 10(1/0)* | MAXIMUM |
| BCLR `imm_dn` | 14(2/0)* | MAXIMUM |
| BSET `dn_dn` | 8(1/0)* | MAXIMUM |
| BSET `imm_dn` | 12(2/0)* | MAXIMUM |
| **BTST `dn_dn`** | **6(1/0)** | **EXACT** |
| **BTST `imm_dn`** | **10(2/0)** | **EXACT** |

BTST's Long forms are deliberately EXACT. The three starred mnemonics
write their destination and their cost depends on the bit's prior
value; BTST only reads, so nothing varies. Publishing BTST as MAXIMUM
would be a silent, permanent accuracy regression in the data.

**Only `n` is a maximum. `r`/`w` are exact on the starred rows too** —
`BCHG.L Dn,Dn` really performs one read and no write. This is why all
68 rows, starred or not, are MATCH rows in the instrumented
cross-check.

## 4. Composition

```
register (Long):   the printed cell, standalone (no EA)
memory   (Byte):   base + Table8-1[mode]["Byte,Word"]
   dynamic base:   BCHG/BCLR/BSET 8(1/1)   BTST 4(1/0)
   static  base:   BCHG/BCLR/BSET 12(2/1)  BTST 8(2/0)
```

## 5. Access shapes, verified across all 68 handlers

| Group | Shape |
|---|---|
| Register, dynamic | no memory access at all |
| Register, static | one extension-word read |
| BCHG/BCLR/BSET memory | one `read8` + one `write8` |
| BTST memory | one `read8`, no write |
| `ai`/`pi`/`pd` | no EA extension word |
| `di`/`ix`/`aw`/`pcdi`/`pcix` | one EA extension word |
| `al` | one `read32` |
| static forms | one extra extension-word read, taken FIRST |

Extension-word order for the static forms is bit-number word at
`pc+2`, then the EA extension word(s) at `pc+4` — confirmed against
`handle_bchg_imm_ai` and `handle_bchg_imm_al` before the tests were
seeded. PC-relative base is the address of the displacement word
itself.

## 6. Double-entry verification

Table 8-1's Byte column derived two independent ways:

1. Hand-typed from the manual as recorded in F-10.
2. Re-derived by parsing R0332's own already-Gate-4-verified
   `k_timing_cmp_b_<mode>_dn` constants and subtracting CMP's printed
   `4(1/0)` base.

Both agreed on all nine modes, PC-relative included.

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 3 Excluded list. No
placeholder swap is due: the current placeholder,
`CMPM.W (An)+,(An)+`, belongs to Table 8-11.
