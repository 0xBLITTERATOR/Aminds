# Technical Specification — MOVE.B/W #imm,Dn Semantics
Release: R0058_CPU_Move_Immediate_Byte_Word

## Objective
Derive `MOVE.B #imm,Dn` / `MOVE.W #imm,Dn`'s encoding as R0057's own
byte/word second wave for the (only) read direction, mirroring
R0025->R0027/R0045->R0047/R0049->R0051/R0053->R0054/R0055->R0056's own
analogous patterns. Since Immediate addressing has no write direction
at all (confirmed R0057), completing this Release closes MOVE's own
ENTIRE addressing-mode surface — all TEN mechanisms, at every size
each supports.

## Encoding

```
MOVE.B #imm,Dn: 0001 DDD 000 111 100
MOVE.W #imm,Dn: 0011 DDD 000 111 100
```
followed by a single 16-bit extension word.

## Same MASK shape as R0057, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK = AM_CPU_OPCODE_MOVE_W_IMM_DN_MASK =
0xF1FF` — the exact same shape R0057 established. Only the SIZE field
(bits 13-12) changes.

`AM_CPU_OPCODE_MOVE_B_IMM_DN_MATCH = 0x103C`,
`AM_CPU_OPCODE_MOVE_W_IMM_DN_MATCH = 0x303C` (from R0057's own
`0x203C`).

Cross-checked against Musashi's own general "move 8/16 d ." catch-all
rows (legend confirms uppercase `I`, immediate, as a legal source
letter at both sizes).

## THE ONE GENUINELY NEW FACT this byte-sized wave introduces —
breaking the recent "nothing new" pattern

Re-verified fresh against Musashi's own `m68ki_read_imm_8` (not merely
assumed to carry over from R0057's own byproduct citation, per "reuse
findings, but re-verify before trusting"):

```c
static inline uint m68ki_read_imm_8(void)
{
    /* map read immediate 8 to read immediate 16 */
    return MASK_OUT_ABOVE_8(m68ki_read_imm_16());
}
```

A byte-sized immediate is read as a FULL 16-bit extension word, then
masked to its own low byte. This is a genuine departure from every
other byte-sized MOVE handler in this project (R0027/R0031/R0035/
R0039/R0043/R0047/R0051/R0054/R0056), all of which call
`am_memory_read8` directly at an EFFECTIVE ADDRESS — Immediate
addressing has no effective address at all, and real MC68000 hardware
always fetches extension words at full 16-bit width, never as a
standalone byte. This Release's own byte handler therefore calls
`am_memory_read16` (NOT `am_memory_read8`) and masks the result to its
own low 8 bits.

This breaks the "byte/word wave introduces nothing new" pattern every
recent mode-111 sub-form's own byte wave has followed (R0047/R0051/
R0054/R0056) — worth stating explicitly rather than defaulting to "no
new mechanism" out of habit, per this project's own "re-confirm, don't
assume" discipline.

The WORD form needs no such adjustment: `am_memory_read16` reads the
full 16-bit value directly, exactly as R0057's own `.L` form reads its
own 32-bit value directly.

## PC advancement

`pc += 4` for BOTH sizes (opcode word + one 16-bit immediate extension
word) — re-confirmed fresh, not assumed from R0057's own `.L`-size
`pc += 6` (two extension words).

## A7 aliasing: not applicable, re-confirmed at these sizes

Same by-construction reason as R0057 — no register operand of any
role whatsoever.

## One fallible Memory operation only, at each size

Re-confirmed fresh: the "effective address read failure" test category
still does not apply, since there is still no effective address at
either size.

## Non-collision with NINE prior sibling rows — the project's FINAL
non-collision proof for MOVE's own addressing-mode surface

Source-mode-111/register-100 is distinct from mode-010 (R0027),
mode-011 (R0031), mode-100 (R0035), mode-101 (R0039), mode-110
(R0043), mode-111/register-000 at BOTH byte and word size (R0047,
Absolute Short), mode-111/register-001 at BOTH byte and word size
(R0051, Absolute Long), mode-111/register-010 at BOTH byte and word
size (R0054, PC-relative Displacement), AND mode-111/register-011 at
BOTH byte and word size (R0056, PC-relative Indexed) — all NINE
already-real sibling rows. This is the LAST non-collision proof MOVE's
own addressing-mode surface will ever require.

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027): N/Z data-dependent from
the fetched (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, despite the genuinely new
byte-read-width fact — the 53rd consecutive Release. Reading a 16-bit
word and masking it (rather than reading an 8-bit value directly) is
instruction semantics specific to how real MC68000 hardware fetches
extension words, not a new CPU-Memory interaction shape (ADR-0005,
still just `am_memory_read16`) or dispatch mechanism (ADR-0007, still
one more linearly-scanned row).

## WITH THIS RELEASE, MOVE'S OWN ADDRESSING-MODE SURFACE IS 100%
COMPLETE

All ten mechanisms, every size each supports, for the first time in
the milestone's history. The EXPLICIT SEQUENCING DECISION's own
precondition (in effect since R0044's own freeze) is finally
satisfied.

## What remains deferred

Every non-MOVE instruction family's own addressing-mode support — the
milestone's own next phase, opening with R0059.
