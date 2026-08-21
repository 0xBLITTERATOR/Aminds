# Technical Specification — EOR.L Dn,(d16,An) Semantics
Release: R0217_CPU_Eor_Displacement

## Objective
Derive `EOR.L Dn,(d16,An)`'s encoding as EOR's own FOURTH addressing-
mode mechanism — Displacement — its own only direction, mirroring
AND's own R0157/OR's own R0190 write-direction establishment pattern.

## Encoding

```
EOR.L Dn,(d16,An): 1011 DDD 110 101 AAA
                    followed by one 16-bit sign-extended displacement
                    extension word
```

`AM_CPU_OPCODE_EOR_L_DN_DI_MATCH = 0xB1A8`, from EOR.L Dn,(An)'s own
R0211 `MATCH = 0xB190` via the `+0x18` ea-mode step (three mode-field
steps of `+0x08` each, `010` → `101`) — re-derived fresh from EOR's
own actual `0xB190` base value, cross-checked by direct bit assembly:
`1011 000 110 101 000 = 0xB1A8`. `AM_CPU_OPCODE_EOR_L_DN_DI_MASK =
0xF1F8`, unchanged shape.

## Genuinely new fallible-operation count, confirmed via AND before
writing any code

Confirmed directly from AND's own `handle_and_l_dn_di`:

```c
status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
if (status != AM_OK) { return status; }
displacement = (int32_t)(int16_t)ext_word;
base = read_address_register(cpu, reg_dst_an);
address = (uint32_t)((int64_t)base + (int64_t)displacement);
src = cpu->d[reg_src];
status = am_memory_read32(memory, address, &dst);
if (status != AM_OK) { return status; }
result = src & dst;
status = am_memory_write32(memory, address, result);
if (status != AM_OK) { return status; }
```

EOR's own handler is identical in structure, with `result = dst ^ src`
in place of `result = src & dst`. THREE fallible Memory operations:
the extension-word read (FIRST), the destination read, and the
destination write — the first time EOR's own `<ea>` phase has exceeded
R0211's own established TWO, because Displacement is the first EOR
mechanism with an extension word at all.

## Execution

```
ext_word = Memory16[pc + 2]                    (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement                    (no fallible operation)
dst = Memory32[address]                        (fallible operation #2)
result = dst ^ Dn
Memory32[address] = result                     (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

Dn (the SOURCE) is never written. `An` (the base address register) is
never modified — Displacement addressing has no auto-modify side
effect at all.

## CCR

Identical formula to R0211's own Dn,(An) finding (N/Z data-dependent,
V/C unconditionally cleared, X never touched).

## A7 aliasing: no exception needed

A7, when used as the base address register, correctly aliases to
usp/ssp per privilege mode — confirmed in both modes. Since
Displacement has no auto-modify side effect, there is no stack-
alignment exception to correct for (unlike Postincrement/Predecrement)
— the same finding AND's/OR's own equivalent Release established.

## No adjacency hazard: EOR's own established hazards, re-checked at
this mechanism

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L lives within this SAME opmode (`110`) but requires ea-mode =
`001` (An direct, a fixed marker pattern reserved by CMPM
specifically) — this Release's own fixed ea-mode `101` excludes it
structurally. EOR.L Dn,Dn (R0017, mode `000`) and EOR.L Dn,(An) (R0211,
ea-mode `010`) are both distinct mode values from this Release's own
`101`. All regression constants already existed in `test_cpu_eor.c`
from prior work and are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; the extension-
word-first three-operation shape is a data-flow-level reuse of AND's/
OR's own already-proven Displacement mechanism, not a new subsystem
relationship.

## Test-authoring bug caught and fixed

The `repeated_n_times_is_reproducible` test initially assumed the same
"settles to zero after an even count" framing used at Postincrement's/
Predecrement's own equivalent tests, but those mechanisms walk to a
NEW address each iteration (via auto-modify) while Displacement always
targets the SAME fixed address (no auto-modify). Four repeated EORs
against the same fixed source value at the same fixed address cancel
back to the ORIGINAL value, not zero. Caught on the first test run,
corrected before freeze.

## What remains deferred

`EOR.B/W Dn,(d16,An)` (byte/word wave). Every other EOR addressing-mode
mechanism (Indexed, Absolute Short, Absolute Long). Immediate-to-`<ea>`
and PC-relative forms — permanently out of scope for EOR.
