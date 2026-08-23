# Technical Specification — Batch B4: AND/OR Timing Data
Release: R0330_CPU_Instruction_Timing_And_Or
Authority: ADR-0014 (Accepted, R0326) — no new decision.

## 1. Objective

Attach EXACT timing data to every AND.B/W/L and OR.B/W/L dispatch row,
computed as `Table 8-4 base + Table 8-1 EA`.

## 2. Exact scope: the 106 rows

All handlers matching `handle_and_[bwl]_*` or `handle_or_[bwl]_*`,
extracted with a function-definition-anchored regex (`static
am_status_t handle_...(am_cpu_t`) rather than a bare string match — the
lesson B3's own spurious comment-only hit taught.

| Family | Count |
|---|---|
| AND.B (17 forms — no `pcdi`) | 17 |
| AND.W (17 forms — no `pcdi`) | 17 |
| AND.L (18 forms) | 18 |
| OR.B (18 forms) | 18 |
| OR.W (18 forms) | 18 |
| OR.L (18 forms) | 18 |
| **Total** | **106** |

AND's own missing B/W `pcdi` forms are a pre-existing feature of this
codebase (confirmed by grep: no `handle_and_b_pcdi_dn` or
`handle_and_w_pcdi_dn` exists; `handle_and_l_pcdi_dn` does), not
something this Release changes or should change.

## 3. Table 8-4's AND and OR rows

Both rows, confirmed byte-for-byte identical to each other by two
independent transcription passes:

| Size | op\<ea\>,An | op\<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|
| Byte, Word | — | 4(1/0) | 8(1/1) |
| Long | — | 6(1/0)\*\* | 12(1/2) |

No `op<ea>,An` column applies (dash in the source — no ANDA/ORA
mnemonic exists). The `**` bump rule and its resolved reading (bumped
base, Table 8-1's own EA time still added on top) are R0328's own,
reused unchanged.

## 4. Composition formula

Identical in shape to R0328/R0329's own, restricted to the two kinds
`ea_dn` and `dn_m` (no `ea_an`, since AND/OR have no An-destination
form):

```
base = Table8-4[mnem][size][kind]
if size == "l" and kind == "ea_dn" and ea_suffix in {"dn","an","imm"}:
    base = (8, 1, 0)   # the ** bump
ea = Table8-1[ea_suffix][size in {"b","w"} ? "Byte,Word" : "Long"]
n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

## 5. Opcode encoding — re-verified

The register-operand-at-bits-11-9 convention (R0328's own finding) was
checked directly against AND's and OR's own handler code before this
Release's test suite was written: `handle_and_b_ai_dn`, `handle_and_b_dn_ai`,
`handle_and_b_dn_pd`, `handle_and_b_dn_aw`, `handle_or_l_dn_al`. All
confirm the same convention as ADD/SUB.

## 6. Test suite requirements

- `tests/machine/test_cpu_timing_and_or.c`: one exposure test per form
  (106 forms, 212 checks) — AND and OR combined into one file, since
  they share exactly one composition shape (unlike ADD/SUB, which each
  got their own file matching this project's one-file-per-mnemonic
  convention, appropriate there because each mnemonic's own file
  already existed from the CPU Architecture milestone; AND's and OR's
  own value-level identity here is the exception, not a departure from
  convention for its own sake).
- `tests/machine/test_cpu_timing_access_count.c`, extended: 42
  representative forms (21 per mnemonic, mirroring B2's own sample
  shape).

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list, including
EOR (deferred to B5 — see Release Document Section 15 for the full
account of why its shape needs its own Gate 0).
