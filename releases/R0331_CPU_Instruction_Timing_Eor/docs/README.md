# R0331 — Release-Specific Documentation

R0331 is the fifth Release of the data-rollout campaign: batch B5,
Table 8-4's own "EOR" row. Unlike R0327-R0330, this batch's central
work was not mechanical composition but resolving a genuine
interpretive question before any code could be written.

## The question, and how it was actually resolved

Table 8-4's EOR row prints its `op<ea>,Dn` column as `4(1/0)***` (B/W)
and `8(1/0)***` (Long) — no `+` sign, unlike every other mnemonic's own
corresponding column. The `***` footnote reads "Only available
effective address mode is data register direct." Read casually, this
could mean either "this cell is a base, and the only EA that can ever
compose with it is Dn" (a composition, degenerate but still a
composition) or "this cell already IS the complete answer for the one
case it describes" (no composition at all).

The distinction matters because it changes what value gets published:
under the first reading, `EOR Dn,Dn` composes `4(1/0) + Table8-1[Dn] =
4(1/0) + 0(0/0) = 4(1/0)` — numerically identical to the second
reading's own direct answer. **The two readings cannot be told apart
by arithmetic alone**, because Table 8-1's own `Dn`/`An` row is
`0(0/0)` — adding zero and not adding anything produce the same
number. The only way to tell them apart is to ask what the *code*
actually does, not what the table's own arithmetic happens to permit.

This Release's own Gate 0 read `handle_eor_b_dn_dn` and
`handle_eor_l_dn_dn` directly: both contain `(void)memory;` and never
call any `am_memory_*` function at all — the handler performs no
effective-address calculation whatsoever, because there is no memory
operand to calculate one for. This settles the question on its own
terms, independent of the numerical coincidence: the `***` cell is not
a base a composition happens to leave unchanged, it is the complete
description of an instruction form that has no effective-address
component to compose. Recorded in
`specs/instruction_timing_eor_semantics.md` Sec 4 as the resolution,
with the coincidental numerical agreement noted explicitly so a future
reader does not mistake it for the actual evidence.

## Why this batch's own cross-check is exhaustive, not sampled

B2 through B4 each measured a representative subset of their own
forms against real bus behaviour, reasonably so given those batches'
mechanism was already proven at R0326 and each new batch was renewing
confidence in a known composition rule. B5 carries a different kind of
risk — a genuine interpretive question this Release itself had to
settle — so every one of its 24 forms, including `EOR Dn,Dn` at all
three sizes, is measured directly rather than sampled. This is not
extra caution for its own sake; it is matching the depth of
verification to the depth of the question actually being answered.
