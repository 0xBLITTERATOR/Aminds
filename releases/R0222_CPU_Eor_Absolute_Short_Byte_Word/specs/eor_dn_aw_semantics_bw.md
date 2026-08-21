# Technical Specification — EOR.B/W Dn,(xxx).W Semantics
Release: R0222_CPU_Eor_Absolute_Short_Byte_Word

## Objective
Derive `EOR.B Dn,(xxx).W`'s and `EOR.W Dn,(xxx).W`'s encoding as the
byte/word wave completing EOR's own SIXTH addressing-mode mechanism —
Absolute Short — opened at R0221's own `.L` form.

## Encoding

```
EOR.B Dn,(xxx).W: 1011 DDD 100 111 000 + 16-bit absolute address extension word
EOR.W Dn,(xxx).W: 1011 DDD 101 111 000 + 16-bit absolute address extension word
```

`AM_CPU_OPCODE_EOR_B_DN_AW_MATCH = 0xB138`,
`AM_CPU_OPCODE_EOR_W_DN_AW_MATCH = 0xB178`, both derived from R0212's
own `EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the
same `+0x28` ea-mode step R0221 used at `.L` (`0xB190` → `0xB1B8`) —
re-derived fresh from EOR's own actual base values, cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_AW_MATCH = 0xC138`/
`AM_CPU_OPCODE_AND_W_DN_AW_MATCH = 0xC178` (R0167) for the arithmetic
step shape. `AM_CPU_OPCODE_EOR_B_DN_AW_MASK`/
`AM_CPU_OPCODE_EOR_W_DN_AW_MASK` are both `0xF1FF` — the same new
shape R0221 introduced, re-confirmed at byte/word width too (not
assumed to revert to `0xF1F8`).

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0221's own no-base-register address computation (zero register
   reads).
2. AND's/OR's own narrow-width write-direction idiom.

## Execution

```
ext_word = Memory16[pc + 2]                             (fallible operation #1)
address = sign_extend_16_to_32(ext_word)                 (no fallible operation)
dst = Memory8[address] / Memory16[address]                (fallible operation #2)
src = Dn & 0xFF / Dn & 0xFFFF
result = dst ^ src
Memory8[address] = result / Memory16[address] = result    (fallible operation #3, SAME address)
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

No address register is read, written, or touched in any way at either
size — this instruction has no register operand for its own effective
address at all, at any size.

## No A7 exception at either size, by construction

No register operand exists at all, at either size — the same finding
R0221's own `.L` size established. There is nothing for A7 to alias
to.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size

CMPA.L lives at opmode `111`, a different opmode value entirely (one
check, reused across both new sizes). CMPM.B/CMPM.W require ea-mode =
`001` (An direct, CMPM's own fixed marker), structurally excluded by
this Release's own fixed ea-mode `111`/sub-mode `000`. EOR.L
Dn,(xxx).W (R0221, opmode `110`), EOR.L/B/W Dn,(An) (R0211/R0212,
ea-mode `010`), and EOR.L Dn,Dn (R0017, mode `000`) are all distinct
mode/opmode values from this Release's own `100`/`101`/ea-mode-`111`/
sub-mode-`000` combination. All regression constants already existed
in `test_cpu_eor.c` from prior work and are reused directly.

## Test-authoring: fixed-address property confirmed trivially

Both `repeated_n_times_is_reproducible` tests confirm the fixed-
address property trivially at this mechanism — since Absolute Short
has no register operand at all, every loop iteration necessarily
targets the exact same fixed address (there is no possible
alternative), consistent with the lesson first applied at R0217.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row (with the same
new `0xF1FF` MASK shape R0221 introduced); combining two already-
proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## What remains deferred

EOR's own Absolute Long mechanism — the LAST remaining EOR addressing-
mode mechanism. Immediate-to-`<ea>` and PC-relative forms — permanently
out of scope for EOR.
