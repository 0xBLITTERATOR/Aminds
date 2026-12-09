# ADR-0038 — Denise, part 2: sprite serializers, attachment, video priority, and the merge

- **Status:** **RATIFIED by Francesco, 2026-09-03** **Amendment A1 (R0580) RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)") — D3's Match reads Denise's counter c (c = p for hpos ≥ 1, 454 + (q ≥ 2) at hpos 0), the single lores beam axis made explicit at the line's wrap; see the end of this document.** — his reply
  "Continua" to the ratification summary that presented this ADR as the
  only pending decision after attempt 3's PASS WITH CONDITIONS (the same
  form as his ADR-0037 ratification; recorded verbatim so the reading is
  his to correct). **Gate 3/4 annotations (2026-09-03, rule 14, in
  place — this ADR is ratified and is not rewritten):** one bounded
  departure from D8 (D-1, a sixth swept comment site — the Denise block
  header's "WHAT IT READS / WHAT IT WRITES" sentences, which carry no
  release number and so escaped every release-number grep; corrected and
  named in the comment), seven renderings R-1–R-7 (the helper's
  parameter list and field placement; obligations 6/7 read as one rule —
  "later" in obligation 7 means a position the beam has already passed;
  byte-identity as proof plus one whole line; obligation 8's vertical
  clause asserted on lines 242/244 because node00BD's terminator makes
  243 invisible; obligation 2's odd-alone case fed the even channel's
  words because SPRITE1's printed DATB is 0; sprite_move.asm used as an
  oracle of LIMITS, not executed). Full account:
  `releases/R0428_Denise_Sprites/docs/gate3_implementation_notes.md`.
  Gate 3 ran on Opus within D8's bounds. History: Gate 1 draft
  2026-09-03; **Gate 2 attempt 1
  (blind Opus, `releases/R0428_Denise_Sprites/docs/gate2_review_attempt1.md`)
  returned FAIL with bounded remediation — two blockers B1–B2, eleven
  conditions C1–C11, the architecture endorsed — all applied in this
  revision, marked "*Gate 2 attempt 1: Bn/Cn/On*"**; **Gate 2 attempt 2
  (blind Opus, `gate2_review_attempt2.md`) returned FAIL with bounded
  remediation — two blockers B1–B2 (the sprite/window offset is 0, not
  +65; C-DS7 had no mechanism), six conditions C1–C6 — all applied,
  marked "*Gate 2 attempt 2: Bn/Cn*"**; **Gate 2 attempt 3 (blind Opus,
  `gate2_review_attempt3.md`): PASS WITH CONDITIONS — zero blockers,
  eight text conditions C1–C8, all applied and marked "*attempt 3 Cn*";
  attempt 2's items verified closed on the merits, the Gate 0 sweep
  reproduced exactly.** Ratified as above (Manifest §4.1, §6.3).
  Model: drafted on the session's model; the Gate Model Policy escalates
  R0428 to Opus for Gates 2 and 3 by Gate 0's dependency analysis.
  Release document: `releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`.
- **Date:** 2026-09-03.
- **Release:** R0428 (Denise sprites). Gate 0 record:
  `releases/R0428_Denise_Sprites/docs/research_gate0.md` (commit fa37f6e)
  — every F-DSn and C-DSn cited below is defined there; F-SPn are
  R0412's, F-DNn and C-DNn R0427's.
- **Amends:** ADR-0028 D6 — its F-SP11 list has FOUR elements (*C11*):
  (1) serial output and all video semantics, (2) the DMA-off vertical
  bar, (3) the blitter's use of open odd slots, (4) collision and
  priority registers. Element 3 was discharged at R0426 (ADR-0036,
  annotated there). **This ADR discharges elements 1 and 2 and the
  BPLCON2-placement half of element 4**; CLXCON/CLXDAT — the other half
  of element 4 — stay deferred to R0429 *(**DONE at R0429, 2026-09-04,
  ADR-0039 D2: element 4 is fully discharged and F-SP11 CLOSES**)*.
  ADR-0028 is annotated in place with exactly that accounting; ADR-0037 D5/D6
  (the Display Representation gains a per-period sprite-presence buffer
  and the accessor a third pointer; the `spr_tick` → `den_tick` order
  becomes a CONSTRAINT, as D6 predicted); ADR-0037 C-DN2 (the HAM hold
  is the PLAYFIELD path's output, refined by C-DS9 — annotated in
  place); ADR-0037 C-DN8 (the Display Representation's definition,
  "colour + planar code per hires period", gains "+ sprite presence" —
  annotated in place and in the live register's row, *attempt 3 C4*). ADR-0026, ADR-0036, ADR-0015: not touched (no fetch, no bus,
  no memory access in this release).
- **Ground truth:** AHRM chapter 4 (nodes 00AE–00D1) read in full,
  chapter 7's priority nodes (0155–0159), Appendix A/B (003F, 0040,
  0041, 0060), the two sprite listings (02D2, 02D3), Figures 4-11, 4-13
  and 7-2 opened as images (R0427's mirror), Figure 6-9 opened at this
  release's Gate 0. Emu68/WinUAE not consulted.

## Context

R0427 gave the machine its playfield pixels and a Display
Representation; the eight sprite channels R0412 modelled still produce
no pixel — their registers and `spr_armed` are stored and consumed by
nothing (ADR-0028's stored-not-consumed row). This ADR consumes them:
per channel, a horizontal comparator and two parallel-to-serial
converters (Figure 4-13, F-DS2/F-DS3), the two-bit or attached four-bit
colour code (F-DS5), the fixed inter-sprite priority and the five
playfield placements of BPLCON2 (F-DS6), the clipping by the display
window (F-DS7), and the merge of the winning colour into R0427's
per-period line. It is the second element of the Denise phase under
R0412's F-SP11 partial order; collisions (R0429) are designed for —
this release records per-period sprite presence — but not implemented.
*(**R0429, 2026-09-04:** implemented there, ADR-0039.)*

Four things make it new architecture (the record's dependency
analysis): eight per-channel comparator/serializer pairs running at
lores-pixel resolution inside the hires-period pipeline; the attach
mechanism, which turns two channels into one four-bit object; the video
priority resolver, whose relations are not transitive and whose one
worked case the manual resolves in prose (F-DS6); and the sprite
coordinate axis, which chapter 4's prose states in halved units and the
manual's own moving-sprite program settles (F-DS4, C-DS1 — *Gate 2
attempt 2: B1*).

## Decisions

### D1 — State: eight serializers, one presence buffer, reset 0

Added to `am_chipset_t`, next to R0412's `spr_*` and R0427's `den_*`:

| scalar | width | what it is |
|---|---|---|
| `spr_sr_a[8]`, `spr_sr_b[8]` | u16 | the two parallel-to-serial converters per channel (Figure 4-13), loaded from `spr_data[n]`/`spr_datb[n]` at a horizontal match, shifted left once per LORES pixel (F-DS3), MSB first |
| `spr_sr_left[8]` | u8 | bits remaining, 16 at a load, 0 = the converter has emitted all sixteen and outputs 0 (F-DS3: "continues until all 16 bits have been transferred") |
| `spr_out[8]` | u8 | the channel's HELD two-bit code for the current lores pixel (bit 0 = DATA's bit, bit 1 = DATB's — F-DS5), taken at the pixel boundary and held through its second hires period (the `den_out` shape of ADR-0037 D3) |
| `den_spr[2][912]` | u8 | the Display Representation's third buffer: per hires period, bit n = sprite n is PRESENT (its own two-bit code ≠ 0 — C-DS4), window-independent; what R0429 reads *(**R0429, 2026-09-04:** R0429 reads the period's LOCAL presence inside `den_tick`, before this buffer is written — ADR-0039 D1's C6 — so the buffer keeps its §21.3 publication role and has NO in-machine reader. The VALUE is the same one this row names.)* |

No new registers. `spr_armed`, `spr_pos`, `spr_ctl`, `spr_data`,
`spr_datb` are R0412's, consumed as stored (write semantics unchanged:
DATA arms, CTL disarms — F-DS1). `bplcon2` bits 5-0 (PF2P2-0, PF1P2-0),
stored since R0427, are consumed here. Reset: every new scalar 0 (each
with its explicit reset line; the buffers by a loop, R0427's R-3 form).
Growth by D1's own table: 2 × 912 + 8 × (2 + 2 + 1 + 1) = 1,824 + 48 =
**1,872 bytes** (*B2* — the Gate 1 draft counted five bytes per
channel and omitted `spr_out`); `sizeof(am_machine_t)` moves and the
RPi4 static assertion with it (D8). The figure Gate 3 writes into
`main.c` and `mmu.h` is the COMPILER's — the sum plus any alignment
padding (both 1,317,112 and 1,872 are multiples of 8 and the struct's
alignment is 8 by `den_hist`, so 1,318,984 is expected) — R0427's own
Gate 3 recorded the same rule.

### D2 — Registers: nothing new; two fields become consumed

BPLCON2 PF2P2-0 (bits 5-3) and PF1P2-0 (bits 2-0) are consumed by D4
(F-DS6). SPRxCTL's ATT (bit 7 of the ODD channel's word — F-DS5) is
consumed by D3. SPRxCTL bit 3 (SRC-3) is NOT consumed — F-DS12 explains
the two summaries' disagreement (it is ECS's SHSH0) and the row stays.
Writes during display land immediately and take effect at the next
period (C-DS5, C-DN1's shape); node00C7's "you can manually move the
sprite horizontally at any time" is the sourced half of that.

### D3 — The sprite pipeline, per hires period, inside `den_tick`

Between ADR-0037 D3's step 5 (colour selection — which, with step 4's
window compare, yields the playfield's `code`/`rgb` for the period and
`in_window`; *C10b* aligned the step number with ADR-0037 D9 and the
record) and its step 6 (emit), `den_tick` performs, for the period at
lores position p = 2·hpos + (q ≥ 2). That `den_tick` reads
`spr_data`/`spr_datb`/`spr_pos`/`spr_ctl`/`spr_armed` directly is
licensed by the chip columns (*O7*): node0060 gives SPRxDATA/SPRxDATB
column D and SPRxPOS/SPRxCTL columns A D — these are Denise's own
registers, which Agnus's DMA merely writes (ADR-0028's chip-column
rule); Denise reading them is not one engine reaching into another's
state (§14.2, §15.6).

1. **Pixel boundary work (q even only — sprites are lores objects,
   F-DS3/F-DS9; on odd q the latches hold).** For each channel n:
   - **Match.** HSTART_n := ((`spr_pos[n]` & $FF) ≪ 1) | (`spr_ctl[n]` &
     1) (F-SP3/F-DS4, nine bits of lores pixels). If `spr_armed[n]` and
     *[Amendment A1 (R0580), RATIFIED 2026-12-04: the match is armed ∧ **c == HSTART_n**, c Denise's counter of ADR-0037 A3 (equal to p except at hpos 0, where it is 454/455).]*
     **p == HSTART_n** — the sprite comparator and the display-window
     comparator share ONE lores beam axis, offset 0 (*Gate 2 attempt 2:
     B1* — the Gate 1 draft added 65 from chapter 4's "pixel 64"; the
     corpus decides for 0: node00B1 and node006F declare one (0,0) axis
     for sprites and the window, in which the window's edge is DIWSTRT
     $81 = 129; node02D2's own comment calls that value "Horizontal
     start * 2 in low byte", i.e. chapter 4's WINDOW OFFSET "64" is the
     window's register value HALVED (129/2), while chapter 4's sprite X
     values are HSTART itself in lores — the spaceship's POS byte $60 =
     96 is HSTART 192 = the chapter's own X (*attempt 3 C1* corrected
     the mechanism: the chapter adds a halved window offset to an
     unhalved sprite axis, so its "H = 128" is 65 short); and node02D3,
     sprite_move.asm, bounces the ship over POS bytes 64…215 = HSTART
     128…430 against the 129…448 window, touching both edges under
     offset 0 and running off the line under +65; C-DS1 keeps only the
     ±1 pipeline residual the corpus cannot settle): `spr_sr_a[n]` :=
     `spr_data[n]`, `spr_sr_b[n]` := `spr_datb[n]`, `spr_sr_left[n]` :=
     16 (node0040: "When a horizontal comparison occurs, the buffers are
     dumped into shift registers").
     A match while a converter is still shifting reloads it (C-DS2).
     The comparison is an EQUALITY at one lores position per line
     (F-DS13); an unarmed channel never matches (node0040: "Writing to
     the SPRxCTL register disables the sprite"). **A CTL write while a
     converter is shifting (*attempt 3 C5*):** it clears `spr_armed`
     (R0412), so no FURTHER load happens; the current sixteen bits
     finish shifting — Figure 4-13 wires the ARM latch's reset only into
     the AND that gates the load L, not into the converters; node00C8's
     prose "This prevents the system from sending any output from the
     data registers to the serial converter or to the screen" reads the
     other way and is recorded as the outlier (a block diagram over a
     gloss — C-DS10, with a hardware trigger).
   - **Shift.** If `spr_sr_left[n]` > 0: `spr_out[n]` := (bit 15 of
     `spr_sr_b[n]`) ≪ 1 | (bit 15 of `spr_sr_a[n]`); both converters
     ≪= 1; `spr_sr_left[n]` −= 1. Else `spr_out[n]` := 0 (the converter
     has "transferred all 16 bits": transparent until the next load).
     The match's own pixel emits bit 15 — "The most significant bit of
     the first data word will be placed in this position" (node00CD).
2. **Codes and presence (every period).** For each pair k = 0..3
   (channels 2k, 2k+1): att := bit 7 of `spr_ctl[2k+1]` (F-DS5). If att:
   code4 := `spr_out[2k+1]` ≪ 2 | `spr_out[2k]`; the pair is one object,
   present iff code4 ≠ 0, colour `den_color[16 + code4]` (Tables
   4-5/4-7; the partner-absent cases 17–19 and 20/24/28 fall out —
   F-DS5, C-DS3). Else each channel n of the pair is its own object,
   present iff `spr_out[n]` ≠ 0, colour `den_color[16 + 4k +
   spr_out[n]]` (Table 4-6: 00 transparent). presence := Σ over n of
   (`spr_out[n]` ≠ 0) ≪ n — each channel's OWN code, attach or not
   (C-DS4) — written to `den_spr[den_cur][den_units]` in step 6 for
   every period, window or border alike (R0429 decides what the window
   means for collision) *(**DECIDED at R0429, 2026-09-04:** convention
   C-CX1 — collisions register only where the window is OPEN; presence
   itself stays window-independent, exactly as this step records it)*.
3. **The sprite winner.** The present object with the lowest channel
   number (node0156: "the lower-numbered sprites appearing in front";
   an attached pair carries its even channel's number). Its group g :=
   channel / 2 (node0157). If no object is present, or `in_window` is
   false (F-DS7: "You cannot display objects outside of the defined
   display window" — the border hides sprites too), the period's colour
   is R0427's `rgb` and D4 is skipped.
4. **D4's resolution** produces the period's colour.

This release adds NO constant (*B1*: the Gate 1 draft's 65 is
withdrawn). **Line boundary (*B2*):** the sprite converters are NOT reset
at hpos 0 — they keep shifting across the boundary exactly as R0427's
serializers do (ADR-0037 D3: "Nothing else resets: serializers keep
draining"); node00C8's "continues until all 16 bits have been
transferred" is unconditional and no source mentions a line-end clamp,
so a sprite matching near the line's end spends its remaining pixels at
the next line's first positions (C-DS7, restated).

### D4 — Video priority: the resolver, from Table 7-2 and node0159's own case

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) — the SITE
> moves, the RULE does not.** `den_hold = rgb` — the playfield colour and
> never the merged one, convention C-DS9 — now lives in `den_emit`, the
> one helper `den_tick`'s per-period tail and `den_quiet_run` share, and
> it is still OUTSIDE the `den_units` bound and still the ONE assignment
> site check 11 counts. Extracting it rather than repeating it is what
> keeps that count at one; the hold's placement outside the bound is
> called out in `den_emit`'s header because check 11, being a site count,
> would not catch a move under it. See ADR-0054 D3.
>
> *Amendment A1 of ADR-0054 (RATIFIED 2026-09-10): the count
> becomes TWO named sites, `den_emit` and `den_emit_run` (the quiet run's
> fill), both `= rgb` and both outside the bound; check 11 gains a
> function-site list so that two is a pin and not a bare count. C-DS9 is
> unchanged in substance.*


Let g be the winning sprite group (0–3), v1 := PF1P (BPLCON2 bits 2-0),
v2 := PF2P (bits 5-3). **A sprite group g is in front of playfield PFn
iff g < vn** (Table 7-2: value v places the playfield in front of the
groups ≥ v — 000 "PF1 SP01 SP23 SP45 SP67", 100 "SP01 SP23 SP45 SP67
PF1"). Then:

- **Dual playfield** (DBLPF = 1): PF1 present iff pf1 ≠ 0, PF2 present
  iff pf2 ≠ 0 (ADR-0037 D4's codes, transparency = code 0). Let B be
  the set of present playfields NOT beaten by the sprite (g ≥ vn). If B
  is empty → the sprite's colour. If B = {PFn} → that playfield's own
  colour (`den_color[pf1]` or `den_color[8 + pf2]`) — NOT R0427's
  combined `rgb`, because the other playfield may be in front of it by
  PF2PRI yet behind the sprite: this is node0159's worked case (PF2PRI
  = 1, PF2P = 010, PF1P = 000: "playfield 1 is in front of sprite 0 or
  1; and sprites 0 through 3 are in front of playfield 2. However,
  playfield 2 is in front of playfield 1 in any area where they overlap
  and where playfield 2 is not blocked by sprites 0 through 3" — Figure
  7-3's sprite vanishing behind PF1 while crossing PF2). If B = {PF1,
  PF2} → R0427's `rgb` (PF2PRI's order between them, unchanged).
- **Single playfield** (DBLPF = 0): the playfield is present iff
  R0427's planar `code` ≠ 0, and its placement is **PF2P** — node0159's
  "Be careful" box: "PF2P2 - PF2P0, bits 5-3, are the priority bits for
  normal (non-dual) playfields"; PF1P is not consulted. Sprite in front iff g <
  v2 or the playfield is absent; otherwise R0427's `rgb` (HAM and EHB
  included — the playfield's own colour is the combined one in single
  mode).

sprite_display.asm's BPLCON2 $0024 (v1 = v2 = 100) puts every sprite in
front of the playfield; the reset value 0 puts the playfield in front of
every sprite — which is why an unprogrammed BPLCON2 hides armed sprites
behind any non-zero playfield pixel, and shows them over the background
(code 0 is absent, not "behind").

**The HAM hold (C-DS9).** ADR-0037's `den_hold` is updated with the
PLAYFIELD path's colour (R0427's `rgb`), before the sprite merge, not
with the merged colour. **This overrides a literal reading, and says so
(*C4*):** node008F's own words are "the color of the pixel immediately
to the left of this pixel is duplicated and then modified", and read
literally "the color of the pixel" is the DISPLAYED, merged colour. The
discriminator is the same node's placement of the hold — "the value in
the color output circuitry is held, and one of the three components …
is modified by bits coming from certain preselected bitplanes", the
circuitry that follows the bitplanes — together with Figure 4-13, which
sends the sprite converters' output "to video priority", i.e. the merge
is DOWNSTREAM of the circuitry whose value is held; the literal reading
would also make a HAM picture change to the right of every sprite,
which no source describes. So: a convention over an overridden
sentence, not over a silence, with a hardware trigger; ADR-0037 C-DN2
annotated ("emitted" → "emitted by the playfield path"), R0427's frozen
behaviour unchanged (no sprite armed ⇒ playfield path = emitted).
**Mechanically (*C1*):** ADR-0037 D3 step 6 changes by one assignment —
`den_line`/`den_spr` take the merged colour and the presence byte,
`den_hold` takes the playfield `rgb` — listed in D8 and pinned by the
structural check (`den_hold` assigned from the playfield colour at
exactly one site).

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3, applied in place
> — this ADR is ratified and is not rewritten).** D3's pipeline gains a
> SKIP PATH as the first statement of `den_sprites`, keyed on a derived
> flag `den_spr_quiet` that is 1 exactly when every `spr_armed`, every
> `spr_sr_left` **and every `spr_out`** is 0. Under that predicate no
> converter can reload (none is armed), shift (none is loaded) or hold a
> stale code, so D3's step 1 writes nothing, presence is 0, no object is
> found and the resolver is never reached — the skip returns the
> playfield colour with `*out_present = 0`, which is precisely what the
> ungated body returns. **The `spr_out` term is the substantive
> addition and it is not decorative:** the sixteenth shift latches the
> last bit pair into `spr_out` in the SAME period it zeroes the counter,
> and `spr_out` is cleared only at the next even q (C-DS10's mid-word
> CTL write and C-DS7's line-crossing run both reach that state), so
> without it a gated model would carry a code the ungated model clears
> one period later. Gate 3's own mutation pass sharpened this further:
> the term is reachable at the flag's re-derivation instant only when
> the sixteenth shift lands INSIDE the `hpos == 0` tick, and a scenario
> was added to produce exactly that line.
>
> *[Amendment A1 to ADR-0042 (R0553), RATIFIED 2026-11-08, the machine's Denise only; the Frozen Reference keeps this annotation:
> the predicate also admits an armed channel whose data words are both 0, with both shifters and `spr_out` 0 (ADR-0042 D1-A1). D3's
> step 1 can then write `spr_sr_left` of a zero-shifter channel - a reload to 16 or a count down, emitting only zeros - and the skip
> leaves it frozen, unobservably (D2-A1).]*
>
> The skip is INSIDE the helper, not at its call site, so D8's
> single-call-site count (check 10) is untouched, and `den_tick` does
> not become a second producer of presence.

### D5 — The Display Representation gains sprite presence; the merge is the only write

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) — the SITE
> moves, the BOUND does not.** The three buffer stores and `den_units++`
> now live in `den_emit`, still inside the one
> `AM_CHIPSET_DEN_LINE_PERIODS` guard check 8 asserts, and `den_emit` is
> still the only writer of `den_spr` outside reset. `den_quiet_run` emits
> its run's periods THROUGH `den_emit` rather than storing through
> pointer aliases, which is why check 8 is unchanged rather than
> re-written to see aliased stores (ADR-0054 D5 names the alternative and
> its price). See ADR-0054 D3.
>
> *Amendment A1 of ADR-0054 (RATIFIED 2026-09-10): the
> per-period call cost the quiet run its gain (Gate 4), so `den_quiet_run`
> now fills through `den_emit_run` — a second named writer of `den_spr`
> with the same bound computed once and INDEXED stores, not pointer
> aliases — and check 8 is re-written to two named sites with the run's
> bound pinned by its spellings. The bound is not traded; the site count
> is.*


`den_line[..][u]` receives D4's colour (the merged one); `den_code`
stays the PLANAR code of the playfield (unchanged — collision "depends
only on the actual bits present in the odd-numbered or even-numbered
bitplanes", node015C); `den_spr[..][u]` receives the eight presence
bits. `am_display_line_t` gains `const uint8_t *sprites`, whose READER
is the host harness (*C9*: R0429's collision logic runs inside the
machine and reads `den_spr` directly; publishing the presence across
§21.3's boundary exists so Gate 4 here and R0429's Gate 4 can observe
it without owning it — §15.7 — the same reason ADR-0037 D5 gave for
`den_code`); the lifetime contract (ADR-0037 D5, C3) covers it. Presence is recorded on every
period, border included, so R0429 has the raw fact and decides the
window question itself (its own Gate 0). *(**R0429, 2026-09-04,
ADR-0039 D1's C6:** the collision logic reads the period's LOCAL
presence inside `den_tick`, not this buffer — so the host harness is
the buffer's ONLY reader, which strengthens rather than changes what
*C9* decided. The window question was decided as C-CX1.)*

### D6 — Order: `spr_tick` before `den_tick` is now a CONSTRAINT

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) — a SECOND
> PRODUCER of `present` is LICENSED, explicitly.** `den_sprites` remains
> the one place that COMPUTES a period's presence. `den_quiet_run`
> produces `present ≡ 0` without calling it, and the second producer is
> licensed because its value is derived from the very predicate
> (`den_spr_quiet`) that governs `den_sprites`' own early-out — the same
> fact, read once per run instead of once per period. The ORDER this
> decision constrains is unchanged, and gains a second reason: it is
> coupling (a) of ADR-0054 D1's observation contract. See ADR-0054
> D2/D3.


ADR-0037 D6 left the `spr_tick`/`den_tick` order free and predicted this
release would fix it. It is fixed: `spr_tick` lands a line's DATA/DATB at
the channel's slots (colour clocks $15–$33, F-DS14) and writes
`spr_armed`; `den_tick` compares and shifts in the same tick — so a
DATA landing at colour clock w must precede w's periods. The same holds
for a Copper MOVE to SPRxPOS/DATA (`cop_tick` before `den_tick`, ADR-0037
D6). `den_tick` stays after `spr_tick` and before `blt_tick`; the
structural check asserts all three positions. No other order changes.

### D7 — What stays stored, and what this release does not decide

SRC-3 (CTL bit 3): stored, not consumed. Collision (CLXCON/CLXDAT):
R0429, which reads `den_spr` and `den_code` *(**DONE, 2026-09-04,
ADR-0039** — from the period's local values, D1's C6)*. ECS sprite features:
excluded (F-DS12). The genlock/ZD interplay with sprites: out of scope.
Sprite DMA sequencing, VSTART/VSTOP, reuse, the field restart: R0412's,
untouched.

### D8 — Gate 3 bounds and Gate 4 obligations

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified).**
> `den_sprites`' single call site (check 10) is unchanged — it is still
> called only from `den_tick` — and so is `den_tick`'s own position by
> name (check 1). What R0446 adds is that `den_tick` is now called from
> TWO places itself: `am_chipset_tick`'s `hpos == 0` branch and
> `den_flush`'s replay. That is not a widening of this decision's
> single-site claims, which are about the helpers' callers inside Denise;
> it is the deferral, pinned by checks 17 and 18. See ADR-0054 D1/D3.


Gate 3 (Opus, `gate-new-mechanism-implementation`) implements D1–D6
with these bounds, exhaustive:

- `include/aminds/am_chipset.h`: the D1 scalars and buffer; the
  `sprites` pointer in `am_display_line_t`; BPLCON2 field macros
  (PF2PRI, PF2P, PF1P) and the SPRxCTL ATT macro; the header's release
  chronicle gains an R0428 entry; the `spr_armed` "until R0428" and the
  R0412 block's "STORED AND NOT CONSUMED" comments reworded (consumed);
- `src/machine/am_chipset.c`: reset lines; D3's sprite phase inside
  `den_tick` between its steps 5 and 6 as one static helper
  `den_sprites(...)` returning the merged colour and the presence byte;
  **the step-6 change of C-DS9** — `den_hold` := the playfield `rgb`,
  `den_line` := the merged colour, `den_spr` := presence (*C1*; the Gate
  1 draft's "the only change to `den_tick`" was false); **`den_colour`'s
  signature widened** to return the dual-playfield codes pf1/pf2 beside
  `rgb` and `code`, so `den_sprites` never re-derives ADR-0037 D4 step
  1's odd/even split — ONE spelling (*C2*; re-extracting pf1/pf2 from
  `code` inside `den_sprites` is forbidden); the accessor fills
  `sprites` — pf1/pf2 are DEFINED in every mode: the odd/even codes in
  dual-playfield mode, 0 otherwise (D4's single-playfield branch never
  reads them — *attempt 2 C3*); `bpl_tick`, `cop_tick`, `spr_tick`,
  `blt_tick`, the decode table: untouched;
- **the claim sites R0428 falsifies, SWEPT (*B1*), each with its
  disposition — all comment or message edits, no behaviour change:**
  `src/machine/am_chipset.c` — the sprite engine's block comment
  ("R0428 is the release that serializes these channels") and the
  `spr_vstart` comment ("HSTART … deliberately NOT derived here") →
  reworded to say where it now is; the BPLCON2 write-case comment
  ("stored for R0428") → consumed; the decode-table comment ("bits 5-0's
  sprite placements are stored for R0428") → consumed; the `den_colour`
  doc line ("R0428's merge needs it") → present tense; the tick-order
  comment ("RELATIVE TO `spr_tick` IT IS FREE THIS RELEASE … R0428 MAKES
  IT A CONSTRAINT") → the constraint stated (D6). `include/aminds/
  am_chipset.h` — the `spr_armed` "until R0428" line and the R0412
  block's "STORED AND NOT CONSUMED" phrases → consumed; the BPLCON2
  "STORED AND NOT CONSUMED until R0428 … because no sprite pixel reaches
  the playfield pipeline" paragraph → consumed; the ADR-0037 D7 "BPLCON2
  bits 5-0 are stored for R0428" note → consumed; the `den_code` doc's
  "R0428's merge will read" → present tense; the release chronicle gains
  an R0428 entry, and its R0427 entry's "There is still no sprite pixel,
  no priority and no collision (R0428/R0429)" is DATED history, left as
  written with this reason (ADR-0037 D2's chronicle precedent).
  *Gate 3 departure D-1 (2026-09-03, rule 14, accepted at Gate 4): a
  sixth `am_chipset.c` comment site — the Denise block header above
  `den_load`, whose "WHAT IT READS" and "WHAT IT WRITES" sentences the
  sprite phase made incomplete (it now also reads BPLCON2's placements
  and the eight channels' POS/CTL/DATA/DATB/armed, and writes D1's
  scalars); corrected, the departure named in the comment. General
  lesson, carried to the live register: block comments describing a
  FUNCTION's inputs and outputs carry no release number and are missed
  by release-number sweeps — sweep for the function's name too.*
  Two more from attempt 3's sweep (*attempt 3 C3*): `am_chipset.c`'s
  `den_colour` comment "with no sprites in this release the rule is
  exactly front-then-back-then-background" → reworded (the sprite merge
  follows in `den_sprites`); the `am_display_line_t` doc block ("its
  12-bit colours, its six-bit planar codes, its length and the line
  number") → gains the presence buffer. Three more sites from attempt
  2's sweep (*C2*): `am_chipset.c`'s
  C-DN5 comment ("node00BE's vertical bar … is R0428's") → present
  tense ("is R0428's, rendered by `den_sprites`"); `am_chipset.h`'s
  `spr_armed` entry's "R0427 makes the PLAYFIELD pipeline and merges no
  sprite pixel … so this field is still consumed by nothing" → consumed
  (the whole entry reworded, not only its first line); the R0412
  chronicle entry's "not sprite pixels" — DATED history, left with this
  reason (the chronicle rule covers R0412 and R0427 alike).
  `tests/machine/test_sprite_dma.c` — a WITNESS SITE (it already is one
  from R0427's D8): its header's "because it does not exist yet (F-SP11)
  … `spr_armed` and HSTART are STORED AND NOT CONSUMED" → reworded
  (consumed at R0428, this suite's scope unchanged); its assertion
  message "will one day be rendered from (F-SP11, the Denise release's)"
  → "is rendered from since R0428" — both claim corrections, no
  behaviour change. `tests/machine/test_denise_playfield.c` — NOT
  edited (obligation 10 rests on it): its "read by nothing here"
  message and its header are DATED to R0427's own scope ("here" = this
  suite), stated so, the R0427 precedent for `test_bitplane_dma.c`;
- `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`: the `sizeof(am_machine_t)`
  figure moves by exactly the D1 growth;
- `tests/machine/test_denise_sprites.c` (new, registered in CMake and
  `verify`); `tests/check_denise_structure.sh` extended with the
  genuinely new checks only (*C10a*: its check (1) already asserts
  `spr_tick` < `den_tick` < `blt_tick` by name): the `den_spr` bound;
  the new reset lines; `den_sprites` called from exactly one site;
  `den_hold` assigned from the playfield colour at exactly one site;
- ADR annotations in place: ADR-0028 (the four-element F-SP11
  accounting of the Amends header), ADR-0037 (D5 buffer/accessor, D6
  constraint, C-DN2 refinement, C-DN8's definition, step 6's
  one-assignment change);
- no other file; `test_denise_playfield.c` is NOT edited — a machine
  with no sprite armed must produce the identical Display Representation
  (obligation 10).

Gate 4 acceptance, white-box on the Display Representation:

1. **sprite_display.asm as a real program** (the R0427 method): the
   spaceship (node00BD's data): lines 109–113 (VSTART $6D), **lores
   positions 192–207** (HSTART 192 = POS byte $60 ≪ 1; the listing's own
   "V = 65, H = 128" comment adds chapter 4's halved window offset 64 to
   the true sprite axis — the ship actually lands 63 lores pixels into
   the 129-based window, *B1/attempt 3 C1*)
   show node00BC's codes
   → COLOR17 $0FF0 / COLOR18 $00FF / COLOR19 $0F0F, code-0 pixels
   showing the playfield (bitplane $FFFF → COLOR01 $0000) and, outside
   the window, the border $0008; BPLCON2 $0024 puts the sprite in front
   of the playfield; the seven null sprites show nothing.
2. **Attachment:** node00C6's SPRITE0/SPRITE1 pair → Table 4-5's codes
   (five colours plus transparent from registers 17–31); the same pair
   with the odd sprite moved one line down → the even sprite alone from
   17–19 and the odd alone from 20/24/28 (node00C6's revert sentence).
3. **Fixed priority:** two overlapping sprites, the lower number in
   front (Figure 4-11); sprite 7 behind sprite 0 wherever both are
   present; a transparent pixel of the front sprite shows the sprite
   behind it (node00B7).
4. **Placements:** Figure 7-3's case (dual playfield, PF2PRI = 1, PF2P
   = 010, PF1P = 000): sprite 0 visible over PF2, hidden under PF1, and
   PF2 hidden under PF1 where PF1 is present; Table 7-2 for each v with
   groups 0–3 (a sprite of group g visible iff g < v); the single-
   playfield case uses PF2P and ignores PF1P (node0159's box); BPLCON2
   = 0 hides an armed sprite behind a non-zero playfield pixel and shows
   it over code-0 background.
5. **Clipping:** a sprite straddling HSTART and HSTOP, and one on a
   line outside VSTART–VSTOP: only the in-window pixels merged, the
   presence bits recorded everywhere (D5).
6. **No-data behaviour:** SPREN cleared mid-sprite → the last fetched
   line repeats on every following line at HSTART (node00BE's vertical
   bar) until CTL is written; manual mode (DMA off): DATB then DATA
   written → a bar from that line on; a CTL write ends it; a POS write
   moves it on the next line unless the new position is still ahead of
   the beam on this line, in which case it re-matches now (node00C7;
   C-DS2 — *O6*).
7. **Serialization facts:** sixteen lores pixels per line, each two
   identical hires periods whether HIRES is set or not (F-DS9); the
   seventeenth pixel transparent; a POS rewrite to a later position
   after the match does nothing until the next line (equality, F-DS13);
   a second match within the same line (POS rewritten to a position
   still ahead) reloads (C-DS2).
8. **Coordinate axis (C-DS1, *B1*):** HSTART 129 puts the sprite's
   first pixel at lores position 129 = DIWSTRT $81's first window pixel;
   HSTART 128 puts it one pixel left of it, clipped; SH0 moves it one
   lores pixel. **node02D3's own limits as a second oracle (*attempt 3
   C7* made the numbers explicit):** with sprite_move.asm's constants,
   POS byte 64 (HSTART 128) puts the sprite's pixels at 128–143 — the
   leftmost one position outside the window that opens at 129; POS byte
   215 (HSTART 430) puts them at 430–445, the rightmost at 445 with
   positions 446 and 447 free before HSTOP's 448; and vertically, VSTART
   44…238 with VSTOP = VSTART + 6 puts the sprite's last line at 243 =
   the window's last line (DIWSTOP $F4 → 244 exclusive) — the vertical
   axis coinciding with the register's exactly is the strongest evidence
   that the horizontal one does too.
9. **HAM hold (C-DS9):** a HAM line with a sprite over it — the pixels
   right of the sprite are what they would be without the sprite.
9c. **CTL mid-shift (C-DS10, *attempt 3 C5*):** a CTL write in the
   middle of a sprite's sixteen pixels — the remaining pixels still
   emitted on this line, nothing on the next.
9b. **Line-end crossing (C-DS7, *attempt 2 B2/C5*):** a sprite matching
   at lores 450 emits its first pixels at the end of line N and the
   remainder at positions 0… of line N+1, presence recorded in both
   published lines, no reset at the boundary.
9a. **Three one-assertion cases (*C8*):** ATT set in an EVEN channel's
   CTL has no effect (node003F: "odd sprites"); under attach `den_spr`
   still carries each channel's OWN presence bit (C-DS4 — the even
   channel's bit clear where only the odd channel's bits are set, and
   vice versa); a Copper MOVE to BPLCON2 at colour clock w changes the
   placement from w's first period (C-DS5/C-DS8).
10. **Invariance:** every pre-R0428 suite green and unmodified,
    `test_denise_playfield.c` included; with no sprite armed the
    Display Representation is byte-identical to R0427's for the three
    listings; two machines byte-identical after a PAL frame with
    sprites, display and Copper live.
11. **Structural:** `spr_tick` < `den_tick` < `blt_tick`; `den_sprites`
    at one site; every D1 scalar reset; the `den_spr` bound.

### D9 — Conventions register (owner R0428/this ADR; trigger)

| id | convention | trigger |
|---|---|---|
| C-DS1 | the sprite comparator and the display-window comparator share ONE lores beam axis — HSTART h displays from lores position h (offset 0); what the corpus cannot settle is a ±1 pipeline offset in Denise's sprite path (D3). *History (*attempt 1 C3, attempt 2 B1*): the Gate 1 draft derived +65 from chapter 4's "pixel 64" against DIWSTRT $81; the corpus decides for 0 — node00B1/node006F's shared (0,0) axis, node02D2's "Horizontal start * 2 in low byte" (chapter 4's 64 is the halved register value, the POS byte), and node02D3's bounce limits (POS bytes 64…215 touch the 129…448 window's edges under 0 and run off the line under +65); chapter 4's "add 64"/"H = 128" prose is a RECORDED OUTLIER (F-DS4, the record's Family-B table)* | a hardware capture aligning a sprite's left edge with the window's — settles the ±1 residual *[Amendment A1 (R0580), RATIFIED 2026-12-04: the one axis is Denise's counter c (2..455), shared with the window flip-flop of ADR-0037 A3.]* |
| C-DS2 | a match while a converter is shifting reloads it (D3) | hardware trace of a POS rewrite mid-shift |
| C-DS3 | attached pair with one channel absent: the four-bit rule with the absent channel's bits 0 — node00C6's revert sentence generalised (D3) | hardware capture |
| C-DS4 | presence per channel = its own code ≠ 0, attach or not, recorded on every period, window-independent (D3, D5) | R0429's Gate 0 *(**ANSWERED 2026-09-04 by ADR-0039's C-CX1** — the window gates the COLLISION, not the presence; C-DS4 stands unchanged as a live convention and is RE-ROWED with a hardware trigger: a capture of an attached pair's presence under collision, owner the milestone release flow)* |
| C-DS5 | mid-line POS/CTL/DATA/DATB/BPLCON2 writes take effect at the next period (D2) | hardware trace |
| C-DS6 | no separate sprite pipeline latency: alignment to the playfield is C-DS1 alone (D3) — so sprite/playfield registration rests on the SUM of C-DS1 and R0427's C-DN10 (the playfield's 6-period tap), and the trigger tests that sum, not either alone (*O5*) | hardware trace of a sprite's edge against a bitplane edge |
| C-DS7 | a sprite whose 16 pixels cross the line's end continues into the next line's first positions — the converters have no line-end reset, R0427's boundary rule applied unchanged (D3; *attempt 2 B2*: the Gate 1 row said "cut", which D3 never implemented) | hardware capture of a sprite matched near the line's end |
| C-DS8 | ATT, PF1P/PF2P/PF2PRI read per period (D3, D4) | hardware trace |
| C-DS9 | the HAM hold follows the playfield path's colour, not the merged colour (D4) | a hardware capture of a HAM line with a sprite over it |
| C-DS10 | a CTL write mid-shift stops further loads but lets the current sixteen bits finish (Figure 4-13's latch gates only the load; node00C8's "or to the screen" recorded as the outlier) (D3) | hardware trace of a CTL write during a sprite's sixteen pixels |

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3, applied in
> place).** D5 is **satisfied UNCHANGED**. Presence is still recorded on
> every period, window or not, per channel and not per pair (C-DS4): the
> skip path writes `*out_present` BEFORE it returns, so a skipped period
> records the 0 the ungated loop would have recorded, and `den_spr`
> keeps its single assignment site inside the one bound guard (check 8).
> The merge remains the only writer of the emitted colour, and the skip
> returns `rgb` — the PLAYFIELD colour — never the local `sprite_rgb`,
> which under the predicate is its initial 0 and would have painted
> black over every idle line. That is one of ADR-0042 D5 obligation 10's
> mutations, and it is caught by three suites at once.

## Alternatives considered and rejected

- **A separate sprite engine after `den_tick`, re-reading the line
  buffer.** A second pass over 908 periods and a second copy of the
  window/priority state; the per-period merge inside `den_tick` is one
  pass and one owner. Rejected.
- **Comparing HSTART against hpos (colour clocks).** Loses SH0's lores
  resolution (node00A5's 140 ns increment). Rejected.
- **Using R0427's combined `rgb` whenever any playfield beats the
  sprite.** Wrong on node0159's own case (PF2 in front by PF2PRI, yet
  blocked by a sprite that PF1 blocks → PF1 shows). Rejected (D4).
- **Presence by pair, ORed.** Forecloses CLXCON's ENSPx choice ("Enable
  sprite 1 (ORed with sprite 0)" is the collision logic's, per pair,
  under a control bit). Rejected (C-DS4).
- **Updating the HAM hold with the merged colour.** Would make HAM
  pictures change to the right of every sprite; no source describes it
  (D4, C-DS9). Rejected.
- **Consuming SRC-3's bit 3.** It is ECS's SHSH0 (F-DS12); on OCS no
  meaning. Rejected.
- **A +65 sprite/window offset** (the Gate 1 draft, from chapter 4's
  "pixel 64"). Rejected at Gate 2 attempt 2 on node00B1/node006F,
  node02D2's halving comment and node02D3's bounce limits (C-DS1's
  history). Recorded here because it was ratified in no version and
  must not return from the same chapter-4 prose.
- **A line-end clamp for sprite converters** (the Gate 1 draft's C-DS7
  wording). No source; R0427's boundary rule already says serializers
  keep draining. Rejected (D3, C-DS7).

## Consequences

- `am_chipset_t` grows by 1,872 bytes (*B2*); the static assertion
  moves to the compiler's figure; the SIXTEEN files that define
  `machine_state_equal` at R0428's start (*C6* — `test_denise_playfield.c`
  was the sixteenth; `test_denise_sprites.c` makes seventeen) cover the
  new state for nothing.
- `am_chipset.c` grows again — 7,090 lines at R0428's start, plus the
  sprite phase (*C6*); the live register's TU-split row is extended with
  this release, owner and trigger unchanged (the §16.2 residual is
  carried, not resolved).
- `den_tick` gains per colour clock: eight comparisons and shifts at
  the two lores boundaries, four pair evaluations and one resolver per
  period — constant, allocation-free; still unmeasured on the Pi 4
  (C-DN8's trigger).
- ADR-0028's F-SP11 loses its first element; `spr_armed`, HSTART and
  ATT are consumed at last; ADR-0028 and ADR-0037 annotated.
- No new constant enters the model: the sprite axis is the window's
  (C-DS1), the only numbers being the manual's register encodings.
- Kickstart 1.3's pointer (a sprite) becomes visible when the Historical
  Boot milestone reaches it.

## Future implications

- R0429 reads `den_spr` and `den_code` per period, applies CLXCON and
  sets CLXDAT in the machine (Annex A.1's condition 1, held open by
  R0427, discharged there); it decides whether clipped sprites collide.
  *(**Done, 2026-09-04, ADR-0039:** from the period's local values
  rather than the buffers (D1's C6); a clipped sprite's overlap does
  NOT register — collisions are evaluated only inside the window,
  convention C-CX1.)*
- Every hardware trigger above joins R0427's in the Visual/hardware
  track; C-DS1's offset is the one a single photograph of a known sprite
  against a known window would settle.

## Amendment A1 (R0580) — the sprite comparator reads Denise's counter c: D3's single lores beam axis, made explicit at the line's wrap

*Text as ratified (revision 5); the release's copy is `releases/R0580_Right_Edge/docs/gate1/adr_0038_a1.txt`. Applied here at R0580's Gate 3 (2026-12-05, Opus 5.5), headings one level down, with the in-place annotations marked "Amendment A1 (R0580)" at the Status, D3's Match paragraph and the C-DS1 row. The draft's title bracket was: [DRAFT, Gate 1, revision 1; revision 3 after Gate 2 round 1: B1].*

**Status: RATIFIED by Francesco 2026-12-04, verbatim: "a: ratifico (Recommended)"** (the fourteen points of `releases/R0580_Right_Edge/specs/right_edge.txt` section 11, revision 5.1, and the texts of the amendments and annotations in `docs/gate1/`; record: `releases/R0580_Right_Edge/docs/gate2/risposte_ratifica.md`).

*(Before, the draft's status:)* Status: DRAFT FOR GATE 2 and for Francesco's ratification. Written by Sonnet 5.5 at Gate 1, 2026-12-04. ADR-0038 has no earlier amendment; this is its first. Applied at Gate 3's first step,
with the in-place annotation "Amendment A1 (R0580)" at D3's Match paragraph and at the C-DS1 row. Companion of ADR-0037 A3 (the counter c and the window); read with it.
Marks: [SOURCED] | [ADOPTED] (his 2026-12-04 "a: adotto come ipotesi (Recommended)") | [DECIDED] | [UNSETTLED].

### A1.1 What it decides
  D3's Match paragraph: "HSTART_n := ((spr_pos[n] & $FF) << 1) | (spr_ctl[n] & 1) ... If spr_armed[n] and p == HSTART_n - the sprite comparator and the display-window comparator share ONE lores
  beam axis, offset 0". After ADR-0037 A3 the window comparator reads Denise's counter c (c = p for hpos >= 1; c = 454 + (q >= 2) at hpos 0, the previous Denise line's last two positions).
  Leaving the sprite match on p would give Denise two horizontal axes that disagree at exactly four positions (p = 0, 1 at hpos 0 against c = 454, 455), against D3's ratified single axis. A1
  makes the single axis explicit: the sprite match is armed && c == HSTART_n. Nothing else in D3 changes (the shift, the reload, the merge rule, the quiet phase).

### A1.2 Why  [DECIDED, by D3's own ratified text; cross-checks]
  [SOURCED] sprites start on an equality with the beam counter "when the horizontal position of the video beam equals the horizontal value in the position register" (node00C8, node0040, Figure 4-13);
  sprite and window share one (0,0) axis (node00B1, node006F); a sprite outside the display window is clipped (node01CD, which is ADR-0038's merge rule).
  [ADOPTED hypothesis-grade] WinUAE matches sprites against the same Denise counter as the window (drawing.cpp:2770, 2831: "s->xpos_lores == denise_hcounter"); the counter's range and restart are
  ADR-0037 A3's.
  Consequences: SPRxPOS horizontal 0 and 1 never start a sprite (c never takes them); 454 and 455 start it in the NEXT row's colour clock 0 (periods 0..1 for 454, 2..3 for 455) and only if that
  period is in window (merge rule). Measured on the host at Gate 0, with sprites on c against on p: NO change in any row of the four titles (Workbench 1.3 has 38,413 matches at horizontal 0/1 today,
  all of null sprites; Spooky Town arms a channel at 454/455 on 3,472 line ends; State of the Art's sprite pixels newly visible are in row periods 34..59, 2,068-2,110 periods, from the window
  change, not from this match).
  REVISION 3 (Gate 2 round 1, B1): the State of the Art sprites at row periods 34..59 were NOT the tail of line v: they are line v+1's OWN sprites, positioned in its left blanking band (hpos
  8..14, c = p = 17..29), exposed because the flip-flop was held across the wrap (a sprite started at c = 454/455 covers only row periods 0..33). Under ADR-0037 A3's gate (D-A3.9) they stay
  out of window, as today: measured on the probe (docs/gate2/evidence/b1_measurements.txt), State of the Art's band M (row periods 30..185) is identical to today's in all 12,800 fields under the
  gate, where without it 3 fields differed. The sprite axis itself (this amendment) is unaffected by the gate: the match reads c whatever the window says; the merge rule decides visibility.

### A1.3 The decision
  D-A1.1: in both trees, the match reads c. Machine: src/machine/am_denise.c:544-547; Frozen Reference: reference/src/machine/am_chipset.c:8479-8482 (the one patch of the ninth correction).
  D-A1.2: C-DS1 (the shared axis, offset 0; the +-1 pipeline residual stays UNSETTLED) is annotated: the axis is Denise's counter c.
  D-A1.3: C-DS4 (collisions and the window; "answered by C-CX1", ADR-0039) is annotated: the window it reads is ADR-0037 A3's.
  D-A1.4: NOT changed: SPRxPOS's nine-bit assembly, the armed latch, a match while shifting reloads (C-DS2), the sprite DMA lines (CC-21, ADR-0028 A1: first control fetch on line 25 PAL), the quiet phase.

### A1.4 Alternatives (7.5)
  (a) Leave the match on p: two axes, four positions disagree; rejected (D3's own text).
  (b) Compare on c only for 454/455 (a special case): a second spelling of the match; rejected.
  (c) Clamp SPRxPOS horizontal to 2..453 (refuse 454/455): invents a refusal the sources do not state; rejected.

### A1.5 Frame dependency (R0579 B1; specs section 1)
  The sprite axis shares the counter's alignment c = p (ADR-0037 A3, UNSETTLED U-A). If the hardware's counter followed the Copper's frame of node004C rather than the model's (15 lores apart,
  R0579 research section 11), a sprite at 454/455 would start up to 15 lores later in row v+1; sprites inside 2..453 are unaffected (their axis is the window's, as D3 ratified). The picture-end
  boundary (AM_DEN_PICTURE_END_P) reaches sprites only in the row after a window's last line (State of the Art: row 0, fields 3529, 9450, 9451 between B = 15 and B = 30). Reopened by the
  real-A500 test of R-DIW-WRAP-HW (a sprite band at SPRxPOS 450..455). REVISION 3: those three fields were measured WITHOUT the gate; with it the B = 15 / B = 30 difference is re-measured by
  Gate 3's decomposition builds (specs RE-11.5), not assumed.

### A1.6 Acceptance and tests
  T-WIN W8 (specs 7.1): armed channels at SPRxPOS horizontal 0, 1, 2, 454, 455; mutant RM20 (the match on p) killed. Existing: tests/machine/test_denise_sprites.c amended in place (its "WIDE OPEN"
  fixture, RE-10.2); tests/machine/test_sprite_dma.c read, expected unchanged; releases/R0557_Spooky_Artefacts/tests/host/test_sprite_ctrl_line.c (and _ref) amended in place (1 assertion each, to be sorted
  FIXTURE or RULE CHANGED at Gate 3). The Oracle at epsilon = 0 on four titles proves the two trees agree.

### A1.7 The section 2.3.1 reading
  As ADR-0037 A3.7: the correction rests on his adopted hypothesis; the sprite axis itself is ADR-0038 D3's, ratified, so this amendment adds no new hypothesis.

### A1.8 Register
  C-DS1's trigger unchanged (a hardware capture aligning a sprite's left edge with the window's); R-DIW-WRAP-HW's sprite band (A1.5) added to it.

---

## Annotation by R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", form B "a: assembly, forma B (Recommended)"); placed at R0583's Gate 3, 2026-12-08

The clauses above are kept as they were ratified; this note records what ADR-0094 (docs/adr/0094-neon-kernels.md, its Amends table 0094.A) changes or annotates in them.

- **D3 (row 9, ANNOTATES).** STEP 1 and STEP 2 of the sprite phase may be computed by `am_den_spr_step_neon` (the AArch64 kernel, eight channels at once) where the build defines AM_SIMD_NEON; their scalar text, moved verbatim into `den_spr_step_scalar`, is the contract; the single call site of `den_sprites` in `den_tick` is unchanged.
