# Technical Specification — Batch B8 (Fourth Slice): Scc Timing Data
Release: R0341_CPU_Instruction_Timing_Scc
Authority: ADR-0014 (Accepted, R0326) — no new decision. This Release
applies R0326's own already-proven outcome-dependent `EXACT`
publication pattern (the mechanism Bcc/STOP/DIVU already use) to a
fourth instruction family. No new Class, no new mechanism.

## 1. Objective

Attach EXACT timing data to Scc's own 16 Register-direct dispatch
rows, selected dynamically per real evaluated condition outcome.

## 2. Exact scope: the 16 rows (Register-direct only)

`handle_st`, `handle_sf`, `handle_shi`, `handle_sls`, `handle_scc`,
`handle_scs`, `handle_sne`, `handle_seq`, `handle_svc`, `handle_svs`,
`handle_spl`, `handle_smi`, `handle_sge`, `handle_slt`, `handle_sgt`,
`handle_sle` — 16 rows, one per M68000 condition code, ALL delegating
to a single shared function, `resolve_scc`.

| Family | Count |
|---|---|
| Scc (16 conditions, Register-direct only) | 16 |
| **Total** | **16** |

**Not 128** (16 conditions × 8 addressing modes) — see Section 5.

## 3. Table 8-6's Scc row

| Size | Register | Memory |
|---|---|---|
| Byte, False | 4(1/0) | 8(1/1)+ |
| Byte, True | 6(1/0) | 8(1/1)+ |

## 4. Gate 0 finding — the outcome affects `n` only, never `r`/`w`

`resolve_scc` was read in full:

```c
static am_status_t resolve_scc(am_cpu_t *cpu, uint16_t opcode, int condition_true)
{
    uint8_t reg;
    uint8_t byte_result;

    reg = (uint8_t)(opcode & 0x07u);
    byte_result = condition_true ? 0xFFu : 0x00u;
    cpu->d[reg] = (cpu->d[reg] & 0xFFFFFF00u) | byte_result;
    cpu->pc += 2u;
    return AM_OK;
}
```

No memory access occurs, for either outcome. `condition_true` affects
only the *value* written to the register — never the number of bus
cycles. Real access is `r=1` (opcode fetch), `w=0`, for BOTH `4(1/0)`
and `6(1/0)`. Each of the 16 condition-specific handlers (e.g.
`handle_seq`) was independently confirmed to follow the identical
shape: evaluate a boolean from `cpu->sr`, delegate to `resolve_scc`,
nothing else.

## 5. Gate 0 finding — no memory-form Scc handler exists

Every one of the 16 `k_opcode_table` entries for Scc uses
`MASK = 0xFFF8` — the addressing-mode field is part of the FIXED match
pattern (register-direct, mode `000`), not a variable bit. No
`handle_s<cc>_ai`/`_al`/`_aw`/`_di`/`_ix`/`_pd`/`_pi` function exists
anywhere in `src/machine/am_cpu.c`, for any condition. **This is a
pre-existing CPU-implementation gap: Scc's own memory-destination
addressing modes are not decoded by this CPU model at all.** Table
8-6's own `Memory` column (`8(1/1)+`, identical for both outcomes) has
no dispatch row to attach timing data to. Implementing new
addressing-mode decoding is CPU-architecture work — out of scope for a
timing-data batch (Smallest Correct Change, Manifest Sec 6.5) — and is
recorded as a known gap, not silently omitted.

## 6. Matching against ADR-0014's Classes — none required

- **Class M** does not fit: two exact, mutually-exclusive outcome
  values, not a "worst-case within 10%" maximum.
- **Class P** does not fit: there is no divergence between documented
  and real `r`/`w` for either outcome to disclose.
- **Class C** does not fit: neither printed cell is impossible or
  unknowable; both are directly usable as printed.

The correct framing is simpler than any of the three Classes: Scc is
an **outcome-dependent EXACT publication**, structurally identical to
Bcc's own taken/not-taken distinction, STOP's own supervisor/user-mode
distinction, and DIVU's own success/overflow-vs-divide-by-zero
distinction — all already proven in R0326's own proof set. The
publishing handler simply selects the correct one of two
pre-computed, printed-value constants at the point of publication,
based on the CPU's own real evaluated state.

## 7. Composition formula

```
n, r, w = k_timing_scc_dn_true  (6, 1, 0)   if condition_true
        = k_timing_scc_dn_false (4, 1, 0)   otherwise
```

Both are standalone, complete, directly-transcribed values — no EA
composition (register-direct, EA time is always zero).

## 8. Opcode encoding — confirmed before writing the generator

Register field at bits 2-0 (`reg = opcode & 0x07`), identical across
all 16 conditions since they share `resolve_scc`. Confirmed directly.

## 9. Test suite requirements

- `tests/machine/test_cpu_timing_scc.c`: one exposure test per
  reachable form — 16 conditions × 2 outcomes, minus ST's own
  unreachable "false" and SF's own unreachable "true" (both
  unconditional on real hardware; `handle_st`/`handle_sf` pass a
  hardcoded `1`/`0` to `resolve_scc`, never evaluating `cpu->sr` at
  all) = 30 forms, 60 checks.
- `tests/machine/test_cpu_timing_access_count.c`, extended: all 30
  reachable forms, exhaustively (60 checks) — no divergence to sample
  around, unlike R0340's own TAS finding.

## 10. Error contract

Unchanged from ADR-0014.

## 11. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list,
including Scc's own Memory-column addressing modes (Section 5) and
TST (the last remaining Table 8-6 mnemonic).
