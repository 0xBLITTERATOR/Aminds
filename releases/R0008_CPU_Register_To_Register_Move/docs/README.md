# R0008 — Release-Specific Documentation

R0008 introduces **no new ADR**.

The dispatch mechanism (ADR-0007) is untouched: `am_cpu_opcode_entry_t
{mask, match, handler}`, the linear scan, and the handler signature
all stay exactly as they were — this Release adds one row and one
handler, mechanically the same "N+1th row" ADR-0007 already
pre-authorizes for any new opcode.

"Two independent register fields extracted from one opcode, for the
first time" is not itself new *in kind*: MOVEQ (R0005) already
extracts two independent fields from one opcode word (a register and
an immediate). What's new in R0008 is that the *second* field also
selects a register whose live value is read as an input — a data-flow
detail inside `handle_move_l_dn_dn`'s body, the same category as
MOVEQ's sign-extension of its immediate or EXT.W's flag-width
subtlety (`releases/R0007_CPU_Sign_Extension/specs/ext_semantics.md`),
both resolved in specs, not ADRs.

No existing architectural boundary moves: ADR-0005 (CPU↔Memory direct
call) is unaffected — MOVE.L Dn,Dn touches no memory beyond the
existing opcode fetch. ADR-0006 (execution stays a CPU-local
primitive) is unaffected. State ownership (Manifest Sec 15.6) is
unaffected — both the read and the write stay inside `am_cpu_t`.

Unlike R0007 (which reversed a real prior speculation on record — R0006
Section 15's guess that EXT would "likely warrant its own ADR"), there
was no prior document speculating an ADR was needed here — this
determination is more clear-cut than R0007's, not less, and was
reasoned fresh and confirmed with the project owner before
implementation began.

See `specs/move_semantics.md` for the full instruction-semantics
treatment, including the MOVEA-adjacency hazard — a real addressing-mode
fact requiring careful documentation and a dedicated test, but not an
architectural decision either.
