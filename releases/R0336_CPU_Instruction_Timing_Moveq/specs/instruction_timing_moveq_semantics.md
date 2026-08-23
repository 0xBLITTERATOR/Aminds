# Technical Specification — Batch B7 (Fourth Slice): MOVEQ Timing Data
Release: R0336_CPU_Instruction_Timing_Moveq
Authority: ADR-0014 (Accepted, R0326) — no new decision.

## 1. Objective

Attach EXACT timing data to MOVEQ's own single dispatch row.

## 2. Exact scope: the 1 row

`handle_moveq`, matched by `AM_CPU_OPCODE_MOVEQ_MASK`/`_MATCH`
(`0xF100`/`0x7000`) — the smallest possible slice this campaign has
attached.

## 3. Table 8-5's MOVEQ row

| Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|
| Long | 4(1/0) | — | — |

A single value, at Long size only (MOVEQ always sign-extends its own
8-bit immediate to fill the full 32-bit destination register — there
is no Byte or Word form). Both other columns are absent.

## 4. Confirming zero memory access and no extension word

`handle_moveq` was read in full: `(void)memory;` at the top of the
function, and no call to any `am_memory_*` function anywhere in the
body — the only bus access this instruction performs is the
dispatcher's own opcode fetch. `cpu->pc += 2u`, with the handler's own
comment stating "opcode word only; MOVEQ has no extension words". This
confirms the printed cell (`r=1`, matching the implicit opcode fetch;
`w=0`) with no composition needed at all — MOVEQ's own "immediate"
value is the low byte of the opcode word itself (`opcode & 0x00FF`,
sign-extended), never a separate extension word.

## 5. Composition formula

```
n, r, w = the printed cell directly (4, 1, 0) - no composition, ever
```

## 6. Opcode encoding — confirmed before writing the generator

`handle_moveq`: `reg = (opcode >> 9) & 0x07` — the destination register
sits at bits 11-9, Table 8-4's own convention, genuinely different
from every other Table 8-5 mnemonic this campaign has attached
(ADDI/SUBI/ANDI/EORI/ORI/CMPI all place their single register field at
bits 2-0). Confirmed directly, not assumed to match the immediately
preceding batches' own convention.

## 7. Test suite requirements

- `tests/machine/test_cpu_timing_moveq.c`: three forms (different
  destination registers, positive/negative/zero immediates), 6 checks
  — confirming the published cell is independent of both the register
  index and the immediate's own value, not merely correct for one
  arbitrarily chosen case.
- `tests/machine/test_cpu_timing_access_count.c`, extended: one form,
  2 checks — a direct real-bus-access confirmation.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
