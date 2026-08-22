# Technical Specification — Accuracy Classification
Release: R0283_CPU_Move_Usp

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0283 reproduces `MOVE An,USP`'s
and `MOVE USP,An`'s correct documented *effect*, including correct
privilege gating and correct `usp`-vs-A7-alias register resolution.

## Sec 20.2 — the smallest slice of a larger, deliberately-split family

Gate 0 research confirmed the real MC68000's `MOVE to/from SR/CCR/USP`
family comprises five distinct forms, only two of which (`MOVE An,USP`
/`MOVE USP,An`) require zero effective-address decoding. This Release
implements exactly those two, deliberately deferring the other three
(`MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR`) to their own future
Releases — direct precedent for this kind of split already exists in
this codebase's own history: R0268 and R0282 split the CCR-immediate
and SR-immediate forms into separate Releases despite differing by
exactly one encoding bit and sharing near-identical handler bodies.
The same "one mnemonic-shape per Release" discipline applies here,
even more strongly, since the remaining three forms differ from this
Release's own pair not just in encoding but in fundamental mechanism
(general `<ea>` decoding vs. pure register-to-register).

## Why `usp` is referenced directly rather than through the A7 alias — a category distinction, not a style choice

`am_cpu_get_a7`/`am_cpu_set_a7` answer "what is A7 CURRENTLY aliased
to." `MOVE An,USP`/`MOVE USP,An` ask a different question: "what is
the value of the register EXPLICITLY NAMED usp, regardless of what A7
currently means." Conflating these would be a real correctness bug,
not a style preference — using the alias helpers here would silently
break the instruction's own defined behavior whenever executed in a
context where usp and the alias happen to diverge (which, by
definition, is exactly the interesting case these instructions exist
to handle). This distinction is documented explicitly in both the
header doc comment and `specs/move_usp_semantics.md`.

## Why `reg==7` needed no new logic, confirmed not assumed

A naive read of "usp is special, needs direct access" might lead to
assuming the An-side register resolution also needs special-casing
for `reg==7`. Gate 0 research confirmed this is NOT the case: because
the privilege check has already succeeded by the time either handler
runs, Supervisor is guaranteed set, so the EXISTING `read_address_
register`/`write_address_register`'s own `reg==7` resolution already
produces exactly the correct real-hardware result (`ssp`) without any
modification. This was verified by direct reasoning about the
call-site's own guaranteed precondition, not assumed — and confirmed
by a dedicated test per direction
(`test_move_{an_usp,usp_an}_a7_resolves_to_ssp`).

## New test file, not an extension — a deliberate style choice

`tests/machine/test_cpu_move_usp.c` is a new file rather than an
extension of `test_cpu_move.c` (the general MOVE.B/W/L family's own
test file). This mirrors RTE/TRAP's own precedent of using a new file
for a privileged, structurally-distinct mnemonic shape rather than
diluting an existing large test file with a fundamentally different
kind of test (privilege-violation assertions, no addressing-mode
matrix at all).

## What remains deferred, stated honestly

- **`MOVE <ea>,CCR`, `MOVE SR,<ea>`, `MOVE <ea>,SR`.** Each its own
  future Release; see the Release Document's own Section 15 for the
  recommended order and the specific open question (CLR's own
  discarded-read bus quirk) flagged for `MOVE SR,<ea>`'s own future
  Gate 0.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds two internal decode extensions. Re-verified
via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
