# Technical Specification — Batch B8 (Second Slice): NBCD Timing Data
Release: R0339_CPU_Instruction_Timing_Nbcd
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition mechanism and register-form naming convention are R0338's
own, reused unchanged.

## 1. Objective

Attach EXACT timing data to every NBCD dispatch row.

## 2. Exact scope: the 8 rows

`handle_nbcd` (Register form) plus `handle_nbcd_ai`, `handle_nbcd_pi`,
`handle_nbcd_pd`, `handle_nbcd_di`, `handle_nbcd_ix`, `handle_nbcd_aw`,
`handle_nbcd_al` (7 memory forms) — 8 rows total, matching Table 8-6's
own two-column NBCD row (`Register` + `Memory`) with no B/W/L split at
all (NBCD is Byte-only).

| Family | Count |
|---|---|
| NBCD (1 register + 7 memory forms) | 8 |
| **Total** | **8** |

## 3. Table 8-6's NBCD row

| Size | Register | Memory |
|---|---|---|
| Byte | 6(1/0) | 8(1/1)+ |

`Register` is a standalone value; `Memory` composes with Table 8-1's
own Byte/Word EA row (NBCD has no Long form to require the Long EA
row).

## 4. Confirming the composition shape

`handle_nbcd_ai` was read in full: it performs a real `am_memory_read8`
against the destination, computes the BCD subtraction, and performs a
real `am_memory_write8` of the result. This matches the printed
`8(1/1)+` base exactly (`r=1` explicit `+1` implicit opcode `=2`,
composed with EA; `w=1`), the same read-modify-write shape
`handle_clr_b_ai` had at R0338. NBCD's own BCD arithmetic (ten's-
complement subtraction with extend-flag borrow) has no bearing on
timing — only the bus-access pattern matters, and it is identical to
CLR's own.

## 5. Composition formula

```
if mode == "reg":
    n, r, w = the printed Register cell directly (6, 1, 0)
else:
    base = Table8-6["Memory"]   # 8(1/1) - Byte only, no size variation
    ea = Table8-1[mode]["Byte,Word"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

## 6. Opcode encoding — confirmed before writing the generator

Same convention as R0338's own CLR/NEG/NEGX/NOT: register field at
bits 2-0 (`handle_nbcd`: `reg = opcode & 0x0007`; `handle_nbcd_ai`:
`reg_an = opcode & 0x07`), no second field. Confirmed directly, not
assumed to carry over automatically.

## 7. Test suite requirements

- `tests/machine/test_cpu_timing_nbcd.c`: one exposure test per form
  (8 forms, 16 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: all 8
  forms exhaustively (16 checks) — not a sample, given the small
  scope.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
