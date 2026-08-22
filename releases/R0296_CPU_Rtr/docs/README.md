# R0296 — Release-Specific Documentation

R0296 introduces **no new ADR**. One more `k_opcode_table` row,
reusing RTS's own current-mode pop template and RTE's own frame
shape, combined in a way neither prior Release needed on its own.

## Why RTR's own register-access pattern could NOT be assumed from RTE

RTR looks, at a glance, like "RTE without the privilege check" — same
frame shape (word then longword), same general "restore CPU state
from the stack" purpose. It would be an easy mistake to copy RTE's own
`cpu->ssp` field access directly and simply drop the privilege check,
producing an instruction that pops from the WRONG stack whenever it
runs in User mode (which, since RTR is unprivileged, is most of the
time in practice). This Release's own Gate 0 treated the register-
access pattern as a question requiring independent verification, not
an assumption to carry over from RTE - the same discipline this
codebase applied when distinguishing BSR/PEA/JSR's own current-mode
alias from MOVE USP's own direct `usp` access (R0283) and from RTE's
own direct `ssp` access (R0279). `test_rtr_uses_current_mode_a7_not_
ssp_directly` encodes the resolution permanently: it deliberately
poisons `ssp` with a garbage value and confirms RTR completes
correctly anyway, using only `usp`.

## The fifth canary-opcode correction, closing out the reserved sub-range's own flat-shape opcodes

With RTR now real, only `TRAPV` remains as a fixed-value, no-operand-
field opcode in the `0x4E70`-`0x4E77` reserved sub-range this codebase
has used for four consecutive canary migrations (RTS, in the sense
that RTS's own real implementation is what STARTED this migration
chain at R0022; then TAS and NBCD, both multi-form opcodes; then RTR;
now the correction lands on TRAPV, itself likely a future Release's
own mnemonic). Once TRAPV is also implemented, this codebase will need
to look outside the `0x4E70`-`0x4E77` range entirely for its next
canary - worth flagging now as a concrete piece of Gate 0 work whenever
that Release arrives.

See `specs/rtr_semantics.md` for the full instruction-semantics
treatment, including the three-way register-access pattern comparison
table.
