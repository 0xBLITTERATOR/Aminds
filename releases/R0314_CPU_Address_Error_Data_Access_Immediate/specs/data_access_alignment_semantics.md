# R0314 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0314 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 140 more call
sites, across ADDI's, SUBI's, ANDI's, ORI's, and EORI's own entire
memory-form family.

## The two-extension-word shape

Unlike ADD/SUB/AND/OR's own register-source forms, these five
mnemonics read an IMMEDIATE value as their own operand, always at
`cpu->pc + 2u` - excluded by the wrapper script's own rule (the
address argument is `cpu->pc`-literal). For the Displacement/Indexed
destination forms (e.g. `handle_addi_w_di`), a SECOND extension word
- the ea displacement - follows at `cpu->pc + 4u`, ALSO excluded by
the same rule. Only after both extension words are read does the
handler compute the destination address and access it - that access,
and only that access, is wrapped.

This confirms the exclusion rule (`address argument textually begins
with cpu->pc`) generalizes correctly regardless of HOW MANY excluded
reads precede the wrapped one in a given handler - the rule is
evaluated independently per call site, with no handler-level state or
counting involved.

## Read-modify-write shape, immediate source

The converted handlers all share the same read-modify-write shape
R0312's/R0313's own `Dn,(An)` direction already proved: read the
destination via `data_read{16,32}`, compute the result using the
immediate value (never itself subject to any check, since it is a
pure constant carried in `cpu->d`-independent local storage, not a
Memory access), then write the result back via `data_write{16,32}` at
the SAME address. Both calls are wrapped independently; a trap on the
read never reaches the write, and vice versa is structurally
impossible since the write only executes after the read succeeds.

## Register-only forms unaffected

ANDI/ORI/EORI's own `#imm,SR` and `#imm,CCR` forms operate entirely
on `cpu->sr`/the CCR bits - no Memory access at a computed address
occurs in either handler. The conversion script found zero call sites
in these handlers (confirmed by its own reported output), correctly
leaving them untouched.
