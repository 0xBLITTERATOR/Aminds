# Docs — R0175

## No new ADR

Reasoned fresh, per the Manifest's Sec 7.5 ADR bar — the
thirty-second consecutive Release in AND's own fresh sub-streak (52nd
overall since R0123's own ADR-0008), despite this Release's own
genuinely new handler shape (the first AND handler with only ONE
fallible Memory operation, and no register operand of any role):

- The dispatch mechanism itself (ADR-0007, one `{mask, match,
  handler}` table row per opcode form) is unchanged — this Release
  adds exactly one row.
- The "no effective address, extension words ARE the value" pattern
  is not a new architectural pattern for this codebase — it was
  already established and documented at MOVE's own R0057/ADD's own
  R0085, and is reused here unchanged, only re-verified fresh (per the
  "reuse across mnemonic boundary" discipline) as applying identically
  to AND's own Immediate form.
- The "no write direction" fact holds for a third, genuinely distinct
  underlying reason (no address exists to write to at all, versus the
  two PC-relative mechanisms' own "hardware forbids it" and "PC is not
  a general register" reasons) — but this is a fact ABOUT the
  addressing mode, not a new mechanism requiring new dispatch, storage,
  or control-flow architecture in this codebase.

No genuinely new architectural pattern is introduced. An ADR would be
warranted only if, e.g., a fundamentally different dispatch shape,
storage representation, or control-flow mechanism were required — none
is.

## MILESTONE THIS RELEASE ESTABLISHES

R0175 completes AND's own addressing-mode coverage at `.L` size for
ALL TEN mechanisms — only the byte/word Immediate wave remains before
AND's own addressing-mode surface is 100% closed.

See `specs/and_imm_dn_semantics.md` for the full instruction-semantics
treatment.
