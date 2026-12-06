# ADR-0040 — Interlace timing: LACE, the field flop (LOF) and the NTSC line flop in the master clock

- **Status:** **RATIFIED WITH CONDITIONS by Francesco, 2026-09-04**, in
  writing (`releases/R0431_Interlace_Timing/docs/PROMPT_1_Ratify_ADR0040.md`:
  "I ratify ADR-0040. The mechanism is accepted: the three flops … the
  field-length rule, the free-running NTSC line flop, and the VPOSR
  composition from the flop"), with his own independent arithmetic
  recorded there. The two conditions, **C-R1** (obligation 11: the
  release is measured with the frozen R0375 method) and **C-R2** (step
  (0) is publish-on-change, verified property by property in D3), are
  part of this text. **Implemented and FROZEN with R0431, 2026-09-04**
  (verify 28,205 / 0). This is the clean ratified text produced at
  Gate 5; the three Gate 2 attempts, the ratification note's
  observations and the Gate 3 annotations are recorded, in full and
  with their dates, in
  `releases/R0431_Interlace_Timing/docs/adr_history.md` and in the
  release folder's `gate2_review_attempt{1,2,3}.md` and
  `gate3_implementation_notes.md`. Nothing decided there is absent
  here; only the iteration is.
- **Date:** 2026-09-04.
- **Release:** R0431 (Interlace timing). Gate 0 record:
  `releases/R0431_Interlace_Timing/docs/research_gate0.md` — every
  F-ILn and C-ILn cited below is defined there; F-AGn are R0409's,
  F-DNn R0427's.
- **Model:** Gates 0–3 were configured on Opus (the user-level
  `~/.claude/settings.json` pins `"model": "opus"`; the project file
  carries no pin). For Gates 0 and 1 that is a Gate Model Policy rule-13
  deviation, recorded under rule 14 and not corrected by a re-run. Gate
  0's dependency analysis escalates Gates 2 and 3 to Opus in their own
  right.
- **Amends, in place and dated (applied at Gate 3):**
  - **ADR-0013** Decision 1 — the parenthesis "non-interlaced; interlace
    is Agnus state for the Custom Chipset milestone": the milestone
    arrived; the per-standard constants become the SHORT field's and
    the clock gains one input. Its Future-implications bullet
    ("revisited … through an explicit line-count interface on
    `am_timing_t`, never a hidden flag") is satisfied by D3/D4 and
    annotated so.
  - **ADR-0015** Decision 4 — the per-CCK order "in this order and no
    other" gains a step (0), the LACE publication, ahead of (1) Timing
    (D3). Decision 1 and E3, the wiring itself, are untouched.
  - **ADR-0025** — Interpretation I-6 DISCHARGED (the literal becomes
    the flop's value; the interpretive step becomes the flop's reset
    and forced value, corroborated by Table 3-13, F-IL2); Decision 1's
    parenthetical "the literal 313 is unreachable in a 312-line model"
    goes false (313 is reachable in a long PAL field); Decision 4 and
    Alternative E — VPOSW/VHPOSW's trigger narrows to "a real
    consumer"; Alternative C — confronted in D3.
  - **ADR-0026** Decision 6 — the LACE/I-6 deferral fires.
  - **ADR-0027** Decision 7 — node005C taken; no Copper change.
  - **ADR-0033** — the sentence that the NTSC 262 − 7 = 255 arithmetic
    "is *why* the manual can promise the counter 'cannot overflow within
    the span of a single screen'" is narrowed: the identity is a
    coincidence of the NTSC short field; the guarantee rests on
    node0188's charge envelope, and an open input is outside it by
    construction, as ADR-0033 already says for PAL's in-screen wrap.
  - **ADR-0037** — D2's LACE row; D8.1's "inherited by the interlace
    release" fact (the LOF = 1 arm is now reachable).
  - **ADR-0039** — Future implications.
  - ADR-0036, ADR-0038: not touched.
- **Ground truth:** AHRM node004D, node0045, node015F, node018A,
  node0069, node0085, node005C, node0074, node0022, node02CD; ECS
  node00A6 banked as corroboration only. Emu68/WinUAE not consulted.

## Context

Since R0325 the master clock (`am_timing_t`, ADR-0013 Decision 1)
produced a fixed frame per video standard — PAL 312 lines of 227 CCK,
NTSC 262 lines alternating 227/228 by the parity of `vpos` (hypothesis
H-1's convention, line 0 short) — and since R0409 VPOSR's LOF bit read
a constant 0 (interpretation I-6: the non-interlaced frame IS the short
field, "0=short frame"). R0410 brought BPLCON0 into the chipset with
LACE stored and not consumed, and named this release as the discharge
of both: "its timing effect (312/313 frame alternation and the LOF
toggle) is an `am_timing` change with no display path to observe it"
(ADR-0026 D6). The display path exists since R0427, and R0427's own
harness runs Commodore's hires_playfield.asm — an interlaced program
whose LOF = 1 arm had been unreachable ever since. The Denise phase
closed at R0429; this is the last item of the milestone's chipset work.

The corpus fixes (Gate 0): the two field lengths per standard, one line
apart, the short one being the normal frame (F-IL2, two independent
sources — node004D and node0085's Table 3-13); LOF's polarity (F-IL1,
three sources plus the listing); that LOF must already describe a field
at that field's first colour clock (F-IL8: read right after VERTB); and
— the one finding that reshapes an existing mechanism — that NTSC's
line alternation runs FREE across the field boundary, because node004D's
four-field pattern ("short field ending on short line / long field
ending on long line / short field ending on long line / long field
ending on short line") is reproducible only by a flop and not by `vpos`
parity (F-IL3, the derivation written out in the record). The corpus is
silent on when LACE is sampled and what a mid-field change does (F-IL9
→ C-IL1–C-IL3).

## Decisions

### D1 — State: three flops in the clock, reset 0

`am_timing_t` gains three `uint8_t` fields, placed last in the struct
in this order, all zeroed by `am_timing_init` and `am_timing_reset`:

- `lace` — the INTERLACE REQUEST, an input: the value of BPLCON0 bit 2
  as last published to the clock (D3). Not a decision of the clock's
  own; stored so that the wrap can consult it without reaching into the
  chipset. An Agnus-side copy of this bit is the hardware's own
  structure, not a modelling duplication: node0022's register summary
  writes BPLCON0 to BOTH chips ("BPLCON0 100 W A D( E )"; node0060
  "AD( E )"), and the beam counter LOF belongs to is Agnus's, which in
  this model is the clock (§15.6: the clock owns the counters, the
  chipset owns BPLCON0, `lace` is the published mirror of one bit and
  has no public reader of its own).
- `lof` — the FIELD FLOP: 1 while the current field is the long one
  (313 PAL / 263 NTSC lines), 0 while it is the short one. The bit
  VPOSR reports (D4). "Frame flop" is the register summary's own word
  for it (F-IL1).
- `long_line` — the NTSC LINE FLOP: 1 while the current line is the
  228-CCK one. Replaces the `vpos & 1` test in `current_line_length`
  (F-IL3). PAL never consults it (F-AG11: all lines 227).

Reset 0 for all three is the sourced power-up state for `lace` (F-IL5,
"reset on power up"), I-6's ratified reading for `lof` (the normal frame
is the short field — F-IL2, two sources), and H-1's inherited convention
for `long_line` (line 0 short; C-IL4 — the phase remains open, only its
carrier changes). Measured growth: `sizeof(am_timing_t)` 24 → 32,
`sizeof(am_machine_t)` 1,318,992 → 1,319,000 (three bytes of payload,
five of alignment); the HAL's static assertion states the new figure.

*[R0565, ADR-0040 Amendment A1, RATIFIED 2026-11-22: the power-on value of `lof` stays 0 (G3); VPOSW bit 15 now writes it (G1), so after Kickstart's write at field 105 every non-interlaced field is long.]*

### D2 — The lengths and the tick

- `frame_line_count(timing)` = the standard's base (312 / 262) + `lof`.
  The constants `AM_TIMING_LINES_PER_FRAME_*` and
  `AM_TIMING_CCK_PER_FRAME_*` keep their values and are re-documented as
  the SHORT field's; no long-field constant is added, because nothing
  in the machine consumes one (the tests derive the long field from
  `am_timing_lines_per_frame`, whose contract becomes "the current
  field's line count").
- `current_line_length(timing)` = 228 iff NTSC and `long_line`, else
  227.
- `am_timing_tick`, in order: advance `hpos`; at the line wrap toggle
  `long_line` (on both standards — the flop is the mechanism, PAL's
  non-consumption lives in `current_line_length`) and advance `vpos`;
  at the field wrap (`vpos == frame_line_count`) set `vpos` 0, increment
  `frame`, and update the field flop: `lof = lace ? lof ^ 1 : 0`. Each
  comparison is made BEFORE the flop it depends on changes, so the line
  wrap fires at the length of the line being left and the field wrap at
  the count of the field being left — the rule the tick already stated
  for lines, extended to both flops. The invariant `vpos <
  frame_line_count()` holds again on return for a separate reason: at
  the wrap `vpos` is 0 and every count is ≥ 262, and away from the wrap
  `lof` never changes.

  *[R0565, ADR-0040 Amendment A1: the field test moves under the line wrap as `vpos >= base + lof` (C-IL7), and the wrap rule becomes `lof = lace ? lof ^ 1 : lof` (C-IL3 re-decided: kept). "Away from the wrap `lof` never changes" no longer holds: VPOSW bit 15 writes it (G1).]*
- Consequences, stated: with `lace` 0 the tick is bit-for-bit R0430's
  (`lof` forced 0 at every wrap; `long_line` toggled 262 times per NTSC
  frame returns to its start, so line 0 is short every frame — F-IL3's
  indistinguishability argument); with `lace` 1 the fields alternate
  short/long from the next wrap (C-IL2), each field keeping the length
  it started with (C-IL1), and on NTSC the four-field pattern follows
  from the free-running flop with a total of 238,875 CCK per four fields
  (F-IL3). A single 263-line NTSC field is 59,832 or 59,833 CCK
  depending on the line flop's phase at its first line; only the
  four-field total is invariant. `frame` counts fields (C-IL5).

  *[R0565, ADR-0040 Amendment A1: no longer bit-for-bit R0430's once a program writes LOF through VPOSW - a non-interlaced wrap keeps the written flop (C-IL3 re-decided).]*

### D3 — The input path: the chipset publishes, the bus carries, the clock consumes

**The pieces.**

- `am_chipset.h`: `static inline int am_chipset_interlace_enabled(const
  am_chipset_t *chipset)` — BPLCON0 bit 2 (`AM_CHIPSET_BPLCON0_LACE`),
  nothing else. LACE moves from the header's "stored and not consumed"
  list to the consumed set. The shape and contract are those of its
  three siblings the bus already consumes once per colour clock
  (`am_chipset_bitplane_claims`, `am_chipset_copper_claims`,
  `am_chipset_blitter_claims`): a header inline reading one recorded
  scalar under "`chipset` must be non-NULL — the bus's own wire,
  established at `am_bus_init`", which rejects a NULL chipset; no NULL
  branch on the per-CCK path.
- `am_timing.h/.c`: `am_status_t am_timing_set_interlace(am_timing_t
  *timing, int enabled)` — stores `lace`; rejects NULL and
  uninitialized like every other entry point; advances nothing. And the
  §15.7 query `am_status_t am_timing_field_is_long(const am_timing_t *,
  int *out)` — the public reader of the field flop (all three queries
  leave `*out` unmodified on error).
- `am_bus.c`, `enter_one_cck` — **step (0), publish-on-change
  (ratification condition C-R2):**

  ```c
  if (am_chipset_interlace_enabled(bus->chipset) != bus->timing->lace) {
      status = am_timing_set_interlace(bus->timing,
                                       am_chipset_interlace_enabled(bus->chipset));
      if (status != AM_OK) { return status; }
  }
  ```

  followed by `am_timing_tick` and `am_chipset_tick` as before.

**The amended per-CCK order (ADR-0015 Decision 4):** (0) the bus
publishes BPLCON0's LACE to the clock when it differs from what the
clock holds; (1) Timing (`am_timing_tick`: cck, hpos, vpos, frame, the
two flops); (2) every clocked participant in the AHRM's historical
priority order; (3) the CPU's pending access is tested. Step (0) is a
participant READ ahead of the tick and does not weaken Decision 4's
"participants' state is current by construction" convention: nothing
observes the machine between (0) and (1); the read consumes a register
value that was final at the end of the previous colour clock — every
writer, the CPU's access after its grant or a Copper MOVE inside the
previous `am_chipset_tick`, ran before this entry; and the value is
consulted only at a wrap (C-IL1). Step (0) has no bypass: `src/` holds
exactly one `am_timing_tick` call, in `enter_one_cck`, and every
time-advancing entry of the bus routes through it.

**Ordering, exactly.** The value any tick consumes is BPLCON0's LACE as
of the instant before that tick — there is no latency — so a BPLCON0
write landing on the LAST colour clock of a field, by either writer, is
seen by that field's wrap: the next `enter_one_cck` publishes first and
its tick IS the wrap.

**Why the comparison is against the clock's own `lace` and not a shadow
copy in the bus.** Francesco's condition said "the bus holds a copy";
the substance — publish only on change — is kept and the shadow is
not: a shadow can disagree with the clock whenever the clock is reset
without it (`am_timing_reset` clears `lace`; `am_bus_reset` touches
bookkeeping only), and a shadow reading 1 while the clock reads 0 would
suppress the very publication that restores agreement. The clock's
field cannot disagree with itself. The bus already reads
`bus->timing->hpos` directly in `cpu_slot_is_eligible`, so the shape is
established.

**Verification that publish-on-change preserves every property this
decision claims (C-R2):** (i) *no invented latency* — preserved: after
step (0) of any colour clock `timing->lace` equals BPLCON0 bit 2 as of
the instant before that clock's tick, because the only instants at
which the two can differ follow a change of the bit or a reset of the
clock, and step (0) runs before every tick and publishes whenever they
differ — the property is equality at every colour clock, and it holds
by the comparison, not by the write frequency; (ii) *the defence
against ADR-0025 Alternative C* (below) — preserved on that same
invariant; (iii) *direction*, participant → clock input — unchanged;
(iv) *C-IL1*, consulted only at the wrap — unchanged; (v) *the amended
Decision 4 order* — unchanged, step (0) still precedes (1) on every
colour clock and merely writes only when needed; (vi) *the RESET
instruction* — a chipset-only reset clears BPLCON0 while the clock keeps
`lace` 1; the next step (0) sees the difference and publishes 0, so the
next wrap forces the short field, with no special case. No property is
broken.

**Status handling, decided on correctness grounds.** The repository
holds two precedents — `am_memory.c` discards statuses under a written
structural-unreachability argument; `am_bus.c` propagates every one.
The setter fails only on NULL or an uninitialized clock, both rejected
at `am_bus_init`, so the failure is structurally unreachable here too;
the status is nevertheless PROPAGATED, because this function's other
call (`am_timing_tick`, same two failure modes, same unreachability)
propagates on the very next line, and one function with two treatments
of the same unreachable failure is a reader's puzzle. Under C-R2 the
branch runs only on a change, so cost plays no part.

**Cost.** One inline read and one integer compare per colour clock; the
setter runs only on a change (in practice twice per program that uses
interlace). The recorded precedent for the hot path
(`cpu_slot_is_eligible`'s macro over a cross-module call) is respected
in kind: the getter is a header inline. The measurement this release
owes is obligation 11.

**ADR-0025 Alternative C, the mirror image, confronted.** ADR-0025
rejected "cache hpos/vpos into chipset state each tick" for "state
duplication of the master clock (§15.6 — one owner), and a
stale-by-one-CCK read hazard". `lace` is that shape reflected: a
participant's register bit mirrored into the clock. It differs in the
four ways that matter: the mirror is compared with its source before
every tick and corrected whenever they differ, so it cannot drift; it
has no public reader, so no second source of truth is exposed; the
clock never DECIDES the value, only consumes it at the wrap; and the
direction is participant → clock INPUT, not clock-state duplication.
The hardware has the same copy (D1's node0022 point).

**ADR-0013's pre-commitment, confronted.** ADR-0013's Future
implications say interlace and H-1 "are revisited by the Custom Chipset
milestone's Agnus/beam-counter work, through an explicit line-count
interface on `am_timing_t`, never a hidden flag." The interface this
ADR ships is explicit in all three directions: the INPUT is a named
setter; the LINE COUNT is the existing §15.7 query
`am_timing_lines_per_frame`, re-documented as the current field's; the
FIELD TYPE is the new §15.7 query `am_timing_field_is_long`, so a caller
can ask which field the count belongs to instead of inferring it. `lof`
is not a hidden flag: it has a public reader, and the chipset's VPOSR
composition uses that reader (D4). The line flop has no separate reader
because `am_timing_line_length` already answers the question it
carries.

**Alternatives for the input path, rejected:** (a) a parameter on
`am_timing_tick` — fifteen call sites, `am_bus.c` and fourteen in four
frozen suites (`test_timing_master_clock.c` ×7, `test_memory_map.c` ×4,
`test_esync_access.c` ×2, `test_audio_dma.c` ×1), for a value that is 0
at every one of them; (b) a non-const timing pointer in the chipset so
the BPLCON0 write handler could set it — breaks ADR-0013 D3(d)'s
"Timing owns the clock" boundary as ADR-0015 E3 wired it (`const struct
am_timing *` everywhere but the bus), for one bit; (c) the machine
layer — the machine does not tick, the bus does; (d) the clock reading
the chipset — a dependency from the clock to a participant, the wrong
direction for the component everything else is timed by; (e)
publishing once per LINE (at `hpos == 0`) — 1/227 of the comparisons,
but it invents a latency the corpus does not state: a write landing
after hpos 0 of a field's last line would reach the clock one field
late, and C-IL1 would then rest on a second, unsourced rule about which
line of the field a write must precede; (f) unconditional
per-colour-clock publication (this ADR's own text before ratification)
— C-R2 chose publish-on-change, and the verification above shows it
loses nothing. Every pre-R0431 bench (a bare `am_timing_t` with no bus)
keeps its posture — no BPLCON0, no LACE, `lace` 0 forever; obligation
9's own bench sets `lace` through the setter deliberately.

### D4 — VPOSR bit 15 from the flop; VPOSW/VHPOSW still unclaimed

`am_chipset_beam_read`'s VPOSR composition obtains the field type
through `am_timing_field_is_long` (a non-OK status propagates, as the
function already propagates its own) and ORs it into bit 15 in place of
the literal `AM_CHIPSET_VPOSR_LOF`, which is removed together with the
I-6 comment block (replaced by a pointer to this ADR and the record).
The chip-ID field (I-8) and V8 are unchanged; the sentence that 313 was
unreachable in a 312-line model is rewritten — in a long PAL field VPOSR
bit 0 and VHPOSR compose vpos 312 (V8 = 1, V7–V0 = 56). Because the
tick runs before every participant, the flop already holds the new
field's value when VERTB latches at (hpos 0, vpos 0) and when a
program's subsequent VPOSR read lands — F-IL8's protocol works as
written. VPOSW and VHPOSW remain unclaimed (ADR-0025 D4): the mechanism
never writes the counters; the trigger "a real consumer, or the
interlace work" narrows to "a real consumer" in the two places that
stated it (`am_memory.h`, the R0409 suite's message).

*[R0565, ADR-0040 Amendment A1 / ADR-0025 Amendment A1, RATIFIED 2026-11-22: VPOSW's bit 15 is claimed (it writes the frame flop, G1); V8 and VHPOSW stay unclaimed.]*

### D5 — Conventions (owner R0431/this ADR; trigger)

| id | convention | trigger |
|---|---|---|
| C-IL1 | LACE is sampled at the field wrap only; the field in progress keeps the length it began with | a hardware trace of a mid-field BPLCON0 write shortening/lengthening the current field |
| C-IL2 | the first field after the wrap that finds LACE = 1 is LONG (LOF 0 → 1); thereafter the flop toggles at every wrap — order sourced by node004D ("312, then 313"), anchoring to the wrap conventional | hardware evidence of the opposite first field *[R0565, ADR-0040 A1: rule unchanged; its phase follows the written flop - after Kickstart's VPOSW write LOF is 1, so the first interlaced field is SHORT (G2's consequence)]* |
| C-IL3 | at a wrap that finds LACE = 0 the flop is forced to 0 (short); a long field in progress completes at 313/263 | hardware evidence *[R0565, ADR-0040 A1: **RE-DECIDED** - at a wrap that finds LACE = 0 the flop KEEPS its value; a RESET instruction does not change it; power-on and `am_timing_reset` give 0 (his Q3 a, G4 a). New with A1: **C-IL7**, the field-end test is made at each line wrap as `vpos >= base + lof`]* |
| C-IL4 | the NTSC line flop resets to 0 (line 0 of frame 0 short — H-1's inherited convention, now the flop's reset value) and runs free across every wrap on both standards; PAL never consults it | H-1's own trigger: a primary-source statement of the phase, or hardware evidence |
| C-IL5 | `am_timing_t.frame` counts FIELDS (one increment per wrap of either length) | — (a naming convention, disclosed in the header) |

All five are rowed in the live register at the freeze, verbatim. The
POT counter's wrap in a 263-line field is NOT a convention of this
ADR's: it is sourced (node0186: "Nothing in the system prevents the
counters from overflowing (wrapping past a count of 255)") and already
ratified by ADR-0033 — see Consequences.

### D6 — Gate 3 bounds and Gate 4 obligations

**Files Gate 3 may touch.** `include/aminds/am_timing.h` (D1's fields;
D3's setter and query; the frame-length note — "Interlaced long fields …
are chipset state and are out of scope until the Custom Chipset
milestone", both halves now false — and the per-frame-totals paragraph,
scoped to the SHORT field because a 263-line field is 132/131 lines;
the §15.7 "Both" → "All three"); `src/machine/am_timing.c` (D1, D2, D3;
H-1's comment block re-worded: the flop is declared in the header,
reset in `am_timing_reset`, toggled in the tick and consulted in
`current_line_length`, so the block is the single place that STATES the
convention and the other three sites point at it); `src/machine/am_bus.c`
(step (0)); `include/aminds/am_bus.h` (the "THE PER-CCK ORDER, and no
other (ADR-0015 Decision 4)" transcription gains step (0));
`include/aminds/am_chipset.h` (the accessor and its macro; the opener's
"What is still missing is interlace timing and physical output" →
physical output; LACE out of the stored-not-consumed sentence; the
`den_done_vpos` comment's "long line at ODD vpos" re-worded to the
flop); `src/machine/am_chipset.c` (the VPOSR composition and its 313
sentence; the I-6 block; CC-21's "any VSTOP >= 312" → "any VSTOP beyond
the current field's last line"; the POT stage's comment gains the
ADR-0033-as-amended sentence; any engine-order comment naming timing's
inputs); `include/aminds/am_memory.h` (the VPOSW trigger sentence);
`src/hal/rpi4/main.c` and `mmu.h` (the `sizeof(am_machine_t)` figure,
stated in both on `main.c`'s own instruction); a new
`tests/machine/test_interlace_timing.c` and its `CMakeLists.txt` rows;
the release folder; the ADRs named in the Amends list, in place and
dated; the two state files at Gate 5 (`CUSTOM_CHIPSET_MILESTONE_STATE.md`
and `CORRECTNESS_CAMPAIGN_STATE.md`, H-1's full-text row).

**Claim corrections to frozen suites, each named.**
- `tests/machine/test_denise_playfield.c` — ASSERTION rewrites (a change
  to validated behaviour, its own line in the release document): the
  "LOF = 0, PERMANENTLY … stays so until the interlace release"
  assertion becomes field-aware, and the BPL1PT and 640-pixel shape
  oracles of node02CD's hires listing become field-dependent (`$20000`
  + 160j on a long field, `$20050` + 160j on a short one — F-IL8 iii);
  the header's exclusion line; its NTSC line-length message naming vpos
  parity as the mechanism.
- `tests/machine/test_denise_sprites.c` — its own copy of the hires
  listing runs in group 10; the header's "byte-identical to R0427's for
  the three listings" → "for the two non-interlaced listings, and for
  the hires listing on short fields"; its hires assertions are
  field-independent and stay as written.
- `tests/machine/test_denise_collisions.c` — the exclusion line.
- `tests/machine/test_agnus_skeleton.c` — the VPOSW message → "a real
  consumer"; the three citations of I-6 as a live interpretation → "LOF
  0 — the short field, ADR-0040" (the assertions stay green; the suite
  never sets LACE).
- `tests/machine/test_timing_master_clock.c` — no assertion changes
  (every one runs on a bare `am_timing_t`, `lace` 0 forever); as a
  rule, every comment and message naming H-1 or "odd vpos"/"odd lines"
  as the MECHANISM of the NTSC line length is re-worded to the flop
  with the same reset phase; its closed-form oracle stays parity-based
  on purpose (obligation 1).
- `tests/machine/test_ports.c` — its two open-input "263" claims
  ("NTSC does not wrap in-screen (7+256 = 263 > 262)"; "it would need a
  263rd boundary") gain "under LACE = 0"; the assertions stay green
  (the suite writes BPLCON0 nowhere).
- No other frozen suite changes. Verified harmless and left as written:
  `tests/machine/test_copper.c`'s Copper MOVE of `$1234` to BPLCON0 (the
  repository's only other LACE = 1 write; the assertion runs sixteen
  colour clocks later inside one line, no wrap occurs).

**The sweep.** Gate 3 sweeps the repository for `interlac`, `LOF`,
`LACE`, `313`, `263`, `long_line`, `vpos & 1`; the parity spellings —
`odd vpos`, `long line`, `short line`, `long field`, `short field`,
`parity`, `I-6`; the release's own constants and enabling values —
`312`, `262`, `BPLCON0` with a bit-2 check on every literal written to
it, `$9204`, `$1234`; `frame` used as a temporal proxy (C-IL5 changes
what it counts); and the literals `70824`/`70,824`, `59605`/`59,605` —
and dispositions every hit in its notes. The lists above are the
expected set; the sweep is the authority. Closed history is left alone
(the R0427 Gate 2 narrative in the state file).

**Obligations (Gate 4 oracles, each from the record).**

1. **LACE = 0 invariance:** `verify` green with every pre-R0431
   assertion unchanged except the named claim corrections; the PAL
   70,824 and NTSC 59,605 per-frame totals and the NTSC line pattern
   under LACE = 0 identical to R0430's. The R0325 suite's closed-form
   oracle derives positions from `vpos` PARITY, deliberately not from
   the implementation, and keeps doing so: its continued agreement with
   the flop IS F-IL3's indistinguishability claim.
2. **PAL alternation (node004D):** after a BPLCON0 write with bit 2 set,
   the field in progress ends at 312; the next has 313 lines and LOF =
   1; the next 312 and LOF = 0; and so on — lines counted by observing
   `vpos` wrap and cross-checked against `am_timing_lines_per_frame`.
3. **NTSC four-field pattern (node004D, verbatim as the oracle):**
   starting from the first short field after enabling, the four fields'
   last lines are short, long, long, short in that order, the field
   lengths 262/263/262/263, and the four fields total 238,875 CCK
   (2 × 525 × 227½) — the cycle total, never a per-field figure. The
   starting point is well-founded for a first enabling from reset and
   after any even number of completed odd-length fields: from reset
   every pre-enable NTSC field is 262 lines, so the long field after
   enabling begins at an even total line count and the first short
   field after it at an odd one. After an odd number of completed
   263-line fields the phase is inverted and the same cycle is entered
   one position later; the oracle states the phase condition rather
   than assuming reset.
4. **LOF via the register (F-IL1, F-IL8):** VPOSR bit 15 read through
   the bus right after VERTB equals the new field's type; in a long PAL
   field VPOSR bit 0 and VHPOSR compose vpos 312 (V8 = 1, V7–V0 = 56).
5. **hires_playfield.asm's two arms (F-IL8):** run on the model's own
   68000, the listing loads BPL1PTH with `$20000` on long fields and
   `$20050` on short ones, and displayed line j's pixels follow ADR-0037
   D8.1's formula with byte offset 160j on long fields and 80 + 160j on
   short ones.
6. **Per-field events (F-IL6):** the Copper's COP1LC restart, VERTB,
   CIA-A's TOD tick and the sprite CC-21 restart each occur exactly once
   per field of either length; CIA-B's HSYNC-derived TOD, a per-LINE
   counter, ticks 313 times in a 313-line field — faithful, and besides
   LOF the one observable a program could use to tell the field lengths
   apart. The CIA-B clause depends on hypothesis H-9 (the CIAs' TOD
   wiring; residual: the TICK pin's physical origin) and is asserted
   CONDITIONAL on it.
7. **C-IL1/C-IL3:** LACE written mid-field changes nothing until the
   wrap, and a write on a field's LAST colour clock is seen by that
   wrap; LACE cleared during a long field lets it complete at 313 and
   every subsequent field is 312 with LOF = 0.
8. **The 313th line through the Display Representation:** in a long PAL
   field the representation publishes a line with `vpos` 312, border
   colour throughout under the standard window ($2C81/$2CC1).
9. **Bench:** `am_timing_set_interlace` rejects NULL/uninitialized;
   `am_timing_reset` clears `lace`, `lof`, `long_line` from a dirty
   state; a bare PAL clock with `lace` set through the setter, ticked
   (312 + 313) × 227 = 141,875 colour clocks, wraps exactly twice —
   after 312 lines and then after 313 — and `am_timing_field_is_long`
   reads 0, 1, 0 across the three fields; the clock alone, no chipset.
10. **Copper across fields (node005C's technique, as the node describes
    it):** a Copper list that, "just after the first line of the
    display", raises an interrupt to the 68000 (a MOVE setting INTREQ's
    COPER bit after a WAIT for that line); the 68000 handler "change[s]
    the contents of the COP1LC location register to point to the second
    list"; "during the vertical blanking interval, COP1LC will be
    automatically reset" — the restart at the next field's (hpos 0,
    vpos 0) fetches from the swapped COP1LC, so the second list runs in
    the next field, on fields of both lengths.
11. **Per-component performance measurement (ratification condition
    C-R1).** At the end of Gate 4, execute the frozen R0375 method (same
    guest binary, same capture, diff against the committed golden
    `tests/execution/frozen/rulez68k.golden`) and record the resulting
    wall clock and Amiga-speed multiple in the release's validation
    report. Rationale: this release adds work to the hottest path in
    the machine — one inline read and one compare per colour clock,
    3,546,895 of them per second of Amiga time — and the earlier defence
    (Performance fifth in §7.3; measure later) was sound at 7.45× and is
    not at the ~0.80× Francesco measured on 2026-09-03 without Denise:
    Manifest §4.5.1 and §17.7 make holding real time a HISTORICAL
    FIDELITY requirement, first in §7.3, and the Roadmap's
    per-component cadence measures after each component — this is the
    last component of the chipset work. Execution boundary: the R0375
    method is the bare-metal measurement on the Raspberry Pi 4, which
    is Francesco's alone; Gate 4 builds the image, records the host wall
    clock of the same frozen guest for context only, and hands off the
    target measurement with the exact R0375 capture and diff commands.
    Nothing else enters this release: no optimisation, no attribution
    work — any unconditionally-ticked engine noticed in the touched
    files is noted in the Gate 3 notes and changed nowhere (§5.3,
    §33.3).

**Mutations Gate 3 must catch, at minimum:** `lof = lace ? !lof : 0` →
`lof = lace` (no alternation); base + `lof` → base (no 313); the flop
not toggled at the line wrap (parity restored); the flop toggled BEFORE
the length comparison (the wrap then uses the next line's length on
every NTSC line); the setter call placed after the tick (a
one-field-late LACE); VPOSR still reading the literal; the
publish-on-change comparison made against anything but the clock's own
`lace` — a shadow never refreshed, or the comparison dropped so that
LACE is published once and never again; a per-field NTSC CCK assertion
in place of the four-field total, caught as a wrong oracle.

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
- **(E) The six input-path alternatives of D3** (tick parameter,
  non-const chipset pointer, machine layer, clock reads chipset,
  per-line publication, unconditional per-CCK publication). Rejected
  there.
- **(F) Saturate the POT counter at 255 instead of letting it wrap in a
  263-line field.** Rejected: it would contradict node0186's documented
  rule ("Nothing in the system prevents the counters from
  overflowing"), not merely add an undocumented one; ADR-0033 already
  ratified the wrap.

## Consequences

- The master clock has, for the first time, an input from a participant
  — one bit, carried by the bus, published on change, consulted only at
  the wrap. ADR-0013 D1's "derived by the tick from per-standard
  historical constants" becomes "…constants and the field flop";
  ADR-0015 D4's per-CCK order gains step (0); both annotated in place.
- I-6 closes. Its ratified value survives as the flop's reset and
  forced value; its interpretive step is corroborated by Table 3-13.
  The register row closes with the hardware-evidence trigger transferred
  to the flop's base ("the normal frame is the short field").
- H-1 stays open with unchanged content (the phase) and a changed
  carrier (a flop, reset 0); its row is re-worded, not closed, in both
  state files, with the narrowed trigger `CUSTOM_CHIPSET_MILESTONE_STATE.md`
  already states ("phase: primary-source statement or hardware
  evidence") and the reason the milestone's beam-counter work cannot
  discharge it: 262 is even, so under LACE = 0 the flop and the parity
  are indistinguishable and no beam-counter observation reaches the
  phase (F-IL3).
- A Copper WAIT for VP 56 in a long PAL field: the comparison is `>=`
  on the eight-bit masked vertical count (node004D's own statement), so
  the condition holds continuously from vpos 56 to 255, fails from 256
  to 311, and is RE-SATISFIED at vpos 312 alone, whose low byte is 56;
  `cop_condition_met` already documents the same aliasing for 44/300 —
  a faithful consequence.
- The POT stage: R0431 extends to the NTSC long field the in-screen
  open-input wrap ADR-0033 already ratified and disclosed for PAL. No
  POT code changes; the effect is downstream of the clock change. The
  counter free-runs, one increment per line boundary after the
  discharge window, and wraps 256 boundaries later wherever that lands
  — a 263-line NTSC field simply makes that boundary the field's own —
  as node0186 states and ADR-0033 ratified. Owner and trigger are
  ADR-0033's own residual row; no second owner is created. Under LACE =
  0 the 262 − 7 = 255 identity holds as before, and `test_ports.c`
  asserts it.
- The R0427 harness becomes a genuine interlace test: both arms of
  Commodore's listing execute.
- `sizeof(am_machine_t)` grows by 8; the HAL assertion and `mmu.h`'s
  figure move (host-side release; no bare-metal step — obligation 11's
  measurement is handed off).
- Live-register rows at the freeze, verbatim: **I-6 → CLOSED** ("I-6
  (LOF=0) | DISCHARGED at R0431: the literal is the field flop, reset 0
  (short); toggles under LACE from the next wrap | trigger for the base
  value (the normal frame is the short field): hardware evidence; owner:
  the milestone release flow"); **H-1** append, in both state files
  ("carrier changed at R0431: a free-running line flop (node004D's
  four-field pattern, F-IL3), reset 0 = R0325's phase convention; the
  phase itself remains conventional; trigger: a primary-source
  statement of the phase, or hardware evidence — the milestone's
  beam-counter work cannot reach it under LACE = 0, 262 being even");
  **the R0427 LOF-arm row → CLOSED** ("both arms reachable since
  R0431"); **C-IL1–C-IL5** as D5.

## Future implications

- The Platform Output milestone consumes the half-line offset (F-IL4)
  and the 313th line; the Display Representation already carries the
  line's `vpos`.
- VPOSW/VHPOSW wait for a real consumer (ADR-0025 D4, narrowed).

  *[R0565, ADR-0040 Amendment A1: VPOSW bit 15 found its consumer (Kickstart 1.3 and *Shinobi*) and is claimed; V8 and VHPOSW still wait.]*
- ECS (BEAMCON0's LOLDIS, VTOTAL, LOL readback) stays out of scope
  (Roadmap §12); node00A6's long = short + 1 is banked as corroboration.
- The per-component performance cadence now has entries
  (`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d); the performance work they
  call for is a separate prompt of Francesco's, not this release's.
- Every trigger above joins the hardware-trace track.

## Amendment A1 (R0565) — VPOSW bit 15 writes the frame flop; a non-interlaced wrap keeps it; the field ends at the line wrap that reaches its count (bug G, *Shinobi*; C-IL3 re-decided, C-IL7 new)

*[R0581 (ADR-0058 A6), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"): annotation - R0581 reads the model's long field (313 lines, vpos 0..312) as the source of the presented lines 29..312 (line 312 exists by G2); a release that re-decides G2 makes line 312 stop arriving (R-PA-VERT's trigger). The header include/aminds/am_timing.h:176-186 still describes R0431's C-IL3 and is stale (a comment-only chore proposed outside R0581, spec FH-11.1).]*

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.md`) (one text with ADR-0025 A1); no text of A1 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0040_a1_0025_a1.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`. One text, appended whole to ADR-0040 and to ADR-0025 (R0556's precedent).

*One text, appended WHOLE to both ADRs at ratification (R0556's precedent, ADR-0026 A2 / ADR-0037 A2: one decision crossing two ADRs, ratified as one text, not split). **ADR-0040's part:** G1's flop write, G2 (C-IL3), G3, G4, C-IL7. **ADR-0025's part:** its Decision 4 ("VPOSW/VHPOSW - documented-but-deferred") is amended for VPOSW's bit 15 alone.*

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (also reworked for Gate 2 attempt 2, N-4: `docs/gate2/blind_review_2.md`, `docs/gate2/response_2.md`).** G4 and C-IL7's line-312 case were decided by his answers, as received: G4 *"a: solo l'accensione (Recommended)"*; the line-312 case within *"a: tutte raccomandate (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22). This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`, findings 2, 11, 12, N2; `docs/gate2/response_1.md`), which changes no rule; the first ratified text is `eb8c6adf`, where C-IL7 was spelled C-IL6. Model: Opus 5.5.

- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** Q3 *"a: accetto (Recommended)"*. As asked (`docs/gate0/domande.md`, Q3): *"a) Accetto G: VPOSW bit 15 scrive LOF; senza LACE il flop resta com'e'; al reset resta 0."*, with the warning he read: *"TUTTI i titoli che avviano il Kickstart (anche i tre dell'insieme di accettazione) dopo il campo 105 hanno campi di una riga in piu'. I golden si rigenerano tutti ... sulla scheda il campo passa da 50,08 a 49,92 Hz"*.
- **Letters, checked.** `docs/adr/0040-interlace-timing.md` and `docs/adr/0025-agnus-skeleton.md` have no `## Amendment` heading on any branch, so this is **A1** in each. **C-IL7**, not C-IL6 (Gate 2 finding 12). ADR-0040's family has C-IL1..C-IL5 (D5, `:329-337`). R0431 drafted a C-IL6 for the POT wrap and struck it at its Gate 2 attempt 3 (`releases/R0431_Interlace_Timing/docs/adr_history.md:24`), so the identifier is not reused. Gate 1's text at `eb8c6adf` spelled this convention C-IL6; nothing else changed with the name.

### A1.1 - Why

*Shinobi*'s second protection polls the beam for line 312 (Gate 0 `t1_titles.md` section 2b). In the model a non-interlaced PAL field is always short (lines 0..311), for two reasons:
- (1) VPOSW ($DFF02A) is unclaimed, so every write is dropped, the LOF bit included (ADR-0025 D4, `docs/adr/0025-agnus-skeleton.md:213-224`; ADR-0040 D4 `:311-327`);
- (2) a field wrap with LACE clear **forces** the flop to 0 (C-IL3, `docs/adr/0040-interlace-timing.md:335`; `reference/src/machine/am_timing.c:195`).

On the original machine, **Kickstart 1.3 itself** sets the long-frame bit at boot. graphics.library's display initialisation, decoded from the ROM at stated offsets (Gate 0 `t2_sources.md` G), does this:

```
$FCAF70 MOVEQ #0,D0 / MOVE.W VHPOSR,D0 / ANDI.L #$FF00,D0 / CMPI.L #$FF00,D0 / BEQ $FCAF70
$FCAF84 MOVEQ #0,D0 / MOVE.W VPOSR,D0 / ORI.L #$8000,D0 / MOVE.W D0,VPOSW   ; LOF := 1
```

**Two VPOSW write cycles**, not one (Gate 2 finding 2, which corrects Gate 1's text). Gate 0's probe logged two write cycles to $DFF02A in the first 3,000 fields of both *Shinobi* and *Workbench 1.3*, at lines 273 and 274 of field 105, and no other (`docs/gate0/evidence/vposw_writes.txt`). Its tap recorded no data, and its PC column was sampled at the line start, so it did not say which instruction wrote them.

The Gate 2 rework recorded each write's value and its writer (`docs/gate2/evidence/vposw_values.txt`: a scratch hook in the word-write path, the new machine at `71a71467`, 400 fields per title). On both titles:
- **both writes are the same instruction**, $FCAF90 `MOVE.W D0,42(A1)` (op $3340, A1 = $DFF000), executed twice, at colour clocks 7,498,569 (line 273, hpos 78) and 7,498,784 (line 274, hpos 66);
- **both values are $8001**: bit 15 (LOF) is 1, and bit 0 (V8) is 1 because VPOSR was read past line 255. LOF was 0 before the first;
- no other VPOSW write occurs in fields 0-399.

Gate 0's second PC, $FC16D8, was the line-start sample (AllocMem), not a writer. Under G1 the first write sets LOF and the second writes the same value, so field 105 is the first long field, as Gate 0 measured with its scratch. V8 = 1 in the written word moves no counter (G1: V8 stays unclaimed; T-G10). With LACE clear nothing toggles the flop afterwards. So **after Kickstart's boot every non-interlaced field is long, 313 lines (0..312)**, and *Shinobi* relies on line 312.

### A1.2 - The decision

- **G1 - VPOSW bit 15 writes the frame flop, at once.**
  - A CPU word write to $DFF02A sets `timing.lof` to bit 15 of the written word, in the colour clock of the write's transfer. VPOSR bit 15 then reads it (ADR-0040 D4's composition, unchanged), and the current field's length follows it (G4, C-IL7).
  - **VPOSW's other bits (V8 among them) and VHPOSW stay unclaimed.** ADR-0025 D4's reason, *"a device-window write that rewrites `hpos`/`vpos` would let a memory access move machine time backwards"*, holds for them. It does not hold for bit 15, which moves no counter.
  - **A byte write to $DFF02A** stays ignored (CC-7, ADR-0023 D2, `am_memory.c` `timed_byte_write`, unchanged).
  - **The Copper cannot write it.** node0052: *"Those it cannot affect at all are numbered $00 to $3E inclusive"*. `cop_move_allowed` (Ref `am_chipset.c:4614`, new `:4620`) already refuses offsets below $40, whatever CDANG holds.
  - **The bench posture** (a memory with no bus, or no clock) keeps the window's placeholder, as VPOSR does without a clock (ADR-0025 D2).
- **G2 - C-IL3 re-decided: a wrap that finds LACE clear KEEPS the flop.** With LACE set the flop toggles at every wrap, as before (C-IL2). "Auto toggle" belongs to LACE (node0045); nothing states that a non-interlaced wrap forces the flop. This is a convention (A1.4), his Q3 a.
- **G2's consequence for interlace, stated** (Gate 2 finding 11). C-IL2's rule is unchanged: with LACE set the flop toggles at every wrap. But its phase now follows the written flop. Today a program that sets LACE finds LOF = 0, and the first interlaced field is LONG (C-IL2's comment, `am_timing.c:183-194`: "the first field after the wrap that finds it set is the LONG one"). After Kickstart's VPOSW write LOF is 1, so **the first interlaced field is SHORT** (1 -> 0) and the long one follows. node004D prints the alternation, "312, then 313", but **it fixes the alternation, not which field comes first relative to the LACE write** (Gate 2 attempt 2, N-4). The phase stays C-IL2's convention ("anchoring to the wrap conventional"), and under G2 it follows the written flop. The board's weave and present gate follow LOF itself, not the order: `am_fb_rpi4_set_field` sets field parity from LOF (`am_fb_rpi4.c:1340`), and the gate is `!lace || lof` (`main.c:1441`, `:2173`). So rows stay where LOF puts them, and the first presented interlaced frame comes one field later. T-G5 asserts the order. C-IL2's row is annotated with this consequence.
- **G3 - the power-on and `am_timing_reset` value stays 0** (D1; I-6's value; WinUAE's hard reset). The boot fields are short until Kickstart's write. vAmiga starts long; that is the recorded dissent, R-LOF-POWERON.
- **G4 - the RESET instruction does not reset the clock** (ADR-0040 D3 (vi): a chipset-only reset). Decided by his answer, as received: *"a: solo l'accensione (Recommended)"*. The flop therefore keeps its value across a RESET instruction. Under G2 it stays where VPOSW or the last interlaced wrap left it, until the next VPOSW write. This is part of C-IL3's re-decision.
  - *Weighed (Gate 2 N2).* node0171 reads the other way in general terms: *"The 68000 RESET instruction works much like external reset or power on. All memory and AUTOCONFIG(TM) cards disappear, and the ROM image appears at location $00000000. The difference is that the CPU continues execution with the next instruction."* It names the memory map and the overlay, not Agnus's counters or the frame flop. G4 keeps the model's existing boundary: the RESET instruction resets the chipset's registers and not the clock (ADR-0040 D3 (vi)). It is a convention with C-IL3's trigger.
  - Gate 1's ratification sheet said *"come gia' per LACE"*, which was loose. After a RESET instruction LACE **does** become 0: BPLCON0 is cleared and republished to the clock at step (0). What is not reset is the clock's own state, `lof` among it.
- **C-IL7 - the field ends at a line wrap, when `vpos` reaches base + LOF or passes it** (spec section G). Today `am_timing_tick` tests `vpos == frame_line_count` on every colour clock (`reference/src/machine/am_timing.c:179-196`, both trees). ADR-0040 D2's invariant argument rested on *"away from the wrap `lof` never changes"* (`am_timing.c:160-164`). G1 removes that premise: a write clearing LOF during line 312 of a long field would leave `vpos == 312 == count`, and the field would never wrap. (Gate 0's scratch had this hazard; it was not reached on the titles it ran.) The test therefore moves inside the line-wrap branch as `vpos >= base + lof`.
  - It is **behaviour-identical for every sequence without a mid-field VPOSW write**: `vpos` changes only at a line wrap, and `lof` changes only at the field wrap, so the two spellings agree everywhere they can both run.
  - With a write, it gives:
    - LOF set at any line up to 311 makes the field 313 lines;
    - LOF cleared at a line up to 311 makes it 312;
    - LOF cleared during line 312 lets that line complete and ends the field after it (313 lines). Decided by his answer, as received, within *"a: tutte raccomandate (Recommended)"*.
  - `vpos < base + lof` then holds at every colour clock except during that one line.

### A1.3 - Sources and weighing

**[established] Primary (AHRM):**
- node0045 (VPOSR, VPOSW): *"VPOSW 02A W A Write vertical most significant bit (and frame flop) ... USE LOF ... V8 ... LOF=Long frame (auto toggle control bit in BPLCON0)"*.
- node015F (Table 7-5): *"Bit 15 LOF (Long-frame bit). Used to initialize interlaced displays."* ... *"Bit 0 High bit of the vertical position (V8). Allows PAL line counts (313) to appear in PAL versions of the Amiga."* ... *"VPOSW Write only Bits same as VPOSR above."*
- node018A: *"VPOSR: Bit 15 Long frame/short frame. 0=short frame"*.
- node0052 (the Copper's register ranges, quoted under G1). Gate 0 attributed this to "COPCON danger bit", but CDANG governs $40-$7E only (`citation_check.md` G6).

**[established] The text that reads the other way, weighed and set aside (A-v; `citation_check.md` G3, which Gate 0 omitted):**
- **node004D**, earlier in the same node as the "(interlace only)" sentence: *"The vertical beam position can be resolved to one line, with a maximum value of 255. There are actually 262 NTSC (312 PAL) possible vertical positions."* Then: *"there are also long and short fields (interlace only). In NTSC, the fields are 262, then 263 lines and in PAL, 312, then 313 lines."*
- **node0085 Table 3-13**: PAL Normal, 283 displayable lines (312 - 29, I-6's corroboration).

**Weighing (B-ii).** node004D's 312 and Table 3-13's 283 describe the normal, short field: the frame a machine has before anything writes the flop, and the one the model keeps for the first 105 fields (G3). Neither says what the flop holds after a program writes it through VPOSW. node0045 and node015F say a program can. Read together, "long and short fields (interlace only)" makes the alternation a property of interlace (C-IL2) and is silent on a written flop with LACE clear. So G1 is stated by the primary sources, and G2 is the convention that fills the silence (A1.4), his Q3 a.

**Original Commodore software (ADR-0036 A1's class).** Kickstart 1.3's write at $FCAF90 is Commodore's own system software setting the bit on every boot. It is evidence that the flop is written in normal operation, and that every program after boot runs on whatever field length that write produces.

**[hypothesis grade] Cross-check.**
- WinUAE 975a167c `custom.cpp`: the frame is maxvpos (312) + lof_store (`:12569-12574`); it toggles at vsync only with LACE (`:12050-12052`); a hard reset sets lof_store = 0 (`:14222`); VPOSW writes it (`:7768-7770`); 313 lines is 49.920 Hz and 312 is 50.080 Hz (`:7030-7032`).
- vAmiga 7ae95310: *"Start with a long frame"* (`Agnus.cpp:114-115`); it toggles only with LACE (`Beam.cpp:278`); VPOSW writes it (`AgnusRegs.cpp:282-296`).

They disagree at power-on and agree after Kickstart's write: both run long fields from then on.

### A1.4 - Conventions

| id | convention | trigger |
|---|---|---|
| **C-IL3** (re-decided; ADR-0040 D5 `:335`) | At a field wrap that finds LACE = 0 the flop **keeps its value**. A RESET instruction does not change it (the clock is not reset by it; his G4 a; node0171 weighed, G4). Power-on and `am_timing_reset` give 0. | hardware evidence of the flop's value after a non-interlaced wrap following a VPOSW write, or after a RESET instruction |
| **C-IL2** (rule unchanged; consequence annotated) | The toggle's phase follows the written flop: after Kickstart's write the first interlaced field is short (G2's consequence). | C-IL2's own trigger |
| **C-IL7** (new) | The field-end test is made at each line wrap, as `vpos >= base + lof`. A VPOSW write takes effect at once, so a LOF change during a field decides that field's length, and a LOF clear during line 312 lets the line complete and ends the field after it. | a hardware trace of a VPOSW LOF write landing in a field's last two lines |
| **R-LOF-POWERON** (dissent row) | vAmiga's long field at power-on is not followed (G3). | hardware evidence of the power-on field length |

### A1.5 - What changes, and the texts annotated

- **The clock (both trees, `am_timing.c`, `include/aminds/am_timing.h`):**
  - the wrap line (`:195`) becomes `timing->lof = (uint8_t)(timing->lace ? (timing->lof ^ 1u) : timing->lof);` (or the equivalent `if (lace) lof ^= 1`), and its C-IL3 comment block (`:183-194`) is annotated;
  - the field test (`:179`) moves inside the line-wrap branch as `>=` (C-IL7), and the invariant comment (`:150-164`) is annotated;
  - a new setter, `am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long)`, which stores 0 or 1 and advances nothing (the shape of `am_timing_set_interlace`, `:227`).
- **The write path, a seam that already exists (memory -> bus -> clock).** The memory holds only a const clock pointer (ADR-0025 D2's attachment; ADR-0040 D3 rejected a non-const pointer in a participant). The write therefore travels the route R0467 opened for the drive's pin event (`am_memory.c` calls `am_bus_drive_pins_event(memory->bus)`, `reference/src/machine/am_memory.c:712`):
  1. `am_chipset_custom_decode` claims offset $02A in a new class, `AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE` (write only; `include/aminds/am_chipset.h:678-716`, both trees);
  2. `custom_reg_for_cycle` admits it for a write only when `memory->bus` and `memory->timing` are both attached (else the placeholder);
  3. `path_word_write`'s custom branch (Ref `:784`, new `:805`) routes that class to a new bus entry, `am_bus_field_flop_write(memory->bus, (value >> 15) & 1u)`;
  4. the entry calls `am_timing_set_field_long(bus->timing, ...)`. The bus owns the only non-const clock pointer (ADR-0015 E3).

  The test is made only inside the custom-register write branch, which a VPOSW write already reaches, so no per-colour-clock cost is added. `tests/check_bus_discipline.sh`'s rules are respected: the call is memory -> bus, not participant -> bus. Gate 3 runs the script, and if any check names the new entry, it is listed in the script deliberately.
- **ADR-0025 annotated in place:** D4 (`:213-224`), "AMENDED by A1 (R0565): VPOSW's bit 15 is claimed, the frame flop is not a counter; V8 and VHPOSW stay unclaimed"; `include/aminds/am_memory.h:413-416` (both trees), the same; the R0409 suite's assertion (`tests/machine/test_agnus_skeleton.c:949-983`, "VPOSW is unclaimed") is amended where it lives, for bit 15.
- **ADR-0040 annotated in place:** D1's I-6 sentence (`:120-122`); D2's wrap rule `lof = lace ? lof ^ 1 : 0` (`:139-147`) and its "with `lace` 0 the tick is bit-for-bit R0430's" consequence (`:151-154`); D4's "VPOSW and VHPOSW remain unclaimed" (`:324-327`); D5's C-IL3 row (`:335`), re-decided, and C-IL7 added; Future implications `:605`.
- **The register:** I-6's row and C-IL3's row annotated; C-IL7 and R-LOF-POWERON added at the freeze.
- **The HAL (the board), Gate 1 item 4: no code change** (`specs/pacing_313.md`):
  - the governor paces by total colour clocks (`src/hal/rpi4/main.c:1285-1294`);
  - rule L's window is 5 s of colour clocks (`guest.c:758-759`);
  - the audio rates are per 64 CCK;
  - the LACE-clear presentation path ignores LOF (`main.c:1441`, `:2173`), and line 312 is outside the presented window (lines 44..299).

  Annotations only, at Gate 3: `AM_KS_FIELD_US` 19,967 us and `RX_FIELD_US` (main.c:1694-1717; `tools/refexport/refexport.c:37`) are the short field's, and become 0.32 % short of a long field (register row **R-KS-FIELD-US**, A1.7); also `main.c:2784` ("50.08"), `main.c:1164-1167`, `am_pointing_model.h:79-84` and `am_audio_rs_window.h:50`.
- **State:** none new (`lof` exists).

### A1.6 - Acceptance

1. *Shinobi*'s stage plays on (host, Oracle epsilon = 0).
2. Host tests (spec section G):
   - T-G1: VPOSW $8000 during line 255 of a short field gives that field 313 lines, and VPOSR bit 15 reads 1 at the next read.
   - T-G2: LACE clear; the following fields stay 313.
   - T-G3: VPOSW $0000 during line 100 of a long field gives 312.
   - T-G4: VPOSW $0000 during line 312 completes line 312 and wraps; the field had 313 lines (C-IL7).
   - T-G5: with LOF = 1 written, the first wrap that finds LACE set makes the next field SHORT (312), then long (313), alternating (C-IL2's phase under G2, Gate 2 finding 11); with LOF = 0, the first is long, as today.
   - T-G6: a RESET instruction keeps LOF (C-IL3).
   - T-G7: `am_timing_reset` gives LOF 0.
   - T-G8: a byte write to $DFF02A changes nothing (CC-7).
   - T-G9: a Copper MOVE to $02A is refused (the Copper halts, CC-18').
   - T-G10: VPOSW's V8 and VHPOSW writes move no counter.
   - T-G11: the bench posture keeps the placeholder.
   - T-G12: the old and new field tests agree over 10,000 fields of every interlace sequence of the existing suite.
3. **The goldens are regenerated** (spec section H, `specs/goldens_plan.md`). Every field from 105 on is 313 lines with 1,110/1,111 samples, so every frame and audio hash from field 105 changes on every title that boots Kickstart. Each difference is explained by decomposition: the corrected Reference built without G must reproduce the old golden except for C's one field.
4. **The board** (sitting rows 1 and 2):
   - rule L on *Spooky Town*;
   - the board Oracle on *Workbench 1.3* PASS;
   - after t = 5 s the status line's `aw: fields=` reads 249/250, not 250/251: the board's own evidence of 313-line fields, with `ratio = 100`.

### A1.7 - Register

- C-IL3 re-decided; C-IL7, R-LOF-POWERON.
- **R-KS-FIELD-US**: the keyboard model's field interval, 19,967 us, is the short field's. After Kickstart's VPOSW write it runs 0.32 % slow against Amiga time, so the 143 ms resync fires at about 143.5 ms, on host and board alike, and the Oracle is untouched. Kept by the smallest correct change. Trigger: a title whose keyboard timing depends on it, or a decision to derive the interval from the field actually closed.
- R-DM-GAMES gains "G corrected".

### A1.8 - Alternatives

- **Force long fields with LACE clear** (Gate 0's first scratch, vG). Rejected: it ignores the program's write, makes the boot fields long against I-6, and was superseded by vG2.
- **Take the write at the next field wrap** (as LACE is, C-IL1). Rejected: node0045 writes the flop itself. *Shinobi* and Kickstart then read VPOSR bit 15 back in the same field. Gate 0's measurement (field 105 long) is the at-once reading.
- **A non-const clock pointer in the memory.** Rejected: ADR-0040 D3's alternative (b), for the same reason. The bus seam exists.
- **Keep `==` and forbid a mid-field LOF clear.** Rejected: a program can write VPOSW at any line, and the machine must not run away.

### A1.9 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This one text, in both ADRs: G1, G2 (C-IL3 re-decided for the wrap, and its stated consequence for C-IL2's phase), G3, G4 (his answer *\"a: solo l'accensione (Recommended)\"*), C-IL7 with its line-312 case (his answer within *\"a: tutte raccomandate (Recommended)\"*), R-LOF-POWERON and R-KS-FIELD-US. His Q3 a accepted the 313-line fields, the regenerated goldens and 49.92 Hz. Gate 2's corrections change no rule: the second VPOSW write writes the same value, the interlace phase is a consequence of G2 as ratified, and C-IL7 is a name.
