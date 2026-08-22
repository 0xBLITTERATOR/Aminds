# R0320 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0320 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 56 more call
sites, across MOVE's own remaining addressing-mode forms and CMPI's/
TST's own entire memory-form family.

## MOVE's own family now complete

R0311 converted MOVE's own plain Address Register Indirect forms
only (4 handlers: `MOVE.W/L (An),Dn` and `MOVE.W/L Dn,(An)`). R0320
converts every other checkable-size MOVE form: Postincrement
(`(An)+`/`Dn,(An)+`), Predecrement (`-(An)`/`Dn,-(An)`), Displacement
(`(d16,An)`/`Dn,(d16,An)`), Indexed (`(d8,An,Xn)`/`Dn,(d8,An,Xn)`),
Absolute Word/Long (`(xxx).W`/`(xxx).L`/`Dn,(xxx).W`/`Dn,(xxx).L`),
and PC-relative source forms (`(d16,PC)`/`(d8,PC,Xn)` - source only,
MOVE has no PC-relative destination). With this Release, MOVE's own
data-access alignment coverage is complete across every addressing
mode it supports.

## Auto-modify side effects and the trap

MOVE's own Postincrement/Predecrement handlers modify the relevant
address register via `write_address_register` (Postincrement) or by
computing the decremented address before the access (Predecrement) -
in both cases, direct inspection of the handler source (e.g.
`handle_move_w_pi_dn`) confirms the register-modifying statement
occurs strictly AFTER the wrapper's own `if (trapped) return AM_OK;`
early return. This means a trap correctly leaves the address register
untouched, exactly matching the pre-existing "cpu completely
untouched on failure" discipline this codebase already applies to
ordinary (non-alignment) access failures - now confirmed, by a
dedicated test, to extend correctly to the Address Error trap path as
well, for both the read direction (Postincrement) and the write
direction (Predecrement-shaped `Dn,(An)+`, tested via a destination
form).

## CMPI and TST: already-proven shapes, no new argument

CMPI's own handlers read an immediate value at `pc+2` (excluded,
always even) then read the destination at a computed address
(wrapped) - identical to ADDI's/SUBI's own shape (R0314), minus the
write (CMPI never modifies its own destination). TST's own handlers
read a single value at a computed address and never write - identical
to CMP's/MOVEA's own shape (R0317). Both conversions required no new
reasoning beyond confirming the address-argument shape matched the
already-established exclusion rule, which it does.
