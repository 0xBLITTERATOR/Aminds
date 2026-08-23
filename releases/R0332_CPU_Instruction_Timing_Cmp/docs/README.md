# R0332 — Release-Specific Documentation

R0332 is the sixth Release of the data-rollout campaign: batch B6,
Table 8-4's own "CMP/CMPA" row. Unlike every prior batch, this
Release's own central question was not "how do these two operands
compose" but "does a bump condition apply at all" — the opposite of
R0328/B2's own question, and answered the opposite way.

## The question, and how it was actually resolved

ADD, SUB, AND, and OR all print their own Long-size `op<ea>,An` /
`op<ea>,Dn` cells as `6(1/0)+**`, where the `**` footnote raises the
base from six clocks to eight whenever the effective address is
register-direct or immediate. Table 8-4's CMP/CMPA row prints the same
shape of cell — `6(1/0)+` — but **without the `**` marker at all**, at
either column, at Long size. Read carelessly, a session that had just
finished four consecutive batches all requiring the bump could assume
CMP/CMPA needs it too, by pattern-matching against the prior batches
rather than reading this batch's own row.

This Release's own Gate 0 deliberately did not do that. It re-read the
transcribed Table 8-4 text directly and confirmed the `**` marker is
genuinely absent from the CMP/CMPA row specifically (not merely absent
from this session's summary of it), then went further and read
`handle_cmp_l_dn_dn`, `handle_cmpa_l_an`, and `handle_cmpa_l_dn` in
full: none of the three contains a single conditional branch on
addressing mode, still less a "cost 8 instead of 6 when the operand is
a register" special case. The base is uniform in the code exactly as
it is uniform in the table. Recorded in
`specs/instruction_timing_cmp_semantics.md` Sec 4 as the resolution,
with both the textual and code-level evidence kept distinct so a
future reader can see this was verified twice, not assumed once and
confirmed once.

## Why the cross-check samples, but samples deliberately at the crux

Unlike B5 (EOR), which measured all 24 forms exhaustively because the
entire batch turned on one genuinely ambiguous footnote, B6's own "no
bump" claim is unambiguous once the table text and the code are both
read — there is no coin-flip interpretation to rule out, only a claim
to confirm. `test_match_rows_b6` therefore samples (28 of the 57
forms, one per addressing mode for each mnemonic) in the spirit of
B2-B4's own practice, but does not sample the part that actually
carries this batch's own risk: every register-direct self case
(`CMP Dn,Dn` at every size; `CMPA Dn,An` and `CMPA An,An` at every
size) is measured, not merely one representative instance of it — the
same principle B5 established, applied here to a narrower blast
radius because the underlying claim is narrower.

## The pre-existing CMP addressing-mode gap, left alone

CMP has no dispatch row at all for `An` as a source operand, at any
size — only CMPA covers comparisons against an address register. This
was confirmed, not merely assumed absent, by an exhaustive check of
every `handle_cmp_*` handler name against the expected 11-mode × 3-size
grid: all 33 expected forms are present and no 34th exists. Filling
this gap is out of scope for a data-rollout batch (Smallest Correct
Change, Manifest Sec 6.5) — the same treatment R0330 gave AND's own
pre-existing Byte/Word `pcdi` gap.
