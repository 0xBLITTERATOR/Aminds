# Technical Specification — MOVE.L Dn,Dn Semantics
Release: R0008_CPU_Register_To_Register_Move

## Objective
Define MOVE.L Dn,Dn's documented MC68000 behavior — the ground truth
this Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

General MOVE instruction word format: `00 ss DDD ddd SSS sss` — bits
15-14 fixed at `00` (identifies the MOVE opcode class), bits 13-12 are
the size field, bits 11-9 select the destination register, bits 8-6
select the destination addressing mode, bits 5-3 select the source
addressing mode, bits 2-0 select the source register. Destination
fields occupy the higher bits, source fields the lower bits.

**MOVE's size field is idiosyncratic**: `01`=byte, `11`=word, `10`=long
— NOT the same bit pattern CLR.L/NOT.L used for their own size fields
(`00`=byte, `01`=word, `10`=long). This must not be assumed to match
the other instructions' convention.

For `.L` (size=`10`), both destination and source restricted to
Dn-direct (mode=`000` on both sides): **MATCH = `0x2000`, MASK =
`0xF1F8`** — fixes bits 15-12 entirely (class+size), wildcards bits
11-9 (destination register), fixes bits 8-6 at `000` (destination
mode), fixes bits 5-3 at `000` (source mode), wildcards bits 2-0
(source register).

**Confidence note** (per this project's established sourcing norm):
verified via two independent, mutually-agreeing direct-source fetches
this session (one initial web search result was internally
inconsistent with well-established knowledge and was explicitly
discarded rather than used). Confirmed concretely: `MOVE.L D0,D1`
(destination=D1=`001`, source=D0=`000`) = `0x2200` — a very commonly
cited canonical example — and `0x2200 & 0xF1F8 == 0x2000`.

## Documented effect

Copies the 32-bit value of the source data register into the
destination data register, unmodified. The source register is left
completely unchanged — this is a copy, not an exchange (contrast with
SWAP, R0006) and not a move-and-clear.

If the source and destination registers are the same (`MOVE.L D3,D3`)
— a real, legal, if degenerate, encoding nothing in the mask/match
forbids — the result is a natural no-op on the register's value, while
flags are still computed and `pc` still advances normally.

## Condition codes

**N** set if the copied value's bit 31 is set, clear otherwise
(data-dependent). **Z** set if the copied value is exactly 0, clear
otherwise. **V** always cleared. **C** always cleared. **X** not
affected. Confirmed via direct fetch against the same MC68000
CCR-effects reference used for CLR/NOT/SWAP/EXT: "MOVE (Between
Effective Addresses): - * * 0 0". Identical shape to
MOVEQ/CLR.L/NOT.L/SWAP/EXT.L — no new flag-computation pattern (unlike
EXT.W's width mismatch, R0007).

## The MOVEA adjacency hazard

When a MOVE-family opcode's **destination mode** field is `001`
(address register direct) instead of `000` (data register direct),
real MC68000 hardware treats the instruction as **MOVEA**, not MOVE —
and MOVEA affects **no condition codes at all**, the opposite of
MOVE's N/Z/V/C behavior. This is a real, documented hardware fact, not
a hypothetical.

This Release's mask (`0xF1F8`) fixes the destination-mode bits at
exactly `000`, so a MOVEA-shaped opcode (e.g. `0x2040`, "MOVEA.L
D0,A0") does not match: `0x2040 & 0xF1F8 = 0x2040 ≠ 0x2000`, correctly
falling through to `AM_ERROR_OPCODE_NOT_IMPLEMENTED` rather than being
silently misdecoded and given MOVE's (wrong, for MOVEA) CCR treatment.
`tests/machine/test_cpu_move.c`'s
`test_move_does_not_misdecode_movea_destination_mode` verifies this
explicitly, with a full pre/post state comparison proving
non-partial-update.

## No extension words

All instruction information (both register numbers) is packed into
the single 16-bit opcode word. `pc` advances by exactly 2.

## Execution time

**Not confidently sourced this session.** One fetch returned an
ambiguous, likely-misparsed value from what appears to be a
multi-dimensional (source-mode × destination-mode) timing table this
project's tooling could not cleanly extract for the specific Dn-to-Dn
case. Per this project's established norm (same treatment as NOP's
unconfirmed bus-cycle sub-breakdown, R0004), this is recorded as
explicitly unconfirmed rather than asserted as a guessed number. No
code in this Release models timing regardless.

## What this Release does not implement

MOVE.B/W Dn,Dn (deferred — see the parent Release Document, Section 2,
for why R0007's partial-register-write idiom doesn't change this);
any memory-addressing-mode form of MOVE, on either side; MOVEA itself.
