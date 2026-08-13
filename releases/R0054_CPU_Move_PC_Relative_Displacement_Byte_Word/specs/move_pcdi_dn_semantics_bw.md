# Technical Specification — MOVE.B/W (d16,PC),Dn Semantics
Release: R0054_CPU_Move_PC_Relative_Displacement_Byte_Word

## Objective
Derive `MOVE.B (d16,PC),Dn` / `MOVE.W (d16,PC),Dn`'s encoding as
R0053's own byte/word second wave for the (only) read direction,
mirroring R0025->R0027/R0045->R0047/R0049->R0051's own analogous
patterns. Since PC-relative addressing has no write direction at all
(confirmed R0053), completing this Release closes PC-relative
Displacement's own ENTIRE addressing-mode coverage — all three MOVE
sizes, permanently read-only.

## Encoding

```
MOVE.B (d16,PC),Dn: 0001 DDD 000 111 010
MOVE.W (d16,PC),Dn: 0011 DDD 000 111 010
```
followed by a single 16-bit extension word holding the signed
displacement (identical to R0053's own extension word).

## Same MASK shape as R0053, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK = AM_CPU_OPCODE_MOVE_W_PCDI_DN_MASK
= 0xF1FF` — the exact same shape R0053 established. Only the SIZE
field (bits 13-12) changes.

`AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH = 0x103A`,
`AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH = 0x303A` (from R0053's own
`0x203A`).

Cross-checked against Musashi's own general "move 8/16 d ." catch-all
rows (legend confirms lowercase `d`, PC-relative displacement, as a
legal source letter at both sizes). Also re-confirmed (searching
`m68k_in.c` for every `pcdi` occurrence) that no instruction anywhere
uses `pcdi` as a destination at any size — CHK2/CMP2, CMPI, and TST
all reference it only as their own source/operand, reinforcing R0053's
own finding rather than merely assuming it transfers to these narrower
sizes.

## Re-confirmed, not assumed: no new mechanism

Per the standing "reason the facts, don't assume from a same-shaped
precedent" discipline (R0039, reapplied R0043/R0047/R0051): checked
the actual facts for PC-relative Displacement specifically rather
than pattern-matching R0047's/R0051's own conclusions (each reached
for a DIFFERENT mechanism):

- `am_memory_read8`/`read16` already exist (R0027) — no new Memory
  primitive needed.
- PC-relative addressing has NO A7 exception at any width, because its
  own base is the program counter, not any register at all (confirmed
  R0053).

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a three-way combination of R0053's own
`pc+2`-relative address computation, already-existing
`am_memory_read8`/`read16`, and R0009's own two-sided partial-width
write idiom.

## Sign-extension re-verified at narrower widths

Sign-extension of the 16-bit displacement (already established at
`.L` size, R0053) is re-verified fresh at these narrower widths, not
assumed to transfer merely because the DISPLACEMENT's own width never
changes — only the FETCHED VALUE's own width does.

## PC advancement

`pc += 4`, identical to R0053 — the displacement is always one 16-bit
extension word regardless of the fetched value's own width.

## A7 aliasing: not applicable, by construction

Same reasoning as R0053.

## Two sequential fallible Memory reads

Reapplies R0053's own two-step-fallible-read discipline unchanged.

## Non-collision with SEVEN prior sibling rows — the project's first
eight-sibling proof against the byte/word-READ sibling set

Source-mode-111/register-010 is distinct from mode-010 (R0027),
mode-011 (R0031), mode-100 (R0035), mode-101 (R0039), mode-110
(R0043), mode-111/register-000 at BOTH byte and word size (R0047,
Absolute Short), AND mode-111/register-001 at BOTH byte and word size
(R0051, Absolute Long) — a DIFFERENT sibling set than R0053's own
`.L`-read eight-sibling proof.

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027): N/Z data-dependent from
the fetched (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 49th consecutive
Release.

## Test-authoring self-check applied from the start

R0053's own newly-caught lesson (a zero displacement makes the
effective-address read overlap the extension-word read, since both
start at `pc+2`) was applied from the FIRST test written in this
Release, rather than discovered again via failing tests — every test
in this Release uses a genuinely non-zero displacement, and the
`repeated_n_times` tests recompute the displacement per iteration to
correctly reach a shared target address despite `pc` changing each
time.

## What remains deferred

`MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism);
immediate addressing; JMP, JSR.
