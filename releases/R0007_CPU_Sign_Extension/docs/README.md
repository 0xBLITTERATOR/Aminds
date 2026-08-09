# R0007 — Release-Specific Documentation

R0007 introduces **no new ADR**, reversing R0006's own speculation
(Section 15 of `releases/R0006_CPU_Register_Direct_Instructions/R0006_CPU_Register_Direct_Instructions.md`)
that EXT would "likely warrant its own ADR for the multi-opcode-single-
instruction decode shape."

That framing was reconsidered and confirmed reversed with the project
owner during this Release's planning. ADR-0007 (R0005) already
generalized the opcode dispatch table to support any number of
`{mask, match, handler}` rows, including multiple rows for one
mnemonic — nothing about the table's type, the dispatch loop, or the
handler signature changes whether EXT.W and EXT.L get their own rows
(as CLR.L/NOT.L/SWAP each did individually in R0006). The one
genuinely non-obvious thing about EXT — that EXT.W's condition-code
computation must reflect a 16-bit word result distinct from the 32-bit
value stored in the register — is an instruction-semantics detail, the
same category as MOVEQ's sign-extension logic or CLR's fixed-flag
behavior, both documented in specs (`moveq_semantics.md`,
`clr_semantics.md`), not ADRs. Neither point creates or moves an
architectural boundary per Manifest §7.5's actual bar, unlike ADR-0005
(which reversed ADR-0004's own named deferral) or ADR-0007 itself
(which fulfilled R0004's own pre-named trigger).

See `specs/ext_semantics.md` for the full instruction-semantics
treatment, including why EXT.W's partial-register write does not
reopen R0006's `.B`/`.W` deferral (`register_only_l_only_scope.md`) —
a related but distinct question, also answered without a new ADR.
