# ADR-0037 — Denise, part 1: the playfield serializer, the colour table, and the Display Representation

- **Status:** **RATIFIED by Francesco, 2026-09-03** (**D5 and C3 amended by ADR-0066 (R0518, ratified 2026-10-03)** for the scanline machine — inline note at D5) — his reply
  "Continua", given to the ratification summary that presented this ADR
  as the only pending decision after attempt 4's PASS WITH CONDITIONS
  (read as the ratification his two previous ones took the same form:
  "Ratifico, vai al Gate 3" for ADR-0035, "ok procedi con il Gate3" for
  ADR-0036; recorded verbatim so the reading is his to correct). Gate 3
  follows on Opus within D8's bounds. **Gate 3/4 annotations (2026-09-03,
  rule 14, in place — this ADR is ratified and is not rewritten):** one
  bounded departure from D8 (D-1, a sixth witness site, below in D8),
  four renderings of ADR silences (R-1–R-4, at the decision each fills),
  one inherited fact (the hires listing's LOF = 1 arm is unreachable
  under I-6). Full account:
  `releases/R0427_Denise_Playfield/docs/gate3_implementation_notes.md`.
  History: Gate 1 draft 2026-09-03; **Gate 2 attempt 1
  (blind Opus, `releases/R0427_Denise_Playfield/docs/gate2_review_attempt1.md`)
  returned FAIL with bounded remediation — four blockers B1–B4, eight
  conditions C1–C8, the architecture endorsed, and the Exec §18.3
  publication boundary DECIDED by that Gate (option (b), D5) — all
  applied, marked "*Gate 2 attempt 1: Bn/Cn*"**; **Gate 2 attempt 2
  (blind Opus, `gate2_review_attempt2.md`) returned FAIL with bounded
  remediation — two blockers B1–B2, five conditions C1–C5, attempt 1's
  items verified closed and the option-(b) boundary CONFIRMED — all
  applied, marked "*Gate 2 attempt 2: Bn/Cn*"**; **Gate 2 attempt 3
  (blind Opus, `gate2_review_attempt3.md`) returned FAIL with bounded
  remediation — two blockers B1–B2, seven conditions C1–C7, both prior
  attempts' items verified closed, option (b) confirmed a second time —
  all applied, marked "*Gate 2 attempt 3: Bn/Cn*"**; **Gate 2 attempt 4
  (blind Opus, `gate2_review_attempt4.md`): PASS WITH CONDITIONS — zero
  blockers, six text conditions C1–C6, all applied and marked "*attempt
  4 Cn*"; attempt 3's items verified closed, the Gate 0 sweep reproduced
  exactly, option (b) confirmed a third time.** Ratified as above (Manifest §4.1,
  §6.3).
  *(The first launch of attempt 3 was cut off by an API session limit
  before it wrote anything and was relaunched on the same model once the
  limit reset — recorded per the "model changes are never a reason to
  stop" rule; no fallback model was used.)*
  Model: drafted on the session's model; the Gate Model Policy escalates
  R0427 to Opus for Gates 2 and 3 by Gate 0's dependency analysis
  (research record, "Dependency analysis"). Release document:
  `releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md` (written
  at kickoff).
- **Date:** 2026-09-03.
- **Release:** R0427 (Denise playfield). Gate 0 record:
  `releases/R0427_Denise_Playfield/docs/research_gate0.md` (commit
  5410962) — every F-DNn and C-DNn cited below is defined there.
- **Amends:** ADR-0026 D1/D7 (the BPLCON0 dowry — HOMOD and DBLPF become
  consumed; COLOR, GAUD, ERSY stay stored with their no-effect reason
  now sourced, F-DN13; the DIW horizontal halves and BPLxDAT become
  consumed; ADR-0026's "no Denise" scope boundary closes for the
  playfield); ADR-0025 (the custom-register window's unclaimed set
  shrinks by 34 offsets — $102, $104, $180–$1BE; the window placeholder
  itself is unchanged). **ADR-0028 is NOT amended** (*Gate 2 attempt 2:
  C2* — the Gate 1 draft claimed F-SP11's "first element" discharged;
  ADR-0028 D6's F-SP11 list is entirely sprite-side — serial output and
  video semantics of sprites, the DMA-off bar, the blitter's slots,
  collision/priority — so R0427 discharges none of it; what R0427
  honours is the PARTIAL ORDER the live register records, playfield
  serializer before the sprite merge; R0428 discharges the first
  element). ADR-0036 is NOT amended
  (D6 below keeps `blt_tick` the last claimant). ADR-0015 is not
  touched (no bus change of any kind — this release makes no memory
  access).
- **Ground truth:** AHRM chapter 3 (nodes 0061–0098) read in full,
  Appendix A's register nodes (0022, 0023, 0027, 002E, 0025, 0026, 002D,
  0042), Appendix B (0060), chapter 7's priority and collision nodes
  (0155–015D), chapter 4's colour and serializer nodes (00B7, 00C8,
  00B2, 00BE), Appendix C's ECS discriminators, chapter 2's sample
  Copper list (0054) and horizontal-resolution node (004C), the Denise
  pin list (023C), the three chapter-3 listings (02CC lores, 02CD hires,
  02D1 HAM), Figures 3-12/3-23/3-24 opened as images. Emu68/WinUAE not
  consulted; the RKRM not fetched (software; stated in the record).

## Context

Every Agnus DMA engine is modelled (bitplanes R0410, Copper R0411,
sprites R0412, audio R0413, disk R0416, UART R0417, blitter R0426), and
the machine still emits no pixel: the six BPLxDAT latches receive the
fetched words and nothing reads them (ADR-0026: "the observable is the
arbiter, the registers and the latches, not pixels"). Manifest §19.3
requires that "Video output must originate from the recreated Denise
behavior", and §21.3 names the stage this ADR creates — *Virtual Amiga
Video State → Display Representation → Platform Output Layer → Physical
Display*. Denise is a phase of several releases under R0412's F-SP11
partial order; this ADR is its first element, the playfield alone:
bitplanes to pixels, the colour table, the horizontal display window,
BPLCON1 scroll, dual playfield, HAM and EHB, and the machine-side
representation of the result. Sprite pixels (R0428) and collisions
(R0429) are designed AROUND, not in: the per-pixel state this ADR keeps
is what they will consume (D5, D9).

Four things make it new architecture rather than another register
block (the record's dependency analysis): the machine's first
pixel-producing participant, running at two or four pixels per colour
clock; a new kind of machine state, the Display Representation, whose
shape decides how the future Platform Output layer and the host tests
see the machine; the fetch-to-display timing (F-DN7), which the manual
states as an offset and this ADR must render as a mechanism; and Exec
Architecture v1.4 §18.3's publication-boundary question, assigned to
this release's Gate 2 with the register-level facts Gate 0 has now
sourced (F-DN14, F-DN15).

## Decisions

### D1 — State: Denise's playfield is `am_chipset_t` scalars and two line buffers, reset 0

Following ADR-0028 D1's shape (per-engine scalars in the chipset
struct, no allocation, byte-wise deterministic, every reset line
explicit):

| scalar | width | what it is |
|---|---|---|
| `bplcon1`, `bplcon2` | u16 | as written (F-DN3). Consumed: PF1H (bits 3-0), PF2H (7-4), PF2PRI (bit 6). PF2P/PF1P (bits 5-0 of BPLCON2) are STORED for R0428 |
| `color[32]` (*Gate 3 rendering R-1: spelled `den_color[32]` in the code, the engine's prefix like every other Denise scalar*) | u16 | COLOR00–COLOR31, stored as `value & $0FFF` (F-DN4: bits 15-12 "Unused (set these to 0)"; write-only, so the mask has no register observable — C-DN6 notes the choice). Why masked at the write while `bplcon1`/`bplcon2` are stored whole: an unmasked $F000 in a write-only colour register would be dead state that splits two behaviourally identical machines under the determinism memcmp — the POTGO precedent in `am_chipset_tick` rejects exactly that — whereas `bplcon0` is already stored whole and `bplcon1`/`bplcon2` follow it (*attempt-1 and attempt-2 observations*) |
| `den_sr[6]` | u16 | the six parallel-to-serial registers, plane 1 at index 0; loaded together from `bpl_dat[0..5]` at the trigger (D3), shifted left one bit per lores pixel (MSB first, F-DN5) |
| `den_sr_left` | u8 | bits remaining in the serializers, 16 at a load, 0 = dry (C-DN5) |
| `den_out` | u8 | the six planes' HELD serializer outputs (bit i−1 = plane i), taken at a pixel boundary and held through a lores pixel's second period (D3 step 1, *B3*) |
| `den_line_vpos` | u16 | the vpos latched when the line being built started (D3 line boundary, *C2*) |
| `den_hist[6]` | u64 | per plane, the serializer's output history, one bit per HIRES pixel period (bit 0 = this period), shifted every period. The delay tap (D3 step 3) reads it: tap 6 + 2·d, d = the plane's playfield delay 0–15 — the F-DN7 latency and the F-DN3 scroll in one mechanism, at most bit 36 |
| `den_hold` | u16 | the last colour emitted, whatever it was — HAM's "pixel immediately to the left" (F-DN11, C-DN2). Reset to 0 like every scalar (one explicit reset line); never cleared at a line or frame boundary |
| `den_line[2][912]` | u16 | the Display Representation: two line buffers of 12-bit colours, one hires pixel period per entry (4 per colour clock; 908 used on a 227-CCK line, 912 on an NTSC long line — F-DN16), `den_line[den_cur]` being built, the other the last completed line |
| `den_code[2][912]` | u8 | the same two lines' PLANAR CODES: bits 5-0 = the six plane bits after BPU masking and delay, before colour lookup — what R0429's collision logic and R0428's merge read (F-DN15). Border/BPU-0 positions carry 0 *(**R0429, 2026-09-04:** the collision logic reads the period's LOCAL code inside `den_tick`, before this buffer is written — ADR-0039 D1's C6; the buffer keeps its §21.3 publication role and gains no in-machine reader. The VALUE is the same one this row names.)* |
| `den_cur` | u8 | which buffer is being built (0/1) |
| `den_units` | u16 | hires periods emitted into the buffer being built so far (the index of the next entry; reset to 0 at the line boundary) — the line's length is COUNTED, never queried from the timing (*C2*). The one D1 scalar that is NOT zero after `am_machine_reset`: reset ticks the chipset twenty times (hpos 1–20), so `den_units` = 80 when reset returns (*Gate 2 attempt 3: B1*) |
| `den_done_vpos`, `den_done_units` | u16 | the completed buffer's line number (latched at the START of that line from the timing's vpos, so the frame wrap and NTSC's alternating lengths are handled without a timing query — *C2*) and its length in emitted periods (908 or 912) |

Reset: every scalar 0 (*Gate 3 rendering R-3:* the five arrays are
reset by loops over their own indices, the scalars by explicit lines;
the structural check counts the scalar lines and the five loops)
(C-DN6: LPEN/LACE/ERSY "reset on power up" are BPLCON0's and already
handled; COLORxx, BPLCON1/2, the serializers and
the buffers have no reset statement in the corpus — recorded, trigger a
source stating a non-zero value). A machine that never writes a Denise
register therefore displays COLOR00 = $000 everywhere: black, which is
what an unprogrammed A500 shows before Kickstart sets its colours.
Growth: 2 × 912 × 3 bytes of buffers plus 64 bytes of colours plus the
scalars ≈ 5.6 KB, inside `am_chipset_t`, so the fifteen cross-instance
memcmp determinism suites (fifteen files define and call
`machine_state_equal` at R0427 — *attempt 3 C4* recounted, *attempt 4
C1* removed the stale "eleven"; ADR-0026 said eight at R0410, ADR-0036
eleven) cover the whole block for nothing
(ADR-0028's argument) and `sizeof(am_machine_t)` moves — D8 lists the assertion.

### D2 — Register decode: 34 offsets become live WRITE registers

| offset | register | effect of a write |
|---|---|---|
| $102 | BPLCON1 | `bplcon1` := value |
| $104 | BPLCON2 | `bplcon2` := value |
| $180 … $1BE | COLOR00 … COLOR31 | `color[(offset − $180) / 2]` := value & $0FFF |
| $110 | BPL1DAT | as R0410 (`bpl_dat[0]` := value) AND the serializer trigger of D3 — the one register with a side effect (F-DN5: "The parallel-to-serial conversion is triggered whenever bitplane #1 is written") |
| $112–$11A | BPL2DAT–BPL6DAT | as R0410, no trigger |
| $106 BPLCON3, $1E4 DIWHIGH, $07C DENISEID | ECS | UNCHANGED — the window's placeholder (F-DN1: absent on the 8362; a read of $07C on the original Denise returns "whatever value is left over on the bus", which the placeholder renders as its fixed value — recorded, no CC-27 membership) |
| $098 CLXCON, $00E CLXDAT | collision | UNCHANGED — R0429 (D9) *(**CLAIMED at R0429, 2026-09-04, ADR-0039 D2:** $098 joins this same WRITE class, $00E the READ_EFFECT class DSKBYTR created)* |

Every one of the 34 is in the Copper-writable class already (none is
in the CDANG window). Reads of all of them stay the window placeholder
(F-DN4: write-only; C-BL10's owner decides read-back for the whole
window). **Blast radius of $180 becoming live, swept not enumerated
(*Gate 2 attempt 1: B2*):** four pre-R0427 test sites use COLOR00 as
the "unclaimed offset" witness — `test_agnus_skeleton.c` (read/write
placeholder), `test_sprite_dma.c` (asserts `$0180` decodes to
CLASS_NONE — a hard FAIL after D2), `test_machine_interrupts.c`
(`REG_UNCLAIMED_W`, a swallowed write — would pass on a false sentence
after D2), `test_copper.c` (`OFF_COLOR00`, a "vanishing" MOVE in one
assertion and an inert MOVE target in six more — the same silent rot).
All four move to the permanently unclaimed witness `$DFF1F6` — one of
the twelve even offsets node0060's address table never lists,
$1E6–$1FC, which its terminal rows declare RESERVED; $1FE is NOT among
them, it is listed as NO-OP(NULL) — the R0416 sentence
`test_agnus_skeleton.c` already carries (*Gate 2 attempt 2: C1*
corrected attempt 1's "$1F0–$1FE"). Each edit is a claim correction and
not a behaviour change; the new suite adds the POSITIVE counterparts (a
CPU write to $180 lands in `color[0]`; a Copper MOVE to $180 no longer
vanishes). **The second family, $102/$104 (*Gate 2 attempt 2: B2* — the
attempt-1 sweep covered only $180):** `test_bitplane_dma.c` carries
`REG_BPLCON1`/`REG_BPLCON2` "NOT claimed" defines and a `***` assertion
that the two writes "store nothing" — after D2 it would pass on a false
sentence; it becomes the POSITIVE assertion (the writes land in
`bplcon1`/`bplcon2`), the fifth witness site. In-code claims that D2
falsifies, all reworded at Gate 3 (D8): `am_chipset.h`'s "BPLCON1 $102
and BPLCON2 $104 are NOT here … until Denise decides their semantics"
and its "A pure-Denise CONTROL register … stays absent, as BPLCON1/2
have been since R0410"; `am_chipset.c`'s "ABSENT ON PURPOSE" and its
"CLXCON, CLXDAT and BPLCON2's sprite fields … keep the window's
placeholder until the display release decides them"; `am_chipset.h`'s
DIW "HORIZONTAL halves are stored-not-consumed until Denise". One
claim is made precise rather than false: `am_chipset.h`'s `spr_armed`
entry (not SPRxDATA's — *attempt 3 C6* corrected the locator) "STORED
AND NOT CONSUMED until Denise" → "until the Denise sprite release
(R0428)". The scope statements "There is no Denise, so nothing
here produces a pixel" (the fetch engine's and the sprite engine's
block comments in `am_chipset.c`) and `test_bitplane_dma.c`'s "There is
no Denise in this release" are reworded to say whose the pixels are
(`den_tick`, R0427); the header's release chronicle lines "There is
still no Denise" (its R0410 and R0412 entries) are DATED history and
are left as written, with an R0427 entry added to the chronicle. **The
third family, BPLCON0's dowry bits becoming consumed (*Gate 2 attempt
3: B2* — the Amends header states it, nobody had swept it):**
`am_chipset.h`'s BPLCON0 field comment ("The remaining bits — HOMOD(11),
DBLPF(10), … — are STORED AND NOT CONSUMED … only the two below are
read") sits directly above the macros Gate 3 adds and becomes false in
the same edit — reworded (HOMOD and DBLPF join the consumed list; "the
four below"); `am_chipset.c`'s BPLCON0 write-case comment ("consuming
them would invent behaviour") — reworded (the write path still stores
whole; `den_tick` now reads two more of the stored bits, from a source);
`am_chipset.c`'s DIWSTRT write-case comment ("the HORIZONTAL half is
Denise's dowry, kept where it was sourced") — reworded (consumed by
`den_tick` since R0427), the twin of the header line already listed;
`test_bitplane_dma.c`'s two assertion messages ("including the bits
Denise consumes and this release does not"; "the horizontal half is
Denise's dowry") are DATED statements about R0410's own scope and are
left as written, with the reason: they describe what R0410 stored, which
is still what it stores. The sweep behind this paragraph covered all
THREE families across `src/`, `include/`, `tests/` and `tools/`.

### D3 — The pixel engine `den_tick`: four hires periods per colour clock, one mechanism for latency and scroll

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) — WHEN the
> work runs, not what it computes.** `den_tick`'s per-clock work is no
> longer executed at its own colour clock except at `hpos == 0`: every
> other clock is appended to a pending run and replayed, in order, one
> `den_tick` per clock, at the first observation after it (ADR-0054 D1's
> five flush sites). The signature narrows to
> `den_tick(chipset, hpos, vpos)` — it read nothing else from `timing` —
> so a replayed clock can be told which clock it is. Step 4's window
> arithmetic moves into `den_window` and step 6's three stores, the bound
> and the hold into `den_emit`, both bodies unchanged, so that the quiet
> run can share them without a second spelling (ADR-0054 D3); every
> single-site check this decision's neighbours name (6, 8, 11) is
> therefore unchanged. **No emitted value, no published line and no
> CLXDAT read differs**: a program cannot distinguish the two machines,
> because every input write flushes first. See ADR-0054 D1.


> **Implementation amended in place 2026-09-09 by ADR-0053 (R0445,
> ratified) — IMPLEMENTATION ONLY, no decision or convention changed.**
> Steps 1, 2 and 3 below are now computed for the colour clock's four
> periods AT ONCE, above the per-period loop, by the helper
> `den_shift_cck` (one call site): the six serialisers shift by
> k = min(shifting periods, `den_sr_left`) bits in one step, the six
> histories take the four periods' bits in one 4-bit push (oldest
> highest, so bit 0 is still the last `den_out` bit), and period q's tap
> is bit (3 − q) of the 4-bit field at 6 + 2·d. Every value — `den_out`,
> `den_sr_left`, `den_sr`, `den_hist`, the tapped BPU-masked bits — is
> identical at every colour clock (the per-clock goldens, and the
> preserved-reference test `test_denise_hoists`). Steps 4–8 stay per
> period, inside the loop. See ADR-0053 D1.

`den_tick(chipset, timing)` runs once per colour clock (D6 for its
place) and performs, for q = 0, 1, 2, 3 (the four hires pixel periods
of colour clock `hpos`, period index u = 4·hpos + q in the line):

1. **Serializer step — two cases, stated separately (*Gate 2 attempt 1:
   B3* — the Gate 1 wording, read literally, dropped the second period
   of every word's sixteenth lores pixel).** out_i is a HELD OUTPUT
   LATCH per plane (six bits of state, `den_out`, listed in D1 and in
   D8's reset). *Case A — a pixel boundary* (HIRES, or q even): if
   `den_sr_left` > 0, then for each plane out_i := bit 15 of `den_sr[i]`,
   every `den_sr[i]` <<= 1, and `den_sr_left` −= 1 once; else (dry,
   C-DN5) out_i := 0. *Case B — lores, q odd:* nothing happens; the latch
   holds the pixel's first-period value, so a lores pixel is two
   identical periods, the sixteenth of a word included (one lores pixel
   = two hires periods, F-DN6). A load (step 0 below) sets `den_sr_left`
   := 16 and refills all six, and the first Case A after a load takes
   bit 15 — the load's own colour clock's first period emits it.
2. **History.** `den_hist[i]` := (`den_hist[i]` << 1) | out_i.
3. **Delay tap.** b_i := bit (6 + 2·d_i) of `den_hist[i]`, where d_i =
   PF1H for odd planes (1, 3, 5) and PF2H for even planes (2, 4, 6)
   (F-DN3). The 6 is F-DN7's latency (1.5 colour clocks = 6 hires
   periods after the BPL1DAT landing, both modes); the 2·d is F-DN3's
   delay in lores-pixel units (hires "scrolling is in increments of 2
   pixels", C-DN9). Then BPU masking: b_i := 0 for i > BPU, and for BPU = 7 every
   b_i := 0 (node0068's "Value not used"; CC-14's fetch engine already
   claims nothing for it — C-DN3, *attempt 3 C5*) (F-DN2's Table 3-5 — a
   BPU code names PLANES 1 through n and no other; F-DN11's "the data from the sixth plane is
   automatically supplied with the value as 0"); with BPU = 0 every b_i
   is 0.
4. **Window.** in_window := (VSTART ≤ vpos < VSTOP) ∧ (HSTART ≤ p <
   HSTOP), with p = 2·hpos + (q ≥ 2) the LORES pixel position of this
   period (F-DN6, F-DN8: the window's horizontal unit is one lores pixel
   and its value IS the position — HSTART $81 opens at lores pixel 129 =
   the first pixel of the standard first word, DDFSTRT $38's unit + 8.5
   CCK), HSTART = DIWSTRT bits 7-0 (H8 = 0), HSTOP = DIWSTOP bits 7-0 +
   256 (H8 = 1), VSTART = DIWSTRT bits 15-8, VSTOP = DIWSTOP bits 15-8
   with bit 8 := ¬bit 7 (F-DN8, the same derivation `bpl_tick` already
   uses for its vertical gate — one spelling, D8 forbids a second). If
   not in_window: code := 0 and rgb := `color[0]` (F-DN4: COLOR00 "is
   also displayed outside the defined display window, in the border
   area"), skip to step 6.
5. **Colour selection (D4)** from the six b_i → (code, rgb).
6. **Emit.** `den_line[den_cur][den_units]` := rgb;
   `den_code[den_cur][den_units]` := code; `den_units` += 1; `den_hold`
   := rgb.
   > **Annotation, 2026-09-03 (R0428 Gate 3, ADR-0038 D4/D8, in
   > place).** This step changes by **one assignment**: `den_line` and
   > the new `den_spr` take the values the sprite merge produced
   > (`den_sprites` runs between step 5 and this step), while `den_hold`
   > keeps taking **`rgb`, the PLAYFIELD path's colour** — convention
   > C-DS9, which overrides a literal reading of node008F and is pinned
   > by a structural check. `den_code` is untouched. With no sprite
   > armed the merged colour equals `rgb`, so R0427's frozen behaviour
   > is unchanged. `den_units` is bounded by 4 × 228 = 912 and Gate 3 asserts
   the bound explicitly (*attempt-1 observation*; *Gate 3 rendering R-2:*
   the assertion is a defensive guard — an out-of-range period is not
   emitted and the tick stays infallible per ADR-0015 — not an abort;
   the structural check pins the guard's presence). *Gate 3 rendering
   R-4:* HIRES, BPU, PF1H, PF2H and the window bounds are read once at
   the head of each colour clock and BPLCON0/BPLCON2/the palette per
   period — behaviourally identical to "read at the emit period",
   because no writer runs between two periods of one colour clock.
   *(Amended in place 2026-09-09 by ADR-0053 D2, R0445, implementation
   only: on the strength of this rendering's second clause, BPLCON0 and
   BPLCON2 are now also read once at the head of the colour clock —
   `den_cpath`, PF2PRI — and only the palette and `den_hold` remain per
   period; the values are identical.)* It is NOT stated to
   equal 4·hpos + q (*Gate 2 attempt 3: B1* withdrew that identity: it is
   false on line 0, see the line boundary below, and it bought nothing).

**Step 0 — the trigger** is not inside `den_tick`: `den_load(chipset)`
copies `bpl_dat[0..5]` into `den_sr[0..5]` and sets `den_sr_left` :=
16, and is called from exactly two places — the fetch engine when it
lands PLANE 1's word (`bpl_tick`, the unit's last cell in both frozen
tables, F-DN5/F-BP12) and the custom write path for BPL1DAT (a CPU or
Copper write; F-DN5: "They may also be written by either
microprocessor"). A load while `den_sr_left` > 0 replaces the
serializers' content at once (C-DN7). Because `bpl_tick` and `cop_tick`
run before `den_tick` (D6), a DMA landing or a Copper MOVE at colour
clock w is serialized from period 4w and reaches the tap at 4w + 6 —
F-DN7's "first pixel 8.5 (lores) / 4.5 (hires) colour clocks after the
unit start" exactly: the lores unit starting at u lands plane 1 at w =
u + 7 and its first pixel is at period 4u + 34 = colour clock u + 8.5;
the hires unit lands at w = u + 3 and its first pixel is at 4u + 18 =
u + 4.5. A CPU write lands after its colour clock's tick (the timed bus
path; the same asymmetry ADR-0036 C-BL18 records) and is therefore
serialized from the NEXT colour clock's first period — C-DN1.

**Line boundary (*C2*).** At hpos = 0, before period 0: `den_done_units`
:= `den_units` (the periods actually emitted into the finished buffer —
908 on a 227-CCK line, 912 on an NTSC long line, whichever the timing
gave, without asking it), `den_done_vpos` := `den_line_vpos` (the vpos
latched when THAT line started, so the last line of a frame is
published as its own number and not as the new frame's 0), then
`den_cur` ^= 1, `den_units` := 0, `den_line_vpos` := the timing's vpos
now. Nothing else resets: serializers keep draining, `den_hist` keeps
shifting, `den_hold` keeps the last colour, `den_out` holds. **The
first published line after reset is PARTIAL by exactly one colour clock
(*Gate 2 attempt 2: C5; attempt 3: B1* corrected the number and the
mechanism):** inside `enter_one_cck` the timing ticks BEFORE the chipset
is called, so hpos 0 of line 0 is the one colour clock no engine ever
observes; `den_tick` runs from hpos 1 — including the twenty ticks
`am_machine_reset` itself performs (hpos 1–20) — so line 0 emits 226
colour clocks and the first `den_done_units` is 4 × (line length − 1) =
**904** on PAL and on the NTSC profile (vpos 0 is a short line); every
later line is full. This is the same structural fact the VERTB
first-frame gap rests on, stated at the right level; it is inherited,
not a Denise rule. During those twenty reset ticks the window is open
(DIWSTRT = DIWSTOP = 0) but the serializers are dry, so the eighty
periods emitted carry code 0 and colour $000: the buffers, `den_hist`,
`den_out` and `den_hold` are still all-zero when reset returns; only
`den_units` (80) is not.
(A window may legally extend to lores position 511, past a 454-position
line — F-DN8's ranges; the positions that exist are the line's, and the
window simply stays open to its end.)

**Why a history tap and not a load queue.** With a delay up to 15 lores
pixels plus the 6-period latency, up to three hires units' loads would
be "in flight" at once (hires units every 16 periods, latency up to
36 — *attempt 4 C3* corrected "8"); a
queue of pending loads needs per-plane FIFOs and due-times. The history
register is the hardware's own shape — a serializer feeding a delay
line whose tap the scroll register selects — and its state is one u64
per plane whatever the delay (Alternatives).

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3, applied in place
> — this ADR is ratified and is not rewritten).** D3's steps 1, 2 and 3
> now sit under ONE SKIP, and the colour selection of step 4 under a
> second, both INSIDE the per-period loop and both keyed on a derived
> flag, `den_pf_quiet`, that is 1 exactly when `den_sr_left == 0`,
> `den_out == 0` and all six `den_hist` are 0. **What each step computes
> is unchanged; when it is computed is not.** Under that predicate step
> 1 would spend nothing and rewrite a zero latch with zero, step 2 would
> shift a zero into a register of zeros, step 3's tap reads bit 6 + 2·d
> of a zero history FOR ANY BPU AND ANY BPLCON1 — so b stays 0 — and
> `den_colour(0)` returns `den_color[0]` in all four of its paths (dual
> playfield transparent, HAM control 00, EHB bit 5 clear, ordinary
> selection), with code, pf1 and pf2 all 0. Every skipped step's output
> is a constant the kept steps write. COLOR00 is still read PER PERIOD
> (C-DN1's timing exactly), the window test is still the per-period one,
> `bpl_vertical_open` still has two callers, and nothing moves above the
> loop. *(Amended in place 2026-09-09 by ADR-0053 D1, R0445,
> implementation only: steps 1, 2 and 3 and their one skip now sit ABOVE
> the per-period loop, once per colour clock, in `den_shift_cck` — the
> flag is invariant across the four periods, so one guard reads what
> four read; the colour-selection skip and everything else in this
> paragraph stay inside the loop, per period, exactly as written.)*
>
> **D3's own rendering "A scan line is not an event in Denise" is
> amended with it** (ADR-0042 D5, Gate 2 attempt 2's C-5). Nothing about
> the PIXEL PIPELINE happens at the boundary — that stays exactly true,
> and the serializers, the history, the hold and `den_out` are untouched
> there. The one thing that now does happen at the END of the
> `hpos == 0` tick is the re-derivation of the SPRITE quiescence flag
> (ADR-0038's half, ADR-0042 D2), which reads eight arm flags, eight
> converter counters and eight held codes and writes one byte **no pixel
> depends on and no register read can see**. The boundary is still not
> an event for the pipeline; it is now the one place a derived flag
> about the pipeline is refreshed, which is a different claim and is
> made rather than left to be discovered.
>
> **D3's cost sentence in the source's own block header is re-read
> under ADR-0039 D5's standing rule** and says the same thing: the four
> periods, the window test, the two helper entries, the three buffer
> writes and the hold happen on every colour clock as before.

### D4 — Colour selection per pixel (F-DN9–F-DN12; C-DN2–C-DN4)

Let b1..b6 be the tapped, BPU-masked plane bits; code := Σ b_i ≪ (i−1)
(bit 0 = plane 1); HIRES, BPU, HOMOD, DBLPF from `bplcon0`; PF2PRI from
`bplcon2` bit 6. In order:

1. **Dual playfield** (DBLPF = 1): pf1 := b1 | b3≪1 | b5≪2, pf2 := b2 |
   b4≪1 | b6≪2 (F-DN10: plane 5 / plane 6 most significant). front,
   back := PF2PRI ? (pf2 as PF2, pf1 as PF1) : (pf1 as PF1, pf2 as
   PF2). rgb := front ≠ 0 ? `color[front + (front is PF2 ? 8 : 0)]` :
   back ≠ 0 ? `color[back + (back is PF2 ? 8 : 0)]` : `color[0]` (Tables
   3-10/3-11: code 000 is "Transparent mode"; PF2's 001–111 select
   COLOR9–COLOR15; Figure 3-12: "The background color shows through
   where there are transparent sections of both playfields"). Hires
   dual playfield has no rule of its own in Denise (*C1*): Denise
   serializes all six latches in both resolutions; in hires the FETCH
   engine never refills planes 5 and 6 (no cells, F-BP12), so with
   nothing else writing them they stay at their reset 0 and Tables
   3-12/3-18's limits EMERGE from the fetch pattern. A CPU that writes
   BPL5DAT/BPL6DAT in hires with BPU = 6 gets them serialized — the
   register-level behaviour, pinned by a Gate 4 obligation.
2. **Hold-and-modify** (HOMOD = 1 ∧ DBLPF = 0 ∧ HIRES = 0 ∧ BPU ≥ 5 —
   F-DN11's four conditions): ctrl := b6≪1 | b5, data := code & $F.
   ctrl 00: rgb := `color[data]`; 01: rgb := (`den_hold` & $FF0) | data
   (blue replaced); 10: rgb := (`den_hold` & $0FF) | data≪8 (red); 11:
   rgb := (`den_hold` & $F0F) | data≪4 (green). With BPU = 5, b6 = 0 by
   D3 step 3's BPU masking — the manual's "automatically supplied with
   the value as 0". `den_hold` is the previous EMITTED colour, border
   included, across lines (C-DN2: the smallest rule; for the standard
   window the first modified pixel of a line therefore modifies
   COLOR00, since the preceding pixels are border).
3. **Extra half-brite** (HOMOD = 0 ∧ DBLPF = 0 ∧ BPU = 6): rgb :=
   `color[code & 31]`; if b6: rgb := (rgb ≫ 1) & $777 (C-DN4: "shifted
   to half-intensity by the sixth bitplane" — each 4-bit component
   halved by one shift).
4. **Otherwise** (single playfield, HOMOD set with its conditions unmet
   included — C-DN3): rgb := `color[code & 31]` (F-DN9: the plane bits
   form the register number, plane 5 most significant; Table 3-17;
   hires is limited to 16 colours by the same emergent fetch-cell fact
   as in step 1). HIRES, like every BPLCON field, is read at the emit
   period (C-DN1): a mid-line HIRES change produces a hybrid word — the
   shift rate changes at the write's colour clock — and C-DN1 is what
   defines it (*attempt-1 observation*).

The code stored in `den_code` is the six-bit planar code in every mode
(F-DN15: collision detection "depends only on the actual bits present
in the odd-numbered or even-numbered bitplanes", whatever the display
mode).

### D5 — The Display Representation, and the publication boundary — DECIDED at Gate 2: option (b)

> **[Amendment by ADR-0066 (R0518), RATIFIED by Francesco 2026-10-03.]** For the scanline machine the accessor `am_chipset_display_line` is replaced by the slot of Denise's row ring carrying the record's stamps `(frame, vpos, serial)`; C3's lifetime becomes the duration of the `on_line` call, after which the slot is released. The Frozen Reference keeps the accessor and the one-line-time contract (ADR-0066 D3, Amends).

> **[Amendment A1 to ADR-0066 (R0526), RATIFIED by Francesco 2026-10-05.]** Stands; the code now conforms.

**What it is.** The machine's Display Representation (Manifest §21.3) is
the last completed scan line: `den_done_units` entries of 12-bit colour
(`den_line[den_cur ^ 1]`) and of planar code (`den_code[den_cur ^ 1]`),
stamped with `den_done_vpos`. One accessor,
`am_chipset_display_line(const am_chipset_t *, am_display_line_t *out)`,
returns pointers into the completed buffers and the stamp; it recomputes
nothing (ADR-0026 D3's "READS the fact" discipline).

> **Annotation, 2026-09-03 (R0428 Gate 3, ADR-0038 D5, applied in place
> — this ADR is ratified and is not rewritten).** A **THIRD BUFFER**
> joins the two: `den_spr[2][912]`, one byte per hires period whose
> bit *n* is set where sprite *n*'s own two-bit code is non-zero,
> recorded on EVERY period including the border, and a **third borrowed
> pointer** `sprites` in `am_display_line_t`. `den_line` now carries the
> **merged** colour (playfield resolved against sprites by ADR-0038 D4)
> and `den_code` is unchanged — still the six-bit PLANAR code, which is
> what R0429's collision logic needs. The lifetime contract below covers
> all three pointers without change. Nothing about the option-(b)
> publication decision moves. It is what the
host tests read (D8) and what a Platform Output layer will consume,
line by line, after the machine's colour clock that closes the line.

**Lifetime contract (*C3*).** The pointers the accessor returns are
BORROWED and valid only until the machine's next line boundary (one
line time, 64 µs of machine time); a consumer that holds them across a
boundary reads a buffer being rewritten. The Display Representation is
the machine's STATE, not an inter-core work item: the queue that carries
a line to a presentation worker, its depth and its copy discipline
belong to the Platform Output ADR, which must copy within the window
this contract gives it.

**Why a line and not a frame.** Exec Architecture v1.4 §18 publishes
per line ("Presentation Work Description" per line or line band; the
annex's lag argument rests on it); a frame buffer in the machine would
be 312 × 912 × 3 ≈ 850 KB of state whose only reader wants lines, and
would fix a frame-rate coupling between machine and presentation that
§18 leaves to the governor. Two buffers, not one, so that the completed
line is stable for a whole line time while the next is built — the
minimum a consumer outside the tick needs, and exactly the window the
contract above states.

**Why colour AND planar code, per pixel, in the machine.** The colour
is the machine's video state: HAM and EHB compute it from the previous
pixel and the palette, Copper writes change the palette mid-line, and
§19.3 says the output must originate from the recreated Denise. The
planar code is what the machine-visible effect — collision (F-DN15) —
is computed from, in the authoritative domain (R0429), and what the
sprite merge (R0428) needs for transparency. Keeping both costs 3 bytes
per period and forecloses nothing.

**The publication boundary (Exec v1.4 §18.3) — decided by Gate 2
attempt 1 on this release, carried to Francesco with this ADR
(*C4*).** The register-level facts (F-DN14, F-DN15, re-derived by the
reviewer): the only machine-visible consequence of pixel generation is
collision, a planar-domain function of the six plane bits and the
sprite bits at each pixel position, configured by CLXCON and
read-and-cleared through CLXDAT; priority affects only which colour is
emitted and is readable by no register — **Exec §18.3's sentence
"sprite priority resolution likewise feeds machine state" has no AHRM
support and is corrected on the record here; Francesco should read this
correction as an amendment to that advisory document**; the colour
registers and BPLxDAT are write-only; the mid-line-effective set is
COLORxx, BPLCON0/1/2, DIWSTRT/DIWSTOP (D3 step 4 recomputes the window
every period, so a Copper MOVE to DIWSTRT moves the border mid-line —
*attempt 3 C3*) and BPLxDAT, by Copper MOVE at 2-CCK resolution or CPU
write. **Decision: option (b).** The machine rasterizes to native
resolution — one 12-bit colour and one six-bit planar code per hires
period — in the authoritative domain; the presentation layer only
converts, scales and paces. The decisive reason (*Gate 2 attempt 2: C3*
corrected two supporting sentences): option (a) requires Denise's
colour path to exist TWICE — once in the machine, where §19.3 puts it
("Video output must originate from the recreated Denise behavior"), and
once again in the colour-domain worker, on the non-authoritative side,
against §14.3 ("The recreated machine defines behavior. The platform
adapts") and §7.2. Hold-and-modify is what makes that duplication
unavoidable rather than optional: each pixel's colour is a function of
the PREVIOUS EMITTED colour (node008F), and under C-DN2 the hold is
never reset, so line N's colours depend on line N−1's last emitted
colour — a per-line work item of Annex A.1's shape (bitplane data,
palette change list, sprite state) is therefore not independently
rasterizable at all, whatever the worker computes. (Annex A.1's
admission criterion concerns MACHINE-VISIBLE feedback; HAM's colour →
colour dependency is not readable by software and does not breach that
criterion — the Gate 1 draft said it did, and that reading is
withdrawn; the argument stands on §19.3/§14.3/§7.2 and on the
cross-line hold.)
**Annex A.1's three conditions, dispositioned:** (1) *pixel-exact planar
collision honouring CLXCON* — held open by this release and made
possible by it: `den_code` carries the six-bit planar code at every
period, before colour lookup, in the machine; **R0429 inherits the
explicit obligation** to compute CLXDAT from `den_code` and the sprite
bits, in the authoritative domain. *(**DISCHARGED at R0429,
2026-09-04, ADR-0039 D3:** `den_collide` computes CLXDAT per hires
period inside `den_tick`, honouring CLXCON's enables and match values —
from the period's own planar code, the same value this buffer stores,
and the period's own sprite presence. The condition is met in the
authoritative domain, which is what Exec §18.3 option (b) required.)* (2) *A copy, never a pointer into
live chip RAM* — satisfied by construction: latch → serializer → line
buffer; nothing downstream follows a bitplane pointer, so a blitter or
CPU rewrite after the DMA slot cannot change a rendered line. (3)
*Colour and control state as a change-list with beam positions, never
an end-of-line snapshot* — DISSOLVED: under (b) there is neither
snapshot nor list; a Copper MOVE at colour clock w affects the periods
from 4w on because `cop_tick` runs before `den_tick` (D6), so mid-line
palette, scroll and control changes are reproduced at pixel granularity
by the machine itself. **What the decision costs, stated:** the
per-line video work Annex A.1 wanted minimal on Core 0 is spent here —
about 908 periods × (six shift-and-tap steps + one selection) per line
inside a 64 µs line time — unmeasured yet; accepted because §7.3 ranks
fidelity and architectural correctness above performance, and because
the annex's own rule is that mechanisms are adopted by measurement. If
measurement later shows Core 0 cannot hold the line deadline, the
remedy is scheduling and line-banding on the presentation side, never
moving HAM out of the machine. C-DN8 records this decision with a real
reopening trigger and owner (D10).

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3/D5, applied in
> place).** D5 is **satisfied UNCHANGED** by the quiescence gate, and
> the statement is worth making because a gate is exactly the kind of
> change that erodes a publication contract quietly. Every period still
> writes its three buffer entries under the one bound guard; the skip
> paths write the same values the ungated paths would have written
> (`den_color[0]`, code 0, presence 0), so `den_units` advances
> identically, the boundary still publishes by swapping, `den_done_vpos`
> and `den_done_units` are unchanged, and an idle line is still
> published every line with its full 904/908/912 entries. The
> Denise-state golden (ADR-0042 D4) records the three published buffers
> over `den_done_units` entries at every publication instant of
> twenty-four scenarios, from the pre-change engine, and they reproduce
> byte for byte. C-DN8's borrowed-pointer lifetime is untouched, and
> C-DN8's registered trigger — Core 0's per-line video cost against the
> Platform Output line budget — is **touched, not discharged**: the idle
> line is now cheaper to produce, which is evidence for that owner's
> question and not an answer to it.

### D6 — Engine order: `den_tick` after the fetch engine and the Copper, before the blitter

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified).** The
> ORDER is unchanged and, since R0446, LOAD-BEARING for a second reason:
> it is coupling (a) of the deferred Denise's observation contract. The
> landing log's index means "the pending clock this landing precedes",
> which is true only because `bpl_tick` runs before Denise's slot in the
> same tick. Two things change in the slot itself: `den_tick` runs there
> only at `hpos == 0` (after the previous line's run is flushed), and
> every other clock is appended — check 17 pins that placement. And the
> two-call-site bound this decision puts on `den_load` is RESTATED over
> the load BODY: `den_load_words` is called from exactly three sites in
> exactly two functions (`den_load`, `den_flush`), because a logged
> landing replays with the words it saw. See ADR-0054 D1/D3.


`den_tick` runs in `am_chipset_tick` AFTER `bpl_tick`, `cop_tick` and
`spr_tick` and BEFORE `blt_tick`. Constraints and freedoms, per
Manifest §16.4:

- **After `bpl_tick` is a CONSTRAINT:** the fetch that lands plane 1 at
  colour clock w triggers the load, and the same colour clock's first
  period must serialize bit 15 of the new word (D3, F-DN7). Moving
  `den_tick` before `bpl_tick` would shift every displayed pixel one
  colour clock right of the manual's arithmetic.
- **After `cop_tick` is a CONSTRAINT:** a Copper MOVE to COLORxx or
  BPLCON1 at colour clock w takes effect from w's first period
  (C-DN1); before it, the write would land after the pixels of its own
  colour clock. This is the same "a Copper MOVE at N is seen at N"
  contract ADR-0026/0027/0028 state for their registers.
- **Relative to `spr_tick` it is FREE this release** (nothing sprite
  reaches the playfield pipeline); R0428 will make it a constraint
  (the sprite serializers must have shifted before the merge) and
  places the merge inside or after `den_tick` — recorded so R0428 does
  not discover it.
  > **Annotation, 2026-09-03 (R0428 Gate 3, ADR-0038 D6, in place).**
  > It is now a **CONSTRAINT**, exactly as predicted, and the merge went
  > INSIDE `den_tick`: `spr_tick` lands a line's SPRxDATA/SPRxDATB at
  > colour clocks $15–$33 and `den_sprites` compares HSTART and shifts
  > in the same tick, so a word landing at colour clock *w* must precede
  > *w*'s four periods. **No engine call moved** and
  > `check_denise_structure.sh` check (1) already asserted the order by
  > name; what changed is the reason, from a free choice to a
  > requirement.
- **Before `blt_tick` is DELIBERATE:** ADR-0036 D6 makes `blt_tick` the
  last engine so that every CLAIM precedes the blitter's open-slot
  test; `den_tick` claims nothing and touches no bus state, so it may
  run on either side, and running before keeps ADR-0036's structural
  check ("`blt_tick` is the last engine call") literally true (§6.5:
  no change to a frozen release's guard). **Coverage note (*C5*):**
  `check_blitter_structure.sh` check (1) matches only the seven named
  `*_tick` calls, so it cannot see `den_tick` and would pass with
  `den_tick` on either side of `blt_tick`; its intent narrows to "last
  among the seven" the moment an eighth engine exists. The new
  `check_denise_structure.sh` therefore asserts `den_tick`'s own
  position (after `spr_tick`, before `blt_tick`) explicitly — recorded
  here so the narrowing is a known fact, not a discovery.

`den_tick` reads `bplcon0`, `bplcon1`, `bplcon2`, `diwstrt`, `diwstop`,
`color[]`, `bpl_dat[]` (through the load) and the timing's hpos/vpos;
it writes only the D1 scalars. It never touches memory, the bus, or an
interrupt: the derive block after it has nothing to derive from it.
**`bpl_tick` → `den_load` is the project's first direct cross-engine
call** (*attempt-2 observation*, argued here so the next engine that
wants one cites a reason and not a precedent): every other inter-engine
fact travels through a recorded scalar (`bpl_claimed`, `cop_claimed`,
`dma_slot_taken`) that a later reader consults. A flag would not do
here: EACH BPL1DAT write triggers a conversion (node0023), and a DMA
landing plus a same-colour-clock Copper MOVE to BPL1DAT are two loads
that must not collapse into one (C-DN7) — a per-CCK flag would merge
them. The call carries an event, not a fact, and it is bounded to two
sites (D8's structural check).

### D7 — Bits with no effect, and what stays stored

COLOR (BPLCON0 bit 9), GAUD (bit 8), ERSY (bit 1): stored (they were),
no effect on the representation — F-DN13 sources each ("does not
affect the RGB video signal"; ZD/BKGND during blanking; sync pads as
inputs, no genlock in the reference configuration). LPEN: Francesco's
row. LACE: the interlace release's (no Denise-side pixel effect in the
corpus) — **DISPOSED at R0431 (ADR-0040 D3), 2026-09-04: LACE leaves
this list, and this Decision's own reason for putting it here is
confirmed rather than overturned.** There is still no Denise-side
pixel effect: the bit is read by `am_chipset_interlace_enabled` and
consumed by the MASTER CLOCK, which lengthens the field; Denise sees
only the extra line the clock produces, through the same
`den_done_vpos` it already publishes. BPLCON2 bits 5-0: stored for R0428. BPLCON0 bits 7-4, 0:
stored, no meaning on OCS (F-DN1). The ZD pin's "background indicator"
is exactly "code = 0 ∧ in_window, or border" — derivable from `den_code`
if a genlock ever enters scope; not modelled.

### D8 — Gate 3 bounds and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`) implements D1–D7
with these bounds, exhaustive:

- `include/aminds/am_chipset.h`: the D1 scalars and buffers, the 34
  new selects (BPLCON1, BPLCON2, COLOR00–31) in the custom enum, the
  `am_display_line_t` type and `am_chipset_display_line` accessor, the
  BPLCON0 bit macros for HOMOD/DBLPF (and the existing HIRES/BPU
  ones), BPLCON1/2 field macros;
- `src/machine/am_chipset.c`: reset lines; the 34 decode rows (WRITE
  class) and their write cases; `den_load` called from exactly two
  sites (the plane-1 landing in `bpl_tick`, the BPL1DAT write case);
  `den_tick` placed per D6; the VSTART/VSTOP/HSTART/HSTOP derivation
  shared with `bpl_tick`'s existing vertical gate (one spelling: the helper
  `bpl_vertical_open` already exists and `den_tick` calls it — no
  refactor is needed, *attempt 3's reading*; if a horizontal twin is
  written it lives beside it, and every existing suite stays
  byte-identical);
- `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`: the
  `sizeof(am_machine_t)` figure moves by exactly the D1 growth (the
  R0426 D-1 precedent, listed this time);
- `tests/machine/test_denise_playfield.c` (new, registered in CMake and
  in `verify`), `tests/check_denise_structure.sh` (new: `den_tick`'s
  position after `spr_tick` and before `blt_tick` asserted by name
  (*C5*), the two `den_load` sites, the COLOR mask at the write, every
  D1 reset line, the `den_units` bound assertion);
- the five witness test sites, each a claim correction (*attempt 1 B2;
  attempt 2 B2*): `tests/machine/test_agnus_skeleton.c` (`REG_COLOR00`
  → `$DFF1F6`, message reworded), `tests/machine/test_sprite_dma.c` (the
  third neighbour probe `$0180` → `$01F6`, message reworded),
  `tests/machine/test_machine_interrupts.c` (`REG_UNCLAIMED_W` →
  `$DFF1F6`, message reworded), `tests/machine/test_copper.c`
  (`OFF_COLOR00` → an `OFF_UNCLAIMED` `$01F6` at its seven assertion
  sites — eleven textual uses plus the define; the "vanishes because
  Denise does not exist yet" message reworded to the reserved-block
  reason), `tests/machine/test_bitplane_dma.c` (`REG_BPLCON1`/
  `REG_BPLCON2` defines' "NOT claimed" comments and the `***` "store
  nothing" assertion turned POSITIVE: the writes land in `bplcon1` and
  `bplcon2`, inspected; its header's "There is no Denise in this
  release" reworded). Nothing else in those files changes;
- *Gate 3 departure D-1 (2026-09-03, rule 14, accepted at Gate 4): a
  SIXTH witness site, `tests/machine/test_timing_master_clock.c`, whose
  whole-chipset memcmp across 100 NOP steps asserted that the per-CCK
  hook is "a genuine no-op". From R0427 that sentence is false for every
  machine — Denise is gated by nothing and emits a colour per period
  whatever is programmed (§19.3) — and no implementation could keep it
  without breaking obligation 11's own `den_units` = 80 / 904 facts. The
  assertion is split, not weakened: the memcmp runs over the struct's
  whole pre-R0427 prefix (`offsetof(am_chipset_t, den_hist)`), and a
  positive assertion pins `den_units` = 880 (80 + 4 × 200). The general
  fact — the chipset tick is no longer a no-op for an unprogrammed
  machine — goes to the live register with an owner.*
- the in-code claims D2 lists (*attempt 2 B2*): `include/aminds/am_chipset.h`
  (the BPLCON1/BPLCON2 "NOT here … until Denise decides" paragraph; the
  "pure-Denise CONTROL register … stays absent, as BPLCON1/2 have been
  since R0410" sentence; the DIW "stored-not-consumed until Denise"
  line; the `spr_armed` entry's "until Denise" made "until R0428"
  (*attempt 3 C6*); an R0427 entry in the header's release chronicle,
  the dated R0410/R0412 lines left),
  `src/machine/am_chipset.c` (the "ABSENT ON PURPOSE" note; the "keep
  the window's placeholder until the display release decides them"
  sentence; the two "There is no Denise, so nothing here produces a
  pixel" block comments) — all comment-only;
- the BPLCON0-dowry family (*attempt 3 B2*): `include/aminds/am_chipset.h`'s
  BPLCON0 field comment above `AM_CHIPSET_BPLCON0_HIRES` (reworded as D2
  says), `src/machine/am_chipset.c`'s BPLCON0 write-case comment and its
  DIWSTRT write-case "dowry" comment (reworded); `test_bitplane_dma.c`'s
  two dated messages left, with the reason — comment-only;
- ADR annotations in place: ADR-0026 (dowry consumed), ADR-0025 (window
  set). ADR-0028 is NOT annotated (*attempt 2 C2*: nothing in it changes
  — R0428 will annotate it when the first F-SP11 element is discharged);
- nothing in `am_bus.c`, `am_memory.c`, the CPU, the timing, the Copper
  or sprite engines beyond the call order; the R0426 blitter untouched;
  `bpl_tick` gains only the `den_load` call at its plane-1 landing.

Gate 4 acceptance, white-box on the Display Representation (tests step
the machine by colour clocks with the R0426 suite's helpers and read
the completed line through the accessor):

1. **The three listings as register programs** (their instruction
   streams driven from the harness where the CPU does not decode an
   instruction — the R0426 D11.1 substitution, recorded): lores
   (node02CC) — the listing writes the NTSC window DIWSTOP $F4C1, so
   VSTOP = 244 (V7 = 1 ⇒ V8 = 0; *B4* corrected the Gate 1 draft's
   "44–299", which is the PAL $2CC1 window the listing does not write,
   and the listing's 8,000-byte fill is exactly 200 lines): **lines
   44–243**, lores positions 129–448 alternate eight pixels of COLOR01
   $0FF0 and eight of COLOR00 $0F00 starting with COLOR01 (bitplane
   $FF00FF00, MSB first), every other position COLOR00 — the fill is
   2,001 long words = 8,004 bytes (`MOVE.W #2000 / DBRA` runs 2,001
   times), uniform, so the oracle is unchanged by the count; hires
   (node02CD, run under a recorded substitution: LACE stored and not
   consumed, LOF permanently 0 per I-6, so the listing's own VLOOP takes
   its LOF = 0 branch and loads BPL1PTH with $20050 = byte 80 of the
   fill every field) — **the oracle follows the listing's CODE, not its
   comments (*Gate 2 attempt 2: B1* — the attempt-1 revision derived
   "400 lines of 80 bytes" from the comments; `DBRA` decrements then
   tests for −1, so `MOVE.W #20 / DBRA` writes 21 long words and
   `MOVE.W #400 / DBRA` runs 401 times)**: the fill is 401 blocks of 21
   long words = 84 bytes, block b holding 21 copies of CHARLIST[b mod 8];
   with BPL1MOD = 80 the pointer advances 160 bytes per displayed line;
   so for displayed line j (0 ≤ j < 200, from line 44) and hires pixel x
   (0 ≤ x < 640) — *Gate 3 fact, inherited by the interlace release: the
   listing's LOF = 1 arm (`$20000`) is unreachable, VPOSR's LOF reading 0
   permanently under I-6; the harness runs the listing as a real 68000
   program and only the LOF = 0 arm executes* — **INHERITED AND CLOSED
   at R0431 (ADR-0040 D4/D6), 2026-09-04: the LOF = 1 arm is reachable
   and both arms execute, one per field.** The formula below is
   therefore the SHORT field's; on a long field the byte offset is
   160·j, because the listing loads `$20000` instead of `$20050`. R0427's
   own harness carries the claim correction (its BPL1PT and 640-pixel
   oracles became field-dependent) and R0431's suite asserts both arms
   in one run — the source long word
   sits at byte m = 80 + 160·j +
   4·⌊x/32⌋, in block ⌊m/84⌋, and the pixel is white $0FFF iff bit
   31 − (x mod 32) of CHARLIST[⌊m/84⌋ mod 8] is set, else blue $000F —
   a line generally shows two adjacent CHARLIST entries with the
   boundary moving two long words RIGHT per line (*Gate 2 attempt 3:
   C1*: line 0 = one long word of entry 0 then nineteen of entry 1;
   line 1 = three of entry 2 then seventeen of entry 3; line 2 = five of
   entry 4 then fifteen of entry 5 — equivalently the line's START
   OFFSET inside its 84-byte block moves two long words left: 80, 72,
   64, …); the last byte the display reads, 31,996, lies inside the
   33,684-byte fill; blue border; window lines 44–243; the code/comment discrepancy is recorded as a Family-B
   outlier in the record; HAM (node02D1) — every pixel of one line
   computed by D4 from the six fixed patterns with all colours black
   (each plane's fill is likewise 8,004 bytes, inside the 8,192-byte
   plane spacing; the colour loop writes 33 registers — COLOR00–31 and
   $1C0, an unclaimed offset, so the placeholder is exercised for free),
   checked against an independent generator written from the record's
   F-DN11 text (not from the implementation), and hand-checked for the
   first sixteen pixels in the test's own comment.
2. **Figure 3-4:** five planes loaded with the figure's four columns
   give COLOR28, COLOR18, COLOR11, COLOR6 in that order.
3. **Dual playfield:** Tables 3-10/3-11 (every PF1 and PF2 code, lores),
   Table 3-12 (hires), PF2PRI both ways, both-transparent = COLOR00
   (Figure 3-12), independent PF1H/PF2H delays (node007B: "They can be
   scrolled separately").
4. **HAM:** Table 3-19's four control codes; BPU = 5 with plane 6 data
   present (ignored); HOMOD with HIRES (C-DN3: normal selection); the
   hold across the border (C-DN2).
5. **EHB:** 64 colours from 32 registers, the halving (C-DN4); BPU = 6
   with HOMOD = 1 is HAM, not EHB.
6. **Scroll (Figure 3-24):** DDFSTRT $30, 21 words fetched, DIW
   standard: delay 0 shows words 2–21 in the window, delay 15 shows the
   early word's last 15 pixels at the window's left; lores delay in
   single pixels, hires in pairs (C-DN9); mid-line BPLCON1 change by
   Copper MOVE takes effect from its colour clock (C-DN1).
7. **Window and border:** COLOR00 outside HSTART/HSTOP and
   VSTART/VSTOP; an odd HSTART opens at the second period pair of a
   colour clock; the standard PAL window covers exactly positions
   129–448 × lines 44–299; the vertical bounds computed by one helper
   (structural).
8. **Timing (F-DN7):** with DIW $81 the first non-border pixel of a
   line is at lores position 129 for DDFSTRT $38 (lores) and $3C
   (hires); moving DDFSTRT by one unit (8 CCK lores / 4 CCK hires) moves
   the first displayed word by 16 pixels with the window fixed; a
   CPU-written BPL1DAT displays one colour clock later than a DMA
   landing at the same hpos (C-DN1).
9. **Mid-line COLOR change:** a Copper MOVE to COLOR01 at colour clock
   w changes the emitted colour from period 4w onward, not before.
10. **No data:** BPU = 0 → COLOR00 everywhere inside the window; BPLEN
    off with BPU ≠ 0 and a CPU-written BPL1DAT → sixteen pixels of data
    then COLOR00 (C-DN5); planes above BPU ignored though `bpl_dat`
    holds data; **each of a lores word's sixteen pixels is two identical
    hires periods, the sixteenth included** (*B3*); **hires with BPU = 6
    and CPU-written BPL5DAT/BPL6DAT serializes planes 5 and 6** (*C1*:
    the 16-colour hires limit is the fetch pattern's, not Denise's).
11. **Invariance (*attempt 1 B2; attempt 2 B2, C5*):** every pre-R0427
    suite green and unmodified except the FIVE witness sites named in
    the bounds, each change a claim correction and not a behaviour
    change; two machines byte-identical after a PAL frame with display,
    Copper and sprites live (the buffers included); a machine that
    writes no Denise register shows $000 everywhere; `den_units` == 80
    immediately after `am_machine_reset` (*attempt 3 B1*), the first
    published line is the 904-period line that hpos 0's unobservability
    implies (PAL and NTSC alike); before that first boundary the
    accessor reports the reset state, `den_done_units` = 0 and
    `den_done_vpos` = 0 (*attempt 4 C4*); from the second line on the PAL
    length is 908 and the NTSC profile's `den_done_units` alternates
    with the phase pinned — 912 for vpos 1 (the odd line is the long
    one, `current_line_length`), 908 for vpos 2, and so on — with
    `den_done_vpos` the finished line's own number across the frame
    wrap (*C2*).
12. **Structural:** `den_tick` after `spr_tick` and before `blt_tick`,
    asserted by name (*C5*); `den_load` at exactly two sites; every D1
    scalar reset; the COLOR mask at the write; the `den_units` bound;
    `blt_tick` still the last engine call (ADR-0036's check untouched).

### D9 — Deferred, named, with owners

Sprite serializers, comparators, ATTACH, the BPLCON2 placements and the
merge into `den_line`/`den_code` → **R0428** (they read `den_code` for
transparency and write the emitted colour; the merge point is D3 step
5's output before step 6). Collisions (CLXCON/CLXDAT) → **R0429** (they
read `den_code` and the sprite bits per period; CLXDAT's read-and-clear
is theirs) *(**DONE, 2026-09-04, ADR-0039** — from the period's local
values rather than from the buffers, D1's C6; the read-and-clear is
`am_chipset_custom_read_effect`'s second case)*. The sprite DMA-off vertical bar (node00BE) → R0428.
Interlace timing (LACE, LOF, I-6) → its own release. Light pen →
Francesco's row. Genlock, ECS → out of scope (Roadmap §12). Physical
output, scaling, HDMI → the Platform Output milestone, which consumes
D5's accessor.

### D10 — Conventions register (owner R0427/this ADR unless stated)

| id | convention as decided | trigger |
|---|---|---|
| C-DN1 | a Denise register write takes effect from the first hires period emitted after it lands: the write's own colour clock for a Copper MOVE or a DMA landing, the next for a CPU access (D3, D6) | hardware trace of a mid-line COLOR change against the beam |
| C-DN2 | HAM's held colour is the previous colour EMITTED **BY THE PLAYFIELD PATH**, border and line boundaries included; never reset (D4). *Annotated 2026-09-03 at R0428's Gate 3 (ADR-0038 C-DS9, in place — this ADR is frozen and is not rewritten): "emitted" is refined to "emitted by the playfield path", i.e. `den_hold` takes `rgb` before the sprite merge and not the merged colour. R0427's own behaviour is UNCHANGED — with no sprite armed the playfield path's colour IS the emitted one — which is why the refinement is an annotation and not an erratum.* | hardware pixel dump of a HAM line whose first window pixel modifies; and, for the refinement, a hardware capture of a HAM line with a sprite over it (ADR-0038 C-DS9's own trigger) |
| C-DN3 | HOMOD with HIRES = 1, DBLPF = 1 or BPU < 5: HAM inactive, normal/dual selection applies; in the single-playfield fall-through plane 6's bit is DROPPED (`code & 31` — Table 3-17 is five bits, the corpus is silent; *attempt 3 C5* named it); BPU = 7 ("Value not used", node0068): every plane masked to 0, mirroring CC-14's fetch-side "claims nothing" (D3 step 3, D4) | hardware result for HOMOD with HIRES or BPU 4; a hardware result for BPU = 7 |
| C-DN4 | EHB half-intensity = each 4-bit component ≫ 1 (D4) | hardware measurement of an EHB colour |
| C-DN5 | a serializer with no reload runs dry after 16 pixels and emits 0 (code 0 → background/transparent) (D3) | hardware capture of a BPLEN-off display with BPU ≠ 0 |
| C-DN6 | reset: COLORxx, BPLCON1/2, serializers, history, hold and buffers all 0; COLOR stored masked to 12 bits (D1) | a source stating a non-zero reset value or a readable upper nibble |
| C-DN7 | a BPL1DAT load while serializing replaces the serializers at once, same latency (D3) | hardware trace of a CPU-written BPL1DAT mid-word |
| C-DN8 | the Display Representation is the last completed line, double-buffered, colour + planar code **+ sprite presence** per hires period, borrowed until the next line boundary; the publication boundary is option (b), decided by Gate 2 attempt 1 on this release (D5). *Annotated 2026-09-03 at R0428's Gate 3 (ADR-0038 D5/Amends, in place): the definition gains the third buffer `den_spr` — one presence bit per sprite channel per period, recorded window-independently — and the accessor a third borrowed pointer, under the same lifetime contract. The publication-boundary decision itself is untouched.* | measured Core 0 per-line video cost on the Pi 4 exceeding the Platform Output milestone's line budget — owner: the Platform Output ADR (the remedy is banding/scheduling on the presentation side, never moving HAM out of the machine)  *Annotated 2026-09-06 at ADR-0047's ratification, in place (bookkeeping, not a change to this frozen release): **FIRED**. Trigger amended by ADR-0047 D3 — busy + output below the 1.25× criterion on the reference configuration, Core 0's video cost the cause; this criterion IS the line budget the trigger named without defining. Disposition: the output copy off Core 0 or halved, under the Platform Output owner (the display/pacing release's ADR) — the presentation side, as this row always said; HAM and the pipeline untouched.* |
| C-DN9 | BPLCON1 delay unit = one lores pixel = two hires periods in both modes (D3) | hardware trace of hires scroll |
| C-DN10 | F-DN7's latency rendered as a fixed 6-period tap after the load (D3) — the record's labelled inference | hardware or Visual-derived trace of the first pixel against the BPL1DAT landing |

The live register carries each row with owner and trigger at Gate 5.

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D2, applied in
> place).** D6's TWO-SITE RULE for `den_load` — the BPL1DAT register
> case and `bpl_tick`'s plane-1 landing, counted by
> `check_denise_structure.sh` check (3) — **gains one line INSIDE
> `den_load` itself**: `den_pf_quiet = 0`. The placement is the rule's
> own consequence and was found the hard way: ADR-0042's Gate 1 draft
> put the invalidation in the register case alone, and Gate 2 attempt
> 1's B-1 observed that this would have left every DMA-FED DISPLAY
> GATED — i.e. blank — because the fetch engine reaches the serializers
> through the OTHER call site. Putting the clear in the callee covers
> both writers, keeps the call count at exactly two, and adds no third
> cross-engine call. A fifteenth structural check now pins it: the flag
> is cleared in exactly one function, and that function is `den_load`.

## Alternatives considered and rejected

- **A whole-frame buffer as the Display Representation.** ≈ 850 KB of
  machine state with one reader that wants lines; couples the machine
  to a frame cadence Exec §18 leaves to the governor; makes the memcmp
  suites compare a frame per step. Rejected (D5).
- **Colour indices only; palette applied by the presentation layer.**
  HAM and EHB make the colour a machine computation; mid-line COLOR
  writes are machine state; §19.3 requires the output to originate in
  the recreated Denise. Rejected — the planar code is kept alongside
  the colour instead, so the planar cut stays available (D5).
- **The planar/colour cut** (Annex A.1, option (a)). Considered by
  this release's Gate 2 — the Gate Exec §18.3 assigns the boundary to —
  and REJECTED: HAM makes each pixel's colour depend on the previous
  emitted colour, so a planar item plus a palette list does not
  determine the picture and the colour-domain worker would have to
  re-implement Denise's colour path outside the authoritative domain
  (§19.3, §14.3, §7.2). The planar code is still published beside the
  colour (D5), so a presentation layer that wants the planar form has
  it; what it may not do is compute the colour itself.
- **A load queue for the scroll delay.** Up to three pending loads per
  plane in hires with per-plane due times; the history tap is one
  register per plane and is the hardware's own shape (serializer →
  delay line → tap). Rejected (D3).
- **Applying the 1.5-CCK latency as an emission offset instead of a
  tap.** Equivalent output, but it would put the latency in the line
  buffer's indexing rather than in the datapath, hiding F-DN7 in an
  index constant (§7.2). Rejected.
- **Resetting the HAM hold to COLOR00 at each line start.** Invents a
  rule the corpus does not state; the previous-emitted-colour rule
  needs no reset and gives COLOR00 anyway wherever the border precedes
  the window. Rejected (C-DN2).
- **Routing the fetch engine's plane-1 landing through the custom
  write path**, so node0023's trigger has one spelling for all three
  writers (*attempt 3 observation*). Rejected: it changes a frozen
  engine's internals (`bpl_tick`'s landing is a direct latch store since
  R0410) for a cosmetic gain (§6.5); the two-site `den_load` call with a
  structural check is the smaller change and names the coupling.
- **Running `den_tick` after `blt_tick`.** No need (it claims nothing)
  and it would loosen ADR-0036's "last engine" structural check.
  Rejected (D6).
- **Serializing at lores granularity with a hires special case.** Two
  code paths for one shifter; the hires-period step with a lores
  half-rate shift is one path and makes the lores pixel's two periods
  identical by construction. Rejected.
- **Consuming DENISEID/BPLCON3/DIWHIGH "harmlessly".** ECS; out of
  scope; the original Denise has none of them (F-DN1). Rejected.

## Consequences

- `am_chipset_t` grows by ≈ 5.6 KB (two line buffers of colour and
  code, 32 colours, the serializer block); `sizeof(am_machine_t)` moves
  by that amount and the RPi4 static assertion with it (D8). The
  fifteen determinism suites cover the new state for nothing; a
  `machine_state_equal` step now compares ≈ 5.6 KB more. On a 227-CCK line
entries 908–911 of the buffers keep the previous line's values —
stale-but-unread, since `den_done_units` bounds every consumer and both
instances of a memcmp pair carry the same tail (*attempt 3
observation*).
- **`am_chipset.c` grows again** — an eighth engine and the colour path
  in a 6,324-line translation unit (*attempt 4 C6*). Not split here
  (§6.5), and the split is BLOCKED by `check_bus_discipline.sh` check
  (4)'s by-name exemption (R0426's register row); the §16.2 residual is
  carried in the live register with an owner (the milestone release
  flow) and a trigger (a maintainability release that first re-cuts
  check (4) to a licensed-function list, then splits — the R0426 row,
  extended to name R0427's addition).
- `am_chipset_tick` gains one engine call per colour clock that does
  4 × 6 shift-and-tap steps and one colour selection per period: the
  first per-CCK work that scales with pixels, not slots (§7.3-5:
  constant, allocation-free; ≈ 24 bit operations and four table
  lookups per colour clock).
- 34 more WRITE registers in the custom decode; the window's unclaimed
  set shrinks; the `$DFF180` witness moves.
- The machine now has a video state a Platform Output layer can
  consume per line; the first display release of that milestone starts
  from `am_chipset_display_line`, not from the latches.
- ADR-0026's dowry is largely consumed and ADR-0026 is annotated in
  place; ADR-0028 is unchanged (no F-SP11 element is discharged here —
  R0428 discharges the first; *attempt 3 C2* removed the earlier
  sentence).
- Kickstart 1.3's boot screen (a single-playfield display set up by the
  ROM) becomes computable when the Historical Boot milestone reaches
  it; nothing in this release runs it.

## Future implications

- R0428 merges sprite pixels at D3 step 5's output and must read
  `den_code` for transparency and `bplcon2` bits 5-0 for placement; it
  makes the `spr_tick` → `den_tick` order a constraint (D6).
- R0429 computes collisions from `den_code` and the sprite bits per
  period, in the machine (the Exec §18.3 admissibility condition).
  *(**Done, 2026-09-04, ADR-0039**; from the period's local values,
  D1's C6.)*
- Every timing convention here (C-DN1, C-DN5, C-DN7, C-DN9, C-DN10) has
  the same trigger as R0426's: a hardware or Visual-derived trace.
- The Platform Output milestone's first ADR (the fidelity ADR the
  Roadmap names) decides scaling, aspect and pacing over D5's line; it
  inherits F-DN8's visible-area facts (283 lines, 368 lores pixels) and
  F-DN16's NTSC half clock.
