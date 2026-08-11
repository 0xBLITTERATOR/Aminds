# Technical Specification — MOVE.L (d16,An),Dn Semantics
Release: R0037_CPU_Move_Displacement

## Objective
Derive `MOVE.L (d16,An),Dn`'s encoding as the project's FIRST Address
Register Indirect with Displacement instruction - a genuinely new
addressing-mode mechanism, distinct from plain indirect/postincrement/
predecrement (R0025-R0036), none of which consume a second extension
word for address computation.

## Encoding

```
MOVE.L (d16,An),Dn: 0010 DDD 000 101 AAA
```
followed by a SEPARATE 16-bit extension word holding a signed
displacement (-32768..+32767).

Derived by substituting source mode `101` for R0025's own already-
verified source mode `010` (`0x2010`) - the same "increment source
mode by (new-old)*8" algebra R0029 (mode 011) and R0033 (mode 100)
each already used: `0x2010 + (0b101-0b010)*8 = 0x2010 + 0x18 =
0x2028`. `AM_CPU_OPCODE_MOVE_L_DI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DI_DN_MATCH = 0x2028`.

## Ground-truth note - verified TWO independent ways this time

1. **Algebraic substitution** (as above), the same method already
   trusted for R0029/R0033.
2. **Direct decoding of Musashi's own opcode-table source**
   (`m68k_in.c`, fetched and grepped directly rather than trusted via
   an AI-mediated paraphrase, after an initial WebFetch summary's own
   bit-string transcription proved internally inconsistent when
   cross-checked against this project's own already-known-correct
   `0x2010`/`0x2080` anchors - the same "don't trust a single web-
   mediated source, escalate to a second independent check" discipline
   R0016/R0023 already established, applied here to a bad TRANSCRIPTION
   rather than a bad claim). The raw table shows:
   `move 32 di d 0010...101000...`. Per R0027's own established
   finding, this row's own column order is col1=DESTINATION addressing
   class, col2=SOURCE restriction - so `di d` actually names
   `MOVE.L Dn,(d16,An)` (a FUTURE write-direction release's own
   territory, mirroring R0033's own read-direction situation relative
   to R0034's named write row), NOT this Release's own read direction.
   This Release's own direction has no specifically-named row; it
   lives inside the general `move 32 d .` catch-all row
   (`0010...000......`, legend `A+-DXWLdxI`), whose own lowercase `d`
   legend letter confirms displacement addressing is a legal SOURCE
   choice at this size - directly decoding this catch-all row's own
   bit pattern with source mode `101` substituted reproduces `0x2028`
   exactly, matching the algebraic derivation independently.

## PC advancement: the first two-word MOVE addressing-mode instruction

Every prior addressing-mode instruction (R0025-R0036) advances pc by
exactly 2 (opcode word only). This instruction consumes a SECOND word
- the displacement - so pc advances by 4. The extension-word-reading
mechanism itself is NOT new: it reuses the exact `am_memory_read16`-
at-`pc+2` primitive and non-partial-update-on-failure discipline BRA
(R0020), Bcc (R0021), and DBcc (R0024) already established - only the
DOWNSTREAM USE of the fetched word is new (an address-computation
addend, not a branch-target offset).

## Sign-extension: the first data-dependent signed addressing arithmetic

Postincrement/predecrement's own deltas (R0031/R0035) are small FIXED
UNSIGNED constants (1, 2, 4) - never a signed, data-dependent 16-bit
field. `handle_move_l_di_dn` sign-extends the raw extension word to
`int32_t` (matching `handle_bra`'s own `int8_t`/`int16_t` sign-
extension idiom) before widening through `int64_t` to add to An's own
32-bit value and truncating back to `uint32_t` - the same wraparound-
safe widen-add-truncate idiom `handle_bra` already established,
avoiding signed-overflow UB. Tested explicitly with both a positive
displacement (top bit clear) and a negative one (0xFFFC = -4,
confirmed to SUBTRACT from An, not add a huge unsigned value).

## Two sequential fallible Memory reads, for the first time in one handler

The extension-word read (at `pc+2`) and the effective-address read (at
`An+displacement`) are each independently fallible. On EITHER failure,
`cpu` is left completely unmodified - `pc` is NOT advanced even if the
extension word was already successfully read, since nothing commits
until BOTH reads succeed. Two distinct failure tests are required (one
per failure point): `test_move_l_di_dn_extension_word_read_failure_
leaves_cpu_completely_unchanged` (opcode positioned so `pc+2` itself is
out of Memory's own range) and `test_move_l_di_dn_effective_address_
read_failure_leaves_cpu_completely_unchanged` (extension word read
succeeds with displacement 0, but the resulting effective address is
out of range).

## A7 aliasing: no new exception

An is only READ (via `read_address_register`, reused unchanged), never
written back - Displacement addressing has NO auto-modifying side
effect, so there is no new A7-specific exception to implement (unlike
postincrement/predecrement's own byte-size `-2`/`+2` exceptions).
`read_address_register`'s own existing usp/ssp aliasing is the only A7
fact that applies here, verified in both privilege modes.

## Non-collision with THREE prior sibling rows - the first three-way check

Source-mode-`101` is distinct from mode-`010` (R0025's own already-real
`MOVE.L (An),Dn`), mode-`011` (R0029's own already-real
`MOVE.L (An)+,Dn`), mode-`100` (R0033's own already-real
`MOVE.L -(An),Dn`), and mode-`001` (still-excluded `MOVE.L An,Dn`).
Three dedicated regression tests (one per already-real sibling)
confirm all three continue to decode correctly and are unaffected by
this Release's own new row - the first Release in this project needing
a THREE-sibling non-collision proof, growing from R0033's own two-
sibling precedent.

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025): N/Z data-dependent from
the fetched value, V/C unconditionally cleared, X unaffected.

## What remains deferred

MOVE.L Dn,(d16,An) (the write direction); MOVE.B/W (d16,An),Dn (the
byte/word second wave); Indexed addressing `(d8,An,Xn)`; absolute
short/long; PC-relative; immediate addressing; JMP, JSR; odd-address
checking.
