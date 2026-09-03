# ADR-0038 — Denise, part 2: sprite serializers, attachment, video priority, and the merge

- **Status:** **Proposed** — Gate 1 draft 2026-09-03, awaiting the blind
  Opus Gate 2 review and Francesco's ratification (Manifest §4.1, §6.3).
  Model: drafted on the session's model; the Gate Model Policy escalates
  R0428 to Opus for Gates 2 and 3 by Gate 0's dependency analysis.
  Release document: `releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`.
- **Date:** 2026-09-03.
- **Release:** R0428 (Denise sprites). Gate 0 record:
  `releases/R0428_Denise_Sprites/docs/research_gate0.md` (commit fa37f6e)
  — every F-DSn and C-DSn cited below is defined there; F-SPn are
  R0412's, F-DNn and C-DNn R0427's.
- **Amends:** ADR-0028 D6 (F-SP11's first element — serial output, the
  horizontal comparison, colours 16–31, attachment, sprite/playfield
  priority, the DMA-off bar — is DISCHARGED here; collision stays
  deferred to R0429; ADR-0028 is annotated in place); ADR-0037 D5/D6
  (the Display Representation gains a per-period sprite-presence buffer
  and the accessor a third pointer; the `spr_tick` → `den_tick` order
  becomes a CONSTRAINT, as D6 predicted); ADR-0037 C-DN2 (the HAM hold
  is the PLAYFIELD path's output, refined by C-DS9 — annotated in
  place). ADR-0026, ADR-0036, ADR-0015: not touched (no fetch, no bus,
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

Four things make it new architecture (the record's dependency
analysis): eight per-channel comparator/serializer pairs running at
lores-pixel resolution inside the hires-period pipeline; the attach
mechanism, which turns two channels into one four-bit object; the video
priority resolver, whose relations are not transitive and whose one
worked case the manual resolves in prose (F-DS6); and a coordinate
relation between sprite HSTART and the display window that the corpus
gives only through two worked examples (F-DS4, C-DS1).

## Decisions

### D1 — State: eight serializers, one presence buffer, reset 0

Added to `am_chipset_t`, next to R0412's `spr_*` and R0427's `den_*`:

| scalar | width | what it is |
|---|---|---|
| `spr_sr_a[8]`, `spr_sr_b[8]` | u16 | the two parallel-to-serial converters per channel (Figure 4-13), loaded from `spr_data[n]`/`spr_datb[n]` at a horizontal match, shifted left once per LORES pixel (F-DS3), MSB first |
| `spr_sr_left[8]` | u8 | bits remaining, 16 at a load, 0 = the converter has emitted all sixteen and outputs 0 (F-DS3: "continues until all 16 bits have been transferred") |
| `spr_out[8]` | u8 | the channel's HELD two-bit code for the current lores pixel (bit 0 = DATA's bit, bit 1 = DATB's — F-DS5), taken at the pixel boundary and held through its second hires period (the `den_out` shape of ADR-0037 D3) |
| `den_spr[2][912]` | u8 | the Display Representation's third buffer: per hires period, bit n = sprite n is PRESENT (its own two-bit code ≠ 0 — C-DS4), window-independent; what R0429 reads |

No new registers. `spr_armed`, `spr_pos`, `spr_ctl`, `spr_data`,
`spr_datb` are R0412's, consumed as stored (write semantics unchanged:
DATA arms, CTL disarms — F-DS1). `bplcon2` bits 5-0 (PF2P2-0, PF1P2-0),
stored since R0427, are consumed here. Reset: every new scalar 0 (each
with its explicit reset line; the buffers by a loop, R0427's R-3 form).
Growth: 2 × 912 + 8 × 5 = 1,864 bytes; `sizeof(am_machine_t)` moves and
the RPi4 static assertion with it (D8).

### D2 — Registers: nothing new; two fields become consumed

BPLCON2 PF2P2-0 (bits 5-3) and PF1P2-0 (bits 2-0) are consumed by D4
(F-DS6). SPRxCTL's ATT (bit 7 of the ODD channel's word — F-DS5) is
consumed by D3. SPRxCTL bit 3 (SRC-3) is NOT consumed — F-DS12 explains
the two summaries' disagreement (it is ECS's SHSH0) and the row stays.
Writes during display land immediately and take effect at the next
period (C-DS5, C-DN1's shape); node00C7's "you can manually move the
sprite horizontally at any time" is the sourced half of that.

### D3 — The sprite pipeline, per hires period, inside `den_tick`

Between ADR-0037 D3's step 4 (the window compare, which yields the
playfield's `code`/`rgb` for the period and `in_window`) and its step 6
(emit), `den_tick` performs, for the period at lores position p =
2·hpos + (q ≥ 2):

1. **Pixel boundary work (q even only — sprites are lores objects,
   F-DS3/F-DS9; on odd q the latches hold).** For each channel n:
   - **Match.** HSTART_n := ((`spr_pos[n]` & $FF) ≪ 1) | (`spr_ctl[n]` &
     1) (F-SP3/F-DS4, nine bits of lores pixels). If `spr_armed[n]` and
     p == HSTART_n + 65 (**C-DS1**: the sprite coordinate origin sits 65
     lores positions left of the window coordinate's — F-DS4's
     derivation from "pixel 64" ↔ DIWSTRT $81 and the spaceship's HSTART
     192 for H = 128): `spr_sr_a[n]` := `spr_data[n]`, `spr_sr_b[n]` :=
     `spr_datb[n]`, `spr_sr_left[n]` := 16 (node0040: "When a horizontal
     comparison occurs, the buffers are dumped into shift registers").
     A match while a converter is still shifting reloads it (C-DS2).
     The comparison is an EQUALITY at one lores position per line
     (F-DS13); an unarmed channel never matches (node0040: "Writing to
     the SPRxCTL register disables the sprite").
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
   means for collision).
3. **The sprite winner.** The present object with the lowest channel
   number (node0156: "the lower-numbered sprites appearing in front";
   an attached pair carries its even channel's number). Its group g :=
   channel / 2 (node0157). If no object is present, or `in_window` is
   false (F-DS7: "You cannot display objects outside of the defined
   display window" — the border hides sprites too), the period's colour
   is R0427's `rgb` and D4 is skipped.
4. **D4's resolution** produces the period's colour.

The 65 in step 1 is the only constant this release adds; D3's comparison
could equivalently be written HSTART_n == p − 65, and the ADR states it
once.

### D4 — Video priority: the resolver, from Table 7-2 and node0159's own case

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
with the merged colour: node008F describes the hold inside the colour
selection that follows the bitplanes ("the value in the color output
circuitry is held, and one of the three components … is modified by
bits coming from certain preselected bitplanes"), sprites are merged
"to video priority" after the converters (Figure 4-13), and the
alternative would make a HAM picture change to the right of every
sprite — a rendering no source describes. Corpus-silent in the letter;
convention with a hardware trigger; ADR-0037 C-DN2 annotated ("emitted"
→ "emitted by the playfield path").

### D5 — The Display Representation gains sprite presence; the merge is the only write

`den_line[..][u]` receives D4's colour (the merged one); `den_code`
stays the PLANAR code of the playfield (unchanged — collision "depends
only on the actual bits present in the odd-numbered or even-numbered
bitplanes", node015C); `den_spr[..][u]` receives the eight presence
bits. `am_display_line_t` gains `const uint8_t *sprites`; the lifetime
contract (ADR-0037 D5, C3) covers it. Presence is recorded on every
period, border included, so R0429 has the raw fact and decides the
window question itself (its own Gate 0).

### D6 — Order: `spr_tick` before `den_tick` is now a CONSTRAINT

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
R0429, which reads `den_spr` and `den_code`. ECS sprite features:
excluded (F-DS12). The genlock/ZD interplay with sprites: out of scope.
Sprite DMA sequencing, VSTART/VSTOP, reuse, the field restart: R0412's,
untouched.

### D8 — Gate 3 bounds and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`) implements D1–D6
with these bounds, exhaustive:

- `include/aminds/am_chipset.h`: the D1 scalars and buffer; the
  `sprites` pointer in `am_display_line_t`; BPLCON2 field macros
  (PF2PRI, PF2P, PF1P) and the SPRxCTL ATT macro; the header's release
  chronicle gains an R0428 entry; the `spr_armed` "until R0428" and the
  R0412 block's "STORED AND NOT CONSUMED" comments reworded (consumed);
- `src/machine/am_chipset.c`: reset lines; D3's sprite phase inside
  `den_tick` between its steps 4 and 6 — the only change to `den_tick`
  — as one static helper `den_sprites(...)` returning the merged colour
  and the presence byte; the accessor fills `sprites`; the sprite
  engine's block comment ("R0428 is the release that serializes these
  channels") and the `spr_vstart` comment on HSTART ("deliberately NOT
  derived here") reworded to say where it now is; `bpl_tick`,
  `cop_tick`, `spr_tick`, `blt_tick`, the decode table: untouched;
- `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`: the `sizeof(am_machine_t)`
  figure moves by exactly the D1 growth;
- `tests/machine/test_denise_sprites.c` (new, registered in CMake and
  `verify`); `tests/check_denise_structure.sh` extended (the three-way
  order `spr_tick` < `den_tick` < `blt_tick`; the `den_spr` bound; the
  new reset lines; `den_sprites` called from exactly one site);
- ADR annotations in place: ADR-0028 (F-SP11 first element discharged),
  ADR-0037 (D5 buffer/accessor, D6 constraint, C-DN2 refinement);
- no other file; `test_denise_playfield.c` is NOT edited — a machine
  with no sprite armed must produce the identical Display Representation
  (obligation 10).

Gate 4 acceptance, white-box on the Display Representation:

1. **sprite_display.asm as a real program** (the R0427 method): the
   spaceship (node00BD's data) at V = 65, H = 128: lines 109–113 (VSTART
   $6D), lores positions 257–272 (HSTART 192 + 65) show node00BC's codes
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
   moves it on the next line (node00C7).
7. **Serialization facts:** sixteen lores pixels per line, each two
   identical hires periods whether HIRES is set or not (F-DS9); the
   seventeenth pixel transparent; a POS rewrite to a later position
   after the match does nothing until the next line (equality, F-DS13);
   a second match within the same line (POS rewritten to a position
   still ahead) reloads (C-DS2).
8. **Coordinate relation (C-DS1):** HSTART 64 puts the sprite's first
   pixel at lores position 129 = DIWSTRT $81's first window pixel;
   HSTART h + 1 moves it one lores pixel; SH0 is that bit.
9. **HAM hold (C-DS9):** a HAM line with a sprite over it — the pixels
   right of the sprite are what they would be without the sprite.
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
| C-DS1 | sprite HSTART h displays from lores position h + 65 (F-DS4's two worked coordinate systems) (D3) | a hardware capture aligning a sprite's left edge with the window's |
| C-DS2 | a match while a converter is shifting reloads it (D3) | hardware trace of a POS rewrite mid-shift |
| C-DS3 | attached pair with one channel absent: the four-bit rule with the absent channel's bits 0 — node00C6's revert sentence generalised (D3) | hardware capture |
| C-DS4 | presence per channel = its own code ≠ 0, attach or not, recorded on every period, window-independent (D3, D5) | R0429's Gate 0 |
| C-DS5 | mid-line POS/CTL/DATA/DATB/BPLCON2 writes take effect at the next period (D2) | hardware trace |
| C-DS6 | no separate sprite pipeline latency: alignment to the playfield is C-DS1 alone (D3) | hardware trace of a sprite's edge against a bitplane edge |
| C-DS7 | a sprite whose 16 pixels cross the line's end is cut at the line (D3) | hardware capture |
| C-DS8 | ATT, PF1P/PF2P/PF2PRI read per period (D3, D4) | hardware trace |
| C-DS9 | the HAM hold follows the playfield path's colour, not the merged colour (D4) | a hardware capture of a HAM line with a sprite over it |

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
- **Deriving the 65 from a hardware model of Denise's counter.** No
  such counter is in the corpus; the two worked coordinate systems are
  what the manual gives, and the offset is recorded with its trigger.

## Consequences

- `am_chipset_t` grows by 1,864 bytes; the static assertion moves; the
  fifteen determinism suites cover the new state.
- `den_tick` gains per colour clock: eight comparisons and shifts at
  the two lores boundaries, four pair evaluations and one resolver per
  period — constant, allocation-free; still unmeasured on the Pi 4
  (C-DN8's trigger).
- ADR-0028's F-SP11 loses its first element; `spr_armed`, HSTART and
  ATT are consumed at last; ADR-0028 and ADR-0037 annotated.
- Kickstart 1.3's pointer (a sprite) becomes visible when the Historical
  Boot milestone reaches it.

## Future implications

- R0429 reads `den_spr` and `den_code` per period, applies CLXCON and
  sets CLXDAT in the machine (Annex A.1's condition 1, held open by
  R0427, discharged there); it decides whether clipped sprites collide.
- Every hardware trigger above joins R0427's in the Visual/hardware
  track; C-DS1's offset is the one a single photograph of a known sprite
  against a known window would settle.
