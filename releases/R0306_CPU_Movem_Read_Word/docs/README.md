# R0306 — Release-Specific Documentation

R0306 introduces **no new ADR**. Eight more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) unchanged;
CPU-Memory interaction (ADR-0005) is unchanged in shape - a loop of
`am_memory_read16` calls is a data-flow detail, not a new interaction
pattern.

## Verifying an unfamiliar mnemonic's encoding correctly, this time

R0304's own doc comment explicitly flagged the risk after an earlier
incorrect recollection of MOVEM's own base opcode was caught and
discarded before landing in any file. This Release closes that loop:
Musashi's own cached opcode table and handler source were consulted
directly at Gate 0, with two entries (PCDI, PCIX) verified byte-for-
byte against Musashi's own explicit fixed-pattern rows before trusting
the general `mode << 3` derivation rule for the remaining six forms.
This confirms the earlier `0x4880` guess's own underlying intuition
was not entirely wrong (MOVEM's own general opcode SHAPE does include
that bit pattern in Musashi's own broad "re ." table row), but was
wrong as an IMPLEMENTABLE constant for this codebase's own per-mode
convention, since mode `000` (Dn-direct) is structurally outside
MOVEM's own legal `<ea>` set - already permanently claimed by EXT.W.

## A genuinely new mechanism, and a genuinely new question, both disclosed

MOVEM is the first instruction in this codebase's own history to
transfer a variable number of registers in one execution, and the
first to raise a real question about mid-instruction atomicity on
failure. Both were treated with the same discipline this project
applies to every prior "genuinely new mechanism" Release (NEGX's
sticky-Z, CHK's undefined-CCR-field resolution, DIVU's/DIVS's own
trap-vs-abort split): reasoned through explicitly, resolved with a
stated rationale, and disclosed in the header's own doc comment rather
than left implicit. See `specs/movem_read_word_semantics.md` for the
full breakdown of the non-atomic failure policy.

## A second instance of the shell-quoting bug class

R0284's own `<ea>`-in-a-shell-command lesson was already documented in
this project's own milestone file. This Release's own first `verify`
attempt hit the SAME underlying issue (a literal shell metacharacter
inside a `COMMAND ... echo` string) with a DIFFERENT specific
character (`(` instead of `<`). The concrete, generalized lesson: ANY
shell metacharacter - not just `<` - is unsafe in these specific
shell-executed strings, and every other echo string in this file's
own history has always avoided them entirely, which is now the
explicit rule this Release's own correction restates.
