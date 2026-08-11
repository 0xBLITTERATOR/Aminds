# Technical Specification — Scc Semantics
Release: R0023_CPU_Program_Control_Scc

## Objective
Derive all sixteen Scc mnemonics' encoding and effects precisely, and
give the full, honest account of the mask-derivation bug found and
fixed during this Release, per Manifest Sec 4.2.

## Encoding

Ground-truth-verified via the Musashi 68000 core's own opcode table
(the same higher-rigor cross-check technique R0016 established for
EOR's own ambiguity):

```
scc 8 . d 0101....11000...
```

```
Scc Dn: 0101 cccc 11000 rrr
```

Sixteen real conditions (all of Bcc's own fourteen, plus T and F -
BRA/BSR's own reserved slots in Bcc's opcode space, both real Scc
mnemonics: "ST" always sets, "SF" always clears):

```
0000 T   0x50C0   1000 VC  0x58C0
0001 F   0x51C0   1001 VS  0x59C0
0010 HI  0x52C0   1010 PL  0x5AC0
0011 LS  0x53C0   1011 MI  0x5BC0
0100 CC  0x54C0   1100 GE  0x5CC0
0101 CS  0x55C0   1101 LT  0x5DC0
0110 NE  0x56C0   1110 GT  0x5EC0
0111 EQ  0x57C0   1111 LE  0x5FC0
```

## A WebFetch discrepancy, correctly distrusted before it could
propagate

An early WebFetch of a general reference page returned a bit-layout
table implying `Scc EQ,D0 = 0x5700` (bits 7-6 not fixed to `11`) -
disagreeing with this document's own derivation (`0x57C0`). Rather
than trust either source blindly, the disagreement was resolved via
the same ground-truth-decode-table technique R0016 used for EOR: a
direct fetch of the Musashi 68000 core's own opcode generator table,
an independent, implementation-level source, confirmed `0101....11000...`
- matching the `0x57C0`-style derivation and identifying the WebFetch
result as a summarization error (a known risk when a fetch tool's own
processing model garbles a bit-level table), not a genuine alternate
encoding. This is recorded explicitly because trusting the wrong
source here would have produced sixteen wrong opcode constants from
the start - a reminder that WebFetch's own AI-summarized output is not
itself authoritative and must be cross-checked against a literal,
implementation-level source when a bit-level table is involved.

## The MASK derivation bug: two wrong attempts, then the fix

This Release deliberately documents its own mistake in full, because
the mistake and its correction are more instructive than a clean
first draft would have been.

**Attempt 1 (`MASK = 0xF1F8`) - wrong.** Copied without re-derivation
from the two-operand Dn,Dn instructions' own mask shape (e.g. `AND.L`,
`MASK = 0xF1F8`), which wildcards a 3-bit *register* field at bits
11-9 while fixing bit 8 as part of an opmode/size field. Scc's own
bits 11-8 are the *entire* condition value - there is no "register at
11-9, opmode bit at 8" split for this instruction at all. `0xF1F8`
therefore left bit 8 of the condition field spuriously FIXED (as part
of the mask) while wildcarding bits 11-9 as if they were a register -
a category error, not the right shape at all. Consequence: any two
conditions whose own 4-bit values agree on bit 8 (exactly half of all
sixteen, e.g. T=`0000` and CC=`0100` both have bit8=0) would have
whichever row appears EARLIER in the dispatch table's linear scan
silently intercept the later one's own opcode, since `opcode & 0xF1F8`
collapses both conditions to the same masked value.

**Attempt 2 (`MASK = 0xF0F8`) - also wrong, in the opposite direction.**
The reasoning "the condition field must be fully wildcarded, not
partially" is correct as far as it goes, but this Release's actual
DESIGN uses **sixteen separate table rows**, one per condition - the
same "row per condition, condition value baked into that row's own
MATCH" shape Bcc's own fourteen rows established (R0021). For that
design, each row's own MASK must FIX the condition field entirely
(since that row represents exactly one specific condition), not
wildcard it. `0xF0F8` would only be correct for a hypothetical
*single* shared row that reads `cccc` at runtime and dispatches
internally - a design this project deliberately does NOT use, since it
would violate ADR-0007's "no shared/branching handlers" (which handler
runs must be decided purely by the dispatch table's own mask/match,
never by a handler reading the opcode's own condition field).

**The fix (`MASK = 0xFFF8`) - correct.** Fixes bits 15-3 entirely
(top nibble `0101`, the full condition field `cccc`, and the `11000`
marker), wildcarding only bits 2-0 (the register field, extracted
inside each handler). This is architecturally the same shape Bcc's own
`MASK = 0xFF00` uses (fix everything the row's own condition already
determines, wildcard only what varies per *instance* of that one
condition - Bcc's own displacement byte; Scc's own register field).

## How the bug was caught

This Release's own exhaustive per-condition truth-table testing (the
same 16-N/Z/V/C-combination discipline R0021 established) failed 130
of 256 planned combinations on the first build - not randomly
scattered, but clustered in exactly the pattern predicted by the
`0xF1F8` bug: conditions sharing bit 8 (T/HI/CC/NE/VC/PL/GE/GT, all
bit8=0, versus F/LS/CS/EQ/VS/MI/LT/LE, all bit8=1) showed cross-
contamination wherever an earlier-bit8-matching row's table position
preceded a later condition needing to reach its own handler. The
`0xF0F8` fix was tried next, rebuilt, and STILL failed (130 failures,
barely changed) - because it broke the SAME sixteen-separate-rows
design in a different way (now every condition's opcode masked down to
just the shared `0x50C0` prefix, all colliding with row 0/`ST`'s own
entry, the first one scanned). Only the third attempt (`0xFFF8`),
re-derived from the bit layout directly rather than pattern-matched
against a prior mask's shape, produced zero failures.

## CCR effects

Scc **reads** the specific CCR bits its own condition needs but
**writes** none of them - `sr` is byte-identical before and after,
the same "no CCR effect at all" shape BRA, Bcc, BSR, and RTS all
share.

## No adjacency hazard

The full-EA (non-Dn-direct) form of Scc (`Scc <ea>` for memory
destinations) shares this same `cccc 11` prefix but with `mode != 000`
- out of scope (Dn-direct only, this project's own consistent posture
since R0008). DBcc's own `11001` marker (one bit over from Scc's own
`11000`) is a fully disjoint bit pattern, proven by a dedicated
regression test (`OPCODE_DBT_SHAPE = 0x50C8`).

## What remains deferred

DBcc (deferred to R0024, whose own `MASK` derivation must use this
Release's own corrected `0xFFF8`-style shape, not the `0xF0F8` shape
briefly and incorrectly considered here); the full-EA form of Scc; any
other memory-addressing-mode form of anything; odd-`pc` Address Error
checking.
