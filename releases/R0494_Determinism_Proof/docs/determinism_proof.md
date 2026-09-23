# The determinism and synchronisation proof — the two supported candidates against the adversarial cases

**DTP Research Release H (R0494), revision 11 — 2026-09-24 — FROZEN** (revision 1
failed its blind review on 6 blocking findings, revision 2 on 7, revision
3 on 4, revision 4 on 2, revision 5 on 4, revision 6 on 3 — §0's BZERO
clause unscoped, the flip's poster, the citation list's unmade repair —
revision 7 on 1 — a `blt_step_kind` clause that contradicted the line it
cited; revision 8 on 2 — two header citations re-pointed at HEAD's lines
while the document is pinned to `4b296ab5`; revision 9 on 1 — the
pinned-tree paragraph mapped one file's shift and mapped it wrong;
revision 5's own: `blt_zero` missing from the
carried state; USEx/LINE read live too, only the slot sequence waits; the
worker's record a subset of I2's state; the last word's one-slot flush — the continuation rule's closing clause wrong
(only the USEx/LINE bits wait for the rebuild; the minterm, shifts, masks,
width and modulos are read live at the cycle's last slot); I2's BZERO
clause false for line mode and source-less blits, which clear it in the
write's own slot — the carried-state list short by the line-dot flag, SIGN (mutated
by the run itself) and the in-flight sequence; "the carried state stands"
at a restart when `blt_start` zeroes most of it; a citation to the wrong
item; the presentation clauses counted two where there are three — a
mid-run re-snapshot must carry the run's per-word state, not only the
BLTSIZE inputs; a non-BLTSIZE register write while busy is a
continuation, not a restart; a reset zeroes the pointers; the D-range
read's criterion is "inside a pending run", not "inside a frame"; the
192 words are a mean, not a bound; §13's sort stated three ways; line
mode's self-overlap is most pixels, not every one — `docs/gate2_blind_review.md`:
the snapshot invariant dropped item 7 — line mode's C fetch reads the
run's own D write through the same pointer; the prefix invariant was
stated over chip-RAM words when BZERO clears at the LATCH, slots before
the write; a hand-off estimate doubled; a measurement attached to the
wrong phenomenon; the pipeline's shape overstated; §13's count wrong).** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes: **[M]** measured (run and environment
named), **[D]** derived at the line cited, **[I]** inferred, **[E]**
estimated, **[H]** hypothesis; **[C]** a constant read from the code. No
`src/` change, no instrument of its own, no board step. This release
argues; it does not measure. Where the brief's §12 asks for a proof, what
follows is a proof ABOUT THE MODEL from the properties A–G established
(R0486 P1–P4, R0490's flush sets, R0491 §4.3's shape — and, for the Sec. 10 point R0491 left open, §4's
disposition), with every step
that would need a measurement named as such and the instrument that would
make it described — not built (§5 of the track state: no `src/` under the
track; the item-2 instrument named in §3.4 is `tools/research/` work,
Release I's to schedule or decline; the other test named, R0484's
per-step hash, is a design release's Gate 4).

Reads: R0493 (§2.1, §2.4, §4 — the two candidates and their conditions;
the counterexamples handed here), R0492 (§2.2–2.4, §3), R0491 (§3.3, §3.8,
§4.2–4.4; the execution document Sec. 6, 6.1, 10, 13 as it read them),
R0490 (§3.5 — the eight-item flush set `:574–695` in full; F-D2 `:922–935`;
F-D3 `:937–946`; F-D4 `:948–956`; F-D7 `:965–989`; `:503–508`, `:556–560`,
`:585`, `:610`), R0487 (§5.3 `:274–283`), R0486 (P1–P4 `:96–120`, S1–S4),
ADR-0036 D2 (the fresh pipeline at restart), ADR-0037 C3 (`0037:491–498`),
ADR-0048 (`:22–33`), ADR-0052 D1/D2/A1.1 (`0052:371–380`), ADR-0058 A2
(the flip per field pair under LACE), `src/machine/am_chipset.c` at the
lines R0490 cites (`:2377`, `:842–868`, `:877`, `:6690–6732`, `:6720–6728`, `:6775–6796`,
`:6786`, `:6802`, `:6848–6858`, `:6870–6877`, `:6925`, `:6934–6938`,
`:6946–6956`, `:7025`, `:7072–7084`, `:7103–7106`, `:7193`, `:7210–7234`,
`:7249–7254`, `:7280–7281`, `:7339–7349`, `:861–867`, `:865–883`), `src/machine/am_machine.c:163`, `:504`,
`src/machine/am_memory.c:886–903`, `src/hal/rpi4/am_fb_rpi4.c:566` (`fb_on_line`) and the flip
(ADR-0052 A1.1's site), `boot.S:24–32`; the brief §12, §13, §17 H. A citation pass
was made before review (DTP-3, DTP-6, DTP-9).

## 0. The result in one paragraph

**Both candidates survive the adversarial pass on determinism; neither
survives it on cost without a measurement this track cannot make — and
the two measurements are named.** For the blitter's cross-core form the
reference semantics is the serial model's run under R0490's eight flush
items, and the D form under compute-or-adopt is exactly equivalent to it
BY CONSTRUCTION provided three invariants hold: (I1) the worker's inputs are the frozen
snapshot — the registers and the source words at their slots from R0490
`:704–708`'s input set, the slot count per word from `:556–557` — and the worker resolves the run's
SELF-overlap (item 7: a later A/B/C fetch of a word its own earlier D
step wrote — a shallow horizontal-major line's consecutive pixels
wherever no vertical step and no word crossing intervenes: C is fetched
through `blt_pt[2]` and the dot written through `blt_pt[3]` into the same
word when BLTCPT = BLTDPT (the ordinary line blit; `:7097–7098` makes
the other case C-BL21's trigger), `am_chipset.c:7211–7212`, `:7025`, until a word crossing
(`:7068–7086`) or a vertical minor step by BLTCMOD (`:7100–7106`, taken
whenever SIGN is clear) moves both pointers; a vertical-major line steps
by BLTCMOD every pixel and self-overlaps only when BLTCMOD = 0) against its own output in run
order, as a same-core run does by executing in order; (I2) at every flush
clock Core 0 MATERIALISES the run to that clock exactly as the same-core
deferred run would — the D words landed, `blt_zero` as the latch left it
(it clears at the word's datapath instant, whether or not USED,
`am_chipset.c:6920–6925` — the cycle's last slot in a sourced area blit,
`index(D) + 1` slots before the word's write, one slot for the run's last
word; the D slot itself, the same slot as the write, in a source-less
area blit whose datapath runs there, `:7249–7254`; and the pixel's own
D slot in line mode), the pointers, `blt_b_hold`, `blt_fill_carry`
and the whole carried per-word state I1 enumerates as the last step left
them, the one latched-but-unwritten word suppressed at a restart or
reset — adopting the worker's per-slot results if delivered to that
clock, computing them itself if not, and never a slot beyond it; (I3) the
worker never writes machine state. Under I1–I3 every one of
the brief's §12 concerns reduces to the serial model's own behaviour at a
flush clock, which R0490 argued exact under items 1–8 — an argument
about the model, untested under every blit shape (R0490 §5 `:1007–1009`),
so the chain is CONDITIONAL on it — and the brief's sixteen §13 cases, in
fourteen rows, either fall into a flush item (nine rows), are excluded by
I3 (one), or are cost cases (four rows: insufficient slack with
cross-core communication overhead; worst-case branch paths; HAL-induced
synchronisation; cache/coherency with false sharing) — none breaks
equivalence, the cost rows bound the gain. The
**synchronisation requirement** is therefore: one hand-off at BLTSIZE,
one join (adopt or compute) at each flush clock, no lock, no wait (Sec.
6.1), the frozen snapshot immutable until the next flush that moves an input,
re-snapshotted there — and its
quantity on the heavy phase, over all eight items (§4's table): ≈ 99
hand-offs a frame plus re-snapshots at items 2 (rate unmeasured) and 5 (0.00 measured
inside busy-at-both-ends steps; the two-steps-a-blit blind spot stands) —
item 6 (the gate closing) needs NO re-snapshot, since a paused slot stream
moves no input (`:7339–7349`: "re-opening it resumes where the blit
stopped") and the obtained-slot sequence matters only to WHEN; joins
≤ 195 (item 3) + 99 (item 4) + item 1's D-range reads (on heavy none falls inside a
pending run — the blt → bpl minimum of 36,756 clocks, R0490 `:243`, is
≈ 96 mean blits of ≈ 382 clocks (R0493 §2.1) later, though 54 a frame
fall inside a FRAME — for the printed blt → bpl row; rows under 0.05
events a frame are omitted, `:237–238`; on KS boot 14 in 1,000 frames land within a line of the write,
`:246`, plus 2.8 a frame within ten lines and 49 within a frame, whose
placement against a pending run is unresolved) + items 2/5/6/8 as above, at a
per-join cost this repository
has never measured (F-D7 [H]; R0487 5.3's [E] 40–200 ns). For the
presentation worker the reference semantics is ADR-0037 C3's line and
ADR-0052 A1.1's flip: determinism of the MACHINE is untouched by
construction (nothing in the machine reads what the worker produces —
R0491 §3.3, §3.8), and the proof reduces to three platform properties — the
line copied inside its 64 µs lifetime, the flip presenting only a fully
cleaned half, the sample ring kept inside its slack — all three the
shipped conventions' obligations, met today on one core and to be met by
a queue, a per-half clean and a cross-core ring on two.
What H cannot do is bound the two candidates' losses: the blitter's
late-worker fraction (the wake-up from `wfe` against ≈ 1.7 µs at the
mean grant cadence — no floor in the record) and the presentation
worker's frame-drop rate (a field missed under ADR-0048's cost shape) —
both need a released second core, i.e. the SMP Bring-Up release; the
one measurement H can specify without it is the write-into-pending-range
rate (an instrument on the host, `tools/research/`), and it is specified
in §3.4.

## 1. Reference semantics (brief §12: "define the serial model as the reference")

**For the blitter.** The serial model executes the blitter's per-slot work
at the slot the arbitration grants (R0485 §3 stage l; R0490 §3.5): at each
obtained slot one of {A fetch, B fetch, C fetch, D write, IDLE} happens in
the sequence `blt_build_sequence` builds from the live registers (`:6690–6732`,
R0490 `:465–466`), the area pipeline latching the computed word — and clearing
`blt_zero` if it is non-zero, `:6920–6925`, whether or not USED (node0126) — at the cycle's last slot
(`:6934–6938`, `:7280–7281`) with the chip-RAM write in a LATER D slot
(`:7252–7254`: `index(D) + 1` slots later for every word but the last, the latch being
at the cycle's last slot — 2 for A+D, B+D and C+D, 3 for A+B+D, A+C+D and
B+C+D, 4 for A+B+C+D, `:6720–6728`; R0490's padded no-A cycles are the
2–3 cases — and 1 slot for the LAST word, whose pending write goes out in
a one-slot `[D]` flush immediately after its cycle, `:7289–7294`,
`:7268–7273`), the pointers advancing with the latch
(`:6946–6956`); a source-less area blit with USED computes its word inside
the D slot that writes it and ends the step with nothing latched (with USE
code 0 there is no D slot and the datapath runs at the cycle's last slot,
`:7185–7193`)
(`datapath_at_d`, `:7193`, `:7249–7250`; R0490 `:643–646`); line mode writes each dot through `blt_pt[3]` (`:7025`) and
fetches C through `blt_pt[2]` (`:7211–7212`) — the same word in the
ordinary line blit. Every observer of the blitter sees, at its
own clock, exactly the words the slots up to that clock have written and
the flags (BBUSY, BZERO) as the slots up to that clock have left them.
`blt_step_kind` — the per-clock observability scalar `blt_step` sets
(`:7208`, downgraded to IDLE for a SING-suppressed dot `:7218–7221` and for
a D slot that finds nothing pending — word 0 of any SOURCED blit,
`:7196–7207`, `:7256`; a source-less blit computes in its D slot and always
writes, `:7249–7254`) — is OUTSIDE the observation set:
no machine participant reads it (the arbiter reads `blt_claimed`), it
exists for the bus trace and the tests, and under the D form it describes
the slot stream, which stays Core 0's, so it is the same value per clock
whichever core computes the word.
R0490 §3.5 showed that a SAME-CORE deferred run — the per-slot work
computed later, at the first of eight flush events, from a history of
the obtained slots — is exact under those eight items (its argument
`:574–695`; F-D4 for the end instant). **That same-core deferred run is
H's reference semantics for the cross-core form**, and the substitution
is CONDITIONAL: the D form is exact against the serial model if (a) it
materialises the same state at the same flush clocks as the same-core
deferred run would, and (b) the same-core deferred run is exact against
the serial model — (b) being R0490's [D] argument, which R0490 §5 itself
leaves untested "under every blit shape" (`:1007–1009`; the test is
R0484's per-step hash, a design release's Gate 4). H proves (a); (b) is
inherited.

**For the presentation worker.** The reference semantics is the shipped
one-core image's: the Display Representation line published at `hpos ==
0` (ADR-0037 D5), copied into the framebuffer by `fb_on_line` within the
line's lifetime (C3: 64 µs), the flip at the field presenting a half
cleaned before the post (ADR-0052 A1.1), the flip once per field pair
under LACE (ADR-0058 A2), the audio sample tapped at every 64th clock
into the ring (ADR-0046 D2) and drained into the DMA chain's segments
(B4/B8). The machine's history does not depend on any of it: no machine
participant reads the framebuffer, the ring or the queue (R0491 §3.3,
§3.8; R0492 §2.4). The proof obligation for the worker is therefore not
"the machine behaves identically" — it does, trivially, because the
worker reads copies and writes platform memory — but "the picture and
the sound are the same bytes at the same presentations", which is a
platform property with three clauses (§2.2).

## 2. The proof, candidate by candidate

### 2.1 The blitter's cross-core form under compute-or-adopt

**The construction** (R0491 §4.3; R0493 §2.1). At BLTSIZE (or at the
flush that ends the previous segment of the same blit), Core 0 freezes
the run's inputs — the registers as they stand (R0490 item 5 guarantees
no FOREIGN write changes them during the run without a flush; the
pointers `blt_pt[0..3]` and the data registers `blt_adat`/`bdat`/`cdat`
the run mutates per word are carried state (I1/I2 below), and so are the
two the run mutates that a reader would not expect to be registers at
all — BLTCON1's SIGN bit in line mode, `:7116–7119`, and DMACONR's BZERO
in both modes, set by `blt_start` `:6789` and cleared, sticky, by the run
at `:6925`/`:7016`), the slot COUNT per word the
registers imply (`:556–557`) together with the in-flight SEQUENCE
(`blt_seq[]`, `blt_seq_len`, rebuilt only at `blt_start` `:6795` and at a
word's or pixel's end `:7299`, `:7227` — the current word finishes on the
sequence it started with), the A/B/C source words at the
addresses the pointers will visit AS THEY STAND — and hands the snapshot
to the worker. The worker computes, in run order, the per-slot results
for the whole remaining run into private memory — per step, the SAME
state I1 and I2 enumerate: each D word, `blt_zero`, the pointers,
`blt_a_old`/`blt_b_old`/`blt_b_hold`/`blt_a_hold`, `blt_adat`/`blt_bdat`/
`blt_cdat`, `blt_fill_carry`, `blt_word`/`blt_row`, the sequence and its
position, the pending-D triple, `blt_line_dot_done` and SIGN (a record
short of any of these would leave Core 0's materialisation and the next
re-snapshot without it — a USEA blit with ASH ≠ 0 adopted at word k
without `blt_a_old` shifts every later word wrongly) — resolving the run's own overlap
(item 7) by reading its own earlier D results where a later A/B/C fetch
addresses a word the run has already written, exactly as the in-order
same-core run would (line mode's C fetch of pixel n+1 reads pixel n's
dot through two pointers holding the same address when BLTCPT = BLTDPT,
`:7211–7212`, `:7025`; a scrolling area
blit's source span overlapping its D span likewise). At each flush clock (items 1–8), Core 0 materialises the run to
that clock — the D words landed, `blt_zero`, the pointers, `blt_b_hold`
and `blt_fill_carry` set as the last step to that clock left them, the
latched-but-unwritten word suppressed where item 5 or 8 says so: if the
worker has delivered the per-slot results to that clock, Core 0 applies
them (ADOPT); if not, Core 0 computes them itself from the same frozen
snapshot (COMPUTE) and applies them. The worker never touches chip RAM, the register file or the
clock (I3). Between flushes nothing in the machine can observe the
difference between landed-now and landed-later, because R0490's eight
items ARE the set of observers (P2 applied to the blitter, R0490
`:574–695`).

**Three invariants, and why each holds.**

- **I1 — the snapshot plus the worker's in-order self-resolution is
  complete, and the snapshot is immutable.** Complete: R0490 `:704–708`
  lists the per-slot work's inputs as exactly {registers unchanged by item
  5, source words at their slots captured or flushed by item 2, the run's
  own earlier writes by item 7, the obtained-slot sequence}; the first two
  are in the snapshot; the third is NOT a snapshot input — it is produced
  by the run itself — and is met by the worker computing in run order and
  reading its own earlier results where a fetch addresses a word the run
  already wrote (item 7's rule for a cross-core run: "treating the run as
  one unit", `:672–676`); the fourth matters only to WHEN a result is
  needed, not WHAT it is, when no input moves (F-D4) — the per-slot
  results are a function of the registers, the source words and the run's
  own prior results alone. Immutable: any
  change to an input from OUTSIDE the run IS a flush item (5 for the
  registers, 2 for a source word, 8 for reset) — the one input the run
  changes itself, SIGN, is carried state — so by the time an input changes Core 0 has
  materialised the run to that clock and re-snapshots for the remainder
  — and a MID-RUN re-snapshot is not R0490 `:704–708`'s BLTSIZE list: at
  BLTSIZE `blt_start` initialises the run's carried state (`:6775–6796`),
  but mid-run that state is the materialisation's, and the re-snapshot
  must carry it: `blt_a_old` (re-derived every word whether or not USEA
  is set, `:6802`, `:6858`, read by the barrel shift `:6851–6857`),
  `blt_b_old`/`blt_b_hold` (`:6870–6873`), `blt_a_hold`, `blt_adat`
  (`:6838`)/`blt_bdat` (`:6868–6870`)/`blt_cdat` (`:6877`),
  `blt_fill_carry`, `blt_word`/`blt_row` (the masks and modulo select on
  them, `:6848–6849`, `:6951–6952`), `blt_seq[]`/`blt_seq_len`/
  `blt_seq_pos` (the in-flight sequence, rebuilt only at a word's or
  pixel's end, `:7299`, `:7227`), the pending-D triple `blt_d_hold`/
  `blt_d_addr`/`blt_d_pending`, `blt_zero` (set at `blt_start` `:6789`,
  cleared sticky by the run `:6925`/`:7016` — a 3-word blit whose word 0
  is non-zero, re-snapshotted at word 1 with words 1–2 zero, would end
  with BZERO 1 instead of 0 if the flag were not carried), and in line
  mode `blt_line_dot_done` (SING's
  one-dot-per-row flag, `:7023–7027`, cleared on a vertical step `:7107`
  — R0490 item 5's "line dot flag", `:624`) and BLTCON1's SIGN bit, which
  the run rewrites every pixel (`:7116–7119`) and which drives the minor
  step (`:7043–7053`) — the counterexample being any USEA blit with ASH ≠ 0
  re-snapshotted at word k, whose worker would otherwise restart word
  k+1 with `blt_a_old` at its BLTSIZE value and shift every later word
  wrongly; a SING line re-snapshotted mid-row, whose worker would draw a
  dot the serial model suppresses; any line re-snapshotted mid-run, whose
  worker would step from a SIGN frozen at BLTSIZE [D].
- **I2 — the state materialised at a flush clock is exactly the same-core
  deferred run's.** The state is R0490 item 5's enumeration (`:621–660`):
  the D words written by the slots to that clock; `blt_zero`, which in a SOURCED AREA blit clears
  at the LATCH of the first non-zero word (`:6925`), `index(D) + 1` slots —
  two to four, or one for the run's last word (`:7289–7294`) — before that
  word's write (`:6720–6728`), and in line mode
  (`:7016`, the write `:7025`) and a source-less area blit (`:7250`, the
  write `:7252–7254`) in the SAME slot as the write — so in a sourced area
  blit a DMACONR read between the latch and the write sees BZERO = 0 on
  the serial model, and the materialisation must reproduce the latch, not
  merely the landed words; `blt_pt[0..3]` as the last step left them (in area mode they advance
  with the latch, `:6946–6956`; in line mode inside `blt_line_pixel`,
  `:7068–7086`, `:7103–7106`, and `blt_pt[0]`'s own Bresenham advance
  `:7043–7053`, with no latch); the carried per-word state I1 enumerates
  (`blt_a_old`, `blt_b_old`, `blt_b_hold`, `blt_a_hold`, `blt_adat`/
  `blt_bdat`/`blt_cdat`, `blt_fill_carry`, `blt_word`/`blt_row`,
  `blt_seq[]`/`blt_seq_len`/`blt_seq_pos`, the pending-D triple,
  `blt_zero`, `blt_line_dot_done`, SIGN); and the one latched-but-unwritten word,
  whose write is suppressed at a BLTSIZE restart (item 5's restart case)
  or a reset (item 8). At the restart `blt_start` (`:6775–6796`) ZEROES
  `blt_word`, `blt_row`, `blt_a_old`, `blt_b_old`, `blt_d_pending`,
  `blt_line_dot_done` and the denial count (`:6790`), SETS BBUSY and BZERO
  (`:6788–6789`), in line mode re-derives `blt_a_hold` from BLTADAT
  (`:6791–6794`) and rebuilds the sequence (`blt_seq_pos` = 0, `:6731`
  area, `:6716` line) — R0490 `:623–626`'s list — while `blt_pt[0..3]`,
  `blt_b_hold`, `blt_fill_carry` (R0490 `:630–634`), `blt_a_hold` in area
  mode (`:6771`) and `blt_adat`/`blt_bdat`/`blt_cdat` STAND (`:6775–6796`
  touches none of them); at a reset nothing of the run survives
  but the D words already in chip RAM (the observable-intermediate-state
  row, item 8). ADOPT: the worker's
  per-slot results are a deterministic function of the snapshot and its
  own prior results (P1's premise, established for the blitter by R0490
  §3.5); Core 0's COMPUTE of the same slots from the same snapshot yields
  the same results — so adopt and compute are interchangeable slot for
  slot, and the choice is invisible to the machine [D]. The EXTENT — to
  the flush clock and not beyond — is the same-core deferred run's rule
  (items 1 and 2: "to the reader's/writer's clock and not beyond") [D].
- **I3 — the worker writes no machine state.** By construction: its output
  is a private buffer Core 0 reads. The execution document's Sec. 6
  ("They must not independently advance machine time", `:662`) and Sec.
  6.1 ("Core 0 never waits for a worker", `:713–720`) are both met — the
  worker advances nothing, and Core 0's fallback is COMPUTE, never a wait
  [D].

**The brief's §12 list, item by item, under I1–I3:**

| §12 concern | where it lands | verdict |
|---|---|---|
| event ordering | every observable event of the blitter (a D word visible, BZERO/BBUSY changing, BLIT raised) happens at a flush clock or at the slot stream's own clock (BBUSY, the end instant — item 4, F-D4); the ordering among them is the serial model's because Core 0 lands prefixes in flush-clock order | preserved [D] |
| register visibility | BBUSY and BZERO: BBUSY is the slot stream's (Core 0's, per clock); BZERO is materialised at every DMACONR read until one finds it 0 (item 3) — from the per-slot results to that read's clock, INCLUDING a latch not yet written (`:6925`) — the same value the serial model shows | preserved under I2's latch clause [D] |
| memory visibility | a D word is in chip RAM by the clock of any read of it (item 1: materialised to the reader's clock) and no earlier than the serial model would have written it MATTERS only to a reader — and every reader is item 1; under I2's "never a slot beyond" no word is ever landed early — the excluded case being a word landed ahead of its serial clock and then overwritten by a foreign write the serial model would have applied BEFORE the blitter's (item 2's destination half), which is exactly why the extent rule stops at the flush clock | preserved under items 1–2 [D] |
| bus ordering | the slot stream (claims, denials, BLTPRI) stays on Core 0 per clock (R0490 `:551–554`, Class A); no bus cycle moves | preserved [D] |
| interrupts | BLIT (INTREQ bit 6) is raised at the end instant, which is the slot stream's (F-D4) — Core 0's clock; item 4 lands the whole run before presenting it | preserved [D] |
| exceptions | none originate in the blitter; a CPU exception during a blit changes a blitter input only through a register write (item 5) or through its stack writes into chip RAM, which are item 2 events if they fall in a pending range | preserved under items 2, 5 [D] |
| DMA | the disk's, audio's, bitplane's and sprites' reads and writes of chip RAM are item 1 / item 2 events against the pending ranges — the address test is the flush trigger (F-D2's strided rectangle or bounding box) | preserved under the address test [D] |
| same-cycle interactions | a CPU read and the blitter's D write in the same colour clock: the record's rule is R0485 Fact 1.3 (`:43–55`) — the CPU's bus cycle settles the previous debt and spins the grant loop, one `enter_one_cck` per stolen slot, BEFORE its own transfer, so the chipset's tick for that clock (the blitter's D slot included, stage l) precedes the CPU's read of the granted clock (R0485 §4 `:186`: "up to and including the grant clock's tick"); a DMA reader in the same clock is ordered by the thirteen-stage order inside the tick (R0485 §3). Item 1's "to the reader's clock" therefore lands the D slot of the grant clock before a CPU read, and lands or omits a same-clock DMA reader's word by the stage order — Core 0 runs both | preserved [D] |
| read-after-write | item 1 (foreign reader of D); item 7 (self) by the worker's in-order self-resolution (I1) — the case that breaks a snapshot-only worker: a shallow horizontal-major line's consecutive pixels inside one word, until a word crossing (`:7068–7086`) or a vertical minor step (`:7100–7106`) moves both pointers (§0), any scrolling area blit whose source span overlaps its D span | preserved under I1 [D] |
| write-after-write | item 2's destination half: a foreign write into the pending D range — the serial model's order is blitter-then-foreign if the D slot precedes the write; the D form lands the prefix to the writer's clock, so the foreign write lands after, as in the serial model | preserved [D]; its RATE unmeasured (§3.4) |
| read-modify-write | the CPU's RMW on a word in the pending D range is a read (item 1) then a write (item 2's destination half) — two flushes, both exact | preserved [D] |
| self-modifying code | the CPU executing from a region the blitter writes: the instruction fetch is a read (item 1) — the CPU fetches what the serial model would have had in RAM by that clock | preserved [D] |
| CPU/chipset races | the beam race (F-D2, blitter → bitplane at 8 clocks) is item 1; the DMACONR poll race (F-D3) is item 3 | preserved [D]; cost §3.1 |
| observable intermediate state | the one-word destination pipeline: at a BLTSIZE restart (item 5) the latched word never reaches RAM; `blt_pt[0..3]`, `blt_b_hold`, `blt_fill_carry`, `blt_a_hold` and the data registers stand (`blt_start` never touches them, `:6775–6796`, R0490 `:630–634`) while the word/row counters, `blt_a_old`/`blt_b_old`, the pending-D flag, the line-dot flag, the denial count and the sequence position are zeroed, BBUSY and BZERO set (R0490 `:623–626`); at a reset (item 8) the latched word is likewise suppressed but the pointers, the modulos, BLTCONx, `blt_b_hold` and `blt_fill_carry` are ZEROED (`am_chipset_reset`, `:842–868`; R0490 `:686–688`: "nothing else of the run survives") — only the D words already in chip RAM do. Core 0 materialises each case as the serial model does, whichever source the results came from | preserved under I2 [D] |

**Where the argument is a proof and where it is not.** I1–I3 and the
table are derived from R0490's flush-set argument, which is itself a
[D]-class argument about the model — not a test. R0490 §5 `:1007–1009`
says what would test it: "whether a run-granular blitter's exactness
holds under every blit shape (the instrument for that is R0484's
per-step hash, to be run when a design exists)". The same instrument
tests the D form: a per-step hash of the machine state under the D form
against the serial model, over the five R0490 windows and the adversarial
cases below. It is a design release's Gate 4, not this document's.

### 2.2 The presentation worker

**The construction** (R0493 §2.4; the execution document's Sec. 7, 18.2
as R0491 read them). Core 0 publishes each Display Representation line at
`hpos == 0` and copies it into a queue slot within its 64 µs lifetime
(ADR-0037 C3, `0037:491–498`; the 64 µs lifetime is C-DN8 at
`am_chipset.h:2852–2854` — the copy is Core 0's, ≈ 3.6 KB a line:
`units` × (2 + 1 + 1) bytes, up to 912 × 4 = 3,648 B, the struct
`am_display_line` at `am_chipset.h:2861–2867` (the three pointers and
`units` at `:2862–2865`, `units` = 904/908/912) and
`AM_CHIPSET_DEN_LINE_PERIODS` 912 at `:1365` — all at the pinned tree
`4b296ab5` [C]; ONLY the window lines
the draw stores are queued — 256 of the 312 published, R0491 B1, as §4's
table counts them — the rest are published and dropped as today); Core 1 drains the
queue into the framebuffer's back half (the 1,280 stores a window line,
the LUT), cleans that half (ADR-0052 A1.1's rule, keyed on the parity it
presents) and sets the per-half drawn-and-clean flag; **Core 0 posts the
flip** at the field boundary as today (B3's mailbox round-trip, R0491 `:205`,
`:683–687` — the post is the machine side's act on the half the flag marks); the
audio sink's tap stays Core 0's (B2, synchronous in the clock), its
segment producer moves to Core 1 (B4's `audio_drain_cb`, and with it the
same producer's two other sites — B8's wait hook on Core 0's spins, R0491
`:211`, and B3′'s call inside the throttle wait, `main.c:1144`, R0491
`:206` — since the ring must keep ONE consumer), the ring being the
hand-off already. The governor's deadline arithmetic and throttle
wait stay on Core 0 (they hold Amiga time — ADR-0052 D1).

**Determinism of the machine: untouched by construction.** The worker
reads the queue (copies), the ring (copies) and writes the framebuffer
and the DMA segments — none of which any machine participant reads
(R0491 §3.3: the mixed pair "is no machine register"; §3.8: "nothing in
the machine reads what the sinks produce"). Every §12 concern is
therefore vacuous for the machine's history [D]. What remains is the
PLATFORM's own determinism — the same bytes presented at the same
presentations — with three clauses:

- **The line clause.** C3's contract: the pointers are valid until the
  next line boundary. Core 0's copy into the queue must complete inside
  that window; it does today (the shipped `fb_on_line` finishes its
  1,280 stores inside the line — B1 costs 6 points, not a stall: R0491 §2's
  ladder, `+fb` 129 against `+hook` 135 [M, board], R0467's after-capture
  of 2026-09-17, `uart_rtf3_after.txt:211–226`), and a
  3.6 KB copy against the 1,280 stores it replaces on Core 0 is the
  design's measurement, not asserted here (§5).
  The queue's depth bounds how far Core 1 may lag: with N slots, Core 1
  may be up to N lines behind before Core 0 must either stall (never —
  Sec. 6.1) or drop a line (degrade output). A dropped line is a visible
  artefact; the depth is the design parameter and the 256 window lines the
  draw stores (R0491 B1, `:202`) its natural upper bound — a field is 312
  lines, 313 in the long field under LACE (ADR-0058 A2 `:430–435`), but the
  other 56–57 are published and dropped as today. [D]
- **The flip clause.** A1.1: the flip presents only what is in RAM — the
  clean of the presented half precedes the post, and A1.1 ratifies that
  `am_fb_rpi4_flip` ITSELF cleans, keyed on its parity argument
  (`0052:371–380`). On two cores the half is written by Core 1, so the
  clean must be Core 1's and must precede Core 0's post — a change to a
  ratified decision, i.e. an amendment to ADR-0052 A1.1 that the Platform
  Output ADR C3 names would carry; recorded for I, not decided here. The
  post must follow Core 1's clean of THAT half: a per-half completion flag Core 1 sets after its
  `dsb`, which Core 0 reads at the field boundary. If Core 1 has not
  finished the half when Core 0 reaches the field boundary, Core 0 does
  not wait (Sec. 6.1) — it presents the previous half again (a dropped
  field), a two-field event under LACE (ADR-0058 A2's pair). [D]

- **The sound clause.** Today the ring's producer (B2's tap) and its
  consumer (B4/B8's drain into the DMA segments) are both Core 0; moving
  the drain to Core 1 makes the ring cross-core for the first time. The
  ring is a single-producer single-consumer queue whose ordering is the
  sample order; its slack is the output queue's ≈ 41.6 ms (ADR-0056 C-AD1)
  and its underrun policy the shipped one (hold the last sample,
  `am_audio_rpi4.h:98`). A Core 1 drain that keeps the queue between its
  bounds presents the same samples in the same order; one that falls
  behind by more than the slack underruns — the sound's analogue of a
  dropped field, bounded by the same unmeasured lag. [D]

The presentation worker is therefore deterministic for the machine and
deterministic for the picture and the sound UP TO the drop and underrun
rates — the fraction of
fields Core 1 misses — which is the cost bound H owes and cannot give
(§3.5).

## 3. The adversarial cases (brief §13), and what survives

Each of the brief's sixteen named cases — in fourteen rows for the
blitter and nine for the presentation worker —
with the strongest counterexample this record can build for each and
the verdict.

### 3.1 The blitter — the nine cases that are flush items

| §13 case | the strongest instance in the record | flush item | survives? |
|---|---|---|---|
| maximum dependency density | the heavy phase's DMACONR poll: 1,015 reads a frame, 10.2 a blit, up to 195 of them flushing (R0490 `:616`; F-D3 for the 1,015 and the 843–891 of 896–939) — every ≈ 41 clocks inside a busy blit (R0493 §2.1) | 3 | yes: each flush lands the prefix to that read; a worker already ahead makes each adopt a copy of ≤ 1/10 of a blit; a late worker makes it a compute — exactness either way [D]; cost: ≤ 195 joins a frame |
| immediate register feedback | a register write while busy — 0.00 measured in all five windows, by the CPU inside a step busy at both ends (R0490 `:348–352`; the two-steps-a-blit blind spot `:997–998`). Item 5 has TWO cases: a BLTSIZE write is a RESTART (`blt_start` from its one call site, `:2377`) — materialise to the restart clock, suppress the latched word; the pointers, `blt_b_hold`, `blt_fill_carry`, area-mode `blt_a_hold` and the data registers stand while the counters, `blt_a_old`/`blt_b_old`, the pending-D flag, the line-dot flag, the denial count and the sequence position are zeroed, BBUSY and BZERO set, line-mode `blt_a_hold` re-derived (`:6775–6796`; R0490 `:623–626`); the worker's remainder discarded and a new BLTSIZE snapshot taken; any other $040–$074 write is a CONTINUATION (`blt_d_pending` is cleared only by reset `:867`, `blt_start` `:6786` and the D write `:7254`, so the latched word IS written at the next D slot) — materialise to the write's clock with NO suppression, re-snapshot the remainder with I1's carried state — the CURRENT word finishing on the SLOT SEQUENCE it started with (rebuilt only at a word's or pixel's end, `:7299`, `:7227`), so only the SLOT SEQUENCE — the number and order of slots — waits for the next `blt_build_sequence`; every register is read LIVE — the minterm, ASH/BSH, DESC, FILL, the masks and the modulos by `blt_area_word` at the cycle's last slot (`:6829–6837`, `:6848–6849`, `:6952`) and by `blt_line_pixel` (`:7002–7010`), and USEx and LINE themselves at every slot (`:7183–7184`, `:7193` for the datapath placement, `:6934` for the latch, `:6946–6949` for the pointer advance) — so a mid-cycle write changes the CURRENT word's value, datapath placement, latch and pointer advance (an A+D blit whose USEA is cleared between its A and D slots computes and writes in the D slot itself and does not advance `blt_pt[0]`), which the materialisation to the write's clock and the re-snapshot both reproduce (an A+D blit whose LF is changed from $F0 to $00 between the A and D slots computes d = 0 and leaves BZERO 1, as the serial model does); the width is BLTSIZE-derived (`:6780`) and changes only at a restart or a reset (`:863`, item 8) | 5 | yes, under the two-case rule [D] |
| back-to-back observable accesses | the KS boot's tight poll, ≈ 23 DMACONR reads a blit (R0490 `:513–515`); the 67,067 of heavy's 99,084 BLTSIZE steps in which BZERO was set by BLTSIZE and cleared inside the same step (`:600–602`); the 39 reads in steps where both flags moved — blit ends inside the step (`:603–606`) | 3 | yes: two reads in one step are two flushes at two clocks; the materialisation rule is per clock, not per step [D] |
| interrupts arriving at the boundary | BLIT raised at the end instant while the CPU is mid-instruction; the handler's first read of the result | 4 | yes: item 4 lands the whole run BEFORE BLIT is presented; the handler reads landed words [D] |
| DMA contention | the beam race: a bitplane fetch of a D word 8 clocks after its write (F-D2, KS boot line mode, 14 events in 1,000 frames) | 1 | yes for exactness: the fetch is item 1, the run materialised to its clock; the WORKER's contribution here may be nil (the word is needed 2.26 µs after its serial write clock — Core 0 computes it if the worker has not, §3.3) [D] |
| memory ownership changes | a BLTxPT write mid-blit — a CONTINUATION (item 5's second case): the pointer moves, the blit goes on from the new address; materialise to the write's clock, no suppression, re-snapshot with the carried state | 5 | yes, under the continuation rule [D] |
| same-cycle CPU/chipset interactions | a CPU read of a D word in the same colour clock as its D slot | 1 | yes: the stage order decides; Core 0 runs the clock and lands the prefix including or excluding that slot accordingly [D] |
| repeated observation of supposedly deferred state | the DMACONR poll again — R0490's own worry ("a deferred blitter cannot know that BZERO has cleared without having done the per-slot work that clears it") | 3 | yes: after the first flush finds BZERO 0 the remaining reads of that blit observe BBUSY only (the slot stream's) — 843–891 of 896–939 busy reads on heavy (F-D3) [D] |
| pathological short temporal windows | a blit of one word, read immediately: the run IS its first flush | 1/3/4 | yes: compute-or-adopt degenerates to compute; a hand-off was paid for nothing — a cost case, exact [D] |

### 3.2 The blitter — the case I3 excludes

| §13 case | why it cannot arise | verdict |
|---|---|---|
| self-modifying code (as a worker hazard) | the worker executes no guest code — the construction gives it the blitter's datapath and nothing else (§2.1), which is what makes I3 statable; the guest's self-modification is a CPU write into chip RAM, item 2 or an ordinary write | excluded by the worker's role [D]; the guest-side case is §12's row above |

### 3.3 The blitter — the four cost rows (six of §13's cases)

| §13 case | the bound, and what it needs | verdict |
|---|---|---|
| insufficient temporal slack / cross-core communication overhead | the first flushing observer: one grant interval after BLTSIZE at the MEAN CPU grant cadence, ≈ 1.7 µs (R0487 `:242` — a mean-derived bound, no floor in the record; the measured in-blit DMACONR spacing is ≈ 41 clocks, R0493 §2.1) against the hand-off (40–200 ns [E] a round trip) plus the worker's wake-up from `wfe` (**no figure in the record**, F-D7) plus one word (≈ 0.10–0.13 µs board [E], R0493 `:83`) — if the worker is late Core 0 computes: exact, and the hand-off is lost | exactness survives; the LATE FRACTION is the bound G asked for and H cannot give: it needs a released core (§4) |
| worst-case branch paths | a branch-heavy worker (line mode's per-pixel path, `:7210–7232`) is late at every flush: Core 0 computes, exactly; the cost is R0493 §2.1's worst case — the flush tests, ≈ 1–2 points against today's Core 0, plus the hand-offs alone, ≈ 0.04–0.2 % (R0493 `:89–90`, `:247–248`: ≈ 99 a frame at 40–200 ns [E]); the B form is what a late worker degenerates TO, its baseline, not a cost above it (R0493 `:96–97`, `:157`) | exactness survives; cost bounded by R0493 [D] |
| HAL-induced synchronisation | none: the D form adds no HAL boundary (the flush set is machine-internal bar the /KBRST reset, item 8 — R0491 §3.1); Sec. 6.1 forbids the wait | survives [D] |
| cache/coherency effects, false sharing | the snapshot and the result cross L2 once each per blit — the result 192 D words at the heavy phase's MEAN (R0490 `:610` [M, host]), the snapshot one word per enabled source channel per word (`:6724–6726`: up to 3 × 192 at the mean); the architectural maximum is 64 × 1,024 = 65,536 words — 128 KB for the result, up to 384 KB for the snapshot (`blt_start`, `:6777–6781`), which a design must meet by a segmented hand-off (the run in pieces, each a prefix) or by a size bound above which the D form is not applied; and building the snapshot at BLTSIZE means Core 0 performs all the A/B/C source reads up front — part of `blt_step`'s 2.2 host points that R0493 counts inside the movable 11.3 (R0490 `:561–562`, `:713–715`) — a term the design must either keep on Core 0 (reducing the movable mass) or hand the worker with addresses instead of words (which item 2's flush then protects); IF the A72 cores participate in cluster coherency when Aminds gains control, no maintenance is owed for a core-to-core buffer [I] — a precondition the execution document's Sec. 13 registers as unestablished (`:1217–1220`: a property of the firmware armstub; `CPUECTLR_EL1` written nowhere in this tree) and owns, the SMP Bring-Up release's Gate 2 to settle; the verdict is conditional on it; false sharing arises only if the result buffer shares a cache line with state Core 0 writes per clock — a layout rule for the design (cache-line alignment of the hand-off buffers; the A72's line size is the SMP Bring-Up release's to cite, not this document's) [D] | survives on layout; cost unmeasured [E] |

### 3.4 The blitter — the one measurement H can specify without a second core

**A foreign write INTO a pending range (item 2, the two unrecorded halves).** R0490's
instrument recorded RAW and WAR pairs by last-writer/last-reader per
word, never whether the blitter's run was pending at the write (`:588–589`: "it
keeps last writer and last reader per word and reports RAW and WAR
only"; `:1013–1015`).
The instrument H specifies: at each BLTSIZE, record the run's A/B/C source
spans and D span (F-D2: strided rectangles for area mode from the
pointers, modulos, width and height; a bounding box for line mode); at
each chip-RAM write by any participant other than the blitter while
`blt_busy` is set, test the address against the pending spans and count
by (writer, span, offset from BLTSIZE in clocks); print per window the
count per frame and the minimum offset. Host-side, in `tools/research/`,
on the five R0490 windows. What it answers: item 2's rate — the number of
re-hand-offs a frame the D form pays — which R0493 §2.1 left in three parts: the D-range half unrecorded; the
not-yet-fetched source half inseparable from the RAW rows (absent on
heavy below the table's threshold, present on 4-plane without a blit
extent to set it against); the already-fetched source half recorded as
WAR blt → X and none on heavy (R0490 `:503–508`, `:585`). The instrument
above records the first two. Until it runs, the density case stays open,
not failed.

### 3.5 The presentation worker — the cases

| §13 case | instance | verdict |
|---|---|---|
| maximum dependency density | the Kickstart screen's 418 Denise flushes a frame (R0486 §4) — irrelevant: the worker consumes finished lines, 312 a frame whatever Denise did inside them | survives [D] |
| immediate register feedback / back-to-back accesses / interrupts / same-cycle / repeated observation / self-modifying code / branch paths | none reach the worker: it reads copies of finished lines and samples | vacuous [D] |
| DMA contention | the audio DMA engine and the GPU's scan-out read DRAM the worker writes; ADR-0048's regression is the measured warning for a DMA-engine copy path (+fb 115 vs 117/118), attributed (not measured) to a synchronous drain and DRAM traffic — a core reader owes no drain IF the cluster is coherent at hand-over (Sec. 13's open precondition, `:1217–1220`) but the DRAM term stands | survives for exactness; the cost is the design's to beat, ADR-0048 the bar [M for the regression, E for the transfer] |
| memory ownership changes | the line's lifetime: C3's 64 µs — Core 0's copy into the queue must complete inside it; the shipped `fb_on_line` already does more inside it | survives [D] |
| pathological short temporal windows | LACE: the flip per field pair (ADR-0058 A2) — a missed half costs two fields, not one | survives for exactness; doubles the drop's visibility [D] |
| insufficient temporal slack | a field is ≈ 20 ms and the queue can hold a field; Core 1's work per field is the movable part of the 12 busy-guest points of 135 — ≈ 10 of ≈ 125 on the real workload by R0491 §0's reciprocal [I] — ≈ 1.7 ms of a 20 ms field at the converted ≈ 10.4 of 125.4 (1.66 ms; 1.78 ms at 12 of 135), less for the movable part [I] | survives; the drop RATE needs a released core (§4) |
| HAL-induced synchronisation | the per-half completion flag (Core 1 → Core 0) and the queue's head/tail — two words, no lock, no wait on Core 0 | survives [D] |
| cache/coherency, false sharing | the queue slots and the flag on their own cache lines; the framebuffer halves are already the GPU's and cleaned per half (A1.1) — the clean moves to Core 1 with the writes | survives on layout [D] |
| cross-core communication overhead | one flag write per field, one queue slot per line (3.6 KB) — the queue copy is the cost, on Core 0, replacing the 1,280 stores | survives; the net on Core 0 is the design's measurement |

## 4. The synchronisation requirement, quantified

| candidate | hand-offs | joins | waits | locks | shared state | what is unmeasured |
|---|---|---|---|---|---|---|
| the blitter's D form | one per BLTSIZE (≈ 99 a frame on heavy) plus one per re-snapshot: item 2 (rate unmeasured, §3.4), item 5 (0.00 measured inside busy-at-both-ends steps, R0490 `:348–352`; the blind spot `:997–998`); item 6 (the gate closing — ≤ 89 in 1,000 frames on heavy, ≤ 895 in 2,000 on 4-plane, R0490 `:666–672`) needs no re-snapshot: a paused slot stream moves no input, only WHEN the results are needed | one per flush clock, all eight items: item 3 ≤ 195; item 4 = 99; item 1's D-range reads: on heavy none inside a pending run for the PRINTED blt → bpl row (minimum 36,756 clocks, R0490 `:243`, ≈ 96 mean blits later; 54 a frame inside a FRAME; rows under 0.05 events a frame are omitted from R0490's table, `:237–238`, as §0 says); on KS boot 14 in 1,000 frames within a line (`:246`), 2.8 a frame within ten lines and 49 within a frame — unresolved against a pending run; items 2, 5, 6 at the rates the hand-off column gives (item 6: none); item 7 none (the worker's own); item 8 at a reset only | none (Sec. 6.1: compute on a late worker) | none | the snapshot buffer (write-once per snapshot segment by Core 0, read by the worker), the result buffer (write-once by the worker, read by Core 0), one "delivered up to word N" counter | the per-join cost (F-D7 [H]; R0487 5.3's [E] 40–200 ns); the worker's wake-up from `wfe` (no figure); item 2's rate (§3.4); the late fraction |
| the presentation worker | one queue slot per window line the draw stores (256 of the 312 published, R0491 B1), one flag per field | none on the machine's side; Core 0 reads the flag at the field boundary | none (a missed half is a dropped field, not a wait) | none | the line queue (N × 3.6 KB), the per-half flag, the ring (already) | the drop rate under load; the net Core 0 saving after the queue copy (ADR-0048's bar) |

**Sec. 10 of the execution document** (R0491 §4.3's open point, handed to
G and I): the D words cross into the authoritative domain at a flush
clock, which is a deterministic, clock-stamped machine boundary but not
Sec. 10's proposed scanline grain. H's reading, as G's (R0493 `:266–272`): Sec. 10's rule is
met in kind (a deterministic event boundary — the flush clock is decided
by Core 0's own clock, never by the worker's timing), and its scanline
grain governs external events, which the D words are not. The execution
document's ADR is where that reading is confirmed or refused (I).

**A machine reset rewinds time** (R0485 Fact 1.1 `:31–36`: `am_timing_reset`
returns `cck` and `frame` to zero; "any pending-history or frontier design
must say what a rewind does to it"): item 8 ends the run — `blt_busy`
cleared (`am_chipset.c:877`), the run's state zeroed, the latched word
suppressed, the D words already in chip RAM kept — and the worker's
remainder is discarded with it; the rewound clock starts no run until the
next BLTSIZE. [D]

**R0490 F-D7's assignment** (`:978–984`: "Release H measures it on the
board") is declined here for the reason R0491 §4.2 gave and DTP-7
records: the measurement needs a second core released from `boot.S`'s
park loop, a `src/` change the track excludes; it is the SMP Bring-Up
release's Gate 4.

**The third candidate G handed H** — audio's flush-item pipeline, behind
its own measurement (R0493 §2.2: the `aud_tick` host split and a
sink-attached profiled run) — is not proved here: its determinism
argument would be the blitter's in shape (a frozen snapshot per
sample-run, the seven items as flushes, materialise-to-the-flush-clock)
but its carried state has not been enumerated the way the blitter's now
is, and doing so before the mass is known would be a design's work, not a
proof's. Recorded as declined, owner the same measurement R0493 names,
reopening trigger a split showing ≥ 3 host points of deferrable mass.

**What both need that this track cannot supply.** A second core released
from `boot.S:24–32`'s park loop — the SMP Bring-Up release (execution
document Sec. 21.1, Francesco's trigger, outside the track's exclusions).
With it, the two bounds are one board sitting each: the blitter's late
fraction (count adopts vs computes per flush over the demo's three
phases) and the presentation worker's drop rate (count presented-previous
per 1,000 fields on Workbench and the demo). Without it, H's proof stands
as a proof about the model and the bounds stand as unmade.

## 5. What this establishes, and what it does not

Establishes [D]: the reference semantics for each candidate (the
same-core deferred run under R0490's eight items; the shipped one-core
presentation under C3 and A1.1); the three invariants under which the
blitter's D form is equivalent to it word for word and clock for clock;
the §12 list discharged item by item under those invariants; the §13
cases sorted as §0 states — nine flush-item rows, one excluded by I3,
four cost rows for the blitter; vacuous for the machine, three platform
clauses and the cost rows for the presentation worker; the synchronisation requirement of each in
kind and, where the record allows, in number. Establishes [I]: the
presentation worker's per-field work ≈ 1–2 ms of a 20 ms field.

Does not establish: any measured join, wake-up, late fraction or drop
rate (all need a released core); item 2's rate (the instrument is
specified in §3.4, not built); the exactness of the D form under every
blit shape by test (R0484's per-step hash, a design release's Gate 4);
the net saving on Core 0 of the presentation worker after its queue copy
(ADR-0048's regression is the measured bar it must clear).

Hands to **I** (the decision): the research's answer is unchanged from G
— two conditional workers, neither an implementation recommendation —
and H adds that neither fails on determinism: the blitter's D form is
exact by construction under I1–I3, and the presentation worker cannot
touch the machine's history at all. What stands between each and a
recommendation is a measurement that needs the SMP Bring-Up release,
plus, for the blitter, item 2's rate (a host instrument) and the design
release's per-step-hash test. Whether V0.2 opens the SMP Bring-Up release
to make those measurements possible is Francesco's; the research has no
further argument to make without them.
