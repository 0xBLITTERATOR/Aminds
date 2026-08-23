# R0344 — Release-Specific Documentation

R0344 attaches Table 8-8 (Bit Manipulation). It is the first batch
since R0326 to publish `MAXIMUM`, and the first ever to mix `MAXIMUM`
and `EXACT` inside a single Release.

## One asterisk, and why it had to be read per-cell

Table 8-8 carries a single footnote — "* Indicates maximum value; data
addressing mode only" — and it would have been easy to apply it at the
granularity of the *table* or of the *size*. Both readings are wrong,
in opposite and equally damaging directions.

The asterisks sit on exactly six cells: the Long **register** forms of
BCHG, BCLR and BSET, dynamic and static. BTST's Long forms sit
structurally right beside them in the same column of the same table and
carry **no** star. Treating the whole table as starred would have
under-claimed accuracy on 62 rows. Treating BTST as starred — the
easier slip, since it is the same column and the same size — would have
baked a permanent, invisible accuracy regression into the published
data for an instruction whose timing is genuinely exact.

The physical reason is legible in the mnemonics once you look for it.
BCHG, BCLR and BSET write their destination, and on real hardware the
cost depends on the bit's prior value; BTST only reads, so it has
nothing to vary. The table is not being arbitrary — it is recording a
hardware fact, and the six-versus-two split is that fact's shape.

## Why this needed no architectural decision

It would have been reasonable to treat "first mixed-kind batch" as a
question for Gate 2. It is not one. ADR-0014 Decision 5 defines Class
**M** and lists its members by name, Table 8-8 included: "DIVS/DIVU;
**the starred Table 8-8 long forms**; MULS/MULU unless their batch
adopts the documented exact formula." The classification was settled at
ADR-0014's own Gate 2, and `timing_publish_cell` has taken the kind as
a parameter since R0326 — so a batch publishing two kinds needs no new
mechanism whatsoever. This Release applies a decision; it does not make
one. That is the second Release running (after R0343) where reading the
architecture record settled a question that looked novel from the
outside.

## What the tests are actually defending

The exposure suite asserts the `kind` by name, not just the numbers:

```
[PASS] bchg dn_dn publishes MAXIMUM 8(1/0)
[PASS] btst dn_dn publishes EXACT 6(1/0)
```

A numbers-only assertion would pass with every row published as
`EXACT`, and would pass again with BTST wrongly published as
`MAXIMUM`. The whole value of the classification is that a consumer can
tell a measured figure from a worst-case bound; a test that cannot
detect the difference is not testing the thing that matters. This is
the same reasoning that made R0343 assert the ROXL/ROXR periods rather
than describe them.

## A quiet confirmation worth noting

R0343 predicted that no placeholder swap would be due here, because the
current placeholder (`CMPM.W (An)+,(An)+`) belongs to Table 8-11. That
held — `test_cpu_timing_exposure.c` came out of Gate 4 at zero diff.
The forward reservation made at R0341 and re-pointed at R0343 is doing
its job: for two Releases running, the placeholder question has been
answered before the batch opened rather than discovered by a failure.
