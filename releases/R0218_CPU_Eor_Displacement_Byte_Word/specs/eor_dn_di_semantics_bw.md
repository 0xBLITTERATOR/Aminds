# Technical Specification — EOR.B/W Dn,(d16,An) Semantics
Release: R0218_CPU_Eor_Displacement_Byte_Word

## Objective
Derive `EOR.B Dn,(d16,An)`'s and `EOR.W Dn,(d16,An)`'s encoding as the
byte/word wave completing EOR's own FOURTH addressing-mode mechanism —
Displacement — opened at R0217's own `.L` form.

## Encoding

```
EOR.B Dn,(d16,An): 1011 DDD 100 101 AAA + 16-bit displacement extension word
EOR.W Dn,(d16,An): 1011 DDD 101 101 AAA + 16-bit displacement extension word
```

`AM_CPU_OPCODE_EOR_B_DN_DI_MATCH = 0xB128`,
`AM_CPU_OPCODE_EOR_W_DN_DI_MATCH = 0xB168`, both derived from R0212's
own `EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the
same `+0x18` ea-mode step R0217 used at `.L` (`0xB190` → `0xB1A8`) —
re-derived fresh from EOR's own actual base values, cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_DI_MATCH = 0xC128`/
`AM_CPU_OPCODE_AND_W_DN_DI_MATCH = 0xC168` for the arithmetic step
shape (not for EOR's own numeric result).
`AM_CPU_OPCODE_EOR_B_DN_DI_MASK`/`AM_CPU_OPCODE_EOR_W_DN_DI_MASK` are
both `0xF1F8`, unchanged shape.

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0217's own THREE-fallible-operation extension-word-first shape
   (extension word read, destination read, destination write).
2. AND's/OR's own narrow-width write-direction idiom.

## Execution

```
ext_word = Memory16[pc + 2]                             (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement                             (no fallible operation)
dst = Memory8[address] / Memory16[address]               (fallible operation #2)
src = Dn & 0xFF / Dn & 0xFFFF
result = dst ^ src
Memory8[address] = result / Memory16[address] = result   (fallible operation #3, SAME address)
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## No A7 exception at either size

Displacement has no auto-modify side effect at all - the same finding
R0217's own `.L` size established. A7, when used as the base address
register, correctly aliases to usp/ssp per privilege mode, with the
alias confirmed unaffected in both modes.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size

CMPA.L lives at opmode `111`, a different opmode value entirely (one
check, reused across both new sizes). CMPM.B/CMPM.W live within this
Release's own new opmodes (`100`/`101`) but require ea-mode = `001`
(An direct, CMPM's own fixed marker), structurally excluded by this
Release's own fixed ea-mode `101`. EOR.L Dn,(d16,An) (R0217, opmode
`110`), EOR.B/W Dn,(An) (R0212, ea-mode `010`), and EOR.B/W Dn,Dn
(R0018, mode `000`) are all distinct mode/opmode values from this
Release's own `100`/`101`/ea-mode-`101` combination. All regression
constants already existed in `test_cpu_eor.c` from prior work and are
reused directly.

## Test-authoring lesson applied directly from R0217

Both `repeated_n_times_is_reproducible` tests (byte and word) were
written applying the R0217 lesson from the start: since Displacement
addressing has no auto-modify side effect, all four loop iterations in
the reproducibility test target the SAME fixed address, unlike
Postincrement's/Predecrement's own walking-address loops. An even
repeat count (4) of XORs against the same fixed source value at the
same fixed address cancels back to the ORIGINAL memory value, not
zero. Both tests passed on the first run with this reasoning applied
up front.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

Every other EOR addressing-mode mechanism (Indexed, Absolute Short,
Absolute Long). Immediate-to-`<ea>` and PC-relative forms — permanently
out of scope for EOR.
