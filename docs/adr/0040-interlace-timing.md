# ADR-0040 — Interlace timing: LACE, the field flop (LOF) and the NTSC line flop in the master clock

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04). Blind Gate 2
  review pending. Model: drafted on the session's model; Gate 0's
  dependency analysis escalates Gates 2 and 3 to Opus. Release
  document: `releases/R0431_Interlace_Timing/R0431_Interlace_Timing.md`.
- **Date:** 2026-09-04.
- **Release:** R0431 (Interlace timing). Gate 0 record:
  `releases/R0431_Interlace_Timing/docs/research_gate0.md` — every
  F-ILn and C-ILn cited below is defined there; F-AGn are R0409's,
  F-DNn R0427's.
- **Amends (in place, dated, at Gate 3/5):** **ADR-0013 Decision 1**
  (the parenthesis "non-interlaced; interlace is Agnus state for the
  Custom Chipset milestone" — the milestone arrived; the per-standard
  constants become the SHORT field's and the clock gains one input);
  **ADR-0025** Interpretation I-6 (DISCHARGED — the literal becomes the
  flop's value; the interpretive step becomes the flop's reset/forced
  value, corroborated by F-IL2's Table 3-13), Decision 4 and
  Alternative E (VPOSW/VHPOSW's trigger narrows to "a real consumer";
  E's "no BPLCON0 exists" reason is spent); **ADR-0026 Decision 6**
  (the LACE/I-6 deferral fires); **ADR-0027 Decision 7** (node005C
  taken, no Copper change); **ADR-0037** D2's LACE row and D8.1's
  "inherited by the interlace release" fact (the LOF = 1 arm is now
  reachable); **ADR-0039** Future implications. ADR-0015 (wiring),
  ADR-0036, ADR-0038: not touched.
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
  chipset.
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
  invariant `vpos < frame_line_count()` holds again on return because
  the new `lof` is computed at the wrap and the count consulted is that
  of the field being LEFT (the same "length of the line being left"
  rule the tick already states for lines).
- Consequences, stated: with `lace` 0 the tick is bit-for-bit R0430's
  (`lof` forced 0 at every wrap; `long_line` toggled 262 times per NTSC
  frame returns to its start, so line 0 is short every frame — F-IL3's
  indistinguishability argument); with `lace` 1 the fields alternate
  short/long from the next wrap (C-IL2), each field keeping the length
  it started with (C-IL1), and on NTSC the four-field pattern follows
  from the free-running flop with a total of 238,875 CCK per four fields
  (F-IL3). `frame` counts fields (C-IL5).

### D3 — The input path: the chipset publishes, the bus carries, the clock consumes

- `am_chipset.h/.c`: `int am_chipset_interlace_enabled(const
  am_chipset_t *chipset)` — BPLCON0 bit 2, nothing else (LACE moves from
  the header's "stored and not consumed" list to consumed).
- `am_timing.h/.c`: `am_status_t am_timing_set_interlace(am_timing_t
  *timing, int enabled)` — stores `lace`; rejects NULL and
  uninitialized like every other entry point; advances nothing.
- `am_bus.c`, `enter_one_cck`: before `am_timing_tick`, one call —
  `am_timing_set_interlace(bus->timing,
  am_chipset_interlace_enabled(bus->chipset))`. The bus is the one
  component that already holds both pointers non-const for exactly this
  purpose (it ticks both; ADR-0015 E3's wiring) and its per-CCK entry
  is the one place where "the value of LACE as of the previous colour
  clock's accesses" is well defined. The publication is one colour
  clock behind the write and is consulted only at a wrap (C-IL1), so
  the ordering is exact: a BPLCON0 write on the last colour clock of a
  field is seen by that field's wrap.
- Why not the alternatives: (a) a parameter on `am_timing_tick` —
  seventeen call sites across six suites and the bus, all frozen but
  one, for a value that is 0 at every one of them; (b) a non-const
  timing pointer in the chipset so the BPLCON0 write handler could set
  it — breaks ADR-0013 D3(d)'s "Timing owns the clock" boundary as
  ADR-0015 E3 wired it (`const struct am_timing *` everywhere but the
  bus), for one bit; (c) the machine layer — the machine does not tick,
  the bus does; (d) the clock reading the chipset — a dependency from
  the clock to a participant, the wrong direction for the component
  everything else is timed by. The bench (a bare `am_timing_t` with no
  bus) therefore never interlaces, which is the correct bench posture:
  no BPLCON0, no LACE.

### D4 — VPOSR bit 15 from the flop; VPOSW/VHPOSW still unclaimed

`am_chipset_beam_read`'s VPOSR composition ORs `timing->lof << 15` in
place of the literal `AM_CHIPSET_VPOSR_LOF`, which is removed together
with the I-6 comment block (replaced by a short pointer to this ADR and
the record). The chip-ID field (I-8) and V8 are unchanged. Because the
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

### D6 — Gate 3 bounds and Gate 4 obligations

**Files Gate 3 may touch:** `include/aminds/am_timing.h`,
`src/machine/am_timing.c` (D1, D2, D3's setter, comments incl. the
frame-length note and H-1's block — the block's "SINGLE home of H-1"
sentence stays true: the flop lives there); `src/machine/am_bus.c` (the
one call); `include/aminds/am_chipset.h` (the accessor's declaration;
the opener's "What is still missing is interlace timing and physical
output" → physical output; LACE out of the stored-not-consumed
sentence); `src/machine/am_chipset.c` (the accessor; the VPOSR
composition; the I-6 block; the engine-order comment if it names
timing's inputs); `include/aminds/am_memory.h` (the VPOSW trigger
sentence); `src/hal/rpi4/main.c` (the `sizeof(am_machine_t)` assertion
— the number moves; the RP2040 tree is not touched); a new
`tests/machine/test_interlace_timing.c` and its `CMakeLists.txt` rows;
the state file and the release folder. **Claim corrections to frozen
suites, each named:** `tests/machine/test_denise_playfield.c` — the
"LOF = 0, PERMANENTLY … stays so until the interlace release" assertion
becomes a field-aware one (the listing sets LACE, so from the second
wrap after its BPLCON0 write the fields alternate) and the BPL1PT and
640-pixel shape oracles become field-dependent (`$20000` + 160j on a
long field, `$20050` + 160j on a short one — F-IL8 iii); its header's
"INTERLACE, LOF, LACE. Its own release" exclusion line updated;
`tests/machine/test_agnus_skeleton.c` — the VPOSW message "a real
consumer or the interlace work" → "a real consumer";
`tests/machine/test_timing_master_clock.c` — no assertion changes
(every one is LACE = 0); its header's future-work line may name this
release. **No other frozen suite changes.** Gate 3 SWEEPS the
repository for `interlac`, `LOF`, `LACE`, `313`, `263`, `long_line`,
`vpos & 1` and dispositions every hit in its notes (the swept-not-
enumerated rule; the list above is the expected set, not the sweep).

**Obligations (Gate 4 oracles, each from the record):**

1. **LACE = 0 invariance:** `verify` green with every pre-R0431
   assertion unchanged except the named claim corrections; the PAL
   70,824 and NTSC 59,605 per-frame totals and the NTSC line pattern
   under LACE = 0 identical to R0430's (the flop and the parity
   coincide — F-IL3).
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
   (2 × 525 × 227½).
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
   per field of either length (a 313-line field has one of each).
7. **C-IL1/C-IL3:** LACE written mid-field changes nothing until the
   wrap; LACE cleared during a long field lets it complete at 313 and
   every subsequent field is 312 with LOF = 0.
8. **The 313th line through the Display Representation:** in a long PAL
   field the representation publishes a line with `vpos` 312, border
   colour throughout under the standard window ($2C81/$2CC1).
9. **Bench:** `am_timing_set_interlace` rejects NULL/uninitialized;
   `am_timing_reset` clears `lace`, `lof`, `long_line`; a bare clock
   ticked 313 × 227 PAL colour clocks with `lace` set through the setter
   wraps once at 312 then at 313 — the clock alone, no chipset.
10. **Copper across fields (node005C's technique):** a VERTB handler that
    swaps COP1LC between two lists sees the restart pick up the swapped
    list at the next field's line 0, on fields of both lengths.

Mutations Gate 3 must catch, at minimum: `lof = lace ? !lof : 0` →
`lof = lace` (no alternation); base + `lof` → base (no 313); the flop
not toggled at the line wrap (parity restored) — obligation 3's pattern
fails; the setter call placed after the tick (a one-field-late LACE)
— obligation 7's "seen by that field's wrap" fails; VPOSR still reading
the literal.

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
- **(E) The four input-path alternatives of D3.** Rejected there.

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
  carrier (a flop, reset 0); its row is re-worded, not closed.
- The R0427 harness becomes a genuine interlace test: both arms of
  Commodore's listing execute.
- `sizeof(am_machine_t)` grows by the three bytes plus padding; the HAL
  assertion moves (host-side release, no bare-metal step).
- State-file rows at ratification, verbatim: **I-6 → CLOSED** ("I-6
  (LOF=0) | DISCHARGED at R0431: the literal is the field flop, reset 0
  (short); toggles under LACE from the next wrap | trigger for the base
  value (the normal frame is the short field): hardware evidence; owner:
  the milestone release flow"); **H-1** append ("carrier changed at
  R0431: a free-running line flop (node004D's four-field pattern, F-IL3),
  reset 0 = R0325's phase convention; the phase itself remains
  conventional"); **the R0427 LOF-arm row → CLOSED** ("both arms
  reachable since R0431"); **C-IL1–C-IL5** as D5.

## Future implications

- The Platform Output milestone consumes the half-line offset (F-IL4)
  and the 313th line; the Display Representation already carries the
  line's `vpos`.
- VPOSW/VHPOSW wait for a real consumer (ADR-0025 D4, narrowed).
- ECS (BEAMCON0's LOLDIS, VTOTAL, LOL readback) stays out of scope
  (Roadmap §12); node00A6's long = short + 1 is banked as corroboration.
- Every trigger above joins the hardware-trace track.
