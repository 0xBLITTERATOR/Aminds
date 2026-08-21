# R0254 — Release-Specific Documentation

R0254 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: 24 more rows. Every handler body reuses two already-proven
mechanisms combined at R0253 (Bit Manipulation's own register-bit-
number source and Memory read-modify-write) plus ADDQ.B's own
already-proven addressing-mode computations (R0230-R0240) - no new
mechanism of its own.

## Why this Release batches all six remaining submodes at once, unlike R0253's own single-submode scope

R0253 deliberately opened Bit Manipulation's own Memory `<ea>`
destination form with ONLY Address Register Indirect, mirroring
ADDQ's/SUBQ's own R0230 precedent of starting a new Memory `<ea>`
family with its own simplest submode. That Release's own Gate 4 came
back clean (zero test-authoring bugs), confirming the combination of
Bit Manipulation's own register-bit-number mechanic with ADDQ's own
Memory read-modify-write idiom introduces no interaction effects
between the two mechanisms. With that confirmation in hand, this
Release batches the remaining six submodes together - directly
following the Optimization Protocol's own "batch aggressively once a
pattern is proven" guidance, and mirroring R0240's own aggressive
12-handler ADDQ/SUBQ batch (which itself came after ADDQ's/SUBQ's own
first several submodes had each proven clean in isolation).

## Why this Release's own test battery is intentionally lighter per submode than R0253's own

See `specs/accuracy_classification.md` for the full argument. In
short: R0253 needed to prove FIVE separate genuinely new facts (the
modulo-8 formula, BTST's own first-ever fallible operation, the
read-modify-write idiom's own correctness, Z's own pre-modification-
value convention surviving the move to Memory, and non-collision
dispatch correctness). NONE of those five facts vary by addressing
submode - they are properties of "Bit Manipulation via Memory," not
properties of "Bit Manipulation via THIS PARTICULAR submode." Once
proven once, re-proving them for each of six additional submodes
would inflate this Release's own test count without finding anything
a shared, submode-independent proof did not already cover. What DOES
vary by submode - the address computation itself and each submode's
own specific failure path - received its own dedicated, submode-
specific test, exactly as ADDQ's/SUBQ's own later `<ea>` submodes
(R0231 onward) also scoped their own per-submode validation lighter
than R0230's own first-submode treatment.

## Why the CMake echo strings avoided the shell-metacharacter issue proactively this time

R0253's own Gate 4 hit a shell syntax error from literal parentheses
in its own echo strings - the same class of bug R0241 had already
diagnosed for angle brackets. This Release's own echo-string wording
("all Memory ea forms") was chosen to avoid BOTH angle brackets and
parentheses from the start, rather than writing the more natural-
sounding `<ea>` or `(An)` phrasing and discovering the issue reactively
a second time. Recognizing a recurring project-specific pitfall and
designing it out proactively, rather than only fixing it after each
individual recurrence, is the discipline this note records for future
Releases still to come that will also touch this same `verify` target.

See `specs/bit_manipulation_memory_ea_semantics.md` for the full
instruction-semantics treatment.
