# Technical Specification — MOVE.L (d8,PC,Xn),Dn Semantics
Release: R0055_CPU_Move_PC_Relative_Indexed

## Objective
Derive `MOVE.L (d8,PC,Xn),Dn`'s encoding as the project's NINTH
addressing-mode mechanism — Program Counter Indirect with Index
(8-Bit Displacement), MC68000 mode 111 with register-field
sub-selector 011 — establishing the mechanism first (and, per real
MC68000 hardware, ONLY — see below) at `.L` size, read direction.

## Encoding

```
MOVE.L (d8,PC,Xn),Dn: 0010 DDD 000 111 011
```
followed by a single 16-bit brief extension word holding the index
register selector, W/L size bit, and 8-bit signed displacement.

## Same MASK shape as R0053, only the low 3 bits differ

`AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK = 0xF1FF` (identical to R0053's own
shape — destination register still wildcarded, source's own full 6-bit
field fixed). `AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH = 0x203B` (from
R0053's own `0x203A`, changing only bits 2-0: `010` -> `011`).

Verified via direct bit construction, cross-checked against Musashi's
own opcode-table legend (`m68k_in.c`, fetched directly), which
explicitly defines lowercase `x` as "program counter indirect with
index" and confirms it as a legal source letter in the general
`move 32 d .` read-direction catch-all row, in the SAME legend string
(`A+-DXWLdxI`) already used to confirm `d` (pcdi) at R0053 — the same
unnamed-read-direction situation every prior mechanism's own first
Release already found.

## The base value: verified fresh, not assumed to transfer from R0053

`pcix`'s own effective-address function in Musashi (`m68kcpu.h`) is:

```c
static inline uint m68ki_get_ea_pcix(void)
{
    m68ki_use_program_space(); /* auto-disable */
    return m68ki_get_ea_ix(REG_PC);
}
```

This calls the SAME `m68ki_get_ea_ix` function R0041's own `.L`
Indexed handler is already grounded in, passing `REG_PC` as the `An`
parameter BY VALUE. Because C evaluates that argument BEFORE
`m68ki_get_ea_ix`'s own body runs its extension-word read
(`m68ki_read_imm_16()`, which is what actually advances `REG_PC`), the
captured `An` value is `REG_PC` AS IT STOOD BEFORE the extension word
was read — i.e. the extension word's own address, byte-for-byte the
same quantity R0053's own `m68ki_get_ea_pcdi` captures as `old_pc`
before ITS OWN extension-word read. So the base is `cpu->pc + 2`,
reused unchanged from R0053 — the two mechanisms' own "base is
captured before its own extension word is read" fact is now
independently confirmed twice, from two separate Musashi functions,
not merely assumed to hold for the second because it held for the
first.

## The index decode: confirmed identical to R0041

Direct inspection of `m68ki_get_ea_ix`'s own body (the shared function
both mechanisms call) confirms that, under `CPU_TYPE_IS_010_LESS` (the
real-MC68000 branch, the same branch R0041's own Gate 0 already
cited), the brief extension word's own sub-fields — index register
type via bit15, index register number via bits14-12
(`REG_DA[extension>>12]`), W/L size via bit11 (`BIT_B`), and a signed
8-bit displacement via bits7-0 (`MAKE_INT_8`) — are decoded
IDENTICALLY regardless of what the base itself is; the function's own
signature takes the base as a plain `uint An` parameter that never
influences the extension word's own bit-field layout. R0041's own
decode logic is therefore reused verbatim, with no modification needed
for the PC-relative base.

Effective address = `(cpu->pc + 2) + Xn(sign-extended per its own W/L
bit) + sign-extend(8-bit displacement)` — R0041's own three-term sum,
reapplied unchanged, with `cpu->pc + 2` substituted for
`read_address_register(cpu, reg_an)` as the base. This is the first
mechanism in the project to combine "no register base" with "a real
register index" in one handler.

## This mechanism has no write direction, by real hardware
construction

Confirmed fresh, not assumed to transfer from R0053's own `pcdi`
finding: grepped Musashi's own `m68k_in.c` for every row whose OWN
DESTINATION spec-ea column is `pcix`, and for every MOVE row's own
destination "allowed ea" legend letter `x` — neither ever appears.
Every MOVE destination row in the table uses only
`ai/pi/pd/di/ix/aw/al` as its own spec-ea, the exact set of mechanisms
this project has already given a write-direction Release to (R0026/
R0030/R0034/R0038/R0042/R0046/R0050) — `pcdi` and `pcix` are both
absent from that set, by construction, for the identical Motorola-PRM
reason R0053's own docs already state: no PC-relative addressing mode
is ever a legal destination `<ea>` on real MC68000 hardware.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical
to R0041's own Indexed `.L` form and R0053's own PC-relative
Displacement `.L` form.

## A7 aliasing: mixed case, confirmed fresh

NOT APPLICABLE to the BASE (there is no base register at all, same
reason as R0053), but the INDEX register role — reused from R0041 —
CAN be A7, exactly as R0041's own dedicated A7-as-index tests (in both
privilege modes) already establish. This transfers unchanged because
the index decode itself is unchanged (see above), confirmed by
inspection rather than assumed merely because "it's still PC-relative"
— this project's own standing "reason the facts, don't assume from a
same-shaped precedent" discipline applied to the A7 question
specifically, not just the base-value question.

## Two sequential fallible Memory reads

Reapplies R0041's/R0053's own two-step-fallible-read discipline
unchanged.

## Non-collision with EIGHT prior sibling rows — the project's first
nine-sibling proof

Source-mode-111/register-011 is distinct from mode-010 (R0025),
mode-011 (R0029), mode-100 (R0033), mode-101 (R0037), mode-110
(R0041), mode-111/register-000 (R0045, Absolute Short),
mode-111/register-001 (R0049, Absolute Long), AND
mode-111/register-010 (R0053, PC-relative Displacement) — all EIGHT
already-real sibling rows, one more than R0053's own eight-sibling
proof, since PC-relative Displacement's own `.L` row is now itself a
real sibling to avoid colliding with.

## CCR effects

Identical shape to `MOVE.L (d8,An,Xn),Dn` (R0041): N/Z data-dependent
from the fetched value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read16`/`read32` primitives. ADR-0007 is unaffected —
one more row, decoded exactly like every other row; combining R0041's
own index-decode machinery with R0053's own program-counter-as-base
machinery is a data-flow-level composition of two ALREADY-PROVEN
mechanisms, not a new subsystem relationship or dispatch shape.

## Test-authoring self-check carried forward, and one new lesson
discovered during Gate 4

R0053's own zero-displacement-overlap lesson was applied proactively
from the start (the dedicated "base is exactly pc+2" test deliberately
exploits the overlap as a feature, as R0053's own equivalent test
does). A NEW lesson was discovered during this Release's own Gate 4:
the `repeated_n_times_is_reproducible` test's first draft tried to
carry the per-iteration varying offset entirely in the 8-bit signed
displacement field, exactly mirroring R0053's own 16-bit-displacement
approach — but the required offset (pc+2 is always several hundred
bytes before the shared target at this project's own test-address
conventions) does not fit in `int8_t`'s `-128..127` range, unlike
R0053's own 16-bit displacement which easily covered it. Caught on the
first test run (2 checks failed), fixed by carrying the per-iteration
varying term in the INDEX register instead (a full 32-bit value, set
fresh before each iteration's own execute call) while holding the
displacement fixed at `0` — worth remembering as a fifth test-
authoring self-check, specific to any future mechanism whose
per-iteration test needs a large data-dependent offset: check which
field can actually HOLD the needed range before choosing where to
carry a varying test value, rather than assuming a prior mechanism's
own field choice transfers just because the goal (reaching a shared
target) is the same.

## What remains deferred

Immediate addressing (mode 111/100, the tenth and final MOVE
addressing-mode mechanism); JMP, JSR; every non-MOVE instruction
family's own addressing-mode support.
