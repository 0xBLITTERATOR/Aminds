# R0317 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0317 introduces no new primitives. It applies R0311's own wrapper
functions and the uniform conversion pattern to 90 more call sites,
across CMP's, MOVEA's, ADDA's, SUBA's, and CMPA's own entire
memory-form family.

## The simplest shape in the campaign so far: one read, no write

Every prior slice in this campaign had at least one read-modify-write
handler. This family has none: CMP compares its own source against a
Dn destination without ever storing a result (only CCR flags change);
MOVEA/ADDA/SUBA/CMPA all operate on an ADDRESS register destination,
which the Memory-access wrapper never touches (address registers are
pure CPU state, not Memory). Each of the 90 converted handlers
therefore has exactly one `data_read{16,32}` call and zero
`data_write{16,32}` calls - the wrapper conversion pattern's own
"if (trapped) return AM_OK;" follow-up appears exactly once per
handler, never twice.

## Reg field layout unchanged from every prior family

MOVEA's/ADDA's/SUBA's/CMPA's own opcode field layout (`reg_dst =
(opcode >> 9) & 0x07`, `reg_src = opcode & 0x07`) is identical to
every register-destination handler already converted (MOVE, ADD, AND,
etc.) - only the destination REGISTER FILE differs (`cpu->a[]` instead
of `cpu->d[]`), which is irrelevant to the wrapper's own concern (the
computed Memory address, not what register eventually receives the
value).
