# Technical Specification — EOR.L Dn,(xxx).L Semantics
Release: R0223_CPU_Eor_Absolute_Long

## Objective
Derive `EOR.L Dn,(xxx).L`'s encoding as EOR's own SEVENTH and FINAL
addressing-mode mechanism — Absolute Long — its own only direction,
mirroring AND's own R0169 write-direction establishment pattern.

## Encoding

```
EOR.L Dn,(xxx).L: 1011 DDD 110 111 001
                   followed by a 32-bit absolute address extension
                   (two consecutive 16-bit extension words, read as
                   one big-endian 32-bit value)
```

Same `0xF1FF` MASK shape as R0221/R0222 (mode 111's own low 3 bits
remain a fixed sub-mode selector). `MATCH = 0xB1B9`, from EOR.L
Dn,(xxx).W's own R0221 `MATCH = 0xB1B8` (sub-mode `000`) via a `+1`
step (Absolute Long is sub-mode `001`) — re-derived fresh from EOR's
own actual `0xB1B8` base value, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9` (from `0xC1B8`) for the
arithmetic step shape.

## Three fallible operations, re-verified via AND before writing any
code

Confirmed directly from AND's own `handle_and_l_dn_al`:

```c
status = am_memory_read32(memory, cpu->pc + 2u, &address);
if (status != AM_OK) { return status; }
src = cpu->d[reg_src];
status = am_memory_read32(memory, address, &dst);
if (status != AM_OK) { return status; }
result = src & dst;
status = am_memory_write32(memory, address, result);
if (status != AM_OK) { return status; }
```

The 32-bit absolute address is read with a SINGLE `am_memory_read32`
call — already big-endian, most-significant-byte-first, matching the
real MC68000's own instruction-stream convention. NO sign-extension is
needed, since the 32-bit value read directly IS the address (unlike
Absolute Short's own 16-bit value, which required sign-extension).
This is fallible operation #1, followed by the destination read (#2)
and destination write (#3) — THREE fallible Memory operations total,
identical count to every prior EOR extension-word mechanism (R0217/
R0219/R0221). EOR's own handler reuses this exactly, with `result =
dst ^ src` in place of `result = src & dst`.

## Execution

```
address = Memory32[pc + 2]                     (fallible operation #1, no sign-extension)
dst = Memory32[address]                        (fallible operation #2)
result = dst ^ Dn
Memory32[address] = result                     (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 6
```

Dn (the SOURCE) is never written. No address register is read,
written, or touched in any way — this instruction has no register
operand for its own effective address at all, at either the Absolute
Short or Absolute Long mechanism.

## CCR

Identical formula to R0211's own Dn,(An) finding.

## PC advancement: a new amount for EOR

`pc += 6` (opcode word + FOUR bytes forming the 32-bit absolute
address) — a NEW advancement amount for EOR, never used before in
EOR's own history (every prior EOR mechanism used `pc += 2` or
`pc += 4`), but already established by AND's own R0169.

## A7 aliasing: NOT APPLICABLE, by construction

Same reason as Absolute Short (R0221-R0222) — no register operand
exists at all.

## No adjacency hazard

CMPA.L lives at opmode `111`, a different opmode value entirely.
CMPM.L requires ea-mode = `001` (An direct, a fixed marker pattern),
structurally distinct from this Release's own fixed ea-mode `111`/
sub-mode `001`. EOR.L Dn,(xxx).W (R0221, sub-mode `000`) is the
closest sibling — a genuine adjacency check, unlike the CMPA/CMPM
checks which are structurally impossible collisions. EOR.L Dn,(An)
(R0211, ea-mode `010`) and EOR.L Dn,Dn (R0017, mode `000`) are both
distinct mode values from this Release's own `111`/`001`. All
regression constants already existed in `test_cpu_eor.c` from prior
work and are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— one more row, decoded exactly like every other row; the single-32-
bit-read address computation is a data-flow-level reuse of AND's own
already-proven Absolute Long mechanism, not a new subsystem
relationship.

## What remains deferred

`EOR.B/W Dn,(xxx).L` (byte/word wave) — the LAST remaining EOR Release
before its entire addressing-mode surface reaches 100% completion.
Immediate-to-`<ea>` and PC-relative forms — permanently out of scope
for EOR.
