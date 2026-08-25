# Specification — `An` as Source, and AND's PC-Relative Byte and Word

## S-1 — `An` direct is a legal source for ADD/SUB/CMP at word and long

Never at byte. **MC68000 User's Manual:** *"Address registers do not
support byte-sized operands."*

The source is read at the operation's width — the low word for a word
operation — and the destination is a **data** register.

These are not `ADDA`/`SUBA`/`CMPA`. That family sits at opmodes 011 and
111, writes an address register, and compares sign-extended at full
width. Confusing the two is the specific mistake this specification
exists to prevent.

## S-2 — Every new PC-relative row carries R0384 from birth

A `(d16,PC)` or `(d8,PC,Xn)` **word or long** operand fetch asserts
program space and must be written through the `_program` wrappers.

A **byte** PC-relative fetch uses `am_memory_read8` and presents no
function code at all, because a byte access has no alignment to violate
and therefore can never raise an Address Error. That asymmetry is
intended and must not be "fixed".

## S-3 — Check the family before assuming the gap

Normative method, and the reason this release was smaller than the brief
expected.

The brief described the AND gap as byte and word PC-relative. Measured,
both sizes already had `(d8,PC,Xn)`; only `(d16,PC)` was missing, and
every refusal confirmed it. Two rows, not four.

**Before writing a decode row, enumerate what the family already has.**
A gap described by family and size is not a gap located.
