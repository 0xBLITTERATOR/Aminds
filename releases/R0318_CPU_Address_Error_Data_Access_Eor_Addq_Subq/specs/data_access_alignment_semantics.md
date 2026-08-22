# R0318 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0318 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 84 more call
sites, across EOR's own reversed-role memory-form family and ADDQ's/
SUBQ's own opcode-embedded-count memory-form family.

## EOR's own reversed role

Unlike AND/OR (forward role: `ea` is the source, `Dn` is the
destination), EOR's own role is reversed: `Dn` is ALWAYS the source,
`ea` is ALWAYS the destination (established at R0017). This means
every EOR memory-form handler is structurally a read-modify-write on
the `ea` side (read `ea`, XOR with `Dn`, write `ea`), with no
`ea`-as-source form existing at all - the wrapper conversion sees
exactly one read call site and one write call site per handler,
identical in shape to AND's/OR's own `Dn,(An)` direction (R0313) even
though the semantic "which side is the source" differs.

## ADDQ's/SUBQ's own opcode-embedded count

ADDQ and SUBQ derive their own "source" operand from a 3-bit field
already present in the opcode word itself (`data = (((opcode >> 9) -
1u) & 0x07u) + 1u`, mapping the 3-bit field to the range 1-8) - no
extension word is read for this value, and no register is consulted.
The destination address is read via `read_address_register` exactly
as every prior AI-form handler already does. This means ADDQ's/SUBQ's
own handlers have the SIMPLEST possible extension-word footprint in
the entire read-modify-write category so far: zero extension-word
reads for the operand, one computed-address read, one computed-address
write - fewer excluded call sites than even the plain-AI forms of
ADD/SUB (which also have zero extension words, but derive their
source from a REGISTER rather than the opcode itself; the distinction
is irrelevant to the wrapper, which only cares about Memory access).

## Confirming decoupling from operand-derivation mechanics

This Release's own primary value is confirming, via two structurally
different operand-derivation mechanics (role reversal for EOR;
opcode-embedded literal for ADDQ/SUBQ) converted in the SAME batch,
that the wrapper's own concern - the computed EFFECTIVE address of the
`ea` operand - is fully independent of how the OTHER operand is
derived. No adjustment to the wrapper functions or the conversion
script was needed for either mechanic.
