# Technical Specification — Batch B7 (Second Slice): ANDI/EORI/ORI Timing Data
Release: R0334_CPU_Instruction_Timing_Andi_Eori_Ori
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition mechanism is R0333's own, reused unchanged; the ANDI Long
`#,Dn` discrepancy required this Release's own verification, documented
below.

## 1. Objective

Attach EXACT timing data to every ANDI.B/W/L, EORI.B/W/L, and
ORI.B/W/L dispatch row (their own Table 8-12 CCR/SR forms excluded).

## 2. Exact scope: the 72 rows

All handlers matching `handle_(andi|eori|ori)_[bwl]_(ai|al|aw|di|dn|ix|pd|pi)`,
extracted with a function-definition-anchored regex — 8 addressing
modes × 3 sizes × 3 mnemonics = 72 rows. Each mnemonic also carries two
additional handlers (`handle_*_b_ccr`, `handle_*_w_sr`) confirmed to
belong to Table 8-12, explicitly excluded from this count and from
this Release's own row-gate flips.

| Family | Count |
|---|---|
| ANDI.B/W/L (8 modes × 3) | 24 |
| EORI.B/W/L (8 modes × 3) | 24 |
| ORI.B/W/L (8 modes × 3) | 24 |
| **Total** | **72** |

## 3. Table 8-5's ANDI/EORI/ORI rows

| Mnemonic | Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|---|
| ANDI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | **14(3/0)** | — | 20(3/2)+ |
| EORI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |
| ORI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |

Every row shares R0333's own ADDI/SUBI shape: no `op #,An` column at
all, no `+` on the `op #,Dn` column at any size (a standalone value),
`+` on the `op #,M` column (composes with Table 8-1). **The one
exception: ANDI's own Long `op #,Dn` value is `14(3/0)`, where EORI
and ORI both share `16(3/0)` with ADDI/SUBI.**

## 4. Confirming the ANDI discrepancy — verified, not assumed

**Question:** is ANDI's own differing Long `#,Dn` value real, or a
transcription artifact this session's own earlier summary introduced?

**Resolved: real, confirmed two ways.**

1. **The transcribed source text itself** was re-read directly at this
   Release's own Gate 0: the ANDI row prints `14(3/0)` at Long size,
   distinctly different from EORI's and ORI's own `16(3/0)` printed
   immediately above and below it in the same table. Not a parsing
   artifact.
2. **Direct inspection of `handle_andi_l_dn`**, the decisive check: it
   performs exactly the same single `am_memory_read32` immediate read
   as `handle_eori_l_dn` and `handle_ori_l_dn` (real access count
   `r=2`, `+1` implicit opcode fetch `= 3`, matching the printed `r=3`
   in `14(3/0)` exactly), with no conditional logic distinguishing it
   from its siblings. The difference lives entirely in the documented
   total cycle count (`n`), which this campaign's own contract
   (ADR-0014) takes from the primary source directly rather than
   re-deriving from bus access counts — the same "`n` differs, `r`/`w`
   does not" pattern this campaign first documented at Table 8-4's own
   `**`-bump cases (R0328/B2) and confirmed again at CMP/CMPA's own "no
   bump" case (R0332/B6).

## 5. Composition formula

```
if mode == "dn":
    n, r, w = the printed op #,Dn cell directly
              (8,2,0 at B/W for all three; 14,3,0 at L for ANDI, 16,3,0 at L for EORI/ORI)
else:
    base = Table8-5["op #,M"][size]   # 12(2/1) at B/W; 20(3/2) at L - same for all three
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

## 6. The CCR/SR exclusion — confirmed, not assumed absent

Table 8-12 (Miscellaneous) lists "ANDI to CCR" (Byte, `20(3/0)`),
"ANDI to SR" (Word, `20(3/0)`), "EORI to CCR" (`20(3/0)`), "EORI to SR"
(`20(3/0)`), "ORI to CCR" (`20(3/0)`), and "ORI to SR" (`20(3/0)`) — all
six forms share the identical printed value, and all six are a
different table from Table 8-5's own ANDI/EORI/ORI rows despite
sharing the mnemonic name. `handle_andi_b_ccr`, `handle_andi_w_sr`, and
their EORI/ORI counterparts implement these forms; they are
deliberately left ungated (`UNAVAILABLE`) by this Release, owned by
whichever future batch reaches Table 8-12.

## 7. Opcode encoding — confirmed before writing the generator

Same convention as ADDI/SUBI (R0333): the EA's own register at bits
2-0, no second register field at bits 11-9. Confirmed directly against
`handle_andi_b_ai`, `handle_eori_b_ai`, and `handle_ori_w_dn` before
this file was written.

## 8. Test suite requirements

- `tests/machine/test_cpu_timing_andi_eori_ori.c`: one exposure test
  per form (72 forms, 144 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (23 of the 72 forms, 46 checks) covering every
  addressing mode at least once for all three mnemonics, spread across
  sizes, and explicitly including `ANDI.L #,Dn` — the batch's own crux
  value — measured directly against real bus behaviour.

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
