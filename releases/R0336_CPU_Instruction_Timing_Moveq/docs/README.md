# R0336 — Release-Specific Documentation

R0336 is batch B7's own fourth slice, Table 8-5's "MOVEQ" row — the
smallest slice this campaign has attached: one dispatch row, one
printed value, no addressing-mode surface at all.

## Why this was chosen over ADDQ/SUBQ

R0335's own closing section offered two remaining Table 8-5 options
without picking one, deliberately: MOVEQ and ADDQ/SUBQ are genuinely
different shapes, and combining them into a single slice would have
blurred two separate verification questions into one Release. This
Release's own Gate 0 picked MOVEQ first, both because it is the
simpler of the two (a single form, versus ADDQ/SUBQ's own multi-mode
grid with a footnoted `op #,An` restriction that needs real
investigation) and because closing the smallest possible slice
cleanly demonstrates the "one genuinely different shape per Release"
discipline this campaign has held since the batching began, even when
the shape in question is trivially small.

## A convention check worth doing even for one row

Every Table 8-5 mnemonic this campaign attached before MOVEQ (ADDI,
SUBI, ANDI, EORI, ORI, CMPI) placed its own single register field at
bits 2-0. It would have been easy to assume MOVEQ follows the same
convention, especially given how small this Release's own scope is —
but a one-row Release is not a reason to skip verification. Reading
`handle_moveq` directly showed the destination register actually sits
at bits 11-9, Table 8-4's own convention (the one every mnemonic
before Table 8-5 used), not the ADDI-family's own bits-2-0 convention.
This is architecturally sensible once seen — MOVEQ's own opcode format
reserves bits 7-0 for the immediate data itself, leaving no room for a
register field there, so the register has to live in the high bits
instead — but it was confirmed, not inferred, before being written into
the test generator, the same standing discipline this campaign has
held since R0328/B2's own opcode-encoding bug, applied here even though
the batch's own size might have tempted a shortcut.
