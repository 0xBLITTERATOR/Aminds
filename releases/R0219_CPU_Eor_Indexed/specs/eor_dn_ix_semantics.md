# Technical Specification — EOR.L Dn,(d8,An,Xn) Semantics
Release: R0219_CPU_Eor_Indexed

## Objective
Derive `EOR.L Dn,(d8,An,Xn)`'s encoding as EOR's own FIFTH addressing-
mode mechanism — Indexed — its own only direction, mirroring AND's own
R0161 write-direction establishment pattern.

## Encoding

```
EOR.L Dn,(d8,An,Xn): 1011 DDD 110 110 AAA
                       followed by one 16-bit brief extension word:
                       bit 15: index_is_an (1=An, 0=Dn)
                       bits 14-12: index register number
                       bit 11: index_is_long (1=.L, 0=.W sign-extended)
                       bits 7-0: signed 8-bit displacement
```

`AM_CPU_OPCODE_EOR_L_DN_IX_MATCH = 0xB1B0`, from EOR.L Dn,(An)'s own
R0211 `MATCH = 0xB190` via the `+0x20` ea-mode step (`010` → `110`,
four mode-field steps of `+0x08` each) — re-derived fresh from EOR's
own actual `0xB190` base value, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (from `0xC190`) for the
arithmetic step shape. `AM_CPU_OPCODE_EOR_L_DN_IX_MASK = 0xF1F8`,
unchanged shape.

## Brief-extension-word index decode, confirmed via AND before
writing any code

Confirmed directly from AND's own `handle_and_l_dn_ix`:

```c
index_is_an = (uint8_t)((ext_word >> 15) & 0x01u);
index_reg = (uint8_t)((ext_word >> 12) & 0x07u);
index_is_long = (uint8_t)((ext_word >> 11) & 0x01u);
disp8 = (int8_t)(ext_word & 0x00FFu);

if (index_is_an != 0u) {
    index_value = (int32_t)read_address_register(cpu, index_reg);
} else {
    index_value = (int32_t)cpu->d[index_reg];
}
if (index_is_long == 0u) {
    index_value = (int32_t)(int16_t)(uint16_t)index_value;
}

address = base + index_value + disp8;
```

EOR's own handler reuses this decode formula unchanged, combined with
R0217's own read-modify-write shape (`result = dst ^ src` in place of
`result = src & dst`).

## Execution

```
ext_word = Memory16[pc + 2]                    (fallible operation #1)
(index_is_an, index_reg, index_is_long, disp8) = decode(ext_word)
index_value = Dn_or_An[index_reg], sign-extended per index_is_long
address = An(base) + index_value + disp8       (no fallible operation)
dst = Memory32[address]                        (fallible operation #2)
result = dst ^ Dn
Memory32[address] = result                     (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

Dn (the SOURCE) is never written. Neither the base address register
nor the index register is ever modified — Indexed addressing has no
auto-modify side effect at all, at either role.

## CCR

Identical formula to R0211's own Dn,(An) finding.

## A7 aliasing: independently confirmed at both roles

A7, when used as the BASE address register, correctly aliases to
usp/ssp per privilege mode (no auto-modify to correct for). A7, when
used as the INDEX register (a genuinely distinct role from the base),
ALSO correctly aliases to usp/ssp per privilege mode — re-confirmed
independently for EOR's own reversed-role write-back direction, not
merely assumed to transfer from AND's own read-direction or write-
direction finding.

## No adjacency hazard: EOR's own established hazards, re-checked at
this mechanism

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L lives within this SAME opmode (`110`) but requires ea-mode =
`001` (An direct, a fixed marker pattern reserved by CMPM
specifically) — this Release's own fixed ea-mode `110` excludes it
structurally. EOR.L Dn,Dn (R0017, mode `000`) and EOR.L Dn,(An) (R0211,
ea-mode `010`) are both distinct mode values from this Release's own
`110`. All regression constants already existed in `test_cpu_eor.c`
from prior work and are reused directly.

## Test-authoring lesson applied directly from R0217

The `repeated_n_times_is_reproducible` test applies the R0217 lesson
from the start: Indexed addressing, like Displacement, has no
auto-modify side effect, so all four loop iterations target the SAME
fixed address. An even repeat count (4) cancels back to the ORIGINAL
memory value, not zero.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; the
brief-extension-word index decode is a data-flow-level reuse of AND's
own already-proven Indexed mechanism, not a new subsystem
relationship.

## What remains deferred

`EOR.B/W Dn,(d8,An,Xn)` (byte/word wave). Every other EOR addressing-
mode mechanism (Absolute Short, Absolute Long). Immediate-to-`<ea>`
and PC-relative forms — permanently out of scope for EOR.
