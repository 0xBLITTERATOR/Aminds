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

### D5 — Conventions (owner R0431/this ADR; trigger)

| id | convention | trigger |
|---|---|---|
| C-IL1 | LACE is sampled at the field wrap only; the field in progress keeps the length it began with | a hardware trace of a mid-field BPLCON0 write shortening/lengthening the current field |
| C-IL2 | the first field after the wrap that finds LACE = 1 is LONG (LOF 0 → 1); thereafter the flop toggles at every wrap — order sourced by node004D ("312, then 313"), anchoring to the wrap conventional | hardware evidence of the opposite first field |
| C-IL3 | at a wrap that finds LACE = 0 the flop is forced to 0 (short); a long field in progress completes at 313/263 | hardware evidence |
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
- ECS (BEAMCON0's LOLDIS, VTOTAL, LOL readback) stays out of scope
  (Roadmap §12); node00A6's long = short + 1 is banked as corroboration.
- The per-component performance cadence now has entries
  (`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d); the performance work they
  call for is a separate prompt of Francesco's, not this release's.
- Every trigger above joins the hardware-trace track.
