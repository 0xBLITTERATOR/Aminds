# R0494 — Gate 2 blind review of the determinism and synchronisation proof

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied; every repair grepped for in
the analysis, the release document and the state file before the next
attempt (DTP-9). The brief tells the reviewer R0454 is FROZEN and MERGED
and asks it to CONSTRUCT counterexamples against the invariants.

## Attempt 1 — verdict FAIL (on revision 1; 6 blocking, 10 conditions, 8 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | I1 put "the run's own earlier D writes" in the snapshot taken at BLTSIZE — they do not exist yet; item 7 (self-overlap) is a worker obligation: line mode fetches C through `blt_pt[2]` and writes D through `blt_pt[3]`, the same word every pixel | `am_chipset.c:7211–7212`, `:7025`; R0490 `:690–694` | I1 restated: the worker resolves self-overlap against its own output in run order |
| B-2 | I2 stated over chip-RAM words; `blt_zero` clears at the LATCH (`:6925`), two or three slots before the write — a DMACONR read in that window sees 0 on the serial model; the restart state (`blt_b_hold`, `blt_fill_carry`, the pointers) uncovered | `am_chipset.c:6925`, `:7280–7281`; R0490 item 5 | I2 restated as "materialise the run" with item 5's state enumeration |
| B-3 | "40–200 ns each way" — R0487 gives tens to a hundred each way, 40–200 a round trip | R0487 `:281–283` | corrected |
| B-4 | "48.0 a frame" attached to the two-transitions case; R0490's figures are 67,067 BLTSIZE steps, 48.0 reads in any-flag-changed steps, 39 reads in both-flags steps | R0490 `:600–614` | the three figures placed |
| B-5 | "latching one slot before its D write" — two or three under the padded cycles; source-less blits latch nothing | `am_chipset.c:7193`, `:7249–7250`, `:7280–7281`; R0490 item 5 | corrected |
| B-6 | "fourteen §13 cases" — §13 has sixteen; the cost rows misnamed | the brief | sixteen in fourteen rows; the four cost rows named as §3.3 names them |

### Conditions, all applied

C-1 the R0493 paraphrase de-quoted; item 2's three halves. C-2 `:242`
labelled a mean-derived bound; the ≈ 41-clock poll spacing beside it.
C-3 one enumeration over all eight items in §0, §4 and the state row;
item 6 quantified. C-4 the sound clause added. C-5 the clean's move
recorded as an amendment to ADR-0052 A1.1 for I, not a property. C-6 the
reference-semantics substitution made conditional where the chain is
made. C-7 worst-case branch paths moved to the cost cases with R0493's
bound. C-8 the busy-guest points converted by R0491's reciprocal. C-9
the copy-vs-stores comparative dropped. C-10 Sec. 10 dispositioned in §4;
`am_fb_rpi4.c:566` cited; the lists mirrored.

### Minor, all applied

M-1 IDLE slots. M-2 F-D1 for ≥ 36,756. M-3 item 3 flushes at every read
until BZERO 0. M-4 an exception's stack writes are item 2 events. M-5
256 of 312 lines. M-6 `:861–867`. M-7 §3.3, "EARLIER". M-8 F-D7's
assignment to H declined explicitly in §4.

Revision 2 committed for attempt 2.
