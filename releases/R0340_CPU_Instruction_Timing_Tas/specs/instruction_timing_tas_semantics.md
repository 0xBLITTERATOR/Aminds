# Technical Specification — Batch B8 (Third Slice): TAS Timing Data
Release: R0340_CPU_Instruction_Timing_Tas
Authority: ADR-0014 (Accepted, R0326) — no new decision. This
Release applies R0326's own already-approved Class P framework
(`specs/instruction_timing_semantics.md` Section 8.4) to a genuinely
new instance, registering the new disclosed simplification **S-2** and
exception-list entry **X-P7**. R0326's own frozen spec file is cited,
not edited (Manifest Sec 11.2).

## 1. Objective

Attach EXACT timing data to every TAS dispatch row, publishing the
documented figure faithfully while disclosing and testing this
model's own real bus-access shortfall against it.

## 2. Exact scope: the 8 rows

`handle_tas` (Register form) plus `handle_tas_ai`, `handle_tas_pi`,
`handle_tas_pd`, `handle_tas_di`, `handle_tas_ix`, `handle_tas_aw`,
`handle_tas_al` (7 memory forms) — 8 rows total, matching Table 8-6's
own two-column TAS row with no B/W/L split (TAS is Byte-only).

| Family | Count |
|---|---|
| TAS (1 register + 7 memory forms) | 8 |
| **Total** | **8** |

## 3. Table 8-6's TAS row

| Size | Register | Memory |
|---|---|---|
| Byte | 4(1/0) | 14(2/1)+ |

## 4. The finding: TAS's own Memory base is genuinely higher

Compare TAS's own Memory base (`14(2/1)`) against CLR/NEG/NEGX/NOT/
NBCD's own shared base (`8(1/1)`): **+6 clocks, +1 read.** This
Release's own Gate 0 did not assume this was an ordinary base value to
compose the same way — it read every one of TAS's own 7 memory-form
handlers directly.

## 5. Confirming the uniform gap — verified against every handler

`handle_tas_ai`, `handle_tas_pi`, `handle_tas_pd`, `handle_tas_di`,
`handle_tas_ix`, `handle_tas_aw`, and `handle_tas_al` were each read in
full. Every one performs exactly one `am_memory_read8` followed by
exactly one `am_memory_write8` — structurally identical to
`handle_clr_b_ai`'s own shape, with no extra bus access of any kind.
If TAS's own base composed with Table 8-1's own EA the same way CLR's
did, the composed `r` would be **one read higher** than every one of
these handlers actually performs, uniformly across all 7 addressing
modes:

| Mode | Composed (documented) | Real (this model) | Gap |
|---|---|---|---|
| `(An)` / `(An)+` / `-(An)` | (18 or 20)(3/1) | (2/1) | −1 read |
| `(d16,An)` / `(d8,An,Xn)` / `(xxx).W` | (22 or 24)(4/1) | (3/1) | −1 read |
| `(xxx).L` | 26(5/1) | (4/1) | −1 read |

Writes match exactly in every case (`w=1`). The gap is constant and
mode-independent — one read, always — ruling out both a transcription
error (which would not produce a uniform pattern across 7 independent
addressing-mode implementations) and a composition-formula error
(the formula itself is identical to every other single-operand
mnemonic this campaign has already verified extensively).

## 6. Primary-source corroboration — already in the milestone's own research record

R0325's own Research record (finding F-6, AHRM node012B) already
documents, independently of this batch's own question:

> Avoid the TAS instruction. [...] the indivisible read-modify-write
> cycle that is used only in this instruction will not fit into a DMA
> memory access slot.

This confirms, from an authoritative primary source already vetted at
this milestone's own Gate 2, that TAS performs a genuinely different
kind of bus cycle on real MC68000 hardware: an **indivisible, locked**
read-modify-write that cannot be interrupted, not even by DMA. This
model's own `handle_tas_*` handlers do not reproduce that lock — they
perform a plain, interruptible read then a plain, interruptible write,
exactly like CLR's own. The MC68000 User's Manual's own higher
documented figure for TAS is consistent with this real hardware
feature; the AHRM's own remark corroborates the underlying mechanism
without this specification claiming the User's Manual itself states
the connection explicitly — the two documents are read as independent,
mutually consistent sources, not conflated.

## 7. Resolution: S-2 (disclosed simplification) and X-P7 (exception-list entry)

Following R0326's own Class P framework (`specs/instruction_timing_semantics.md`
Section 8.4) precisely, which explicitly anticipated this case
("single-operand forms join only if their handler's access pattern —
e.g. CLR's read-before-write — is traced to differ"):

- **S-2** (new disclosed simplification, alongside S-1's own
  fetch-ahead gap): this model does not implement the MC68000's own
  indivisible/locked bus cycle for TAS. Consequence: TAS's own real
  execution in this model is interruptible by DMA in a way the
  documented figure assumes it is not — a named obligation for the
  future bus-wiring Release (ADR-0015), which will need an actual
  locked-bus-cycle primitive if DMA-slot contention around TAS is ever
  modeled precisely.
- **X-P7** (new exception-list entry, extending Class P): TAS's own 7
  memory forms. Documented figure published and charged exactly as
  composed; the model's own real access is one read short at every
  form, `w` identical. Trigger for re-examination: bus-trace evidence,
  or an actual locked-cycle implementation at the bus-wiring Release
  (same triggers Class P's own other entries already carry).

**What this means for publication:** the documented `n(r/w)` is
published exactly as composed (base `14(2/1)` + Table 8-1 EA, the same
formula every other single-operand mnemonic used) — `kind = EXACT`,
matching Table 8-6 precisely. This Release does **not** adjust the
published value to match the model's own simplified bus behaviour
(unlike X-C1's own resolution for STOP, which changed the published
value because the documented figure was physically impossible for the
model to produce). TAS's own documented figure is not impossible —
it is simply higher than what an un-locked read-then-write pair
requires, and Class P's own established shape (publish documented,
disclose and test the real shortfall) is the correct fit, not X-C1's.

## 8. Composition formula

```
if mode == "reg":
    n, r, w = the printed Register cell directly (4, 1, 0) - no gap, no memory access at all
else:
    base = Table8-6["Memory"]   # 14(2/1) - Byte only
    ea = Table8-1[mode]["Byte,Word"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w   # published as-is; real r is 1 lower (X-P7/S-2)
```

## 9. Opcode encoding — confirmed before writing the generator

Same convention as R0338/R0339's own CLR/NEG/NEGX/NOT/NBCD: register
field at bits 2-0, no second field. Confirmed directly against
`handle_tas` and `handle_tas_ai` before this file was written.

## 10. Test suite requirements

- `tests/machine/test_cpu_timing_tas.c`: one exposure test per form (8
  forms, 16 checks), asserting the DOCUMENTED composed values.
- `tests/machine/test_cpu_timing_access_count.c`, extended:
  - `test_match_rows_b8c`: TAS's own Register form (matches exactly,
    ordinary mechanism, 2 checks).
  - `expect_tas_lock_difference`: a new helper, structurally identical
    to `expect_recorded_difference` (S-1's own mechanism) but with
    S-2-accurate wording, so a future failure is never misattributed
    to the wrong simplification.
  - `test_tas_indivisible_lock_exception_list`: all 7 memory forms,
    exhaustively (not sampled, given the genuine interpretive weight),
    each confirming the real access shortfall against X-P7 (7 checks).

## 11. Error contract

Unchanged from ADR-0014.

## 12. Out of scope (disclosed)

Every item in the Release Document's Section 5 Excluded list.
