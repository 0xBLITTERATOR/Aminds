# R0337 — Release-Specific Documentation

R0337 is batch B7's own fifth and final slice, Table 8-5's "ADDQ" and
"SUBQ" rows — closing Table 8-5 entirely, the table this campaign
opened at R0333 after finishing Table 8-4's own seven mnemonics
(B1-B6).

## Reading a footnote correctly under time pressure to pattern-match

By this point in the campaign, five prior Table 8-5 slices had
established a comfortable rhythm: standalone `op #,Dn` column, base
composed with Table 8-1 for the memory column, single register field.
ADDQ/SUBQ's own footnote — "`*` as printed in the source; word-size
only for An" — could have been read quickly as "no Long-size An form
exists," especially since the prior five slices trained a expectation
that footnotes mark size-restricted forms. This Release's own Gate 0
did not take that reading on faith: it looked at exactly where the
asterisk sits (only on the Byte/Word row's own An cell, never on the
Long row's) and then enumerated the real handlers directly, finding
both `handle_addq_w_an` and `handle_addq_l_an` present as genuine
dispatch rows. The correct reading — the asterisk marks the absence of
a *Byte*-sized An form, not a Long-sized one — only became visible by
checking both the table's own typography and the actual code, not by
extrapolating from the footnote's own English phrasing alone.

## A second asymmetry, found while confirming the first

While confirming the footnote's own reading, this Release's own Gate 0
also noticed something the footnote itself says nothing about: ADDQ's
own Word `op #,An` value equals its own `op #,Dn` value, but SUBQ's
own Word `op #,An` value is genuinely double its own `op #,Dn` value.
Nothing about the M68000's own general architecture predicts this in
advance — it is simply what the table prints, and it needed the same
"read the real handler code directly" treatment as the footnote
itself. `handle_addq_w_an` and `handle_subq_w_an` turned out to be
otherwise identical in shape (a trivial register-to-register
arithmetic operation with zero memory access), which settled the
question: the asymmetry lives entirely in the manual's own documented
cycle count, not in anything the CPU model's own bus behaviour would
reveal on its own. This is disclosed explicitly, not smoothed over,
because a future reader comparing ADDQ and SUBQ's own timing data
should be able to see the asymmetry is real and confirmed, not an
authoring inconsistency.

## Table 8-5 closes here

With this Release, every mnemonic Table 8-5 lists — ADDI, ADDQ, ANDI,
CMPI, EORI, MOVEQ, ORI, SUBI, SUBQ — has its own addressing-mode-
appropriate timing data attached, except the six ANDI/EORI/ORI-to-
CCR/SR forms deliberately deferred to Table 8-12 at R0334. The
campaign's own next open table, in numeric order, is Table 8-6
(single-operand instructions).
