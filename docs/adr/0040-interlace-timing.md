# ADR-0040 — Interlace timing: LACE, the field flop (LOF) and the NTSC line flop in the master clock

- **Status:** **RATIFIED WITH CONDITIONS by Francesco, 2026-09-04** —
  in writing (`PROMPT_1_Ratify_ADR0040.md`: "I ratify ADR-0040. The
  mechanism is accepted: the three flops … the field-length rule, the
  free-running NTSC line flop, and the VPOSR composition from the
  flop"), with his own independent arithmetic recorded there (the
  four-field pattern, 238,875 vs 238,874, the 313-line count, the vpos
  312 aliasing) and **two conditions applied in this text before Gate
  3: C-R1** (obligation 11 — the release is measured with the frozen
  R0375 method) **and C-R2** (step (0) becomes publish-on-change, with
  the property verification recorded in D3). His §4 observations
  (obligation 6's H-9 dependency; two sweep gaps — `frame` as a
  temporal proxy, the literals 70,824/59,605; the NTSC long field's
  non-fixed CCK total; assertion rewrites separated from comment
  corrections in the release document; the status-propagation
  precedent decided; a clean ratified text at Gate 5 with the attempt
  history moved to `releases/R0431_Interlace_Timing/docs/adr_history.md`)
  are applied where they touch this text and owed at Gates 3/5 where
  they do not. History: Gate 1 draft 2026-09-04; **revised
  2026-09-04 after Gate 2 attempt 1** — blind Opus,
  `releases/R0431_Interlace_Timing/docs/gate2_review_attempt1.md`,
  returned FAIL with bounded remediation: five blockers B-1–B-5 (two
  ratified ADRs amended without being named; one "verbatim" quotation
  not in the corpus; the model statement wrong; D6's bounds
  incomplete), thirteen conditions C-1–C-13, the mechanism D1–D4
  verified correct item by item — all applied in this revision, marked
  "*attempt 1: Bn/Cn/On*"; **Gate 2 attempt 2** — blind Opus,
  `gate2_review_attempt2.md`, FAIL with bounded remediation: three
  blockers B-1–B-3 (a second frozen suite runs the interlaced listing;
  ADR-0025 Decision 1's "313 unreachable" clause unnamed; the sweep
  terms could not reach 312/262, behind which the POT counter's
  263-line wrap hid), eleven conditions C-1–C-11, the mechanism
  verified correct a second time, attempt 1's items checked closed one
  by one — all applied in this revision, marked "*attempt 2: Bn/Cn/On*";
  the reviewer asked for one targeted blind re-review of C-IL6 alone;
  **Gate 2 attempt 3** — targeted blind Opus, `gate2_review_attempt3.md`,
  C-IL6 FAIL: the wrap is transcribed, not a convention — node0186
  says "Nothing in the system prevents the counters from overflowing
  (wrapping past a count of 255)" — and ADR-0033 already ratified it,
  in-screen, on PAL (B-1, B-2); the `test_ports.c` "263" hits were the
  item's own live site, dismissed on a false description (B-3); C-1–C-3;
  attempt 2's other thirteen items verified closed at HEAD — the
  remedy applied in this revision, marked "*attempt 3: Bn/Cn/On*":
  C-IL6 dropped, ADR-0033 named in Amends, the bullet re-worded as a
  sourced consequence; the reviewer's own standing statement: with
  this item remedied ADR-0040 stands at PASS WITH CONDITIONS).
  **Model, read from the settings files and not assumed (*attempt 1:
  B-4, C-12*):** `.claude/settings.json` carries a `permissions` block
  and nothing else; `~/.claude/settings.json` carries `"model":
  "opus"` and no `fallbackModel` or `effortLevel` key — so Gates 0 and
  1 were CONFIGURED to run on Opus, not on rule 13's Sonnet: a rule-13
  deviation, recorded here per rule 14 and not corrected by a re-run
  (`CLAUDE.md`: model changes are never a reason to stop). Gate 0's
  dependency analysis escalates Gates 2 and 3 to Opus. Release
  document: `releases/R0431_Interlace_Timing/R0431_Interlace_Timing.md`.
  **GATE 3 ANNOTATIONS (2026-09-04, rule 14, in place — this ADR is
  ratified and is not rewritten; the Gate 3 record is
  `releases/R0431_Interlace_Timing/docs/gate3_implementation_notes.md`,
  the specification
  `releases/R0431_Interlace_Timing/specs/interlace_timing_implementation.md`):**
  D1–D4 were implemented as written, and the mechanism needed no
  reinterpretation. **Four renderings** the ADR left open (R-1 the three
  fields go last in `am_timing_t`, in D1's order — the measured growth
  is 24 → 32 bytes and `am_machine_t` 1,318,992 → **1,319,000**, the
  compiler's figures; R-2 the toggles are spelled `x ^ 1u` on a
  `uint8_t`; R-3 one named macro `AM_CHIPSET_BPLCON0_LACE` rather than a
  bare `0x0004u` in a header, which moves LACE into the named
  consumed-field set; R-4 a braced `case` block for the VPOSR query's
  two locals). **One deviation, D-1:** `src/hal/rpi4/mmu.h` carries the
  same `sizeof` figure in prose and is edited too, although D6's bounds
  name only `main.c` — `main.c`'s own assertion message instructs
  updating both. **Five sites the D6 sweep found beyond its enumerated
  list, all inside files D6 names**, corrected as claim corrections and
  recorded in the notes (D-2): `am_chipset.h`'s beam-read doc block
  ("LOF constant 0 (interpretation I-6)"), the BPLCON0 write case's
  "the rest … still consumed by nothing" list, the audio block's
  "C-12/I-6 stored-not-consumed shape" label, the POT stage's "one
  frame" sentence, and `test_denise_playfield.c`'s NTSC line-length
  message naming vpos parity as the MECHANISM. **Mutation testing found
  two real gaps in the acceptance suite** (not in the implementation):
  D6's "setter after the tick" mutation SURVIVED until an assertion for
  D3's own boundary claim — a BPLCON0 write on a field's LAST colour
  clock is seen by that field's wrap — was added; and the reset
  assertion ran on an already-clean clock, so a deleted `lof = 0u` line
  failed nothing until a dirty-state reset check was added. Both are
  now caught, along with every mutation D6 lists. **Obligation 11 is
  NOT performed here** (Gate 4's, and its target measurement is
  Francesco's alone), and the release is not frozen.
- **Date:** 2026-09-04.
- **Release:** R0431 (Interlace timing). Gate 0 record:
  `releases/R0431_Interlace_Timing/docs/research_gate0.md` — every
  F-ILn and C-ILn cited below is defined there; F-AGn are R0409's,
  F-DNn R0427's.
- **Amends (in place, dated, at Gate 3/5):** **ADR-0013 Decision 1**
  (the parenthesis "non-interlaced; interlace is Agnus state for the
  Custom Chipset milestone" — the milestone arrived; the per-standard
  constants become the SHORT field's and the clock gains one input)
  **and ADR-0013's Future-implications bullet on interlace** (*attempt
  1: B-2* — "revisited … through an explicit line-count interface on
  `am_timing_t`, never a hidden flag": confronted in D3/D4 below and
  annotated as satisfied by `am_timing_set_interlace`,
  `am_timing_lines_per_frame` and the new `am_timing_field_is_long`);
  **ADR-0015 Decision 4** (*attempt 1: B-1* — the per-CCK order "in
  this order and no other" gains a step (0), the LACE publication,
  ahead of (1) Timing; the amended order is written out in D3 and
  `include/aminds/am_bus.h`'s transcription of it is in D6's bounds);
  **ADR-0025** Interpretation I-6 (DISCHARGED — the literal becomes the
  flop's value; the interpretive step becomes the flop's reset/forced
  value, corroborated by F-IL2's Table 3-13), **Decision 1** (*attempt
  2: B-2* — the VPOSR composition's LOF source becomes the field flop,
  and its parenthetical "the literal 313 is unreachable in a 312-line
  model — one line, stated" goes false: 313 is reachable in a long PAL
  field), Decision 4 and Alternative E (VPOSW/VHPOSW's trigger narrows
  to "a real consumer"; E's "no BPLCON0 exists" reason is spent),
  Alternative C (confronted in D3 — `lace` is its mirror image, and the
  difference is argued, *attempt 2: C-10*); **ADR-0033** (*attempt 3:
  B-2* — its per-line paragraph's sentence that the NTSC 262 − 7 = 255
  arithmetic "is *why* the manual can promise the counter 'cannot
  overflow within the span of a single screen'" is narrowed in place:
  the identity is a coincidence of the NTSC SHORT field, not the
  mechanism — the guarantee rests on node0188's charge envelope, and an
  open input is outside it by construction, as ADR-0033's own words
  already say for PAL's in-screen wrap; nothing else in ADR-0033
  changes — its ratified "increment (wrapping 255→0)" is exactly what
  happens in a 263-line field); **ADR-0026 Decision 6**
  (the LACE/I-6 deferral fires); **ADR-0027 Decision 7** (node005C
  taken, no Copper change); **ADR-0037** D2's LACE row and D8.1's
  "inherited by the interlace release" fact (the LOF = 1 arm is now
  reachable); **ADR-0039** Future implications. ADR-0015 Decision 1/E3
  (the wiring itself), ADR-0036, ADR-0038: not touched (*attempt 1: B-1*
  corrected the previous "ADR-0015 not touched" — Decision 4 IS
  amended).
- **Ground truth:** AHRM node004D, node0045, node015F, node018A,
  node0069, node0085, node005C, node0074, node0022, node02CD; ECS
  node00A6 banked as corroboration only. Emu68/WinUAE not consulted.

## Context

Since R0325 the master clock (`am_timing_t`, ADR-0013 Decision 1)
produces a fixed frame per video standard — PAL 312 lines of 227 CCK,
NTSC 262 lines alternating 227/228 by the parity of `vpos` (hypothesis
H-1's convention, line 0 short) — and since R0409 VPOSR's LOF bit reads
a constant 0 (interpretation I-6: the non-interlaced frame IS the short
field, "0=short frame"). R0410 brought BPLCON0 into the chipset with
LACE stored and not consumed, and named this release as the discharge
of both: "its timing effect (312/313 frame alternation and the LOF
toggle) is an `am_timing` change with no display path to observe it"
(ADR-0026 D6). The display path exists since R0427, and R0427's own
harness runs Commodore's hires_playfield.asm — an interlaced program
whose LOF = 1 arm has been unreachable ever since (recorded as a Gate 3
fact). The Denise phase closed at R0429; this is the last item of the
milestone's chipset work.

The corpus fixes (Gate 0): the two field lengths per standard, one line
apart, the short one being the normal frame (F-IL2, two independent
sources); LOF's polarity (F-IL1, three sources plus the listing); that
LOF must already describe a field at that field's first colour clock
(F-IL8: read right after VERTB); and — the one finding that reshapes an
existing mechanism — that NTSC's line alternation runs FREE across the
field boundary, because node004D's four-field pattern ("short field
ending on short line / long field ending on long line / short field
ending on long line / long field ending on short line") is reproducible
only by a flop and not by `vpos` parity (F-IL3, the derivation written
out). The corpus is silent on when LACE is sampled and what a mid-field
change does (F-IL9 → C-IL1–C-IL3).

## Decisions

### D1 — State: three flops in the clock, reset 0

`am_timing_t` gains three `uint8_t` fields, all zeroed by
`am_timing_init` and `am_timing_reset`:

- `lace` — the INTERLACE REQUEST, an input: the value of BPLCON0 bit 2
  as last published to the clock (D3). Not a decision of the clock's
  own; stored so that the wrap can consult it without reaching into the
  chipset. That an Agnus-side copy of this bit exists is the hardware's
  own structure, not a modelling duplication (*attempt 2: O-1*):
  node0022's register summary writes BPLCON0 to BOTH chips — "BPLCON0
  100 W A D( E )" (node0060: "AD( E )") — and the beam counter that
  LOF belongs to is Agnus's, which in this model is the clock (§15.6:
  the clock owns the counters; the chipset owns BPLCON0; `lace` is the
  published mirror of one bit, with no public reader of its own).
- `lof` — the FIELD FLOP: 1 while the current field is the long one
  (313 PAL / 263 NTSC lines), 0 while it is the short one. The bit
  VPOSR reports (D4). "Frame flop" is the register summary's own word
  for it (F-IL1).
- `long_line` — the NTSC LINE FLOP: 1 while the current line is the
  228-CCK one. Replaces the `vpos & 1` test in `current_line_length`
  (F-IL3). PAL never consults it (F-AG11: all lines 227).

Reset 0 for all three is the sourced power-up state for `lace`
(F-IL5), I-6's ratified reading for `lof` (the normal frame is the
short field — F-IL2, now two sources), and H-1's inherited convention
for `long_line` (line 0 short; C-IL4 — the phase remains open, only
its carrier changes).

### D2 — The lengths

- `frame_line_count(timing)` = the standard's base (312 / 262) + `lof`.
  The constants `AM_TIMING_LINES_PER_FRAME_*` and
  `AM_TIMING_CCK_PER_FRAME_*` keep their values and are re-documented as
  the SHORT field's; no long-field constant is added, because nothing
  in the machine consumes one (the tests derive the long field from
  `am_timing_lines_per_frame`).
- `current_line_length(timing)` = 228 iff NTSC and `long_line`, else
  227.
- `am_timing_tick`, in order: advance `hpos`; at the line wrap toggle
  `long_line` (both standards — the flop is the mechanism, PAL's
  non-consumption is `current_line_length`'s), advance `vpos`; at the
  field wrap (`vpos == frame_line_count`) set `vpos` 0, increment
  `frame`, and update the field flop: `lof = lace ? !lof : 0`. The
  wrap fires at the right count because the count consulted at the
  comparison is that of the field being LEFT (`lof` is written only
  after the comparison — the same "length of the line being left" rule
  the tick already states for lines); and the invariant `vpos <
  frame_line_count()` holds again on return for a separate reason — at
  the wrap `vpos` is 0 and every count is ≥ 262, and away from the wrap
  `lof` never changes (*attempt 1: C-6* separated the two statements).
- Consequences, stated: with `lace` 0 the tick is bit-for-bit R0430's
  (`lof` forced 0 at every wrap; `long_line` toggled 262 times per NTSC
  frame returns to its start, so line 0 is short every frame — F-IL3's
  indistinguishability argument); with `lace` 1 the fields alternate
  short/long from the next wrap (C-IL2), each field keeping the length
  it started with (C-IL1), and on NTSC the four-field pattern follows
  from the free-running flop with a total of 238,875 CCK per four fields
  (F-IL3). `frame` counts fields (C-IL5).

### D3 — The input path: the chipset publishes, the bus carries, the clock consumes

- `am_chipset.h`: `static inline int am_chipset_interlace_enabled(const
  am_chipset_t *chipset)` — BPLCON0 bit 2, nothing else (LACE moves from
  the header's "stored and not consumed" list to consumed). **The shape
  is its three siblings' (*attempt 2: C-3*):** `am_chipset_bitplane_claims`,
  `am_chipset_copper_claims` and `am_chipset_blitter_claims` are the
  predicates the bus already consumes once per colour clock, each a
  `static inline` in the header reading one recorded scalar under the
  contract "`chipset` must be non-NULL — the bus's own wire, established
  at `am_bus_init`" (which rejects a NULL chipset), and this bit is the
  same kind of thing. The same contract applies here, stated in the
  header; no NULL branch on the per-CCK path.
- `am_timing.h/.c`: `am_status_t am_timing_set_interlace(am_timing_t
  *timing, int enabled)` — stores `lace`; rejects NULL and
  uninitialized like every other entry point; advances nothing.
- `am_bus.c`, `enter_one_cck`: before `am_timing_tick`, **step (0),
  publish-on-change (ratification condition C-R2):**

  ```c
  if (am_chipset_interlace_enabled(bus->chipset) != bus->timing->lace) {
      status = am_timing_set_interlace(bus->timing,
                                       am_chipset_interlace_enabled(bus->chipset));
      if (status != AM_OK) { return status; }
  }
  ```

  The setter is called only when BPLCON0 bit 2 differs from what the
  clock holds — in practice twice per program that uses interlace, not
  3,546,895 times per second of Amiga time. **The comparison is made
  against the clock's own `lace`, not against a shadow copy held in
  the bus** (Francesco's condition said "the bus holds a copy"; the
  substance — publish only on change — is kept, and the shadow is not,
  for a reason his own property list makes visible: a shadow can
  disagree with the clock whenever the clock is reset without the
  shadow — `am_timing_reset` clears `lace`, `am_bus_reset` touches
  bookkeeping only — and a shadow that reads 1 while the clock reads 0
  would suppress the very publication that restores agreement; the
  clock's field cannot disagree with itself. The bus already reads
  `bus->timing->hpos` directly in `cpu_slot_is_eligible`, so the shape
  is established.) **Verification that publish-on-change preserves
  every property D3 claims, recorded as C-R2 requires:** (i) *no
  invented latency* — preserved: after step (0) of any colour clock
  `timing->lace` equals BPLCON0 bit 2 as of the instant before that
  clock's tick, because the only instants at which the two can differ
  are those following a change of the bit or a reset of the clock, and
  step (0) runs before every tick and publishes whenever they differ;
  the invariant "mirror equals source at every colour clock" is what
  the "no latency" claim rests on, and it holds by the comparison, not
  by the write frequency; (ii) *the defence against ADR-0025
  Alternative C* — preserved, and restated on the correct invariant:
  the mirror cannot drift because it is COMPARED with its source before
  every tick and corrected whenever they differ — the unconditional
  refresh was the mechanism, equality at every colour clock is the
  property; (iii) *direction* (participant → clock input) — unchanged;
  (iv) *C-IL1* (consulted only at the wrap) — unchanged: the wrap reads
  `lace` exactly as before; (v) *ADR-0015 Decision 4's amended order* —
  unchanged: step (0) still precedes (1) on every colour clock, it
  merely writes only when needed; (vi) *the RESET instruction* — a
  chipset-only reset clears BPLCON0 while the clock keeps `lace` 1;
  the next step (0) sees the difference and publishes 0, so the next
  wrap forces the short field — the right behaviour, reached with no
  special case. No property is broken. **Status handling, decided on
  correctness grounds (Francesco's §4):** the repository holds two
  precedents — `am_memory.c` discards statuses under a written
  structural-unreachability argument, `am_bus.c` propagates every one.
  The setter fails only on NULL or an uninitialized clock, both
  rejected at `am_bus_init`, so the failure is structurally
  unreachable here too; the status is nevertheless PROPAGATED, because
  this function's other call (`am_timing_tick`, same two failure modes,
  same unreachability) propagates on the very next line, and one
  function with two treatments of the same unreachable failure is a
  reader's puzzle. Under C-R2 the branch runs only on a change, so cost
  plays no part in the choice. The bus is the one component that
  already holds both pointers non-const for exactly this purpose (it
  ticks both; ADR-0015 E3's wiring). **This amends ADR-0015 Decision 4's
  per-CCK order (*attempt 1: B-1*), which becomes: (0) the bus publishes
  BPLCON0's LACE to the clock; (1) Timing (`am_timing_tick`: cck, hpos,
  vpos, frame — and now the two flops); (2) every clocked participant
  in the AHRM's historical priority order; (3) the CPU's pending access
  is tested.** Step (0) is a participant READ ahead of the tick, and it
  does not weaken Decision 4's "participants' state is current by
  construction" convention: nothing observes the machine between (0)
  and (1), the read consumes a register value that was final at the end
  of the previous colour clock (every writer — the CPU's access after
  its grant, or a Copper MOVE inside the previous `am_chipset_tick` —
  ran before this entry), and the value is consulted only at a wrap
  (C-IL1). **Ordering, stated exactly (*attempt 1: C-2*):** the value
  any tick consumes is BPLCON0's LACE as of the instant before that
  tick — there is no latency — which is why a BPLCON0 write landing on
  the LAST colour clock of a field, by either writer, is seen by that
  field's wrap: the next `enter_one_cck` publishes first and its tick
  IS the wrap.
- Why not the alternatives (*attempt 1: C-1, C-3*): (a) a parameter on
  `am_timing_tick` — fifteen call sites, `am_bus.c` and fourteen in four
  frozen suites (`test_timing_master_clock.c` ×7, `test_memory_map.c`
  ×4, `test_esync_access.c` ×2, `test_audio_dma.c` ×1), for a value
  that is 0 at every one of them; (b) a non-const timing pointer in the
  chipset so the BPLCON0 write handler could set it — breaks ADR-0013
  D3(d)'s "Timing owns the clock" boundary as ADR-0015 E3 wired it
  (`const struct am_timing *` everywhere but the bus), for one bit;
  (c) the machine layer — the machine does not tick, the bus does; (d)
  the clock reading the chipset — a dependency from the clock to a
  participant, the wrong direction for the component everything else
  is timed by; (e) publishing once per LINE (at `hpos == 0`) instead of
  once per colour clock — 1/227 of the cost, but it invents a latency
  the corpus does not state: a write landing after hpos 0 of a field's
  last line would reach the clock one field late, and C-IL1 would then
  rest on a second, unsourced rule about which line of the field a
  write must precede; **(f) unconditional per-colour-clock publication
  (this ADR's own text before ratification) versus publish-on-change —
  Francesco's condition C-R2 chose publish-on-change, and the property
  verification above shows it loses nothing: the comparison is one
  inline read and one integer compare per colour clock, the setter
  runs only on a change, and every property (i)–(vi) holds.** Comparing
  before every tick is the design with no invented latency and no
  unconditional call on the hottest path. **Cost, weighed against the recorded precedent
  (`am_bus.c`'s `cpu_slot_is_eligible`, which chose a macro over a
  cross-module call inside the denial loop):** step (0) is two direct
  calls per colour clock on a path that already makes two heavier ones
  (the tick and the whole chipset tick); Performance is fifth in §7.3's
  order and Historical Fidelity first; the getter is an inline read of
  one scalar (the siblings' shape above) and the setter a branch-light
  leaf function. If a bare-metal measurement ever shows the setter to
  matter, that is a later, measured change, not a pre-emptive one.
  **Step (0) has no bypass (*attempt 2: O-5*):** `src/` holds exactly
  one `am_timing_tick` call, in `enter_one_cck`, and every
  time-advancing entry of the bus routes through it — so the
  publication precedes EVERY tick, which is what makes the "no
  latency" statement above complete rather than usual. Every
  pre-R0431 bench (a bare `am_timing_t` with no bus) keeps its
  posture — no BPLCON0, no LACE, `lace` 0 forever — and obligation 9's
  own bench sets `lace` through the setter deliberately (*attempt 2:
  C-6*).
- **ADR-0025 Alternative C, the mirror image, confronted (*attempt 2:
  C-10*).** ADR-0025 rejected "cache hpos/vpos into chipset state each
  tick" for "state duplication of the master clock (§15.6 — one owner),
  and a stale-by-one-CCK read hazard". `lace` is that shape reflected:
  a participant's register bit mirrored into the clock each colour
  clock. It differs in the four ways that matter: the mirror is
  refreshed unconditionally on every colour clock, so it cannot drift
  (which is also alternative (e)'s real defect); it has no public
  reader, so no second source of truth is exposed; the clock never
  DECIDES the value, only consumes it at the wrap; and the direction is
  participant → clock INPUT, not clock-state duplication. The hardware
  has the same copy (D1's node0022 point).
- **ADR-0013's pre-commitment, confronted (*attempt 1: B-2*).** ADR-0013's
  Future implications say interlace and H-1 "are revisited by the
  Custom Chipset milestone's Agnus/beam-counter work, through an
  explicit line-count interface on `am_timing_t`, never a hidden flag."
  The interface this ADR ships is explicit in all three directions:
  the INPUT is a named setter (`am_timing_set_interlace`); the LINE
  COUNT is the existing §15.7 query `am_timing_lines_per_frame`, whose
  contract is re-documented as "the CURRENT FIELD's line count" (it was
  "this standard's", and the two were the same number until now); and
  the FIELD TYPE is a new §15.7 query, `am_status_t
  am_timing_field_is_long(const am_timing_t *, int *out)`, so that a
  caller can ask which field the count belongs to instead of inferring
  it. `lof` is therefore not a hidden flag: it has a public reader, and
  the chipset's VPOSR composition uses that reader (D4) rather than the
  struct field. The line flop `long_line` has no separate reader
  because `am_timing_line_length` already answers the question it
  carries. The ADR-0013 bullet is annotated in place, dated, as
  satisfied.

### D4 — VPOSR bit 15 from the flop; VPOSW/VHPOSW still unclaimed

`am_chipset_beam_read`'s VPOSR composition obtains the field type
through `am_timing_field_is_long` (D3's new query; a non-OK status
propagates, as the function already propagates its own) and ORs it into
bit 15 in place of the literal `AM_CHIPSET_VPOSR_LOF`, which is removed
together with the I-6 comment block (replaced by a short pointer to this
ADR and the record). The composition's own comment sentence "the
literal 313 being unreachable in a 312-line model, one line, stated"
goes false and is rewritten (*attempt 1: C-13*). The chip-ID field (I-8) and V8 are unchanged. Because the
tick runs before every participant, the flop already holds the new
field's value when VERTB latches at (hpos 0, vpos 0) and when a program's
subsequent VPOSR read lands — F-IL8's protocol works as written. VPOSW
and VHPOSW remain unclaimed (ADR-0025 D4): the mechanism never writes
the counters; the trigger "a real consumer, or the interlace work"
narrows to "a real consumer" in the two places that state it
(`am_memory.h`, the R0409 suite's message — a claim correction, D6).

### D5 — Conventions (owner R0431/this ADR; trigger)

C-IL1 (LACE sampled at the wrap only), C-IL2 (the first field after the
wrap that finds LACE = 1 is long — order sourced by node004D, anchoring
conventional), C-IL3 (LACE = 0 at a wrap forces the flop to 0; a long
field in progress completes), C-IL4 (the line flop resets 0 and runs
free on both standards — H-1's phase stays open under H-1's own
trigger), C-IL5 (`frame` counts fields). Triggers as the Gate 0 table.
All five go to the state file's register at ratification, verbatim.
*(Attempt 2's B-3 had this revision add a C-IL6 for the POT counter's
wrap in a 263-line field; attempt 3 struck it: the wrap is SOURCED —
node0186, verbatim: "Nothing in the system prevents the counters from
overflowing (wrapping past a count of 255)" — and already ratified by
ADR-0033, so it is a consequence with an existing owner, recorded
under Consequences, not a convention of this ADR's.)*

### D6 — Gate 3 bounds and Gate 4 obligations

**Files Gate 3 may touch:** `include/aminds/am_timing.h` (D1's three
fields; D3's setter and `am_timing_field_is_long`; the frame-length
note at its lines 87–89 — "Interlaced long fields … are chipset state
and are out of scope until the Custom Chipset milestone" — both halves
of which go false, and the per-frame-totals paragraph at 91–95, which
must be scoped to the SHORT field because a 263-line field is 132/131
lines, not 131/131 — *attempt 1: C-10*); `src/machine/am_timing.c` (D1,
D2, D3's setter and query; H-1's comment block — **re-worded, not
preserved (*attempt 1: C-5*)**: after this release the flop is declared
in `am_timing.h`, reset in `am_timing_reset`, toggled in
`am_timing_tick` and consulted in `current_line_length`, so the block
stays the single place that STATES the convention and each of the
other three sites points at it; the "SINGLE home" sentence is rewritten
to say exactly that); `src/machine/am_bus.c` (the one call and its
status check); `include/aminds/am_bus.h` (its "THE PER-CCK ORDER, and
no other (ADR-0015 Decision 4)" transcription gains step (0) — *attempt
1: B-1*); `include/aminds/am_chipset.h` (the accessor's declaration;
the opener's "What is still missing is interlace timing and physical
output" → physical output; LACE out of the stored-not-consumed
sentence; the `den_done_vpos` comment's "912/908 alternating on NTSC
with the long line at ODD vpos" — a second spelling of H-1's phase,
true only under LACE = 0, re-worded to name the flop — *attempt 1:
B-5.3*); `src/machine/am_chipset.c` (the accessor; the VPOSR
composition and its 313 sentence; the I-6 block; the engine-order
comment if it names timing's inputs); `include/aminds/am_memory.h` (the
VPOSW trigger sentence); `src/hal/rpi4/main.c` (the `sizeof(am_machine_t)`
assertion — `am_timing_t` grows from 24 to 32 bytes, so the figure
moves by 8; the RP2040 tree carries no such assertion); a new
`tests/machine/test_interlace_timing.c` and its `CMakeLists.txt` rows;
**two state files** — `CUSTOM_CHIPSET_MILESTONE_STATE.md` and
`CORRECTNESS_CAMPAIGN_STATE.md` (H-1's full-text row, *attempt 1: B-5.5,
C-11*) — and the release folder; the ADRs named in the Amends list, in
place and dated. **Claim corrections to frozen suites, each named
(*attempt 1: B-5*):** `tests/machine/test_denise_playfield.c` — the
"LOF = 0, PERMANENTLY … stays so until the interlace release" assertion
becomes a field-aware one (the listing sets LACE within its first
instructions, so every field from the first wrap after that write
alternates; the harness reads VPOSR in some field N ≥ 1 and targets
frame + 2, the same parity, so the two assertions move together) and
the BPL1PT and 640-pixel shape oracles become field-dependent (`$20000`
+ 160j on a long field, `$20050` + 160j on a short one — F-IL8 iii);
its header's "INTERLACE, LOF, LACE. Its own release" exclusion line
updated; `tests/machine/test_denise_collisions.c` — the same exclusion
line at its line 114; `tests/machine/test_agnus_skeleton.c` — the VPOSW
message "a real consumer or the interlace work" → "a real consumer",
AND its three citations of I-6 as a live interpretation (the header
comment "with LOF = 0 (I-6)", the `expected_vposr` helper's "LOF - I-6,
constant 0", the VPOSR message "LOF 0 (I-6)") re-worded to "LOF 0 — the
short field, ADR-0040" (the assertions themselves stay green: the suite
never sets LACE); `tests/machine/test_timing_master_clock.c` — no
assertion changes (every one runs on a bare `am_timing_t`, `lace` 0
forever), and **a rule rather than a count (*attempt 2: C-1*): every
comment and every assertion message in that suite that names H-1 or
"odd vpos"/"odd lines" as the MECHANISM of the NTSC line length (the
header block, the closed-form oracle's comment, the future-work line,
and the NTSC tick-semantics group's messages — at least a dozen sites)
is re-worded to the flop with the same reset phase; each stays true of
the outcome and is corrected about the cause**; its closed-form oracle
stays parity-based on purpose, as obligation 1 says;
`tests/machine/test_denise_sprites.c` (*attempt 2: B-1*) — it carries
its own copy of node02CD's hires listing (`k_hires`, BPLCON0 `$9204`)
and runs it in its group 10; its header's "the Display Representation
is byte-identical to R0427's for the three listings" is re-worded to
"for the two non-interlaced listings, and for the hires listing on
short fields"; its hires assertions are field-independent and stay as
written — `no_sprite_anywhere` holds on either arm and line 100 is
reachable in a field of either length — stated there in one sentence.
**No other frozen suite changes.** **Two further live sites inside
`src/machine/am_chipset.c`, reachable only by the constants (*attempt
2: B-3*):** CC-21's reasoning "any VSTOP >= 312, or VSTOP < VSTART" is
re-worded to "any VSTOP beyond the current field's last line" (312 is
the PAL SHORT field's count; VSTOP = 312 is a displayed line in a long
field); and the POT stage's sourced identity "262 − 7 = 255 … WHY the
manual can promise the counter cannot overflow within the span of a
single screen" gains one sentence (ADR-0033 as amended by R0431,
*attempt 3*): the counter free-runs, one increment per line boundary
after the discharge window, wrapping past 255 as node0186 states and
ADR-0033 ratified; the 262 − 7 = 255 identity is the NTSC short
field's coincidence, and in a 263-line field the 256th boundary lands
in-screen — as it already does on PAL (312 − 8 = 304). **Two sweep hits verified harmless
and left as written (*attempt 1: C-9*):** `tests/machine/test_copper.c`'s
Copper MOVE of `$1234` to BPLCON0 (the repository's only other LACE = 1
write — the machine is recomposed per group and the assertion runs
sixteen colour clocks later inside one line, so no wrap occurs) and
**`tests/machine/test_ports.c`'s two "263" hits are NOT false positives
(*attempt 3: B-3* corrected this disposition, which had called them a
sprite-position sum): both sit in its open-input test — the comment
"NTSC does not wrap in-screen (7+256 = 263 > 262)" and the message "it
has NOT wrapped in-screen (it would need a 263rd boundary)" — and both
become claim corrections, "under LACE = 0" (the assertions stay green:
the suite writes BPLCON0 nowhere, its only `0x0100` hits being POTGOR's
DATLX mask, so its fields remain 262/312).** Gate 3 SWEEPS the repository for `interlac`, `LOF`, `LACE`,
`313`, `263`, `long_line`, `vpos & 1`, **the parity spellings the
first list cannot reach — `odd vpos`, `long line`, `short line`, `long
field`, `short field`, `parity`, `I-6`** (*attempt 1: B-5*), **and the
release's own constants and its enabling values — `312`, `262`,
`BPLCON0` with a bit-2 check on every literal written to it, `$9204`,
`$1234`**, (*attempt 2: B-3*), **and two more (Francesco's §4): `frame`
used as a temporal proxy — C-IL5 changes what it counts, and under
LACE = 1 fields and frames diverge — and the literals `70824`/`70,824`
and `59605`/`59,605`, since `AM_TIMING_CCK_PER_FRAME_*` are re-documented
as the short field's and both numbers appear in suites and messages** —
and dispositions every hit in its notes
(the swept-not-enumerated rule; the list above is the expected set,
not the sweep). One hit is closed history and is left alone:
`CUSTOM_CHIPSET_MILESTONE_STATE.md`'s R0427 Gate 2 narrative ("the hires
listing's oracle derived (LOF = 0 branch …)") (*attempt 2: O-12*).
`include/aminds/am_timing.h`'s §15.7 sentence "Both leave `*out`
unmodified on error" becomes "All three" (*attempt 2: C-11*).
`docs/adr/0025-agnus-skeleton.md` joins the ADRs annotated in place
and dated (Decision 1's 313 clause, I-6, Decision 4, Alternatives C
and E).

**Obligations (Gate 4 oracles, each from the record):**

1. **LACE = 0 invariance:** `verify` green with every pre-R0431
   assertion unchanged except the named claim corrections; the PAL
   70,824 and NTSC 59,605 per-frame totals and the NTSC line pattern
   under LACE = 0 identical to R0430's (the flop and the parity
   coincide — F-IL3). The R0325 suite's closed-form oracle derives
   positions from `vpos` PARITY, deliberately not from the
   implementation, and keeps doing so: its continued agreement with the
   flop IS F-IL3's indistinguishability claim, checked by an oracle
   written before the claim existed (*attempt 2: O-10*).
2. **PAL alternation (node004D):** after a BPLCON0 write with bit 2 set,
   the field in progress ends at 312; the next has 313 lines and LOF =
   1; the next 312 and LOF = 0; and so on — lines counted by observing
   `vpos` wrap and cross-checked against `am_timing_lines_per_frame`.
3. **NTSC four-field pattern (node004D, verbatim as the oracle):**
   starting from the first short field after enabling, the four fields'
   last lines are short, long, long, short in that order ("short field
   ending on short line / long field ending on long line / short field
   ending on long line / long field ending on short line"), the field
   lengths 262/263/262/263, and the four fields total 238,875 CCK
   (2 × 525 × 227½). The starting point is well-founded for a FIRST
   enabling from reset, and after any even number of completed
   odd-length fields (*attempt 1: O-2*; *attempt 2: C-2* scoped it):
   from reset every pre-enable NTSC field is 262 lines, so the long
   field after enabling begins at an even total line count and the
   first short field after it at an odd one — exactly the condition for
   a 262-line field to end on a short line. After a prior interlace
   episode that completed an odd number of 263-line fields (obligation
   7's own scenario) the flop's field-start phase is inverted and the
   cycle is entered one position later; the four-field pattern is the
   same cycle either way, and the oracle states the phase condition
   rather than assuming reset. **A 263-line NTSC field is NOT a fixed
   CCK total** (Francesco's §4): it is 59,832 or 59,833 CCK depending
   on the line flop's phase at its first line; only the four-field
   total (238,875) is invariant, which is why this obligation asserts
   the cycle total and no implementer adds a per-field figure.
4. **LOF via the register (F-IL1, F-IL8):** VPOSR bit 15 read through
   the bus right after VERTB equals the new field's type; in a long PAL
   field VPOSR bit 0 and VHPOSR compose vpos 312 (V8 = 1, V7–V0 = 56).
5. **hires_playfield.asm's two arms (F-IL8):** run on the model's own
   68000, the listing loads BPL1PTH with `$20000` on long fields and
   `$20050` on short ones, and displayed line j's pixels follow ADR-0037
   D8.1's formula with byte offset 160j on long fields and 80 + 160j on
   short ones — the same listing R0427 runs, now exercising both arms.
6. **Per-field events (F-IL6):** the Copper's COP1LC restart, VERTB,
   CIA-A's TOD tick and the sprite CC-21 restart each occur exactly once
   per field of either length (a 313-line field has one of each) —
   while CIA-B's HSYNC-derived TOD, a per-LINE counter, ticks 313 times
   in a 313-line field: faithful, and besides LOF the one observable a
   program could use to tell the field lengths apart (*attempt 2:
   C-7*). **The CIA-B clause depends on hypothesis H-9** (the CIAs' TOD
   wiring — limb 1 verified, limb 2 corrected at R0404, residual: the
   TICK pin's physical origin, A500 schematics); the clause is asserted
   against the model's own HSYNC-derived wiring and is CONDITIONAL on
   H-9's residual, named here so the dependency is stated rather than
   built on (Francesco's §4).
7. **C-IL1/C-IL3:** LACE written mid-field changes nothing until the
   wrap; LACE cleared during a long field lets it complete at 313 and
   every subsequent field is 312 with LOF = 0.
8. **The 313th line through the Display Representation:** in a long PAL
   field the representation publishes a line with `vpos` 312, border
   colour throughout under the standard window ($2C81/$2CC1).
9. **Bench:** `am_timing_set_interlace` rejects NULL/uninitialized;
   `am_timing_reset` clears `lace`, `lof`, `long_line`; a bare PAL
   clock with `lace` set through the setter, ticked (312 + 313) × 227 =
   141,875 colour clocks, wraps exactly twice — after 312 lines and
   then after 313 (*attempt 1: C-4* corrected the count from 313 × 227,
   which sees one wrap) — and `am_timing_field_is_long` reads 0, 1, 0
   across the three fields; the clock alone, no chipset.
10. **Copper across fields (node005C's technique, as the node describes
    it — *attempt 1: C-7*):** a Copper list that, "just after the first
    line of the display", raises an interrupt to the 68000 (a MOVE
    setting INTREQ's COPER bit after a WAIT for that line); the 68000
    handler "change[s] the contents of the COP1LC location register to
    point to the second list"; "during the vertical blanking interval,
    COP1LC will be automatically reset" — i.e. the restart at the next
    field's (hpos 0, vpos 0) fetches from the swapped COP1LC, so the
    second list runs in the next field, on fields of both lengths.
11. **Per-component performance measurement (ratification condition
    C-R1).** At the end of Gate 4, execute the frozen R0375 method (same
    guest binary, same capture, diff against the committed golden
    `tests/execution/frozen/rulez68k.golden`) and record the resulting
    wall clock and Amiga-speed multiple in the release's validation
    report. Rationale, carried here as the condition asks: this
    release adds work to the hottest path in the machine — one inline
    read and one compare per colour clock, and under C-R2 a call only
    on change — 3,546,895 colour clocks per second of Amiga time. The
    earlier defence rested on §7.3 placing Performance fifth and on
    deferring measurement; that defence was sound at 7.45× and is not
    at the ~0.80× Francesco measured on 2026-09-03 without Denise:
    Manifest §4.5.1 and §17.7 make holding real time a HISTORICAL
    FIDELITY requirement, first in §7.3, and the Roadmap's
    per-component cadence measures after each component — this is the
    last component of the chipset work, so the measurement is owed
    here. **Execution boundary:** the R0375 method is the bare-metal
    measurement on the Raspberry Pi 4 (ARM generic timer, the UART
    capture), which is Francesco's alone (`CLAUDE.md`; Exec v1.4 §4.3
    "execution Francesco's alone"); Gate 4 therefore builds the image,
    records the host-side wall clock of the same frozen guest for
    context only, and HANDS OFF the target measurement with the exact
    R0375 capture and diff commands — the release freezes with his
    figure in the validation report, or with the hand-off recorded as
    outstanding and the freeze conditional on it, whichever he
    decides. Nothing else enters this release: no optimisation, no
    attribution work — the touched files are read for the
    unconditionally-ticked-engine pattern and any instance is NOTED in
    the Gate 3 notes and changed nowhere (§5.3, §33.3).

Mutations Gate 3 must catch, at minimum: `lof = lace ? !lof : 0` →
`lof = lace` (no alternation); base + `lof` → base (no 313); the flop
not toggled at the line wrap (parity restored) — obligation 3's pattern
fails; the flop toggled BEFORE the length comparison (the wrap then
uses the next line's length on every NTSC line — the likelier slip,
*attempt 2: C-9*) — obligation 1's NTSC totals fail; the setter call
placed after the tick (a one-field-late LACE) — obligation 7's "seen by
that field's wrap" fails; VPOSR still reading the literal; **the
publish-on-change comparison made against anything but the clock's own
`lace` — a shadow that is never refreshed, or the comparison dropped so
that LACE is published once and never again (C-R2's mutation, in the
form the no-shadow design takes)** — obligation 7's "LACE cleared →
short fields" fails; **a per-field NTSC CCK assertion in place of the
four-field total** — must be caught as a wrong oracle, not passed half
the time (Francesco's §4).

## Alternatives considered and rejected

- **(A) Keep vpos parity for the NTSC line length and accept the
  one-CCK-per-two-frames divergence under interlace.** Rejected: the
  corpus discriminates (F-IL3) and Historical Fidelity outranks the
  smaller diff (§7.3); the flop costs one byte and one toggle and is
  indistinguishable under LACE = 0.
- **(B) LOF toggling regardless of LACE ("the flop always runs; LACE
  only lengthens the field").** Rejected: node0045 calls LACE the
  flop's "auto toggle control bit", and a toggling LOF with LACE = 0
  would contradict I-6's ratified base (and F-IL2's two sources for the
  normal frame being the short field).
- **(C) Sample LACE continuously so a mid-field write shortens or
  lengthens the current field.** Rejected: unsourced (F-IL9 a), and it
  would let a register write move a field boundary the Copper and the
  sprites are already committed to; C-IL1 with its trigger instead.
- **(D) A long-field constant per standard in `am_timing.h`.**
  Rejected: no consumer; a second spelling of "base + 1" is the defect
  the E-period comment records having been bitten by.
- **(E) The five input-path alternatives of D3** (tick parameter,
  non-const chipset pointer, machine layer, clock reads chipset,
  per-line publication). Rejected there.

## Consequences

- The master clock has, for the first time, an input from a participant
  — one bit, carried by the bus, consulted only at the wrap. ADR-0013
  D1's "derived by the tick from per-standard historical constants"
  becomes "…constants and the field flop"; annotated in place.
- I-6 closes. Its ratified value survives as the flop's reset and
  forced value; its interpretive step is now corroborated by Table 3-13.
  The register row closes at Gate 5 with the same hardware-evidence
  trigger transferred to the flop's base ("the normal frame is the short
  field").
- H-1 stays open with unchanged content (the phase) and a changed
  carrier (a flop, reset 0); its row is re-worded, not closed — **in
  both state files** (*attempt 1: C-11*): `CORRECTNESS_CAMPAIGN_STATE.md`'s
  full-text row still gives the trigger as "Custom Chipset beam-counter
  work, or any primary-source statement", a trigger that has now fired
  twice (R0409, R0431) without discharging the phase; both rows are
  re-worded to the narrowed trigger `CUSTOM_CHIPSET_MILESTONE_STATE.md`
  already states — its row reads "phase: primary-source statement or
  hardware evidence" (*attempt 2: C-5* — quoted as it stands) — with
  the reason the milestone's work cannot
  discharge it: 262 is even, so under LACE = 0 the flop and the parity
  are indistinguishable and no beam-counter observation reaches the
  phase (F-IL3).
- The per-CCK order of ADR-0015 Decision 4 is amended (D3): step (0),
  the LACE publication, precedes the tick; `am_bus.h` transcribes the
  amended order.
- A Copper WAIT for VP 56 in a long PAL field: the comparison is `>=`
  on the eight-bit masked vertical count (node004D's own statement), so
  the condition holds continuously from vpos 56 to 255, fails from 256
  to 311, and is RE-SATISFIED at vpos 312 alone, whose low byte is 56;
  `cop_condition_met` already documents the same aliasing for 44/300 —
  a faithful consequence, recorded (*attempt 1: O-9*; *attempt 2: C-8*
  worded it exactly).
- The POT stage (*attempt 3: C-1, C-2*): R0431 extends to the NTSC
  long field the in-screen open-input wrap ADR-0033 already ratified
  and disclosed for PAL. No POT code changes; the effect is downstream
  of the clock change. The mechanism, stated as the model implements
  it: the counter free-runs, one increment per line boundary after the
  discharge window, and wraps 256 boundaries later wherever that lands
  — a 263-line NTSC field simply makes that boundary the field's own —
  as node0186 states ("Nothing in the system prevents the counters from
  overflowing (wrapping past a count of 255)") and ADR-0033 ratified;
  saturation would contradict that documented rule, not merely add an
  undocumented one (*attempt 3: O-1*). Owner and trigger are ADR-0033's
  own residual row (a source giving the PAL charge envelope, or
  hardware evidence); no second owner is created (*attempt 3: C-3*).
  Under LACE = 0 the 262 − 7 = 255 identity holds as before, and
  `test_ports.c` asserts it.
- The R0427 harness becomes a genuine interlace test: both arms of
  Commodore's listing execute.
- `sizeof(am_machine_t)` grows by the three bytes plus padding; the HAL
  assertion moves (host-side release, no bare-metal step).
- State-file rows at ratification, verbatim: **I-6 → CLOSED** ("I-6
  (LOF=0) | DISCHARGED at R0431: the literal is the field flop, reset 0
  (short); toggles under LACE from the next wrap | trigger for the base
  value (the normal frame is the short field): hardware evidence; owner:
  the milestone release flow"); **H-1** append, in both state files ("carrier changed at
  R0431: a free-running line flop (node004D's four-field pattern, F-IL3),
  reset 0 = R0325's phase convention; the phase itself remains
  conventional; trigger: a primary-source statement of the phase, or
  hardware evidence — the milestone's beam-counter work cannot reach it
  under LACE = 0, 262 being even"); **the R0427 LOF-arm row → CLOSED** ("both arms
  reachable since R0431"); **C-IL1–C-IL5** as D5.

## Future implications

- The Platform Output milestone consumes the half-line offset (F-IL4)
  and the 313th line; the Display Representation already carries the
  line's `vpos`.
- VPOSW/VHPOSW wait for a real consumer (ADR-0025 D4, narrowed).
- ECS (BEAMCON0's LOLDIS, VTOTAL, LOL readback) stays out of scope
  (Roadmap §12); node00A6's long = short + 1 is banked as corroboration.
- Every trigger above joins the hardware-trace track.
