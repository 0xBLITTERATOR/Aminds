# Technical Specification — EOR.L Dn,(xxx).W Semantics
Release: R0221_CPU_Eor_Absolute_Short

## Objective
Derive `EOR.L Dn,(xxx).W`'s encoding as EOR's own SIXTH addressing-
mode mechanism — Absolute Short — its own only direction, mirroring
AND's own R0165 write-direction establishment pattern. This is the
FIRST EOR mechanism living in MC68000 addressing mode 111 (the
"extended" mode).

## Encoding

```
EOR.L Dn,(xxx).W: 1011 DDD 110 111 000
                   followed by one 16-bit sign-extended absolute
                   address extension word
```

## A new MASK shape, re-verified via AND before writing any code

Confirmed directly from AND's own R0164/R0165 finding: unlike every
prior EOR addressing-mode row (ea-mode `010` through `110`), whose own
low 3 bits (the An register field) were always WILDCARDED, mode `111`'s
own low 3 bits are a SUB-MODE SELECTOR (`000` = absolute short, `001` =
absolute long, `010`/`011` = PC-relative forms, `100` = immediate) — a
FIXED part of the pattern, not a variable register. `MASK = 0xF1FF`
(not `0xF1F8`).

`MATCH = 0xB1B8`, from EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190` via
the `+0x28` ea-mode step (five mode-field steps of `+0x08` each, `010`
→ `111`) — re-derived fresh from EOR's own actual `0xB190` base value,
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8` (from `0xC190`) for the
arithmetic step shape.

## No base-register read at all, confirmed via AND before writing any
code

Confirmed directly from AND's own `handle_and_l_dn_aw`:

```c
status = am_memory_read16(memory, cpu->pc + 2u, &ext_word);
if (status != AM_OK) { return status; }
address = (uint32_t)(int32_t)(int16_t)ext_word;
src = cpu->d[reg_src];
status = am_memory_read32(memory, address, &dst);
if (status != AM_OK) { return status; }
result = src & dst;
status = am_memory_write32(memory, address, result);
if (status != AM_OK) { return status; }
```

No `read_address_register` call at all — the first EOR addressing-mode
handler with zero register reads for its own address computation.
EOR's own handler reuses this exactly, with `result = dst ^ src` in
place of `result = src & dst`.

## Execution

```
ext_word = Memory16[pc + 2]                    (fallible operation #1)
address = sign_extend_16_to_32(ext_word)       (no fallible operation)
dst = Memory32[address]                        (fallible operation #2)
result = dst ^ Dn
Memory32[address] = result                     (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

Dn (the SOURCE) is never written. No address register is read,
written, or touched in any way — this instruction has no register
operand for its own effective address at all.

## CCR

Identical formula to R0211's own Dn,(An) finding.

## A7 aliasing: NOT APPLICABLE, by construction

This is the first EOR addressing mode where A7-independence holds by
construction — no register operand exists at all, so there is nothing
for A7 to alias to. A THIRD distinct reason for A7-independence in
EOR's own history (after "no auto-modify" for Displacement and
Indexed), reused from AND's own R0164/R0165 finding.

## No adjacency hazard

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L requires ea-mode = `001` (An direct, a fixed marker pattern),
structurally distinct from this Release's own fixed ea-mode `111`/
sub-mode `000`. EOR.L Dn,Dn (R0017, mode `000`) and EOR.L Dn,(An)
(R0211, ea-mode `010`) are both distinct mode values from this
Release's own `111`/`000`. All regression constants already existed in
`test_cpu_eor.c` from prior work and are reused directly.

## Test-authoring lesson applied directly

The `repeated_n_times_is_reproducible` test applies the fixed-address
lesson from R0217/R0219 directly, made even more obviously applicable
here: since Absolute Short has NO register operand at all, every loop
iteration necessarily targets the exact same fixed address (there is
no possible alternative). An even repeat count (4) cancels back to the
ORIGINAL memory value, not zero.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row (with its own new
MASK shape); the no-base-register address computation is a data-flow-
level reuse of AND's own already-proven Absolute Short mechanism, not
a new subsystem relationship.

## What remains deferred

`EOR.B/W Dn,(xxx).W` (byte/word wave). EOR's own Absolute Long
mechanism. Immediate-to-`<ea>` and PC-relative forms — permanently out
of scope for EOR.
