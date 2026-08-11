# Technical Specification — MOVE.B/W (An),Dn Semantics
Release: R0027_CPU_Move_Address_Register_Indirect_Byte_Word

## Objective
Derive `MOVE.B (An),Dn`'s and `MOVE.W (An),Dn`'s encoding precisely as
R0025's own byte/word second wave, resolve the correct ground-truth
citation (a real research finding worth recording carefully), and
establish `am_memory_read8`/`write8` as the project's first byte-
granular Memory primitive, per Manifest Sec 4.2.

## Encoding

MOVE's own general field layout (R0008), reused unchanged by R0025's
own `MOVE.L (An),Dn`: `dest register` (bits 11-9), `dest mode` (bits
8-6), `source mode` (bits 5-3), `source register` (bits 2-0), size
nibble (bits 15-12) idiosyncratic to MOVE (`01`=byte, `11`=word,
`10`=long).

```
MOVE.B (An),Dn: 0001 DDD 000 010 AAA
MOVE.W (An),Dn: 0011 DDD 000 010 AAA
```

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0025's own already-verified formula (dest mode fixed at
`000`, source mode fixed at `010`) - the identical bit-layout algebra
R0025 itself used to derive its own `.L` match from R0008's general
layout, not a fresh derivation.

`AM_CPU_OPCODE_MOVE_B_AI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_AI_DN_MATCH = 0x1010`. Verified: `MOVE.B
(A0),D1 = 0x1210` (`& 0xF1F8 == 0x1010`).
`AM_CPU_OPCODE_MOVE_W_AI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH = 0x3010`. Verified: `MOVE.W
(A0),D1 = 0x3210` (`& 0xF1F8 == 0x3010`).

## Ground-truth research finding: Musashi's own row-naming convention,
resolved carefully

During Gate 0 research, cross-checking this Release's own encoding
against the Musashi 68000 core's own opcode-table generator
(`m68k_in.c`) required resolving a genuine ambiguity, worth recording
precisely since a naive reading would have produced a wrong citation.

Musashi's MOVE rows are named `move <size> <col1> <col2>`. Decoding
the bit patterns directly (not just reading the row labels) and
cross-checking the resulting MATCH values against this project's own
already-frozen, already-tested encodings established the true
convention: **`col1` names the DESTINATION's own addressing class,
and `col2` restricts the SOURCE** (`d` = Data Register Direct, `a` =
Address Register Direct, `.` = any other source addressing mode,
decoded at runtime by one general catch-all handler).

Concretely: the row `move 32 ai d  0010...010000...` decodes to
MATCH `0x2080` when its wildcards are set to zero - which is exactly
R0026's own already-frozen `MOVE.L Dn,(An)` encoding (destination =
Address Register Indirect, source = Dn direct), NOT `MOVE.L (An),Dn`.
This means Musashi's own generator does not produce a specifically-
named row for "(An),Dn" at any size (the direction R0025 and this
Release implement) - that direction, with destination fixed at Dn
direct, falls inside the general `move <size> d .` row (dest=Dn
direct, source mode fully wildcarded, matching any of several source
addressing letters Musashi bothers to enumerate as legal but does not
split into individually-named handlers). This project's own per-
opcode dispatch table (ADR-0007) is deliberately more granular than
Musashi's own handler-generation grouping, by design - choosing one
row per exact opcode pattern rather than one row per handler-
generation family is not a discrepancy to resolve, it is simply a
different, intentional granularity.

This finding does not affect either Release's own correctness:
R0025's own `MOVE.L (An),Dn` encoding (`0x2010`) was independently
verified through OTHER means at the time (the concrete `0x203C`
opcode cross-check, and this project's own already-frozen R0008 field
layout) and remains correct. The lesson recorded here is purely about
CITATION precision: a Musashi row's own label text must be confirmed
by decoding its actual bit pattern and cross-checking the resulting
MATCH value against an independently-known-correct anchor before
citing it as ground truth for a specific instruction - matching this
project's own standing "cross-check against direct fetches, don't
trust a summary at face value" discipline, applied here to a table
row's own NAME rather than to a search-engine summary.

## `read_address_register` is reused unchanged, at both sizes

Both handlers call R0025's own `read_address_register(cpu, reg)` with
the source register field, identically to how R0025's own `MOVE.L
(An),Dn` already does. No modification was required - the second and
third concrete confirmations (after R0026's own destination-side reuse)
that the helper was built generally enough for its intended reuse.

## The project's first byte-granular Memory primitive

`am_memory_read8`/`am_memory_write8` are added to `am_memory.h`/`.c`,
mirroring `am_memory_read16`/`write16`'s own shape (R0004) exactly:
same bounds-check style (a single range check against
`AM_MEMORY_INTERIM_SIZE`, simpler than the 16/32-bit versions since a
single byte has no multi-byte range to overflow-check and no
endianness to compose), same signature convention, same "write exists
for test-seeding symmetry" rationale `am_memory_write16`'s own doc
comment already states. ADR-0005's boundary (CPU calls Memory
directly, no Machine Bus) is unaffected - this is a new access
GRANULARITY, not a new caller/callee relationship.

## Two-sided partial-width write (R0009's own idiom, reused)

Both handlers write the fetched value into ONLY the destination Dn's
own low byte/word; the destination's stale upper bits survive
untouched - the identical idiom `MOVE.B/W Dn,Dn` (R0009) already
established, here combined for the first time with a Memory-sourced
value rather than a register-sourced one. N/Z are computed from the
narrow fetched value alone (the "widen-for-flags-only" idiom, also
R0009's own), never from the full 32-bit destination register after
the partial write.

## No adjacency hazard

MOVE's own destination-mode-`001` (MOVEA) exclusion (R0008) is
unaffected at either size - both matches fix destination mode at
`000`, unrelated to MOVEA's own `001`. Source-mode-`001` (Address
Register Direct, "MOVE.B/W An,Dn") is a different, still-excluded
value at both sizes - `OPCODE_MOVE_B_AN_DIRECT_SHAPE` (`0x1008`) and
`OPCODE_MOVE_W_AN_DIRECT_SHAPE` (`0x3008`) each prove this via a
dedicated regression test, the byte/word siblings of R0025's own
`OPCODE_MOVE_L_AN_DIRECT_SHAPE` (`0x2008`).

## The address register is never modified

Identical fact to R0025's own `MOVE.L (An),Dn`: plain Address Register
Indirect addressing has no side effect on the register it reads,
regardless of the size of the value fetched. Proven directly at both
sizes by `test_move_b_ai_dn_leaves_address_register_unchanged` and
`test_move_w_ai_dn_leaves_address_register_unchanged`.

## CCR effects

Identical shape to `MOVE.B/W Dn,Dn` (R0009) and `MOVE.L (An),Dn`
(R0025): N/Z reflect the fetched value at its own narrow width, V/C
unconditionally cleared, X unaffected.

## What remains deferred

MOVE.B/W Dn,(An) (write side, byte/word); MOVE.L/B/W (An),(An)
(memory-to-memory); MOVE.B/W An,Dn (Address Register Direct as
source); postincrement, predecrement, displacement, indexed, absolute,
and PC-relative addressing modes; JMP, JSR; odd-address checking.
