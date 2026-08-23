# R0342 — Technical Specification: TST Timing Data

Release: R0342_CPU_Instruction_Timing_Tst
Authority: ADR-0014 (Accepted, R0326) — no new decision. The `Memory`
composition mechanism is R0328's own, reused unchanged; the
bare-size-suffix register-form naming convention is CLR/NEG/NEGX/NOT's
own (R0338), reused unchanged.

## 1. Objective

Attach EXACT timing data to every TST.B/W/L dispatch row, closing
Table 8-6.

## 2. Exact scope: the 24 rows

All handlers matching `handle_tst_[bwl](_(ai|al|aw|di|ix|pd|pi))?`,
extracted with a function-definition-anchored regex — 8 forms (1
register + 7 memory modes: `ai`, `al`, `aw`, `di`, `ix`, `pd`, `pi`) ×
3 sizes = 24 rows.

| Family | Count |
|---|---|
| TST.B/W/L (8 forms × 3) | 24 |

## 3. Table 8-6's TST row

| Mnemonic | Size | Register | Memory |
|---|---|---|---|
| TST | Byte, Word, Long | 4(1/0) | 4(1/0)+ |

Unlike CLR/NEG/NEGX/NOT/NBCD (all double Register to `6(1/0)` and
Memory base to `12(1/2)+` at Long) and unlike TAS (Byte-only), TST
prints the SAME `4(1/0)` / `4(1/0)+` pair at every size. `Register` is
a standalone value, identical across sizes (destination is Dn, no
write, no long-doubling); `Memory` composes with Table 8-1 across the
seven addressing modes, and is numerically identical to `Register`
before EA composition (both `(4,1,0)`) — TST is the first Table 8-6
mnemonic whose Memory base costs nothing beyond the EA time itself.

## 4. Confirming the read-only, no-doubling shape

`handle_tst_b` and `handle_tst_l` (register forms) were read in full:
both read `cpu->d[reg]` directly, with no `am_memory_*` call beyond
the dispatcher's own opcode fetch, and advance `pc` by exactly 2 at
every size — confirming the size-invariant `4(1/0)`.

`handle_tst_b_ai` and `handle_tst_l_al` (memory forms) were read in
full: each performs exactly ONE destination read
(`am_memory_read8`/`data_read32`), never writes, and the Long form's
own EA-address fetch (`am_memory_read32` at `cpu->pc + 2`) is the
addressing mode's own extension-word cost, not an extra destination
access — confirming the Memory base does not double at Long, matching
the printed row exactly.

## 5. Composition formula

```
if mode == "reg":
    n, r, w = (4, 1, 0)   # identical at every size
else:
    base = (4, 1, 0)       # TST Memory base, identical to Register
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = 0
```

No conditional bump applies anywhere in TST's own row (none printed;
unlike Table 8-4's own `**` Long-immediate bump).

## 6. Double-entry verification of all 24 cells

Computed two independent ways before any implementation code was
written:

1. **Hand-typed Table 8-1** (the same EA-time table documented in the
   M68000 manual, already used at R0328/R0338-R0340), composed with
   TST's own `(4, 1, 0)` base.
2. **Regex-parsed from the codebase's own already-verified CLR
   constants**: `k_timing_clr_[bwl]_(ai|al|aw|di|ix|pd|pi)` extracted
   directly from `am_cpu.c`, with CLR's own printed base (`(8,1,1)` at
   Byte/Word, `(12,1,2)` at Long) subtracted out to recover Table
   8-1's own EA additions — a path that reuses no hand-typed EA data
   at all.

Both paths produced byte-for-byte identical results across all 24
cells:

| Mode | B/W `n(r/w)` | L `n(r/w)` |
|---|---|---|
| Register | 4(1/0) | 4(1/0) |
| (An) | 8(2/0) | 12(3/0) |
| (An)+ | 8(2/0) | 12(3/0) |
| -(An) | 10(2/0) | 14(3/0) |
| (d16,An) | 12(3/0) | 16(4/0) |
| (d8,An,Xn) | 14(3/0) | 18(4/0) |
| (xxx).W | 12(3/0) | 16(4/0) |
| (xxx).L | 16(4/0) | 20(5/0) |

## 7. Opcode encoding — confirmed before writing the generator

`handle_tst_b` (the register form): `reg = opcode & 0x0007` — a single
register field at bits 2-0, matching CLR/NEG/NEGX/NOT/NBCD's own bare
size-suffix convention exactly (`handle_tst_b` IS the register form;
there is no `handle_tst_b_dn`). `handle_tst_b_ai` (a memory form):
`reg_an = opcode & 0x07` — the EA's own register, same bit position.
Confirmed directly against `handle_tst_b`, `handle_tst_l`,
`handle_tst_b_ai`, and `handle_tst_l_al` before this file was written.

## 8. The disclosed test correction

R0341's own Section 15 reserved `ASL.W (An)` as the successor to
`TST.W`'s own placeholder role in four pre-existing tests
(`test_cpu_timing_exposure.c`: `test_an_unattached_form_reports_unavailable`,
`test_an_unattached_trapped_form_reports_unavailable`,
`test_publication_is_deterministic`'s own mixed sequence;
`test_cpu_timing_access_count.c`: `test_an_unattached_form_is_measured_and_recorded`).
This Release attaches TST's own dispatch rows, so all four uses are
swapped to `AM_CPU_OPCODE_ASL_W_AI_MATCH` — confirmed still gated `0`
(Table 8-7's own shift/rotate rows remain un-attached by this
Release's own scope) both before and after this Release's own
implementation. Necessity was confirmed by an actual Gate 4 failure
(3 of the 4 sites hard-fail; the fourth's own assertion does not
depend on which form is un-attached, so it does not fail, only its
comment goes stale) — see this Release's own `docs/README.md` for the
full before/after evidence.

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
