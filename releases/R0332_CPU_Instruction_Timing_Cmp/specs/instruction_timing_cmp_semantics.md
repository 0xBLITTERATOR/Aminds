# Technical Specification — Batch B6: CMP/CMPA Timing Data
Release: R0332_CPU_Instruction_Timing_Cmp
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition mechanism for CMP/CMPA's own `ea_dn`/`ea_an` forms is
R0328's, reused unchanged; the absence of a `**` bump marker on
CMP/CMPA's own Long row (unlike ADD/SUB/AND/OR) required this
Release's own verification, documented below.

## 1. Objective

Attach EXACT timing data to every CMP.B/W/L and CMPA.W/L dispatch row.

## 2. Exact scope: the 57 rows

CMP: all handlers matching `handle_cmp_[bwl]_*_dn`, extracted with a
function-definition-anchored regex — 11 addressing modes
(`{ai,al,aw,di,dn,imm,ix,pcdi,pcix,pd,pi}`) × 3 sizes = 33 rows. **No
`an`-suffixed forms exist for CMP at any size** — comparing against an
address register's own value is CMPA's job, not CMP's; this is a
pre-existing dispatch-table gap (confirmed by exhaustive enumeration:
all 33 present handlers match the 11-mode × 3-size grid exactly, with
no 34th or 12th-mode form anywhere), not a timing-data gap, and is out
of scope to fill here.

CMPA: all handlers matching `handle_cmpa_[wl]_*`, extracted the same
way — 12 addressing modes
(`{ai,al,an,aw,di,dn,imm,ix,pcdi,pcix,pd,pi}`, including `an` this
time, since `CMPA <ea>,An` legitimately compares against another
address register) × 2 sizes (Word, Long — CMPA has no Byte form, since
address registers are never byte-addressed) = 24 rows.

| Family | Count |
|---|---|
| CMP.B (11 forms) | 11 |
| CMP.W (11 forms) | 11 |
| CMP.L (11 forms) | 11 |
| CMPA.W (12 forms) | 12 |
| CMPA.L (12 forms) | 12 |
| **Total** | **57** |

## 3. Table 8-4's CMP/CMPA row

| Size | op\<ea\>,An | op\<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|
| Byte, Word | 6(1/0)+ | 4(1/0)+ | — |
| Long | 6(1/0)+ | 6(1/0)+ | — |

The `op Dn,<M>` column is entirely absent ("—" in the printed table):
CMP only ever compares, it never writes a result back to memory, so
there is no memory-destination form at all — a genuinely simpler shape
than every prior mnemonic's own three-column row. Both remaining
columns carry `+` (compose with Table 8-1) at every size, and **neither
column carries a `**` marker on its Long line** — the detail this
Release's own Gate 0 had to verify rather than assume.

## 4. Resolving the "no bump" claim — verified, not assumed

**Question:** ADD/SUB/AND/OR's own Long rows all print `6(1/0)+**`,
where `**` means "the base of six is increased to eight if the
effective address mode is register direct or immediate." CMP/CMPA's
own Long row prints plain `6(1/0)+` with no `**` at all. Is this really
a difference in the M68000's own documented behavior for CMP/CMPA, or
a transcription omission?

**Resolved: it is a genuine difference, not an omission.** Two
independent pieces of evidence, both checked before any code was
written:

1. **The transcribed source text itself** (F-10,
   `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`)
   was re-read directly at this Release's own Gate 0: the CMP/CMPA row
   is printed without a `**` on either column at either size, while
   the ADD/SUB/AND/OR rows immediately above and below it in the same
   table clearly do carry the marker. The absence is not a parsing
   artifact of this Release's own tooling — it is what the source
   prints.
2. **Direct inspection of the real handler code**, the decisive check:
   `handle_cmp_l_dn_dn`, `handle_cmpa_l_an`, and `handle_cmpa_l_dn`
   were read in full. None contains any conditional branch on
   addressing mode, any special-cased cost for register-direct
   operands, or any deviation from the same "read both operands,
   compute flags, no memory access" shape every other CMP/CMPA handler
   follows. There is no bump logic anywhere in the code to omit or
   include — the base value is uniform by construction, matching the
   table's own uniform (unbumped) printed value exactly.

## 5. Composition formula

```
base_cmp   = size in {"b","w"} ? (4,1,0) : (6,1,0)   # op<ea>,Dn column
base_cmpa  = (6,1,0) regardless of size               # op<ea>,An column
ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

No conditional bump applies anywhere in CMP/CMPA's own row (it has
none printed, and none in the code). Every cell — including every
register-direct and immediate case — is the plain, uniform base plus
Table 8-1's own EA time, with EA(Dn) = EA(An) = 0(0/0).

## 6. Opcode encoding — confirmed before writing the generator

`handle_cmp_b_ai_dn`: `reg_dst` (the CMP destination Dn) at bits 11-9,
`reg_src_an` (the EA's own register) at bits 2-0. `handle_cmpa_w_dn`:
`reg_dst` (the CMPA destination An) at bits 11-9, `reg_src` (the EA's
own Dn register) at bits 2-0. Same convention as ADD/SUB/AND/OR
(destination register always at bits 11-9, EA's own register always
at bits 2-0) — confirmed directly against CMP/CMPA's own code, not
assumed to transfer from the previous batch.

## 7. Test suite requirements

- `tests/machine/test_cpu_timing_cmp.c`: one exposure test per form
  (57 forms, 114 checks) — exhaustive, matching the file naming and
  coverage convention every prior batch's own dedicated suite used.
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (28 of the 57 forms, 56 checks) covering every
  addressing mode at least once for both CMP and CMPA, plus every
  register-direct self case **exhaustively** at every applicable size
  (`CMP Dn,Dn` at B/W/L; `CMPA Dn,An` and `CMPA An,An` at W/L — seven
  forms total) since those are the batch's own crux claim (Section 4)
  and deserve the strongest available confirmation against real bus
  behaviour, matching the depth-of-verification-to-depth-of-risk
  discipline B5's own Release established.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
