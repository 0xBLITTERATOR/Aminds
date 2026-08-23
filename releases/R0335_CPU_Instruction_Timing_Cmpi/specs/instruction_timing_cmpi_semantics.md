# Technical Specification — Batch B7 (Third Slice): CMPI Timing Data
Release: R0335_CPU_Instruction_Timing_Cmpi
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition mechanism combines R0333's own register-field convention
with R0332's own read-only shape (CMP/CMPA at Table 8-4), both reused
unchanged.

## 1. Objective

Attach EXACT timing data to every CMPI.B/W/L dispatch row.

## 2. Exact scope: the 24 rows

All handlers matching `handle_cmpi_[bwl]_(ai|al|aw|di|dn|ix|pd|pi)`,
extracted with a function-definition-anchored regex — 8 addressing
modes × 3 sizes = 24 rows, confirmed to match exactly (no more, no
fewer than the expected grid).

| Family | Count |
|---|---|
| CMPI.B (8 forms) | 8 |
| CMPI.W (8 forms) | 8 |
| CMPI.L (8 forms) | 8 |
| **Total** | **24** |

## 3. Table 8-5's CMPI row

| Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|
| Byte, Word | 8(2/0) | — | 8(2/0)+ |
| Long | 14(3/0) | — | 12(3/0)+ |

Same shape as every other Table 8-5 immediate mnemonic in one respect
(standalone `op #,Dn` column, no `+`) and genuinely different in
another: the `op #,M` column, though present and `+`-marked (composes
with Table 8-1), is a **read-only compare**, not a read-modify-write —
its own base value (`8(2/0)` at B/W, `12(3/0)` at L) is correspondingly
smaller than ADDI/SUBI/ANDI/EORI/ORI's own memory-destination base
(`12(2/1)` at B/W, `20(3/2)` at L), consistent with performing one
fewer bus cycle (no write) throughout.

## 4. Confirming the read-only shape — verified, not assumed

**Question:** does CMPI's own `op #,M` column, despite carrying a `+`
like every write-capable Table 8-5 mnemonic's own column, actually
perform a write, or is it read-only like CMP's own shape at Table 8-4?

**Resolved: read-only, confirmed by direct code inspection.**
`handle_cmpi_b_ai` was read in full: it performs a real
`am_memory_read8` against the destination address, computes the
comparison result "for flags only — never stored" (per the handler's
own comment), and contains **no** corresponding `am_memory_write8`
anywhere in the function body. This matches the smaller printed base
exactly: no write component, `w=0` throughout, the same shape CMP's
own `op<ea>,Dn` column had at Table 8-4 (R0332/B6).

## 5. The Long `#,Dn` value — a coincidence noted, not explained

CMPI's own Long `op #,Dn` value (`14(3/0)`) happens to match ANDI's own
Long value from R0334. This Release's own Gate 0 re-read the printed
table text directly for CMPI's own row rather than assuming the match
held without checking — the two mnemonics' own values could easily
have diverged, and confirming CMPI's own row independently was the
only way to know. No primary-source statement connecting ANDI's and
CMPI's own Long register-direct costs was found; the coincidence is
recorded here as an observed fact, per No Fabricated Knowledge
(Manifest Sec 6.4) — not offered as an explained pattern.

## 6. Composition formula

```
if mode == "dn":
    n, r, w = the printed op #,Dn cell directly (8,2,0 at B/W; 14,3,0 at L)
else:
    base = Table8-5["op #,M"][size]   # 8(2/0) at B/W; 12(3/0) at L - read-only, w=0
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w   # w always 0
```

## 7. Opcode encoding — confirmed before writing the generator

Same convention as every Table 8-5 mnemonic this campaign has
attached: the EA's own register at bits 2-0, no second register field
at bits 11-9. Confirmed directly against `handle_cmpi_b_ai` and
`handle_cmpi_b_dn` before this file was written.

## 8. Test suite requirements

- `tests/machine/test_cpu_timing_cmpi.c`: one exposure test per form
  (24 forms, 48 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (9 of the 24 forms, 18 checks) covering every
  addressing mode at least once, spread across sizes, explicitly
  confirming `w=0` throughout against real bus behaviour.

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
