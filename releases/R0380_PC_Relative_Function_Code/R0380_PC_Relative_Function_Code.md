# R0380 — PC-Relative Function Codes: a Finding, Not a Change

**Status:** FROZEN — **Date:** 2026-08-25
**CPU behaviour changed:** **none.** `git diff` on `src/` and
`include/` is empty.

## 1. Why this release changes nothing

The campaign brief §4.2 gives Gate 0 one obligation and one instruction:

> *"Gate 0 must establish: the MC68000's function-code encoding and
> which space a PC-relative operand fetch asserts, from the Authorized
> source. This is an architectural fact and should be findable; **if it
> is not stated plainly, that itself is the finding and the change
> waits.**"*

**Half of it is findable. The half that decides the change is not.**

## 2. What the manual does establish

The function-code encoding, stated **twice** and identically —
Table 3-3 (Function Code Outputs) and Table 6-1 (Reference
Classification):

| FC2 FC1 FC0 | Address Space |
|---|---|
| 0 0 1 | User **Data** (1) |
| 0 1 0 | User **Program** (2) |
| 1 0 1 | Supervisor **Data** (5) |
| 1 1 0 | Supervisor **Program** (6) |

So the brief's reading of the divergence is right: 1↔2 and 5↔6 are
exactly data↔program.

## 3. What the manual does not establish

**Which space a PC-relative operand fetch asserts.** Searched
exhaustively: in the entire User's Manual only **two** sentences relate
program space to data space, and both are about exception vectors —
*"All exception vectors reside in the supervisor data space, except for
the reset vector, which is in the supervisor program space"*, and the
`SP`/`SD` legend of the vector table.

Nothing states what a `(d16,PC)` or `(d8,PC,Xn)` operand read asserts.

## 4. The measurement, which is clean

Taken with R0378's instrument over all 127 families, after R0379.

The remaining SSW defined-bit divergences are **1,022**, and they take
exactly **two** values:

| ours | corpus | cases |
|---|---|---|
| `0x15` — R/W read, FC 5 (supervisor **data**) | `0x16` — FC 6 (supervisor **program**) | 535 |
| `0x11` — R/W read, FC 1 (user **data**) | `0x12` — FC 2 (user **program**) | 487 |

The R/W and I/N bits **agree** in every one. Only the function code
differs.

Decoding the opcode of every diverging case:

| addressing mode | cases |
|---|---|
| `(d8,PC,Xn)` | 522 (51.1%) |
| `(d16,PC)` | 500 (48.9%) |
| **anything else** | **0** |

**All and only the two PC-relative modes.** The brief's signature is
confirmed exactly.

## 5. A correction to R0379's own note

R0379 recorded that if R0380 closed the brief's stated 986, a 36-case
residue would remain, and told R0380 to expect one.

**There is no residue.** The count is 1,022, not 986 — the brief's
figure was low by the same ~2% R0378 already recorded across its whole
table. With R0379's 978, the two causes account for all 2,000 original
divergences exactly. The brief's *"two causes, no residue"* is right;
R0379's note was reasoning from the brief's number instead of from a
measurement, and is corrected here.

## 6. Also confirmed: there is no internal inconsistency to decide on

R0379 was decidable without an explicit statement because the model
contradicted **itself** — a published cell claiming a read the handler
never performed. This one is not.

`data_access_function_code` returns 1 or 5 for every data access, and
the instruction-fetch path explicitly uses 2 or 6 with `I/N = 1`. The
model already distinguishes program from data for instruction fetches,
and treats PC-relative operands as data **consistently**. There is
nothing internally wrong to repair; there is only a question the manual
does not answer.

## 7. The decision, and the case for the other one

**Recorded and not taken**, per §4.2. The code is unchanged.

Francesco should know that his own **standing instruction** points the
other way, and I would rather say so than let the brief's letter quietly
overrule its spirit:

> *"Chiudi i difetti che l'evidenza nomina. Non inseguire quello che il
> manuale dichiara inaffidabile."*

The manual does **not** declare the function code unreliable. It defines
it, twice. What it declares unpredictable is the stacked program counter
— a different field, already out of scope on those exact grounds
(R0378's Gate 0). So the standing instruction's second clause does not
protect this field from being closed.

And this project already has a precedent for **manual-silent** behaviour
that is distinct from manual-*contradicting* behaviour:

- **R0368's H-1**: the manual contradicted the corpus, so the manual won
  and the divergence was disclosed. Not this case — the manual says
  nothing.
- **R0370**: the manual was silent on BCD's undefined domain, the corpus
  was unanimous, and the corpus's behaviour was adopted as a **disclosed
  convention with a falsifying trigger**. That is this case exactly.

The evidence here is as clean as evidence gets: 1,022 of 1,022, two
values, two addressing modes, no residue, R/W and I/N agreeing
throughout. And the risk is nil — **the Amiga does not decode FC2–FC0**,
so nothing in historical software behaviour depends on it either way.

**If Francesco says so, this becomes a one-line change and a disclosed
convention.** It waits because §4.2 says it waits, not because the case
is weak.

## 8. Verification

- `git diff` on `src/` and `include/`: **empty**.
- `verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.
- Every figure regenerated by `tools/frame_sweep.sh`.
