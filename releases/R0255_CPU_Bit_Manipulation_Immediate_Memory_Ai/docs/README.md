# R0255 — Release-Specific Documentation

R0255 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Each handler body combines two already-
proven mechanisms - R0244's own immediate-bit-number extension word
and R0253's own Memory AI destination access - for the first time on
the same instruction.

## Why this Release is scoped to only AI, unlike R0254's own full six-submode batch

R0254 batched all six remaining Memory `<ea>` submodes for the
REGISTER-bit-number form in one Release, because that form's own
addressing computations were already fully proven by ADDQ.B's own
R0230-R0240 handlers, and R0253 had already proven the "Bit
Manipulation plus Memory" combination introduces no interaction
effects. The IMMEDIATE-bit-number form is different: it introduces its
own genuinely new fact (a bit-number extension word that must be read
BEFORE any addressing-mode extension word), and the AI submode - the
only submode with NO addressing-mode extension word of its own -
cannot exercise that ordering at all. Batching DI/IX/AW/AL alongside
AI in this Release would mean shipping the ordering-dependent
submodes' own correctness on the strength of AI's own tests, which
prove nothing about ordering. Scoping to AI alone here, then verifying
the ordering explicitly once DI/IX/AW/AL are implemented, keeps each
Release's own claims honest about what its own tests actually cover.

## Why the two failure-path tests needed careful engineering to isolate each failure point

A naive single test using an invalid address register everywhere might
have accidentally exercised the destination-read failure while never
independently confirming the extension-word read's OWN failure path
works. The two tests in this Release are deliberately constructed so
that each one holds ONE of the two inputs (the opcode's own placement
relative to the memory boundary; the address register's own validity)
fixed at a "good" value while making the OTHER one "bad" - this is the
only way to attribute an observed failure to a SPECIFIC one of the two
reads, rather than merely confirming "something can fail somewhere."

## Why the two-extension-word ordering claim is stated conservatively, not overclaimed

It would have been tempting to write in this Release's own
documentation that "the extension-word ordering has been verified,"
since the handler's own source code DOES read the bit-number word
before computing the address (matching Musashi's own structure).
But this Release's own AI-only scope means no TEST actually exercises
a scenario where getting that order backward would produce an
observably different result - AI never reads a second extension word,
so an implementation that (incorrectly) read the address extension
word first would behave IDENTICALLY to the correct implementation for
every test in this Release. The documentation is deliberately honest
about this gap rather than claiming coverage the test suite does not
actually provide - the ordering will be genuinely tested only once a
submode with its own extension word is implemented.

See `specs/bit_manipulation_immediate_memory_ai_semantics.md` for the
full instruction-semantics treatment.
