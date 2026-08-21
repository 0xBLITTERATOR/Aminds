# R0267 — Release-Specific Documentation

R0267 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, filling out CMPI's own addressing
surface with an opmode value already established by CMPI's own Dn
forms.

## Why "every piece is already proven" was not treated as "the combination is already proven"

Three previously-proven mechanisms fed into this Release: the seven
addressing computations, the immediate-fetch idiom, and CMPI's own
flag formula. It would have been reasonable, on the strength of that,
to assume the Release was low-risk boilerplate — recombine three known
pieces and move on. What that framing misses is that NONE of the three
prior mechanisms ever had to answer the question this Release's own
combination raises for the first time: when an instruction carries
both an immediate operand and an addressing-mode extension word, which
comes first in the instruction stream? CMPI's own Dn form never needed
an ea extension word; every existing memory-form handler never needed
an immediate. The order was derivable from the Motorola opcode format
directly, and was derived that way — not inferred from "well, the
other pieces worked fine" reasoning, which would have said nothing
about ordering at all.

## Why the ordering claim got a test that could actually fail

A comment stating the correct order is cheap to write and easy to get
subtly wrong without anyone noticing, since a WRONG order that still
happens to read valid-looking bytes will not crash — it will just
silently compute a plausible but incorrect effective address and
immediate value. `test_cmpi_l_di_extension_word_ordering` was built
specifically so the two possible orderings diverge observably: one
produces `Z=1`, the other `Z=0`. A test using arbitrary operand values
where both orderings happened to agree would have been worse than no
test at all, since it would look like proof while proving nothing.

## Why the generator bug matters as a process note, not just a fixed bug

The interleaving bug (immediate-fetch code accidentally inserted
inside another statement's own `if` block) was caught by reading the
generated source before compiling, not by a failing test — the broken
code would likely not even have compiled cleanly in its original form,
and if it had, the resulting logic would have been wrong in a way a
narrow test might not have caught depending on which forms were
checked first. The lesson carried forward: when a code generator is
used to produce many near-identical handlers from a template, reading
a representative SAMPLE of the generated output directly — not just
trusting the generator's own "20 handlers produced" success message —
is a necessary step before wiring anything into the dispatch table,
the same discipline this Release applied to every other claim in its
own scope.

See `specs/cmpi_address_semantics.md` for the full instruction-
semantics treatment.
