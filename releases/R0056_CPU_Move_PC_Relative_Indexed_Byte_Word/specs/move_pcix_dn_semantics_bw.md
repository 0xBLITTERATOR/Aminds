# Technical Specification — MOVE.B/W (d8,PC,Xn),Dn Semantics
Release: R0056_CPU_Move_PC_Relative_Indexed_Byte_Word

## Objective
Derive `MOVE.B (d8,PC,Xn),Dn` / `MOVE.W (d8,PC,Xn),Dn`'s encoding as
R0055's own byte/word second wave for the (only) read direction,
mirroring R0025->R0027/R0045->R0047/R0049->R0051/R0053->R0054's own
analogous patterns. Since PC-relative Indexed addressing has no write
direction at all (confirmed R0055), completing this Release closes
PC-relative Indexed's own ENTIRE addressing-mode coverage — all three
MOVE sizes, permanently read-only.

## Encoding

```
MOVE.B (d8,PC,Xn),Dn: 0001 DDD 000 111 011
MOVE.W (d8,PC,Xn),Dn: 0011 DDD 000 111 011
```
followed by a single 16-bit brief extension word (identical to R0055's
own extension word).

## Same MASK shape as R0055, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK = AM_CPU_OPCODE_MOVE_W_PCIX_DN_MASK
= 0xF1FF` — the exact same shape R0055 established. Only the SIZE
field (bits 13-12) changes.

`AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH = 0x103B`,
`AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH = 0x303B` (from R0055's own
`0x203B`).

Cross-checked against Musashi's own general "move 8/16 d ." catch-all
rows (legend confirms lowercase `x`, PC-relative index, as a legal
source letter at both sizes, in the same legend string already used to
confirm `d`/pcdi at R0054). Also re-confirmed (grepping `m68k_in.c`
for every `pcix` occurrence, at every size) that no instruction
anywhere uses `pcix` as a destination: only MOVEM references it, and
only as its own source ("er" = effective address to register) —
reinforcing R0055's own finding rather than merely assuming it
transfers to these narrower sizes.

## Re-confirmed, not assumed: no new mechanism

Per the standing "reason the facts, don't assume from a same-shaped
precedent" discipline (R0039, reapplied R0043/R0047/R0051/R0054):
checked the actual facts for PC-relative Indexed specifically rather
than pattern-matching R0054's own conclusion (reached for a DIFFERENT
mechanism, PC-relative Displacement, which has no index register at
all):

- `am_memory_read8`/`read16` already exist (R0027) — no new Memory
  primitive needed.
- The brief-extension-word decode and the mixed A7-aliasing case
  (R0055: base not applicable, index register can be A7) are both
  entirely size-independent — the extension word's own bit layout and
  the index value's own sign-extension-per-W/L-bit logic never depend
  on the FETCHED value's own width.

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a combination of R0055's own
extension-word-decode/three-term-sum computation, already-existing
`am_memory_read8`/`read16`, and R0009's own two-sided partial-width
write idiom.

## PC advancement

`pc += 4`, identical to R0055 — the brief extension word is always one
16-bit word regardless of the fetched value's own width.

## A7 aliasing: the same mixed case as R0055, re-confirmed at these
sizes

NOT APPLICABLE to the base (no base register at all). APPLICABLE and
re-confirmed for the index role, via dedicated tests in both privilege
modes at each size — not assumed to transfer merely because the SIZE
changed.

## Two sequential fallible Memory reads

Reapplies R0055's own two-step-fallible-read discipline unchanged.

## Non-collision with EIGHT prior sibling rows — the project's first
nine-sibling proof against the byte/word-READ sibling set

Source-mode-111/register-011 is distinct from mode-010 (R0027),
mode-011 (R0031), mode-100 (R0035), mode-101 (R0039), mode-110
(R0043), mode-111/register-000 at BOTH byte and word size (R0047,
Absolute Short), mode-111/register-001 at BOTH byte and word size
(R0051, Absolute Long), AND mode-111/register-010 at BOTH byte and
word size (R0054, PC-relative Displacement) — a DIFFERENT sibling set
than R0055's own `.L`-read nine-sibling proof.

## CCR effects

Identical shape to `MOVE.B/W (d8,An,Xn),Dn` (R0043): N/Z data-dependent
from the fetched (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 51st consecutive
Release.

## Test-authoring self-checks applied from the start

Both prior lessons were applied proactively rather than rediscovered:
(1) R0053's own zero-displacement/index-overlap lesson — the dedicated
"base is exactly pc+2" test deliberately exploits the overlap between
the byte read and the extension word's own high byte (big-endian) as
a feature; (2) R0055's own field-range lesson — the
`repeated_n_times_is_reproducible` tests carry the per-iteration
varying offset in the INDEX REGISTER (D7), not the 8-bit displacement
field, since the required offset does not fit `int8_t`'s range. Both
sizes' own 64 new tests passed on the first full build/test run except
for one arithmetic slip in the base-address test (see below).

## One test-authoring bug caught and fixed during Gate 4 (not a
production bug)

The `test_move_b_pcix_dn_base_is_extension_word_address_not_opcode_address`
test initially asserted the wrong byte value: with a zero index and
zero displacement, the effective address (`pc+2`) lands on the
extension word's own FIRST (most-significant, since `am_memory_write16`
stores big-endian) byte, not its second/low byte as first assumed.
Caught on first test run (1 check failed) and fixed by asserting the
correct byte (`0x08` from extension word `0x0800`, not `0x00`) —
worth remembering: when a test deliberately exploits an address
overlap between a wide write and a narrow read, the byte OFFSET within
the wide value that the narrow read actually lands on must be
traced explicitly (big-endian: offset 0 is the high byte), not
assumed.

## What remains deferred

Immediate addressing (mode 111/100, the tenth and final MOVE
addressing-mode sub-form); JMP, JSR; every non-MOVE instruction
family's own addressing-mode support.
