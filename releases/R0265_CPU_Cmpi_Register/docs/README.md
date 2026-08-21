# R0265 — Release-Specific Documentation

R0265 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: three more rows, in a genuinely new opcode region (top
nibble `0000`) no prior Release has ever populated.

## Why this Release started with a question instead of a plan

Every prior Release in this arc started from a fairly settled Gate 0
recommendation. This one started from a doubt: the milestone file said
CMPI was unscoped, but a test file already had tests with "cmp" and
"imm" and "dn" all in the name. Chasing that doubt down — rather than
picking whichever answer was more convenient (skip the Release because
it looks done, or implement it because the milestone note says to,
without checking why the names looked similar) — is what surfaced the
actual fact: two real, separate 68000 opcodes exist for "compare
immediate to a data register," and this codebase had implemented
exactly one of them. Neither the milestone note nor the test names
were lying; they were each describing a different, correct half of the
picture, and only reading the actual opcode bits reconciled them.

## Why EOR's own version of this question was checked too, even though nothing prompted it

Once CMP/ADD/SUB/AND/OR were all found to share the "general opcode
already covers the immediate-to-Dn case" property, it would have been
easy to assume EOR does too and move on. It was checked anyway,
because assuming a property holds for six mnemonics on the strength of
five confirmed cases is exactly the kind of shortcut this project's
own "re-derive, don't assume" discipline exists to catch. EOR turned
out to be the exception: its own general opcode never lets an
immediate reach a register at all, which means EORI (whenever it is
scoped) will be introducing a genuinely new capability, not a second
route to an already-reachable one. Recording that distinction now
means a future EORI Release does not have to rediscover it.

## Why the scope stopped at Dn-only, not the whole `*I` family at once

CMPI's own memory `<ea>` forms, and ADDI/SUBI/ANDI/ORI/EORI more
broadly, were all visible candidates for this same Release. They were
left out on purpose: this Release's own job was to prove the
IMMEDIATE-GROUP OPCODE SHAPE itself — a new top nibble, a new
register-field position, a new decode boundary against Bit
Manipulation's own adjacent `0x08` immediate forms — while reusing a
flag formula that was already fully proven. Adding ADDI's/SUBI's/etc.'s
own write-back behavior, or CMPI's own memory read-modify-write shape,
in the same Release would have mixed a genuinely new architectural
question (the opcode shape) with several already-well-understood ones
(write-back, memory RMW), making it harder to tell which part of any
future test failure belonged to which claim. The next Release can now
batch several of these siblings aggressively, because the one truly
novel piece — the opcode shape itself — is proven and isolated here.

See `specs/cmpi_semantics.md` for the full instruction-semantics
treatment, including the exact encoding comparison that resolved the
CMP-vs-CMPI question.
