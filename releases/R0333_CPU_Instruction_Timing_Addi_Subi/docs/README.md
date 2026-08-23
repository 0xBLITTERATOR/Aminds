# R0333 — Release-Specific Documentation

R0333 is the seventh Release of the data-rollout campaign: batch B7's
own first slice, Table 8-5's "ADDI" and "SUBI" rows — the first
Release in the campaign to leave Table 8-4 behind. B1 through B6
closed Table 8-4 completely (MOVE/MOVEA, ADD/ADDA, SUB/SUBA, AND, OR,
CMP/CMPA, EOR, plus DIVS/DIVU/MULS/MULU's own already-published
MAXIMUM-kind conventions from R0326).

## Why ADDI/SUBI, and why not the whole table

Table 8-5 covers nine mnemonics with at least four genuinely different
shapes: the plain immediate-to-memory-or-register family (ADDI, ANDI,
EORI, ORI, SUBI — a real write column, a standalone register-direct
column), CMPI (no write column at all, the same "compare never
stores" shape CMP itself had at Table 8-4), MOVEQ (no extension word
whatsoever — its own "immediate" is the low byte of the opcode word
itself), and ADDQ/SUBQ (a 3-bit "quick" immediate embedded in the
opcode, plus a real `op #,An` column with its own word-size-only
footnote). Attempting all nine in one Release would have meant either
skipping the campaign's own established discipline of verifying each
mnemonic's own opcode-encoding convention and composition shape before
generating code (Roadmap Sec 10's "exactly one new architectural
concept" per human-scale increment), or producing a Release large
enough to make that verification hard to follow. This Release's own
Gate 0 scoped the smallest clean slice instead: ADDI and SUBI, which
share byte-for-byte identical printed values (mirroring ADD/ADDA and
SUB/SUBA's own relationship at Table 8-4) and the simplest possible
shape within Table 8-5 — a genuine two-column composition with no
special-purpose forms, no absent write column, no missing extension
word, and no quick immediate field.

## The `op #,Dn` column's own standalone shape

Every mnemonic this campaign has attached from Table 8-4 had at least
one composable "+"-marked column touching the register-direct case
(EOR's own `***`-marked cell was the sole prior exception, and it
needed its own dedicated interpretive resolution at B5). Table 8-5's
own `op #,Dn` column is different in a way that needed no such
resolution: it simply never carries a `+` at all, for any of the nine
mnemonics the table lists, because an immediate instruction's
register-direct destination has zero effective-address time by
definition (Table 8-1's own `Dn`/`An` row is `0(0/0)`) and the table's
own author printed the complete answer directly rather than a
redundant composition. This Release's own Gate 0 confirmed the reading
against `handle_addi_b_dn`'s own body — one bus access beyond the
opcode fetch (the immediate word), with no effective-address
calculation of any kind — before writing a single constant, the same
discipline applied to every genuinely new shape this campaign has
encountered.

## The register-field convention, genuinely different this time

Every Table 8-4 mnemonic this campaign attached (ADD, SUB, AND, OR,
CMP/CMPA, EOR) has two register-selecting fields in its own opcode: one
at bits 11-9, one at bits 2-0. ADDI/SUBI have only one — the EA's own
register, at bits 2-0 — because the second operand is the immediate
value carried in extension words, not a register at all. Bits 11-9 in
ADDI/SUBI's own opcode words are part of the fixed mnemonic/size
identity, not a variable field. This was confirmed directly against
`handle_addi_b_ai` and `handle_subi_w_dn` before any test generator was
written, continuing the standing discipline this campaign adopted
after R0328/B2's own opcode-encoding bug: never assume a convention
transfers from the previous batch's own mnemonic family without
checking the new family's own real code first.
