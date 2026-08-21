# Technical Specification — Immediate-Register Semantics
Release: R0266_CPU_Immediate_Register

## Objective
Derive the encoding and CCR effects of `ADDI/SUBI/ANDI/ORI/EORI
.B/.W/.L #imm,Dn` precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Why five mnemonics were batched together

R0265's own explicit purpose was to isolate ONE genuinely new question
— the immediate-group opcode shape and its own fetch sequencing —
from every other already-proven mechanism, specifically so that
question could be answered once and reused freely afterward. This
Release is that reuse: each of the five mnemonics here needs nothing
new beyond CMPI's own already-proven immediate-fetch idiom and its
own mnemonic's already-proven Dn,Dn register-form CCR formula. Batching
them mirrors the Release Optimization Protocol's own "batch
aggressively when a pattern is proven" clause at close to full
strength — the only per-mnemonic work is selecting which of two
already-known CCR formulas applies and confirming the top-byte
arithmetic, not deriving anything new.

## Encoding

```
ORI.B  Dn: MASK 0xFFF8, MATCH 0x0000   ORI.W  Dn: MATCH 0x0040   ORI.L  Dn: MATCH 0x0080
ANDI.B Dn: MASK 0xFFF8, MATCH 0x0200   ANDI.W Dn: MATCH 0x0240   ANDI.L Dn: MATCH 0x0280
SUBI.B Dn: MASK 0xFFF8, MATCH 0x0400   SUBI.W Dn: MATCH 0x0440   SUBI.L Dn: MATCH 0x0480
ADDI.B Dn: MASK 0xFFF8, MATCH 0x0600   ADDI.W Dn: MATCH 0x0640   ADDI.L Dn: MATCH 0x0680
EORI.B Dn: MASK 0xFFF8, MATCH 0x0A00   EORI.W Dn: MATCH 0x0A40   EORI.L Dn: MATCH 0x0A80
```

Top bytes spaced by `0x02` (`ORI=0x00, ANDI=0x02, SUBI=0x04, ADDI=0x06,
[0x08=Bit Manipulation immediate forms, already occupied], EORI=0x0A,
[0x0C=CMPI, already implemented]`), matching the real MC68000 opcode
map exactly. Confirmed by direct derivation, not assumed from memory
of the opcode map alone — each top byte's own bit pattern was
constructed explicitly (`0000 00oo` where `oo` selects the mnemonic)
and cross-checked against the already-implemented CMPI's own `0x0C`
for internal consistency of the spacing.

## CCR: two formulas, each independently re-confirmed by direct source reading

**ADDI/SUBI** — read directly from `handle_add_l_dn_dn`/
`handle_sub_l_dn_dn` (R0010/R0011) before writing any *I handler: N/Z
from the result, V from signed overflow, C from unsigned carry/borrow,
and — the detail that could NOT be assumed from CMPI's own shape,
since CMPI never touches X at all — X MIRRORS C exactly, set and
cleared together in the same `if` block.

**ANDI/ORI/EORI** — read directly from `handle_and_l_dn_dn`/
`handle_or_l_dn_dn`/`handle_eor_l_dn_dn` (R0016/R0017): N/Z from the
result, V and C UNCONDITIONALLY CLEARED, X left completely untouched
(not even referenced in the CCR-clearing mask). This is the same
shape CMPI's own logical-adjacent sibling would have, but CMPI itself
provided no CCR formula to reuse here at all (CMPI's own formula is
CMP's, not AND's/OR's/EOR's) — only the immediate-fetch idiom carried
over from CMPI, the CCR formula came from each mnemonic's own Dn,Dn
form independently.

## Write-back: a single-sided reduction of an already-proven two-sided idiom

ADD.B/W Dn,Dn (R0013) already proved the two-sided partial-width idiom
(source's stale upper bits discarded on read, destination's stale
upper bits preserved on write) for two DIFFERENT registers. Here,
source and destination are the SAME register (Dn itself, combined with
an immediate that has no "stale bits" concept at all, since it's
freshly fetched from memory each time) — this is a strict subset of
the two-sided case, not a new question, but the reduction was traced
explicitly (both mechanically, by writing out `cpu->d[reg_dst] =
(cpu->d[reg_dst] & UPPER_MASK) | result` with `reg_dst` used for both
the read and the write) before being trusted, rather than assumed
correct by analogy alone.

## EORI: confirmed and re-confirmed as a genuinely new capability

R0265's own research already established that EOR's own general
opcode is one-directional (source is always Dn, destination is always
the `<ea>` field — never able to accept an immediate operand at all,
since immediate addressing can only ever occupy an EA-field slot,
which EOR's own general opcode never uses as a source). This Release
re-verified that finding independently before relying on it: no
`AM_CPU_OPCODE_EOR_*_IMM_*` constant exists anywhere in the header,
confirming there was never a hidden way to XOR an immediate into a
register before this Release. `test_eori_l_is_first_way_to_xor_
immediate_into_a_register` makes this concrete with a full-bit-
inversion test case, not merely asserted in prose.

## Proactive collision checks: source tree and test tree both clean, with a specific concern resolved

`grep`'d the entire header/source tree for all fifteen new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same fifteen values before writing any test code: the
raw grep surfaced many hits for `0x0000u`, `0x0080u`, and `0x0400u` —
overwhelmingly plain data-value literals (zero, small displacements,
common immediate operands) rather than dispatched opcode words, a
distinction the raw grep cannot make by itself. Rather than trust that
interpretation on pattern-matching alone, a full `cmake --build build
--target verify` run was executed after implementation, specifically
to let the REAL dispatcher settle the question: if any pre-existing
test had constructed literal opcode `0x0000` (or any of the other
fourteen new values) and executed it expecting a DIFFERENT prior
behavior (e.g. "not yet implemented"), that test would have failed
once ORI.B's own real effect started decoding there instead. Zero
failures resulted — confirming the interpretation was correct, but by
observed behavior rather than by grep pattern alone.
