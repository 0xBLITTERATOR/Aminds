# R0384 — PC-Relative Operand Fetches Assert Program Space

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

## 1. Why this release exists

R0380 measured the divergence exactly, established that the manual does
not settle it, and **deliberately did not change the code** because the
campaign brief §4.2 said the change waits. It also set out the case for
deciding otherwise, and Francesco decided: *"ok diventa una riga."*

R0380 stays frozen as written. Identifiers are permanent (§10.1), so the
change is this release.

## 2. What the manual does and does not say

**It defines the encoding, twice** — Table 3-3 and Table 6-1,
identically: 1 user data, 2 user program, 5 supervisor data, 6
supervisor program.

**It does not state which space a PC-relative operand fetch asserts.**
In the entire User's Manual only two sentences relate program space to
data space, and both concern exception vectors.

So this is a **disclosed convention over manual-silent behaviour**, in
the shape R0370 established for BCD's undefined domain — and explicitly
**not** the R0368 H-1 case, where the manual *contradicted* the corpus
and the manual won. The distinction is the whole justification and is
written into the source at the change itself.

**Falsifying trigger:** a Motorola statement, or a bus-level hardware
trace, showing a PC-relative operand fetch asserting data space.

## 3. The evidence

R0367's corpus reports program space for exactly **1,022** group-0
frames, and decoding every one of those opcodes gives **522
`(d8,PC,Xn)` and 500 `(d16,PC)` and nothing else**. The R/W and I/N bits
agreed throughout; only the function code differed.

**The I/N bit is not changed.** A PC-relative operand is not an
instruction fetch, and the corpus agrees with this model on that bit in
every case.

## 4. The change

`program_access_function_code` plus two read wrappers, used at:

- **49 read sites** in the hand-written `_pcdi` / `_pcix` handlers.
- `ea_read`'s own path, for mode 7 registers 2 and 3.
- **MOVEM**, which needed its own treatment (§5).

The `_pcdi`/`_pcix` handlers that only **write** — `JSR`, `PEA` — are
untouched: their write goes to the stack, which is data space, and they
never read the PC-relative operand.

## 5. MOVEM needed finding, and the instrument found it

The first pass took the divergence from 1,022 to **73**, not to zero.

The residue was **MOVEM with a PC-relative source** — opcodes `4CFA`,
`4CFB`, `4CBA`, `4CBB`. Its handlers read through a shared helper,
`movem_[wl]_er_transfer`, rather than calling the wrappers directly, so
they fell outside the first pass entirely.

The flag was threaded through that one helper rather than into eight
handlers, and the four PC-relative forms pass it.

**That residue is the reason R0378 was built.** A release working from
the brief's figures alone would have declared 1,022 closed and shipped
73 divergences it never saw.

## 6. Result

| | before | after |
|---|---|---|
| SSW defined bits differ | 1,022 | **0** |
| SSW defined bits agree | 46,367 (97.8%) | **47,389 (100.0%)** |

**Two of the three architecturally defined frame fields now agree in
every comparable frame across the whole corpus** — the special status
word's defined bits and the access address, both 47,389 of 47,389.

Frames agreeing on **all three** defined fields: **46,342 of 47,389,
97.8%**, up from the campaign's opening 41,491.

The remaining 1,047 are the status register — R0381's question, which
does not yield a statable rule and stays open.

## 7. Consequence for historical software: none

**The Amiga does not decode FC2–FC0.** This is corrected because the
special status word is architectural state this model claims to produce,
not because anything depends on it. The release document says so rather
than implying an impact it does not have.

## 8. Verification

- `verify`: **25,446 PASS, zero FAIL.** Release configuration clean.
- MCL68: `ALL_DONE` at 1,611,724 — the ratchet ran and held.
- Before/after measured with R0378's instrument over all 127 families.
- Untouched: the instruction register, the program counter, the eleven
  undefined SSW bits.
