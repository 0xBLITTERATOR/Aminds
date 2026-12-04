# ADR-0037 — Denise, part 1: the playfield serializer, the colour table, and the Display Representation

- **Status:** **RATIFIED by Francesco, 2026-09-03** (**D5 and C3 amended by ADR-0066 (R0518, ratified 2026-10-03)** for the scanline machine — inline note at D5) **Amendment A1 (R0551) RATIFIED by Francesco 2026-11-02 ("R0551: «R0551 A1: D1 a, D2 a, D3 a; sì") — D3 step 3 re-decided: BPLCON1's scroll is a delayed load of the serializer, 6 + 2·d periods after the landing, and a delay change moves loads, never pixels already shown; C-DN1's BPLCON1 clause rewritten, C-DN7 and C-DN10 annotated, C-DN11 and C-DN12 added; the Frozen Reference corrected by base plus patch (R0551); see the end of this document.** **Amendment A2 (R0556) RATIFIED by Francesco 2026-11-08 ("R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»") — C-DN3's BPU = 7 clause re-decided: in lores Denise decodes six planes, planes 5 and 6 from their BPL5DAT/BPL6DAT latches as last written by any writer; HAM, EHB and dual playfield by their six-plane rules; in hires every plane masked, as before; collision (ADR-0039 C-CX6) treats planes 5 and 6 as present; the Frozen Reference corrected by base plus patch (R0556); see the end of this document.** **Amendment A3 (R0580) RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)") — the display window is a flip-flop on Denise's own counter c (2..455, restarting each line; 454/455 at hpos 0 of the next row), set at c == HSTART and cleared at c == HSTOP, so a window past the line's end stays open across the wrap; a row's periods below AM_DEN_PICTURE_END_P (15) take the previous line's vertical state, and the picture line's gate (cleared there, opened by a BPL1DAT load or the HSTART match) closes the left border of a held line; after reset the window is closed and CLXDAT reads $0000; D1, D3 step 4, D3's Line boundary and D10 annotated; the Frozen Reference corrected by base plus patch (R0580, the ninth correction); see the end of this document.** — his reply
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

*[Amendment A3 (R0580), RATIFIED 2026-12-04: four more scalars, u8, reset 0 — `den_hdiw` (the horizontal window flip-flop, D-A3.2), `den_vlast` (the vertical state at the last colour clock), `den_vprev` (line v's vertical state, taken at the row rotation, D-A3.3) and `den_pgate` (the picture line's gate, D-A3.9); in the machine they follow `cont_n` in `am_denise_t` (both layouts, no offset or size moved), in the Reference they are the last members of `am_chipset_t`; see A3.2.]*

| scalar | width | what it is |
|---|---|---|
| `bplcon1`, `bplcon2` | u16 | as written (F-DN3). Consumed: PF1H (bits 3-0), PF2H (7-4), PF2PRI (bit 6). PF2P/PF1P (bits 5-0 of BPLCON2) are STORED for R0428 |
| `color[32]` (*Gate 3 rendering R-1: spelled `den_color[32]` in the code, the engine's prefix like every other Denise scalar*) | u16 | COLOR00–COLOR31, stored as `value & $0FFF` (F-DN4: bits 15-12 "Unused (set these to 0)"; write-only, so the mask has no register observable — C-DN6 notes the choice). Why masked at the write while `bplcon1`/`bplcon2` are stored whole: an unmasked $F000 in a write-only colour register would be dead state that splits two behaviourally identical machines under the determinism memcmp — the POTGO precedent in `am_chipset_tick` rejects exactly that — whereas `bplcon0` is already stored whole and `bplcon1`/`bplcon2` follow it (*attempt-1 and attempt-2 observations*) |
| `den_sr[6]` | u16 | the six parallel-to-serial registers, plane 1 at index 0; loaded together from `bpl_dat[0..5]` at the trigger (D3), shifted left one bit per lores pixel (MSB first, F-DN5) |
| `den_sr_left` | u8 | bits remaining in the serializers, 16 at a load, 0 = dry (C-DN5) *[Amendment A1 (R0551), RATIFIED 2026-11-02: each parity now has its own count (`left[2]` in the pending-load state); `den_sr_left` stays and is written as the larger of the two (Gate 3's choice among D7-A1's three options, recorded in `releases/R0551_Scroll_Delayed_Load/docs/gate3_implementation_notes.md`).]* |
| `den_out` | u8 | the six planes' HELD serializer outputs (bit i−1 = plane i), taken at a pixel boundary and held through a lores pixel's second period (D3 step 1, *B3*) |
| `den_line_vpos` | u16 | the vpos latched when the line being built started (D3 line boundary, *C2*) |
| `den_hist[6]` | u64 | per plane, the serializer's output history, one bit per HIRES pixel period (bit 0 = this period), shifted every period. The delay tap (D3 step 3) reads it: tap 6 + 2·d, d = the plane's playfield delay 0–15 — the F-DN7 latency and the F-DN3 scroll in one mechanism, at most bit 36 *[Amendment A1 (R0551), RATIFIED 2026-11-02: retired (D7-A1). In the machine (`am_denise_t`) the field is replaced in place by the 48-byte pending-load state `den_dl` (up to three pending words with an age and a pending flag per parity, the entry count, a bits-left count per parity); no size or offset moves. In the Frozen Reference it is kept, unwritten, as a member of the pinned prefix (register row R-DNHIST-REF).]* |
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
> *[Amendment A1 (R0551), RATIFIED 2026-11-02: steps 1-3 are re-derived (the delayed load, no history): `den_shift_cck` is kept as the one call site and computes the colour clock's four periods at once again, with the load split at its period; `test_denise_hoists`'s preserved reference is replaced by the specification's own per-period model, re-derived where it lives (his Q4 (a)).]*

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
   *[Amendment A1 (R0551), RATIFIED 2026-11-02: superseded in part — the load happens at the compare point, per parity: a pending word is loaded into the planes of parity P when its age equals 6 + 2·d_P (modulo a whole word), the bits-left count of that parity is set to 16 and the load's own period emits bit 15 (D1-A1, D2-A1). Case A and Case B are unchanged.]*
2. **History.** `den_hist[i]` := (`den_hist[i]` << 1) | out_i. *[Amendment A1 (R0551), RATIFIED 2026-11-02: retired: there is no delay line after the load (D7-A1).]*
3. **Delay tap.** b_i := bit (6 + 2·d_i) of `den_hist[i]`, where d_i =
   PF1H for odd planes (1, 3, 5) and PF2H for even planes (2, 4, 6)
   (F-DN3). The 6 is F-DN7's latency (1.5 colour clocks = 6 hires
   periods after the BPL1DAT landing, both modes); the 2·d is F-DN3's
   delay in lores-pixel units (hires "scrolling is in increments of 2
   pixels", C-DN9). Then BPU masking: b_i := 0 for i > BPU, and for BPU = 7 every
   b_i := 0 (node0068's "Value not used"; CC-14's fetch engine already
   claims nothing for it — C-DN3, *attempt 3 C5*) *[Amendment A2 (R0556), RATIFIED 2026-11-08: the BPU = 7 clause is re-decided — with HIRES = 0 the planes shown are six (b_i for i ≤ 6; planes 5 and 6 from their latches, any writer); with HIRES = 1 every b_i := 0 as before; see A2.2 items 2-4.]* (F-DN2's Table 3-5 — a
   BPU code names PLANES 1 through n and no other; F-DN11's "the data from the sixth plane is
   automatically supplied with the value as 0"); with BPU = 0 every b_i
   is 0.
   *[Amendment A1 (R0551), RATIFIED 2026-11-02: the tap is retired: b_i is the serializer output itself, the pixel appearing in the load's own period; the 6 + 2·d is now the load's offset from the landing (D1-A1, C-DN10 as annotated, C-DN11). PF1H/PF2H per parity (F-DN3) and the BPU masking stay exactly as written; in hires only bits 2-0 of each delay act (C-DN12).]*
4. **Window.** *[Amendment A3 (R0580), RATIFIED 2026-12-04: the compare below is replaced — c := (hpos = 0) ? 454 + (q ≥ 2) : p; at the first period with p = AM_DEN_PICTURE_END_P den_pgate := 0; c = HSTART sets den_hdiw and den_pgate; c = HSTOP clears den_hdiw; vert := (p < AM_DEN_PICTURE_END_P) ? den_vprev : (VSTART ≤ vpos < VSTOP); in_window := vert ∧ den_hdiw ∧ den_pgate; a BPL1DAT load sets den_pgate. See A3.2 (D-A3.1 to D-A3.10).]* in_window := (VSTART ≤ vpos < VSTOP) ∧ (HSTART ≤ p <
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
16 *[Amendment A1 (R0551), RATIFIED 2026-11-02: superseded: the trigger appends a pending word (the six words, age 0, pending for both parities) and loads nothing; at most three wait, a fourth landing discarding the oldest (D2-A1, C-DN11). The two call sites and the `den_pf_quiet` clear are unchanged.]*, and is called from exactly two places — the fetch engine when it
lands PLANE 1's word (`bpl_tick`, the unit's last cell in both frozen
tables, F-DN5/F-BP12) and the custom write path for BPL1DAT (a CPU or
Copper write; F-DN5: "They may also be written by either
microprocessor"). A load while `den_sr_left` > 0 replaces the
serializers' content at once (C-DN7). Because `bpl_tick` and `cop_tick`
run before `den_tick` (D6), a DMA landing or a Copper MOVE at colour
clock w is serialized from period 4w and reaches the tap at 4w + 6 *[Amendment A1 (R0551), RATIFIED 2026-11-02: the first pixel appears at 4w + 6 + 2·d, as before, now as the load's period (D1-A1)]* —
F-DN7's "first pixel 8.5 (lores) / 4.5 (hires) colour clocks after the
unit start" exactly: the lores unit starting at u lands plane 1 at w =
u + 7 and its first pixel is at period 4u + 34 = colour clock u + 8.5;
the hires unit lands at w = u + 3 and its first pixel is at 4u + 18 =
u + 4.5. A CPU write lands after its colour clock's tick (the timed bus
path; the same asymmetry ADR-0036 C-BL18 records) and is therefore
serialized from the NEXT colour clock's first period — C-DN1.

**Line boundary (*C2*).** *[Amendment A3 (R0580), RATIFIED 2026-12-04: at the rotation `den_vprev` := `den_vlast` as well (D-A3.3); the window state is carried across the boundary, never reset there; and "during those twenty reset ticks the window is open" below is no longer true: the flip-flop resets to 0 and HSTART 0 never matches, so the reset window is closed (C-DN15).]* At hpos = 0, before period 0: `den_done_units`**Line boundary (*C2*).** At hpos = 0, before period 0: `den_done_units`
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
window simply stays open to its end.) *[Amendment A3 (R0580), RATIFIED 2026-12-04: becomes "a window past the line's end stays open across the wrap (A3)": HSTOP 456..511 never closes the flip-flop by itself.]*

**Why a history tap and not a load queue.** With a delay up to 15 lores
pixels plus the 6-period latency, up to three hires units' loads would
be "in flight" at once (hires units every 16 periods, latency up to
36 — *attempt 4 C3* corrected "8"); a
queue of pending loads needs per-plane FIFOs and due-times. The history
register is the hardware's own shape — a serializer feeding a delay
line whose tap the scroll register selects — and its state is one u64
per plane whatever the delay (Alternatives). *[Amendment A1 (R0551), RATIFIED 2026-11-02: annotated, not rewritten: the pending word with an age is what A1 adopts, in the form of whole-word entries (three in flight, the same count as above), because the tap re-shows pixels already displayed when the scroll changes mid-line (R-CAPRI-LINE) and the photographs of a real A500 show a delayed load (A1.1, A1.5). The history register's shape was a design choice, no source cited (A1.1).]*

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3, applied in place
> — this ADR is ratified and is not rewritten).** D3's steps 1, 2 and 3
> now sit under ONE SKIP, and the colour selection of step 4 under a
> second, both INSIDE the per-period loop and both keyed on a derived
> flag, `den_pf_quiet`, that is 1 exactly when `den_sr_left == 0`,
> `den_out == 0` and all six `den_hist` are 0 *[Amendment A1 (R0551), RATIFIED 2026-11-02: the predicate's third term is now "no word pending" (D7-A1); `den_sr_left == 0` reads "both parities dry"]*. **What each step computes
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
3. **Extra half-brite** (HOMOD = 0 ∧ DBLPF = 0 ∧ BPU = 6) *[Amendment A2 (R0556): or BPU = 7 with HIRES = 0 — D-A2 item 3]*: rgb :=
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
   Copper MOVE takes effect from its colour clock (C-DN1). *[Amendment A1 (R0551), RATIFIED 2026-11-02: the change moves the load comparison from its colour clock; the picture changes at the next load of the affected parity (C-DN1's BPLCON1 clause as rewritten, C-DN11; R0551's tests T-INC-*, T-DEC-*).]*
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
| C-DN1 | a Denise register write takes effect from the first hires period emitted after it lands: the write's own colour clock for a Copper MOVE or a DMA landing, the next for a CPU access (D3, D6) *[Amendment A1 (R0551), RATIFIED 2026-11-02: the BPLCON1 clause is rewritten (for BPLCON1 the row read, through D3's tap and D8 obligation 6, "takes effect from its colour clock"; that reading is superseded and kept above as written): for BPLCON1 that moves the load comparison from that period on; the picture changes at the next load of the affected parity, not at the write (D1-A1, D2-A1). Open in this clause: at which period a BPLCON1 write acts against the load compare (the ECS overscan series read about two periods, half a colour clock, earlier than the machine's; a reading, not a mechanism; registered here and in C-DN11, not under C-DN10). The rule for the other registers is unchanged.]* | hardware trace of a mid-line COLOR change against the beam; for BPLCON1, C-DN11's trigger |
| C-DN2 | HAM's held colour is the previous colour EMITTED **BY THE PLAYFIELD PATH**, border and line boundaries included; never reset (D4). *Annotated 2026-09-03 at R0428's Gate 3 (ADR-0038 C-DS9, in place — this ADR is frozen and is not rewritten): "emitted" is refined to "emitted by the playfield path", i.e. `den_hold` takes `rgb` before the sprite merge and not the merged colour. R0427's own behaviour is UNCHANGED — with no sprite armed the playfield path's colour IS the emitted one — which is why the refinement is an annotation and not an erratum.* | hardware pixel dump of a HAM line whose first window pixel modifies; and, for the refinement, a hardware capture of a HAM line with a sprite over it (ADR-0038 C-DS9's own trigger) |
| C-DN3 | HOMOD with HIRES = 1, DBLPF = 1 or BPU < 5: HAM inactive, normal/dual selection applies; in the single-playfield fall-through plane 6's bit is DROPPED (`code & 31` — Table 3-17 is five bits, the corpus is silent; *attempt 3 C5* named it); BPU = 7 ("Value not used", node0068): every plane masked to 0, mirroring CC-14's fetch-side "claims nothing" (D3 step 3, D4) *[Amendment A2 (R0556), RATIFIED 2026-11-08: the BPU = 7 clause is rewritten as A2.3's row at the freeze — in lores six planes decoded, planes 5 and 6 from their latches (any writer); HAM, EHB and DPF by their six-plane rules; in hires every plane masked. The rest of the row is unchanged.]* | hardware result for HOMOD with HIRES or BPU 4; a hardware result for BPU = 7 |
| C-DN4 | EHB half-intensity = each 4-bit component ≫ 1 (D4) | hardware measurement of an EHB colour |
| C-DN5 | a serializer with no reload runs dry after 16 pixels and emits 0 (code 0 → background/transparent) (D3) | hardware capture of a BPLEN-off display with BPU ≠ 0 |
| C-DN6 | reset: COLORxx, BPLCON1/2, serializers, history, hold and buffers all 0; COLOR stored masked to 12 bits (D1) | a source stating a non-zero reset value or a readable upper nibble |
| C-DN7 | a BPL1DAT load while serializing replaces the serializers at once, same latency (D3) *[Amendment A1 (R0551), RATIFIED 2026-11-02: annotated: a BPL1DAT landing while a word is shifting queues a pending load; the serializer is replaced when the new word loads, 6 + 2·d periods after the landing (it was: at once, the tap then delaying the output by the same amount). The displayed picture is the same for a constant delay, under D1-A1's conditions (BPLCON1 constant, HIRES constant, landings four colour clocks or more apart, a hires delay of at most 7): the old truncation and the new one fall on the same output period (T-MIDWORD, two landings three colour clocks apart, shows four is sufficient, not necessary); only the serializer's own state differs, and the assertions that read it are re-derived (A1.6).]* | hardware trace of a CPU-written BPL1DAT mid-word |
| C-DN8 | the Display Representation is the last completed line, double-buffered, colour + planar code **+ sprite presence** per hires period, borrowed until the next line boundary; the publication boundary is option (b), decided by Gate 2 attempt 1 on this release (D5). *Annotated 2026-09-03 at R0428's Gate 3 (ADR-0038 D5/Amends, in place): the definition gains the third buffer `den_spr` — one presence bit per sprite channel per period, recorded window-independently — and the accessor a third borrowed pointer, under the same lifetime contract. The publication-boundary decision itself is untouched.* | measured Core 0 per-line video cost on the Pi 4 exceeding the Platform Output milestone's line budget — owner: the Platform Output ADR (the remedy is banding/scheduling on the presentation side, never moving HAM out of the machine)  *Annotated 2026-09-06 at ADR-0047's ratification, in place (bookkeeping, not a change to this frozen release): **FIRED**. Trigger amended by ADR-0047 D3 — busy + output below the 1.25× criterion on the reference configuration, Core 0's video cost the cause; this criterion IS the line budget the trigger named without defining. Disposition: the output copy off Core 0 or halved, under the Platform Output owner (the display/pacing release's ADR) — the presentation side, as this row always said; HAM and the pipeline untouched.* |
| C-DN9 | BPLCON1 delay unit = one lores pixel = two hires periods in both modes (D3) | hardware trace of hires scroll |
| C-DN10 | F-DN7's latency rendered as a fixed 6-period tap after the load (D3) — the record's labelled inference *[Amendment A1 (R0551), RATIFIED 2026-11-02: rewritten: F-DN7's latency rendered as the load's offset from the landing, 6 periods plus 2·d, the pixel appearing in the load's period. The labelled inference and its trigger are unchanged. A note, not a change: the OCS photograph `hilo` places the load at 4-6 and rejects "+2 periods" (D5-A1); the 6 stands, and the overscan residual is registered under C-DN11 and C-DN1's BPLCON1 clause, not here.]* | hardware or Visual-derived trace of the first pixel against the BPL1DAT landing |
| C-DN11 *(A1, R0551)* | the scroll is a delayed load: 6 + 2·d periods after its landing, d as the register stands in that period; a delay change moves the loads still pending and never a pixel already shown; a missed load waits a whole word more; when an entry loads for a parity every older entry still pending for that parity is dropped (the oldest-first loop does not stop at the first match); an entry is dropped at the end of the period in which its age is 68; at most three words wait, the fourth landing discarding the oldest; the offset 6 is the same in both resolutions (D1-A1 to D5-A1). The picture equals today's only for constant BPLCON1, constant HIRES, landings four colour clocks or more apart (and a hires delay of at most 7); a mid-line HIRES change shows 6 + 2·d periods earlier. **Inventions, declared:** the overflow rule, the stale cut at 68, the queue depth, and the rule that a load drops every older entry still pending for its parity; no source or photograph decides them. Owner: R0551 / Amendment A1 | a hardware capture of a mid-line BPLCON1 increase and decrease on an OCS machine (the photographs of the timing, overscan, simple and bpl0dat families are ECS; only `hilo` and `copbpl` are OCS), or a primary statement on how Denise loads; also a measurement of the half-colour-clock alternation between lines, of the hires start, of when a BPLCON1 write acts against the load compare (the ECS overscan series read about two periods earlier than the machine's: a reading, not a mechanism), and of two writers landing less than four colour clocks apart, which is also where the drop-older rule bites |
| C-DN12 *(A1, R0551; D2 (a))* | in hires only bits 2-0 of each delay act (D6-A1) | a hardware trace on an OCS machine of hires scroll with bit 3 set (the evidence is ECS), or a primary statement; the node0088 sentence's reading in D6-A1 is not a source |
| C-DN13..C-DN16 *(A3, R0580)* | the window as a flip-flop on Denise's counter (C-DN13); the vertical carry below AM_DEN_PICTURE_END_P (C-DN14); the window closed and CLXDAT $0000 after reset (C-DN15); the picture line's gate (C-DN16) — the rows as ratified are in A3.3 at the end of this document; C-DN1 annotated there (registers read as they stand at the period) | A3.3, each row's own |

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
  delay line → tap). Rejected (D3). *[Amendment A1 (R0551), RATIFIED 2026-11-02: annotated: ADOPTED in the form of whole-word entries with an age (up to three, oldest first, a pending flag per parity), not per-plane FIFOs; see D1-A1, D2-A1 and A1.4.]*
- **Applying the 1.5-CCK latency as an emission offset instead of a
  tap.** Equivalent output, but it would put the latency in the line
  buffer's indexing rather than in the datapath, hiding F-DN7 in an
  index constant (§7.2). Rejected. *[Amendment A1 (R0551), RATIFIED 2026-11-02: still rejected: under A1 the latency is in the datapath as the load's offset (C-DN10 as rewritten), not in the buffer's indexing.]*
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

## Amendment A1 (R0551) — BPLCON1's scroll is a delayed load of the serializer; a delay change moves loads, never pixels already shown

*Text as ratified (revision 3); the release's copy is `releases/R0551_Scroll_Delayed_Load/docs/adr_0037_a1.md`. Section numbers A1.n below refer to this amendment. Applied here at R0551's Gate 3 (2026-11-02), with the in-place annotations marked "Amendment A1 (R0551)" at D1, D3, D8 obligation 6, D10 (C-DN1, C-DN7, C-DN10; C-DN11 and C-DN12 added) and the Alternatives. Gate 3's choice for `den_sr_left` (D7-A1, the second review's N18): option 1, the field stays and is written as the larger of the two bits-left counts; the reason is in `releases/R0551_Scroll_Delayed_Load/docs/gate3_implementation_notes.md`.*

**Status: RATIFIED by Francesco 2026-11-02, verbatim: "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì"** (D1 a, D2 a, D3 a; to be applied to `docs/adr/0037-denise-playfield.md` at Gate 3's first step). *(Before:* **Status: DRAFT, revision 3 (the second Gate 1 revision, 2026-11-02: text only; it discharges the blind Gate 2's attempt 2, PASS WITH CONDITIONS, C12-C20, `docs/gate2_blind_review_2.md`). Not ratified.** It governs nothing until Francesco answers `docs/domande_ratifica.md`. The blind Gate 2 has reported twice (attempt 1: FAIL with bounded remediation; attempt 2: PASS WITH CONDITIONS); no third attempt is needed if C12 is discharged as written, and the orchestrating session checks it by diff. **Model in force for this step: Sonnet 5.5** (`claude-sonnet-5-5`), his Q5 (a); no deviation.)

His words, verbatim, 2026-11-02, on `docs/q_domande.md`: **"R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a"**. What they decide:
- **Q1 (a):** proceed; the final model is fixed at Gate 1 on the photographs.
- **Q2 (a):** the vAmigaTS photographs of a real A500 are admitted as hypothesis-grade evidence and the test instrument; never a source, never copied. **Extended, his word of the same day, verbatim: "a"** (`docs/q_domande.md`, "Q2 estesa"), to the thirty further photographed tests the blind review named (`docs/gate1_photographs_extended.md`).
- **Q3 (a):** Gate 1 decides the mid-line decrease from the photographs and reproduces it if they show the gap. **They do (`docs/gate1_photographs.md`, `docs/gate1_photographs_extended.md`); D3-A1 reproduces it.**
- **Q4 (a):** C-DN1's BPLCON1 clause and `test_denise_hoists` are rewritten where they live; C-DN1 is annotated in ADR-0037.
- **Q5 (a):** Gates 0, 1, 4, 5 on Sonnet; Gate 2 (blind, before Gate 3) and Gate 3 on Opus.
- **Q6 (a), Q7 (a), Q8 (a):** the sitting (three F and two H images; one visit, two image sets; no write test) - `specs/scroll_delayed_load.md` section 8.

**Release:** R0551, a Reference-correcting release (Manifest 28.5, 31.4; `reference/README.md` "The procedure"; ADR-0023 Amendment A1). **Gate 0 record:** `releases/R0551_Scroll_Delayed_Load/docs/gate0_research.md`. **Register row closed on shipment:** R-CAPRI-LINE (`docs/research/r_capri_line/findings.md`). **Revision history:** revision 1 = Gate 1; **revision 2 = this Gate 1 revision: it discharges the blind review's conditions C1-C11** (`docs/gate2_blind_review_1.md`; the table is in the Release Document), changes the text of D1-A1, D2-A1, D5-A1, D6-A1, D7-A1 and of C-DN11 and C-DN12, adds the layout decision (A1.2 D7-A1, A1.6), and records the thirty-photograph readings in A1.5. **The model's form and offset did not change.** **Revision 3 (this text) discharges the second review's C12-C20** (the table is in the Release Document, "Gate 2 blind review 2"): D5-A1, D1-A1, A1.4, C-DN1, C-DN7, C-DN10, C-DN11, D7-A1, A1.6, A1.7 and the register text are changed in words only; **no model, number of a test, or title changed**. **Order:** the blind review ran before his answers to the ratification sheet, which is why B1 and B2 reach him with it.

### A1.1 - Why

**What D3 decided, and on what grounds.** D3 step 3 reads the scroll as a tap on a per-plane history of the serializer's output: "b_i := bit (6 + 2·d_i) of `den_hist[i]`". It chose the history over a load queue because "a queue of pending loads needs per-plane FIFOs and due-times" and because "The history register is the hardware's own shape" - "a serializer feeding a delay line whose tap the scroll register selects". **No source is cited for that shape: it is a design choice.** The research record (`docs/research/r_capri_line/findings.md`) says so: "It cites no source for that shape: it is a design choice."

**What the tap does when the scroll changes mid-line.** A higher tap reads pixels that were already shown. In *Capricorn One* (fields 3,673-4,689) the Copper writes the next line's BPLCON1 at colour clock 194, while the current line is still in the window; on a line where the scroll goes 0 to 15 the ribbon's last pixels are shown again, 15 lores pixels to the right: the dash (2-24 pixels; 804 fields; the Reference draws the same dash, the Oracle being at epsilon = 0).

**What fired.** No trigger of D10 has fired: no hardware trace of the AHRM's own kind exists. The reopening rests on **his decision of 2026-11-01** ("ordine: a con aggiunta della rimozione della linea su caprocorn on") and on **hypothesis-grade evidence** (A1.5): thirty-five photographs of a real A500 (the five of `timing1-5` and thirty further ones), whose late-line increases the tap does not draw (on `overscan1-4` the real machine shows an anomaly that moves with the scroll step and fades as the write moves later; the tap shows one at a fixed place on every line), two emulators' models, and a datasheet whose text agrees with both on the unit.

**The corpus is silent on the mechanism.** AHRM node0088: "Delay means that an extra word of data is fetched but not immediately displayed." It names no register, no tap and no load, and says nothing of a BPLCON1 change in mid-line; node008B: "The amount of delay in horizontal scrolling is controlled by bits 7-0 in BPLCON1." The sentence is compatible with both readings.

### A1.2 - The decisions

The specification (`specs/scroll_delayed_load.md` section 1) states them as code reads them; this section states what is decided.

**D1-A1 - The scroll is a delayed load.** Each BPL1DAT landing creates a **pending word** (the six planes' words). **A pending word is loaded into the serializer of a plane parity when its age, counted in hires periods from the landing, equals 6 + 2*d for that parity's delay d** as the register stands in that period (PF1H for planes 1, 3, 5; PF2H for planes 2, 4, 6; F-DN3). **The pixel appears in the load's own period** (a lores pixel two periods, a hires pixel one). The 6 is C-DN10's latency, now the load's offset from the landing, not a tap.

**The identity, narrowed (the blind review's B2).** For a delay that does not change, a word's first pixel appears 6 + 2*d periods after its landing: **exactly what the tap shows today, when all of these hold: (i) BPLCON1 is constant over the words involved; (ii) BPLCON0's HIRES bit is constant over them; (iii) the BPL1DAT landings are at least four colour clocks apart; and (iv) under D6-A1 (a), a hires delay is at most 7.** (C-DN9, C-DN10.) **Two classes of picture are therefore not today's, and A1 declares them:**
- **Class 1 - a mid-line change of the HIRES bit, at any scroll, scroll 0 included.** Today the HIRES bit changes the serializer's shift rate at the write's clock and the history tap shows that rate change 6 + 2*d periods later (ADR-0037 D3); under D1-A1 with offset 6 there is no delay line after the load, so **the rate change is visible 6 + 2*d periods earlier than today** (6 periods, a colour clock and a half, at scroll 0; 16 at scroll 5). *Measured:* T-HSW-UP d0 (lores to hires at clock 44, word `$AAAA` at 40, delay 0): today `[170,172) [174,176) [178,180) [182,184) [186,187) ...`, the model `[170,172) [174,176) [178,180) [181,182) [183,184) ...` (`docs/gate1_evidence/cases_rev.txt`). **The OCS photograph of exactly this case (`BPLCON0/hilo`) is closer to the model than to today's picture, and shows a part that neither draws** (`docs/gate1_photographs_extended.md` 4.4; hires pixels). *Top group (lores to hires):* the gaps before the last hires block read 9.4 and 5.8 in the photograph, 10 and 6 in the model, 7 and (below the detector) 3 in today's code; the staircase's ends are within 1.0 of the photograph in the model and up to 4.0 in today's code. *Bottom group (hires to lores):* the ends are off by up to 3.9 in the model and by up to 9.8 in today's code, and the photograph shows a gap of 10.8 that **no offset draws**. One photograph, hypothesis-grade: it supports (a) over (b) and does not show that (a) is right. None of the three titles exercises it (measured: 0 fields move in *State of the Art* and *Workbench 1.3*, and none in *Capricorn One* outside the dash's line).
- **Class 2 - landings less than four colour clocks apart (two writers).** One writer cannot land BPL1DAT more often than every four colour clocks (a 68000 `MOVE.W Dn,(An)` takes 8 CPU clocks = 4 colour clocks; a Copper MOVE takes 4 colour clocks; hires DMA lands every 4 colour clocks), so three pending words suffice for any single writer (D2-A1). Two writers (DMA and Copper, Copper and CPU) can overflow it, and **then the queue's overflow rule - a fourth landing discards the oldest - decides the picture. That rule is an invention (no source, no photograph), declared as such in C-DN11 with its trigger**; T-OVERFLOW (`d = 15`, four landings in four clocks) draws `[204,208) ...` where today's code draws `[200,208) ...` (`cases_rev.txt`).

**D2-A1 - What a delay change does (the model's consequences), and one rule of removal.**
- *Increase.* A pending word that has not reached its load point waits longer; the serializer runs dry first and the picture shows **zeros** (background) for the extra 2*(d' - d) periods: **no pixel is shown twice** (the dash is gone).
- *Decrease after the load.* A word already loaded keeps shifting; the next word loads earlier, **overwriting the last pixels of the old one** (they are dropped, as a tap drops them today).
- *Decrease before the load.* If the new target age has already passed, the word **waits a whole word more** (32 periods in lores, 16 in hires).
- **The rule of removal and of "lost" - one rule, written identically in `specs/scroll_delayed_load.md` R2 and in C-DN11 (the blind review's B3).** **When an entry loads for a parity, every older entry still pending for that parity is dropped** (**an invention, declared in C-DN11: no source and no photograph decides it, and the photographs do not speak against it**. Its reason is that a word whose turn comes while a younger word loads is lost, never shown later, so a word never appears after a word that landed after it. It bites only where landings are not exactly one word apart while BPLCON1 changes, that is Copper- or CPU-written BPL1DAT; at the DMA cadence landings fall one word apart and the rule and its variants coincide. **The variants are pinned apart by tests:** "a load drops older entries of both parities" by T-OVERFLOW (M14), "a load drops only the next-older entry" by T-DROP-TWO (M14b), "an older entry survives" by T-LOST (M13).) **The oldest-first loop does not stop at the first match** (two entries can load for the two parities, or the same parity, in one period; the younger, last in the loop, wins). **An entry with no parity pending is removed, wherever it stands in the queue** (with the rule above a dead entry is never behind a pending older one, so removing from the head and removing anywhere coincide). **An entry is dropped at the end of the period in which its age is 68** (so an entry that loads at exactly age 68 is shown: T-STALE-EDGE; a cut at 67 is M12b).
- *Why 68, derived (N2, C6).* The latest period at which a word can load if it misses its load point once is T_max + W = (6 + 2*15) + 32 = 68 (a lores delay of 15 and one whole word of waiting). **This holds in lores.** In hires (W = 16, T at most 20) an entry can have up to four chances before 68 (20, 36, 52, 68), so "has missed twice" is a lores statement; the cut is a bound on the age, not a count of misses. An entry that has not loaded by then is **dropped, and that is an invention** (no source), bounding the age to a byte and the state to the queue. A load at exactly age 68 is reachable (lores, d = 15: a write of 1 so that the compare at 36 misses, and 15 again before 68) and is shown (T-STALE-EDGE: `d = 15; W ffff @40; C = 1 @43; C = f @50` draws `[232,264)`; a cut at 67 draws nothing, and today's tap draws `[176,232)`). It replaces draft 1's 128, which had no derivation. T-STALE draws nothing; with 128 the word would show at period 236 (`cases_rev.txt`, M12).
- *Words in flight: three, and why (N3).* **Under D6-A1 (a) a hires delay is at most 7 (load at most 20 periods after the landing), a lores delay at most 15 (36).** A word that misses its load point once waits one more word (W = 32 lores, 16 hires), so an entry lives at most 68 periods (lores) while a single writer lands every 32 periods or more (lores DMA: every 8 colour clocks; every 16 periods in hires, where an entry lives at most 36): **three entries are needed by a lores delay of 13-15 (load at 32-36, after the next landing) with a missed word's extra word, and by a Copper burst every four colour clocks**; a single writer never needs more (Class 2). The fourth landing discards the oldest (invention, Class 2). *(Draft 1's reason, "a hires word at delay 15 loads 36 periods after landing", held only without the hires mask, i.e. under D6-A1 (b).)*
- *What is not touched:* pixels already in the serializer; the fetch, the Copper, the window, sprites, colour selection, BPU masking (steps 4-8 unchanged).

**D3-A1 - The decrease gap is reproduced (his Q3 (a)).** All five timing photographs show it (`docs/gate1_photographs.md` section 3): at N = 6..15 (timing1) and at N = 15 (timing2, timing3) the real A500 draws a black gap of 16 - N pixels where the word was missed, and none where the load had happened. The model draws it. **The overscan series (`docs/gate1_photographs_extended.md` 4.1-4.2) agree in kind:** the late-line steps show a gap or an overwrite that moves by one lores pixel per step.

**D4-A1 - Odd and even playfields load independently.** Each parity has its own compare, its own serializer count and its own pending flag; a word may be loaded for one parity and still pending for the other. (Supported by node008B: "You set the delay separately for each playfield". **Not exercised by any photograph, the thirty further ones included.**)

**D5-A1 - One offset for both resolutions; the bound, restated (N1); what the photographs say, as scores (C12); the difference declared.** The offset 6 is the same in lores and hires (C-DN10's equality, unchanged). **Six is the largest offset compatible with C-DN10**: the pixel appears in the load's period and the first pixel at scroll 0 appears 6 periods after the landing, so an offset above 6 would put a pixel before its load (the instrument has no offset above 6). **It is chosen because it removes the delay line after the load (one mechanism, Manifest 7.2) and gives the best decrease threshold reachable** (timing1: N = 7, against the photograph's partial 6 and full 7).

**What the photographs say about it, as the scores say it** (draft 1 said "about 4-8", which was not a bound; draft 2 said that hilo "fits better with each step of offset up to 6" and that the photographs "would take a little more than 6": **both are withdrawn, because the scores do not say them**).
- **timing1 and timing2** score offsets 4 and 6 alike.
- **hilo (OCS), top group, offsets 0, 2, 3, 4, 5, 6** (`docs/gate1_evidence/hilo_features.txt`, `hilo_extra.txt`; hires pixels): end errors **14.5, 10.5, 12.5, 6.5, 8.5, 3.5**; gap-width errors **8.2, 7.2, 7.2, 1.2, 1.2, 0.8**. **The scores are not monotone** (offset 3 is worse than 2 in the ends, 5 worse than 4). The gap widths, which need no calibration, are best at 4-6 and far worse at 0-3. The end errors move with the single anchor they are scored against (a uniform shift, good to 2-5 hires pixels, `docs/gate1_photographs_extended.md` section 2), so **they do not discriminate between offsets**; the gap widths do.
- **The "+2 periods" knob** (a load two periods later than the model's, the scratch instrument's `DL_EXTRA=2`; C-DN10 does not allow it) **is rejected by the OCS photograph**: hilo's gaps read **11 and 7** against the photograph's **9.4 and 5.8** (gap error **2.8** against 0.8 at offset 6); with four periods more, 12 and 8 (4.8) (`hilo_extra.txt`; the blind review's own run gave the same).
- **The overscan increase series (ECS)** are matched exactly by "+2 periods" in count and one band short by 6 (13 / 9 / 5 / 1 against 12 / 8 / 4 / 0), and that assumes the real Copper write falls where the machine's does.

**So the photographs do not agree on a global load offset above 6.** The one OCS photograph that discriminates places the load at 4-6, and only the ECS overscan series ask for two periods more. **The overscan residual is therefore not an excess of the offset over 6, and it is not registered as a question about C-DN10's latency.** It is read as **a relative timing, about two periods (half a colour clock), between a BPLCON1 write and the load compare**: placing the load decision two periods later against the write (the knob) is, for which word takes which delay, the same as the BPLCON1 write acting two periods earlier with the load unmoved; the second form leaves hilo (which writes no BPLCON1) exactly at the model's fit and reproduces the overscan counts 13 / 9 / 5 / 1 (the blind review derived this from the knob's measured sequences; it was **not built separately**). It is also the scale of the half-colour-clock alternation between lines that timing1's partial N = 6 shows (`docs/gate1_photographs.md` section 5, item 1). **This is a reading consistent with three measurements, not a finding of mechanism, and it is registered as such: under C-DN11, with C-DN1's BPLCON1 clause (A1.3), not under C-DN10.** The model keeps 6; the residual is declared. The photographs **do not agree with the model in hires for the left-gap start** (`docs/gate1_photographs.md` section 5, item 3): the model's hires left gaps start one hires word (8 lores pixels) earlier than in the photographs. **Declared residual; not fitted away** (no single offset fits both modes; a per-mode offset would be unsourced).

**D6-A1 - Hires uses bits 2-0 of each delay (C-DN12), if he agrees (D2 of `domande_ratifica.md`).** The photographs show that in hires bit 3 of PF1H/PF2H has no effect: the timing photographs' gap series restarts at N = 9, **and all eight `simple` photographs show the left edge of the hires block going back at the ninth step where today's code draws a continuous slant** (`docs/gate1_photographs_extended.md` 4.3; simple0 measured: the model within 1.5 hires pixels on 16 of 16 groups, today's code on 8 of 16). WinUAE's own mask agrees. **No title changes either way (measured).** *A reading of node0088 (N10), a reading and not a source:* "You can have up to 15 pixels of delay. In high resolution mode, scrolling is in increments of 2 pixels." reads at least as naturally as **0 to 14 hires pixels in steps of 2 (three bits)** as 0 to 30 (four): the unit of "pixels" in the first sentence is not stated. Alternative (b): keep today's four bits (a hires delay up to 30 hires pixels), a delay above 7 then loads after the next word has landed (covered by the three-word queue); the photographs' hires rows N = 9..15 and the `simple` restarts are then not matched.

**D7-A1 - State, layout and quiescence (what Gate 3 must satisfy, not how).**
- **State:** the pending words (three, six words each) with an age and a pending flag per parity, an entry count, and a bits-left count per parity (`left[2]` in the member; **what becomes of today's one `den_sr_left` is not decided here: see the item below**); **no delay line**.
- **Layout decision, with the compiler's figures (the blind review's B4; `docs/gate1_evidence/layout_figures.txt`). (a), adopted:** **in the machine, `den_hist[6]` (48 bytes at offset 152, 8-aligned, in both layouts) is replaced in place by the new state, declared as a 48-byte member (`am_den_dl_t`: `uint16_t w[3][6]; uint8_t age[3], pend[3], n, left[2], pad[3]`; the name and the exact members are Gate 3's within the 48 bytes).** The compiler: **OFF `sizeof(am_denise_t)` 15,744 and `sizeof(am_machine_t)` 1,486,032, ON 1,892,992 and 5,060,736 - all four unchanged**, the offsets of every later field unchanged, the last own field ending at 15,740 (OFF; 4 bytes of slack, as today) and 8,076 (ON; 116 bytes before cell D at 8,192). **No HAL file moves** (`src/hal/rpi4/main.c`'s two `_Static_assert`s, `mmu.h`, `tests/machine/test_disk_drive.c`, `tests/check_cores_default.sh` CD4 and the image recipe's declared-file list stay as they are). **The ON placement is the private image before cell D** (core 1's region: the pending words are written by `den_load_words` and the Denise step, on core 1 in the cores layout, and by core 0 only at init and behind a drain, ADR-0080 D3.1), **never in cell R, cell A or the ring** (D3.3 (2)). **In the Reference, `den_hist` is kept, unwritten, and the new fields are declared after it** (the header's own rule: the prefix up to `offsetof(am_chipset_t, den_hist)` = 632 is pinned by `tests/machine/test_denise_collisions.c:1297`; `tests/machine/test_timing_master_clock.c` pins its prefix only up to `offsetof(am_chipset_t, clxdat)` (`:920-921`) and is not cited for this); the Reference's `sizeof(am_chipset_t)` is 9,320 today and grows by about 48 bytes at the end, pinned by no assertion. **(a) is what was computed and verified.** **(b), refused:** keeping `den_hist` beside the new state in the machine grows OFF `sizeof(am_denise_t)` to 15,792 and `sizeof(am_machine_t)` to 1,486,080 (ON: unchanged, 68 bytes of slack before cell D), which moves `main.c:242`, the figures in `mmu.h:23-25`, `tests/machine/test_disk_drive.c:1416` and `:1434`, CD4 and the recipe's list: **HAL files, not slipped in** (it would go to Francesco as a question). **The tests that read `den_hist` in the machine** (`test_denise_trace.c:181`, `test_denise_quiescence.c:378`, `test_denise_playfield.c:2053`, R0445's and R0484's hoists/serializer tests, R0541's `test_cores_teardown.c:99`) **are re-derived with the state**, as the spec's list says. **R0541's field-count check lives in `tests/check_denise_process_structure.sh`** ((5)(9) at lines 155-204 for the OFF layout and its ON block at about 330-395: "every am_denise_t field has a reset line in am_denise_reset", the base's 53 fields by name): `den_hist` leaves the list, the new member joins it with its reset line (the count stays 53 if the state is one member **and `den_sr_left` stays a field**: option 1 or 3 of the `den_sr_left` item below; option 2 makes it 52), and the parser must read the new declaration (R0532's rule: a member silently dropped from the list is a failure).
- **`den_sr_left` (the second review's N18): a design choice NOT YET MADE; an item for Gate 3, with its options, and not decided silently here.** Today `am_denise_t` carries one `den_sr_left` (`uint8_t`, `include/aminds/am_denise.h:122` and `:179`), set to 16 by `den_load_words`, spent by `den_shift_cck`, read by the quiescence predicate (`src/machine/am_denise.c:1681`) and cleared by `am_denise_reset`; the Reference has its twin. The model needs a bits-left count **per parity**, which the 48-byte member carries as `left[2]`; the scratch instrument keeps `den_sr_left` written as the larger of the two (`dl.inc`: `max(left[0], left[1])`). The field count "stays 53" counts `den_sr_left` as a field that is still there. The options, each with what it touches:
  1. **`den_sr_left` stays and is written as `max(left[0], left[1])`** (a derived copy; the predicate reads it unchanged, "both counts 0" being "the larger is 0"). The writer-set checks (`tests/check_denise_structure.sh:814-822`, and (16) in `tests/check_denise_process_structure.sh`) keep their names; the cost is a byte to keep in step with `left[]`.
  2. **`den_sr_left` is retired in place**, the predicate reading `left[]`: the field count becomes 52 and both structure scripts lose the name; if the byte is removed rather than made padding, later offsets move and the four `sizeof` figures must be re-computed, and **any figure that moves is a question to Francesco (HAL files), exactly as for layout (b)**.
  3. **`den_sr_left` stays as dead state** (unwritten, as the Reference's `den_hist` is): it needs a register row like `R-DNHIST-REF`, owner and trigger, and its writer set shrinks to the reset.
  The same question stands for the Reference's twin. **Gate 3 chooses, records the choice and its reason in its own document, and re-derives (16) and `check_denise_structure.sh` accordingly; no option is the default.**
- **`den_hist` after this release.** In the machine it is gone. **In the Reference it is dead state (unwritten, an unread member of the pinned prefix): register row `R-DNHIST-REF`** (A1.6; the R-0023-PREV precedent).
- **Quiescence.** `den_pf_quiet` is 1 exactly when no word is pending, both bits-left counts are 0 and `den_out` is 0 (the old `den_hist == 0` term goes with the history). Everything else, including whether the hoisted per-colour-clock form of R0445 survives, is Gate 3's, under D8-A1's obligations. **An entry may stand across hpos 0 and across a replay boundary** (it is state in `am_denise_t`, not in the record; the dash's own geometry: the write for the next line lands while the current line is displayed): T-ACROSS-HPOS0 (`cases_rev.txt`) and a Gate 3 state test.

### A1.3 - D10, the conventions register

- **C-DN1, rewritten for BPLCON1.** *A Denise register write takes effect from the first hires period emitted after it lands: the write's own colour clock for a Copper MOVE or a DMA landing, the next for a CPU access (unchanged). **For BPLCON1 that moves the load comparison from that period on; the picture changes at the next load of the affected parity, not at the write (D1-A1, D2-A1).*** Trigger: unchanged for the other registers; for BPLCON1 see C-DN11. **Open in this clause (the second review's B5): at which period a BPLCON1 write acts against the load compare.** The overscan increase series read it as about two periods (half a colour clock) earlier than the machine's (D5-A1); that reading is registered here and in C-DN11, not under C-DN10. The old clause is kept, struck through and annotated "A1, R0551".
- **C-DN7, annotated.** *A BPL1DAT landing while a word is shifting **queues a pending load; the serializer is replaced when the new word loads, 6 + 2*d periods after the landing** (it was: at once, the tap then delaying the output by the same amount). **The displayed picture is the same for a constant delay, under D1-A1's conditions** (BPLCON1 constant, HIRES constant, landings four colour clocks or more apart, a hires delay of at most 7): the old truncation (at the landing, seen through the tap) and the new one (at the load) fall on the same output period (T-MIDWORD, whose two landings fall 3 colour clocks apart, shows that landings four colour clocks apart are sufficient for the identity, not necessary); only the serializer's own state differs, and the assertions that read it are re-derived (A1.6).* Trigger: hardware trace of a CPU-written BPL1DAT mid-word.
- **C-DN10, rewritten.** *F-DN7's latency rendered as the load's offset from the landing, **6 periods plus 2*d, the pixel appearing in the load's period** (it was: a fixed 6-period tap after the load).* The labelled inference is unchanged; so is its trigger. **A note, not a change:** the OCS photograph `hilo` places the load at 4-6 and rejects "+2 periods" (D5-A1); the 6 stands, and the overscan residual is **not** a question about it: it is registered under C-DN11 and C-DN1's BPLCON1 clause.
- **C-DN11 (new).** *The scroll is a delayed load: 6 + 2*d periods after its landing, d as the register stands in that period; a delay change moves the loads still pending and never a pixel already shown; a missed load waits a whole word more; **when an entry loads for a parity every older entry still pending for that parity is dropped (the oldest-first loop does not stop at the first match); an entry is dropped at the end of the period in which its age is 68; at most three words wait, the fourth landing discarding the oldest; the offset 6 is the same in both resolutions (D1-A1 to D5-A1). The picture equals today's only for constant BPLCON1, constant HIRES, landings four colour clocks or more apart (and a hires delay of at most 7); a mid-line HIRES change shows 6 + 2*d periods earlier. Inventions, declared: the overflow rule, the stale cut at 68, the queue depth, and the rule that a load drops every older entry still pending for its parity; no source or photograph decides them.*** **Owner:** R0551 / this amendment. **Trigger:** a hardware capture of a mid-line BPLCON1 increase and decrease **on an OCS machine** (the photographs of the five timing tests and of the overscan, simple and bpl0dat families are ECS; only `hilo` and `copbpl` are OCS), or a primary statement on how Denise loads; **also** a measurement of the half-colour-clock alternation between lines (`gate1_photographs.md` section 5, item 1), of the hires start (item 3), of **when a BPLCON1 write acts against the load compare (the overscan series read about two periods, half a colour clock, earlier than the machine's, on ECS photographs; a reading consistent with three measurements, not a mechanism; D5-A1)**, and of two writers landing less than four colour clocks apart, which is also where the drop-older rule bites.
- **C-DN12 (new, conditional on D2).** *In hires only bits 2-0 of each delay act.* Trigger: **a hardware trace on an OCS machine** of hires scroll with bit 3 set (the evidence is ECS), or a primary statement; **the node0088 sentence's reading above is not a source.**
- **C-DN9, unchanged.**

### A1.4 - Alternatives considered (7.5)

- **Keep the tap (refuse A1).** Holds D3 as ratified; the dash stays; no photograph is matched on any of the five timing tests (feature scores 0.0, `gate1_evidence/feature_scores.txt`), the overscan increase series (an anomaly at a fixed place on 15 lines against the photographs' 13 / 9 / 5 / 1), the `simple` hires blocks (8 of 8) or `hilo`'s mid-line switch (up to four hires pixels in the top group, up to 9.8 in the bottom group). Declined by his decision of 2026-11-01.
- **The Gate 0 prototype** (the tap changes at the next load; zeros on an increase; no decrease gap; no state change). Removes the dash and moves exactly the same fields of the three titles (the final model's frame hashes equal its on all 12,000 *Capricorn One* fields). Not chosen: it **does not reproduce the decrease gap** that all five timing photographs show (his Q3 (a)), takes a write only at the next load, and its pending-change queue is a second mechanism beside the tap. Kept as the cheaper fallback if he declines D1.
- **The load at the landing (offset 0).** Keeps the serializer's state identical to today's for delay 0 (**fewer re-derived goldens**) **and keeps today's picture of a mid-line resolution switch**; the photographs' thresholds are then four lores pixels late: timing1's decrease gap starts at N = 10 (photographs: 6-7), timing2's first group is 2 blocks (photographs: 3); **the overscan increase series show 9 / 5 / 1 / 0 anomalies against the photographs' 13 / 9 / 5 / 1 (four bands short); hilo's gaps read 7 and 3 hires pixels against the photograph's 9.4 and 5.8.** Share of the model's gap features that the photographs also show, timing1 to timing5: 1.00, 0.50, 0.71, 0.35, 0.78 against 1.00, 0.57, 0.80, 0.50, 0.84 for offset 6 (`feature_scores.txt`). **Offered as D1 (b). Its state and layout are not computed**: under (b) the word loads at the landing and **a 6-period delay line after the load stays** (the instrument's `hist >> (6 - phi)`), so the state is the queue plus a delay line; the 48-byte member, its 3 padding bytes and the OFF struct's 4 bytes of slack were verified for (a) only, and Gate 1 would re-draft the layout if he chose (b).
- **Offsets 2 and 4.** Intermediate; 4 matches timing2's grouping and puts timing1's threshold at N = 8; hires start 200 as offset 6; at offset 4 the overscan counts are 11 / 7 / 3 / 0 (photographs 13 / 9 / 5 / 1).
- **A one-word holding register per parity, no queue** (the single-latch shape; named plainly: **not** WinUAE's. Gate 0 read WinUAE as a free-running modular comparator, `docs/gate0_research.md` section 3, which is a different alternative and was not measured). Fails today's constant delays 13-15 in lores (the load point is the next word's landing: measured on the scratch instrument, the left gap vanishes at N = 13-15) and hires at 8+ (without the mask): **three words in flight are what the delay range needs.**
- **A level comparison** (load as soon as the target has passed). Never a decrease gap; contradicted by the photographs (M2 is killed by T-DEC-MISS).
- **Per-mode offsets** (lores 6, hires 3). Fits hires left-gap start; draws a hires decrease gap at every N (photographs: N = 6, 7 only). Unsourced; not chosen.
- **A global load offset above 6 ("+2 periods", the overscan increase series' fit).** Needs a delay after the pixel's load or a change of C-DN10's 6 (every Denise picture would move against its colour changes by two periods, half a colour clock). **Rejected by the OCS photograph `hilo` (gaps 11 and 7 against 9.4 and 5.8, D5-A1); the overscan residual is registered as the timing of a BPLCON1 write against the load compare (C-DN11, C-DN1), not as this alternative.**

### A1.5 - Evidence classes

- **Primary.** AHRM node0088, node008B (quoted in `docs/gate0_research.md` section 2): silent on the mechanism and on a mid-line change. Nodes 01DE, 0225, 0265 and 0281 (read at Gate 1, as Gate 0 required): a glossary entry ("In playfield horizontal scrolling, specifies how many pixels the picture will shift for each display field."), a one-line glossary entry ("To move a playfield smoothly in a vertical or horizontal direction.") and two index pages; none bears on the mechanism.
- **Secondary, original hardware, hypothesis-grade (his Q2 (a), extended by his "a").** **Thirty-five photographs of a real A500** (vAmigaTS `bdbc379862f5a1de6f5e9c8c298597c0079a4942`; AGPL-3.0, read in place, never copied): the five timing photographs (`gate1_photographs.md`: increase gap N; decrease gap 16 - N when the load was missed and none otherwise; hires bit 3 inert) and thirty further ones (`gate1_photographs_extended.md`: the overscan increase series' moving gap and its fading count (15 / 9 / 5 / 1 / 0-1 / 0), the decrease series' staircase, `simple0-14`'s hires restart at the ninth step (8 of 8), `hilo`'s mid-line switch (OCS), and nine photographs that do not discriminate: `bpl0dat1-4`, `copbpl1-3`, `1h`, `2h`). **Twenty-nine are ECS and six (`hilo` and the five `copbpl`) OCS.** A third party's photographs of a monitor. **The OCS photographs of the tests that discriminate: one (`hilo`); its top group is closer to the model than to today's picture, and its bottom group has a gap (10.8 hires pixels) that no offset draws.**
- **Hypothesis-grade, emulators (never code donors).** WinUAE 975a167c `custom.cpp` (as pinned by R-CAPRI-LINE's findings and read at Gate 1 in that research's working copy) (`do_delays_3_ecs`: the pending word is copied into the shifter when the position equals the delay; `compute_toscr_delay`: `delaymask = fetchmode_mask >> toscr_res`); vAmiga 7ae95310 (`Agnus::setBPLCON1` recomputes the scroll comparison values; `Denise::drawLoresOdd` loads the shift registers only if armed by a BPL1DAT write). Both load a pending word; neither re-shows a pixel. **Provenance (N8):** the files are a working copy without `.git` (`research-capri-line/xcheck/`): sha256 `custom.cpp` `9385a46bb06ce5112311a981a236811f480c150bdc2e0dfef311ed9ab9abff47`, `AgnusRegs.cpp` `ecb385da5946ab64462de1ce5fee7daafd86fc36b8cfcd39d74edaeef9ad84d3`, `Denise.cpp` `d03cabf81d79d097b23dfb8fe776aed8da463cc2295bfbf69d4cd13ff41596f5`; the commits are the research record's short hashes (the full hashes and the fetch URLs were not recorded; the upstream repositories are tonioni's WinUAE and Dirk Hoffmann's vAmiga).
- **Commodore's Denise datasheet** (P/N 252126-01, 1988), read at Gate 1 from the PDF's own text (`docs/sources/verify_quotes_gate1.sh`): "The parallel to serial conversion is triggered whenever bit plane #1 is written, indicating the transmission of all bit planes for the next 16 pixels." and "Scroll LSB is 1 pixel @ low res, 2 at HRES, 4 @ SHRES". **It is not admitted as a source** (its first page: "Information contained herein is the unpublished, confidential and trade secret property of Commodore Business Machines, Inc."; **provenance (N8): the file `denise_specs.pdf`, 41,372 bytes, sha256 `ff30d6d389737a9774ac521e2e985f47ac49dc6fe153339d585b36bc15c9f978`, fetched at Gate 0 from amigawiki.org (the exact URL was not recorded); not committed; quoted at no length**; not in Manifest 4.3.1's list; **D3 of the ratification sheet**). It agrees with C-DN9 on the unit and **says nothing about a change in mid-line, about the load or about hires bit 3.** The Gate 0 report that its text layer was empty is corrected here: the pages carry text in their content streams; the report's OCR search was unnecessary.
- **Not found:** a recording of *Capricorn One* on real hardware; the ROM Kernel Reference Manuals are not in the sources directory (UNSOURCED, unchanged from Gate 0).

### A1.6 - Amends (N4), Gate 3 bounds, the cost, and Gate 4 obligations

**Amends**, each annotated "Amendment A1 (R0551)" in place, never rewritten:

| place | what it said | how A1 supersedes it |
|---|---|---|
| ADR-0037 D3 step 1, the last sentences | a load "sets `den_sr_left` := 16 and refills all six, and the first Case A after a load takes bit 15" | the load is at the compare point, per parity |
| D3 step 2 (history) | "`den_hist[i]` := (`den_hist[i]` << 1) \| out_i" | retired (D7-A1) |
| D3 step 3 (delay tap) | "b_i := bit (6 + 2·d_i) of `den_hist[i]`" | the load offset 6 + 2*d (D1-A1); b_i is the serializer output |
| D3, "serialized from period 4w and reaches the tap at 4w + 6" | the latency as a tap | the first pixel at 4w + 6 + 2*d, as before |
| D3, "Why a history tap and not a load queue" | the choice and its reason | annotated: the pending word with an age is what A1 adopts; the three-in-flight count is the same |
| D3's ADR-0053 and ADR-0042 annotations | steps 1-3 hoisted; the quiescence predicate | the hoist is Gate 3's to keep or replace; the predicate gains "no word pending" |
| D8 obligation 6 | "mid-line BPLCON1 change by Copper MOVE takes effect from its colour clock (C-DN1)" | moves the load comparison from there (A1.3) |
| D10 C-DN1, C-DN7, C-DN10 | the old rows | rewritten/annotated (A1.3); C-DN11, C-DN12 added |
| Alternatives, "A load queue for the scroll delay" | rejected | annotated: adopted in the form of whole-word entries with an age |
| ADR-0053 D1/D3 | `den_shift_cck` and the preserved reference | Gate 3 re-derives the preserved reference where it lives |
| ADR-0042 D1-D3, ADR-0054 D2 | the quiescence predicate; the quiet run | the predicate's third term (D7-A1); the quiet run is only taken with both flags and no landing inside: unchanged |
| **ADR-0080 D3.1, D3.3** | the cores layout: the private image, cells D, R, A, the ring | **the layout decision (a): `den_hist[6]` replaced in place by the 48-byte pending-load state in the private image, before cell D; no cell, no size and no offset moves** |
| ADR-0066 | Denise state and its record | the record is unchanged (inputs: landings and BPLCON1 writes, in the same order); the state gains the pending words |
| `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, R-CAPRI-LINE | open | closed on shipment; C-DN11 and C-DN12 added to the live register with owner and trigger |

**New register row, with owner and trigger (N4; the R-0023-PREV precedent, ADR-0023 A1.D4): `R-DNHIST-REF`** - *the Reference's `den_hist[6]` (`reference/include/aminds/am_chipset.h`) is kept, unwritten and unread by any decision, as a member of the pinned prefix up to `offsetof(am_chipset_t, den_hist)` (A1.2 D7-A1).* **Owner:** the next release that changes the Reference's chipset layout or re-pins that prefix (`tests/machine/test_denise_collisions.c:1297`, the one assertion that pins it). **Trigger:** that release's Gate 0 sweeps this row and removes the field with the pin change, or Francesco asks.

**Register text for the live rows** (as A3's was given): *"C-DN11 (new, ADR-0037 A1, R0551, 2026-11-xx): the scroll is a delayed load - a word loads 6 + 2*d periods after its landing, d as the register stands in that period; a delay change moves pending loads, never a pixel shown; a missed load waits a whole word; when an entry loads for a parity every older entry pending for that parity is dropped; an entry is dropped at the end of the period in which its age is 68 (an entry that loads at exactly 68 is shown); at most three wait. The picture equals today's only for constant BPLCON1, constant HIRES, landings four colour clocks or more apart. Inventions: the overflow rule, the stale cut, the depth, the drop-older rule. Trigger: a hardware capture of a mid-line BPLCON1 increase and decrease on an OCS machine; measurements of the half-colour-clock line alternation, of the hires start, of when a BPLCON1 write acts against the load compare (about two periods, half a colour clock, on the ECS overscan series: a reading, not a mechanism), of two writers within four colour clocks. C-DN12 (if adopted): in hires only bits 2-0 of each delay act. Trigger: a hardware trace on an OCS machine of hires scroll with bit 3 set. R-DNHIST-REF: the Reference's den_hist kept unwritten."*

**Gate 3 bounds:**
- `src/machine/am_denise.c` (and `include/aminds/am_denise.h`): `den_load_words`, `den_shift_cck`, the quiescence predicate, `am_denise_reset`; **and by one patch**, `reference/corrections/R0551_scroll_delayed_load.patch`, `reference/src/machine/am_chipset.c` and `reference/include/aminds/am_chipset.h` (same functions by the Reference's names).
- **Nothing else in `src/`, `include/`, `tools/`, `third_party/` or any HAL file.** **Layout (a) needs no HAL file** (D7-A1: the four `sizeof` figures do not move). If Gate 3 finds that (a) cannot hold, that is **a question to Francesco, not a change of bounds** (layout (b) edits `src/hal/rpi4/main.c`, `mmu.h`, `tests/machine/test_disk_drive.c`, `tests/check_cores_default.sh` and the image recipe's list).
- **Gate 3 carries, from the second review:** **T-STALE-EDGE and M12b** (a word that loads at exactly age 68 shows; a cut at 67 is killed), **T-DROP-TWO and M14b** (three entries, the youngest drops both older ones; "drops only the next-older" is killed), M14 (both parities), the `den_sr_left` choice (D7-A1), and the run sheet's R4/R5 stops (`specs/scroll_delayed_load.md` 8.5).
- **Tests first** (his Q4 (a)): the new cases and their mutants in `releases/R0551_Scroll_Delayed_Load/tests/host/` (`specs/scroll_delayed_load.md` section 2), written and failing before the code; the existing assertions that read the old state or the old reading re-derived where they live, each annotated "R0551 / ADR-0037 A1".
- `golden/`: regenerate and compare; only *Capricorn One*'s F lines (804) and END line move, measured (`specs/scroll_delayed_load.md` section 6).
- The pins re-cut, each previous value recorded (section 7).

**The cost, estimated (N5; an estimate, not a measurement).** *Core 1's replay on Capricorn One's heaviest phase costs 46,724 to 47,194 busy cycles per replay (about one line; `releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md` section 3.1), against core 0's `T_P` of 77,609 to 80,625 cycles (sitting (c), the same file): about 30,000 cycles of margin before core 1 becomes the critical path.* The serializer step is a minority of the replay (R0484's rewrite of it alone moved the whole host run by 5-6 %, `src/machine/am_denise.c:1092-1094`). Landings fall at clock granularity, so ages differ by multiples of 4 and **at most one load period per parity per colour clock** is possible: a per-clock form costs a few compares per queued entry and the 64-bit history work disappears; the earlier quiescence (no 36-period history to drain) works the other way. **Even a doubling of the step stays inside the margin.** Gate 3 keeps a path for a constant delay with nothing pending that costs what today's does.

**R-GNG-TRIPWIRE is not re-read on the host (N5).** It is **MET and CLOSED** (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`; `gate4_board_sittings.md`: "R-GNG-TRIPWIRE | CLOSED, MET"): a board reading in a K image, which a host run cannot repeat. What Gate 4 measures instead is **core 1's per-replay busy cycles on the host, before and after the change, on Capricorn One's heaviest phase** (R0537's line profile or equivalent), against the estimate above; the sitting keeps its `ratio >= 100` stop on R1-R3. **The closure audit records that the milestone's acceptance reading predates R0549 and R0551** (the Release Document already says so).

**Gate 4:** `verify` green on a clean clone; the Oracle at epsilon = 0 on the three titles; **the host measurement above** and R0544's speedup read on the host; the board sitting is Francesco's alone.

### A1.7 - The 2.3.1 reading

Manifest 2.3.1 lets the Frozen Reference change "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth". ADR-0023 A1.D5 stated how R0530 met it, A3.7 how R0549 did ("The Authorized Technical Ground Truth (§4.3.1) includes validated observations."; Francesco: "C5 sì"). **Here the basis is weaker than R0549's:** the primary text is silent; the observations are thirty-five photographs of an A500 (twenty-nine ECS), admitted as hypothesis-grade evidence (Q2 (a), extended) and not as validated observations; the rest is two emulators' models. The change rests on **his decision of 2026-11-01** and on the reading that the tap is **shown wrong by an original machine** (the five timing photographs, the overscan increase series, the `simple` hires blocks, the OCS `hilo`) where the corpus does not decide. **This is a second new reading of the Manifest, and is put to him as the ratification line** (`domande_ratifica.md`).

**v1.3's cycle-level checks (28.5, 31.4):** the rule is evaluated per period at a fixed point of the Denise step; it reads only Denise's own state and the registers as the record carries them; both trees change identically (**measured: the three titles, every field, machine and Reference, and the five timing frames of Gate 1**; the thirty further frames were run on the machine tree and on today's code, and the Reference's equality there is inferred, `gate1_photographs_extended.md` section 2; the specification's expected values come from one model and the scratch instrument matched it on 800 random cases, 400 of them with two writers); the Oracle holds at epsilon = 0 on the three titles by measurement (`gate1_photographs.md` section 7, repeated with the revised rule in `gate1_photographs_extended.md` section 7).

### Changes from revision 1

D1-A1 (the identity narrowed; the two classes declared with measured numbers and the hilo photograph); D2-A1 (one rule of removal and "lost", the stale cut derived at 68 instead of 128, the three-word reason restated, the overflow rule declared an invention); D3-A1 (the overscan series); D5-A1 (the offset's bound restated; the photographs' reading); D6-A1 (the eight `simple` photographs; the node0088 reading); D7-A1 (the layout decision (a) with the compiler's figures; the ON placement; the Reference; the structure check's place; `den_hist`'s row); C-DN11 and C-DN12 (the rule, the classes, the inventions, the OCS triggers); A1.4 (the single-latch alternative named plainly; the offset above 6); A1.5 (thirty photographs, the provenance pins); A1.6 (the ADR-0080 row, `R-DNHIST-REF`, the cost estimate, the tripwire wording, Gate 4's host measurement). **The model and its offset are unchanged.**

### Changes from revision 2 (the second review's C12-C20; words only, no model, test value or title changed)

D5-A1 (the scores stated, "more offset is better" withdrawn, "+2 periods" rejected by hilo, the overscan residual re-homed as the timing of a BPLCON1 write against the load compare); D1-A1 (hilo by both groups, and what it does and does not support); C-DN1, C-DN10, C-DN11 and the register text (the residual's home; the drop-older rule among the inventions; the stale cut worded as "at the end of the period in which its age is 68"); C-DN7 (narrowed); D2-A1 (the rule's grade; "missed twice" for lores only; T-STALE-EDGE; the variants' tests); D7-A1 (the wrong citation removed; (a) the only layout verified; `den_sr_left` as an explicit Gate 3 item with its options); A1.2 units; A1.4 (the offset alternative recast; D1 (b)'s delay line); A1.5; A1.6 (Gate 3 carries); A1.7 (the measured basis). **The model and its offset are unchanged.**

### Erratum E1 to Amendment A1.2 (D7-A1, the Reference's layout): "pinned by no assertion" is false for R0540's Reference board-image recipe (Gate 4 host, 2026-11-02; words only, not a re-ratification)

A1.2 (D7-A1) says the Reference's `sizeof(am_chipset_t)` "is 9,320 today and grows by about 48 bytes at the end, pinned by no assertion". **That last clause is false for one consumer.** R0540's Reference board-image recipe (`releases/R0540_Cores_Allocation/tests/target/build_reference_images.sh`, stage 5) compiles the HAL at `40be259d` (`reference_hal_commit.txt`) around the corrected Reference, and that HAL's `src/hal/rpi4/main.c:195` asserts `sizeof(am_machine_t) == 1333128u` (its `mmu.h:22` states the same figure). After R0551 the Reference's `am_machine_t` is 1,333,176, so the recipe stops at stage 5 with `static assertion failed: "am_machine_t changed size: update the figure in this comment and in mmu.h, both of which state it (R0398/F-3)"` (measured at Gate 3: `docs/gate3_evidence/r0540_reference_images_stage5.txt`; the grep of Gate 1 covered `tests/`, `reference/` and `releases/*/tests` and did not look inside the recipe's extracted HAL). **What the erratum changes: nothing decided.** D7-A1's layout (a), the Reference's growth by 48 bytes at the end, and every ratified behaviour stand. **What it records:** (1) the pin exists; (2) R0551's own sitting is not affected (F and H images are the machine; the board Oracle compares with host builds of the Reference, which carry no such assertion); `verify` is not affected (RB4/RB5 run stages 0-4); (3) the remedy edits a HAL file of the recipe's extract (a declared patch to that assertion, or a new HAL commit), which is Francesco's decision (Manifest 6.3), and is **not made here**; (4) the alternative of giving the Reference the machine's in-place layout (no growth) contradicts D7-A1's "den_hist kept, unwritten" and the pinned prefix, so it is not available without his word either. **Register row `R-REF-IMG-SIZE`** (proposed at Gate 3; Release Document, Register rows): owner, **the next release that needs a Reference board image** (for example a re-reading of R0544's speedup against the corrected Reference); the fix is a HAL edit, Francesco's call; trigger, that release's Gate 0.

## Amendment A2 (R0556) — BPU = 7 in lores: Agnus fetches four planes, Denise decodes six (CC-14 and C-DN3 re-decided)

*Text as ratified, appended WHOLE to both ADR-0026 and ADR-0037: it was ratified as one text, so it is not split. **This ADR's part is D-A2 items 2-5 (Denise decodes six planes; HAM, EHB and DPF; collision) and C-DN3** (A2's own allocation, G2 N4). The release's copy is `releases/R0556_Spooky_Missing_Pictures/docs/adr_0037_a2_0026_a2.md`. Section numbers A2.n below refer to this amendment. Applied here at R0556's Gate 3 (2026-11-08), headings one level down, with the in-place annotations marked "Amendment A2 (R0556)" that A2.4 item 3 lists. Line citations inside the text (`:NNNN`) are to the files and the code as they stood when the amendment was ratified. The register rows (A2.3) are rewritten at the freeze.*

**Status: RATIFIED by Francesco 2026-11-08, verbatim: *"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"*** (R1 a and R2 a: the rule texts and their §2.3.1 readings as written; R3 a: the dead D stores kept with a comment; R4 a: one patch and one tag; R5 a: Gate 3 on Opus; R6 a: the sitting as proposed). *(Before: DRAFT, Gate 1 revision 2, 2026-11-08.)* It discharges the blind Gate 2's attempt 1 (`docs/gate2_blind_review_1.md`, cited **G2 Bn/Cn/Nn**). **D-A2 item 1 goes to ADR-0026 (A2); items 2-5 go to ADR-0037 (A2)** [G2 N4]. The annotations go into ADR-0039 and ADR-0053.

- **Release:** R0556, a Reference-correcting release, as ADR-0036 A4 (`adr_0036_a4.md`).
- **Evidence:**
  - `docs/research/spooky_town/bpu7_sources.md` (the source record of 2026-11-07);
  - `docs/research/spooky_town/findings.md` F1, F5;
  - `docs/research/r0556_missing_pictures/gate0_findings.md` F3 (the prototype, machine side only [G2 C6]).
- **His words, verbatim:** *"1.si"*, *"2.non lo so"*.
  - **The question "1.si" answered is the session's paraphrase** [G2 C14]. As asked on 2026-11-08: "BPU = 7: accetti le prove indirette (foto ECS, i due emulatori, le demo stesse) come base sufficiente, o preferisci aspettare una prova su un OCS vero?".
  - The rule text below is the session's statement of what F3 tested, confirmed at ratification.

### A2.1 — Why, and what the evidence is

**The conventions:**
- **CC-14** (ADR-0026, R0410): "BPU=111 fetches nothing (clamp-to-6 weighed and rejected: inventing a seventh-plane rule the sources refuse) | trigger: hardware evidence", with the ratified mid-line edge "stops fetching at the next slot" (Status, `0026-bitplane-dma.md:7-9`).
- **C-DN3** (ADR-0037, R0427), BPU = 7 clause: "every plane masked to 0, mirroring CC-14's fetch-side "claims nothing" (D3 step 3, D4) | … a hardware result for BPU = 7".

**The program** (F1, F3, measured). In three stretches where it shows pictures, *Spooky Town* writes:
- `BPLCON0 = $7A00` (lores, BPU = 7, HOMOD, COLOR);
- `BPL5DAT = $7777` and `BPL6DAT = $CCCC`, by the CPU, once per stretch. The third stretch's write is [inferred] from the frames: the trace's last field was not flushed [G2 N3].

That is the HAM control sequence R, G, B, B every four lores pixels (ADR-0037 D4 step 2, ctrl = b6·2 + b5; G2 N6). Aminds draws the stretches black.

**The AHRM, quoted exactly** [G2 C11]:
- node0068 (Table 3-5): "111 Value not used";
- node0022: "BPU =Bitplane use code 000-110 (NONE through 6 inclusive)" and "0 = Extra Half Brite (EHB) if HAM=0 and BPU=6 and DBLPF=0";
- node0092: "extra-half brite ( EHB ) enabled if DBLPF =0 and BPUx =6";
- node008F: "The following bits in BPLCON0 must be set for hold-and-modify mode to be active: … Bits BPU2, BPU1, and BPU0 - bits 14, 13, and 12, are 101 or 110 (five or six bitplanes active)".

These are **conditions stated over the defined range 000-110**. node008F's is necessary, not sufficient. **D-A2 rests on the hypothesis that, in lores, Denise decodes 111 as 110**, under which the stated HAM and EHB conditions hold as for six planes. The one hardware photograph supports it: EHB, whose stated condition is BPU = 6, fires there with BPU = 7.

**The hypothesis-grade evidence** (`bpu7_sources.md` §3-§4; pinned):
- WinUAE `3ce96be0` and vAmiga `f51a6bf9`: one hypothesis, not two, by R0530's ratified framing, "their independence is not established" (`0023-interrupt-backbone.md:458`). In lores BPU = 7, four planes are fetched and six decoded, planes 5 and 6 from BPL5DAT and BPL6DAT, with HAM6 active under HOMOD.
- **A community photograph of a real A500** (vAmigaTS `invplanes1`; an ECS Agnus, Denise unstated): planes 5 and 6 shown from their static registers, EHB active, in lores; nothing in hires. The HAM case is not tested.
- Community write-ups of the shipped "HAM7" trick.

**What the evidence is, stated exactly** [G2 B1, by the same standard as ADR-0036 A4.1]:
- one original-hardware photograph, on an ECS Agnus, of the EHB case;
- one emulator hypothesis;
- the intent of a program of unknown provenance (a modified copy), whose YouTube references may or may not be hardware ("2.non lo so").

This is close to R0551's base (photographs of a real A500) for the EHB case, and weaker for the HAM case. **It is the base he accepted with "1.si", and reconfirmed knowing this statement: *"C-BL21:Confermo;  BPU = 7: Confermo"*** (2026-11-08).

### A2.2 — The decision (the rule text, to be confirmed by him)

**D-A2 — With BPLCON0's BPU = 111 and HIRES = 0 (lores):**
1. **(ADR-0026 A2) Agnus fetches as for BPU = 4.** Planes 1-4 are fetched in their slots. Planes 5 and 6 take no slot, their pointers do not advance, and no modulo is added to them.
2. **(ADR-0037 A2) Denise decodes six planes.** Planes 5 and 6 come from the current BPL5DAT and BPL6DAT latches, **as last written by any writer**: the CPU, the Copper, or the last DMA fetch before BPU became 7 [G2 C10 (b)]. They are loaded into the serializer at each BPL1DAT landing or write, as every plane is (`bpl_dat[6]`, `den_load_words`; node0023). No new data path.
3. **(ADR-0037 A2) HAM and EHB by their six-plane rules:** HAM when HOMOD = 1 and DBLPF = 0; EHB when HOMOD = 0 and DBLPF = 0.
4. **(ADR-0037 A2) With DBLPF = 1** [G2 C10 (a)], dual playfield's rules apply to six planes: playfield 1 from planes 1, 3, 5 and playfield 2 from 2, 4, 6, with planes 5 and 6 static. **A hypothesis**; nothing covers it.
5. **(ADR-0037 A2; ADR-0039 annotated) Collision** [G2 C10 (d)]: under D-A2 planes 5 and 6 are within the shown count, so C-CX6 treats them as present. **A hypothesis, with a test** (A2.4). Whether *Spooky Town* reads `CLXDAT` is not claimed here: revision 1's statement is withdrawn.

**With HIRES = 1, BPU = 111 is unchanged:** nothing is fetched and every plane is masked (the photograph shows nothing).

**Mid-line changes** [G2 C10 (c)] follow the per-slot (Agnus) and per-colour-clock (Denise) decode of the live `bplcon0`. The CC-14 edge is rewritten:
- 6 → 7 in lores stops planes 5 and 6 at the next slot;
- 7 → 6 starts them at the next slot;
- 7 lores → hires stops every plane at the next slot (hires 7 fetches nothing).

All three are pinned by tests and recorded as hypotheses (no source).

**Recorded as hypotheses:**
- OCS = ECS;
- the HAM case (inferred, not observed);
- the DPF case;
- collision;
- the frozen pointers and modulo of planes 5 and 6;
- the mid-line edges.

### A2.3 — Conventions

| row | text |
|---|---|
| CC-14 *(rewritten, ADR-0026 A2, R0556)* | BPU = 111: in lores Agnus fetches four planes (planes 5 and 6: no slot, no increment, no modulo); in hires nothing. Mid-line: 6 → 7 stops 5 and 6 at the next slot, 7 → 6 starts them, 7 lores → hires stops all. Base: his "1.si" (A2.1). **Trigger:** a capture on an OCS Agnus (8370/8371); BPU = 7 in hires seen fetching; planes 5 and 6's pointers or modulo seen to move [G2 C10 (e)] |
| C-DN3 *(BPU = 7 clause rewritten, ADR-0037 A2, R0556)* | BPU = 7: in lores six planes decoded, planes 5 and 6 from their latches (any writer); HAM, EHB and DPF by their six-plane rules; in hires every plane masked. The rest of C-DN3 (HOMOD with HIRES, DBLPF or BPU < 5; plane 6 dropped in the fall-through) is unchanged. **Trigger:** a capture of the HAM case (HOMOD = 1, BPU = 7); any result on an OCS Denise (8362); a DPF capture with BPU = 7 |
| C-CX6 *(annotated, ADR-0039)* | with D-A2, planes 5 and 6 are within the shown count in lores BPU = 7 (a hypothesis) |

The register rows (`CUSTOM_CHIPSET_MILESTONE_STATE.md:596`, `:656`, `:682`) and R-BPU7 (`PLATFORM_INPUT_MILESTONE_STATE.md:234`) are updated at the freeze, and R-BPU7 closes.

### A2.4 — What changes, and the texts amended [G2 C5, C6]

1. **The Reference:** in the one R0556 patch (ADR-0036 A4.4 item 1), tag `frozen-reference-r0556`. **Every site is in `reference/src/machine/am_chipset.c`** (the Reference has no `am_denise.c` [G2 C6]):
   - Agnus: `:4154` (comment), `:4216` (gate), `:4238` (fetch), `:4343` (modulo), `:10103` (`am_ep_bpl_class`);
   - Denise's decode: `:8736` (`den_cpath`), `:8749` (EHB), `:8914` (`shown`);
   - the self-test copies: `:7994` and `:8032` (colour), `:9098` (shift).

   The Reference side has never been built: Gate 3 builds it first.
2. **The machine:**
   - `src/machine/am_chipset.c` `:4069-4070` (comment), `:4131`, `:4153`, `:4241`, `:7603`;
   - `src/machine/am_denise.c` `:1058`, `:1071`, `:1236`, and the self-test copies `:293`, `:331`, `:1420`.
3. **Ratified texts annotated or amended in place:**
   - ADR-0026: Status `:7-9` (CC-14's mid-line clause), `:190-194` ("BPU=111 claims nothing at all"), item 5 `:293`, `:436`;
   - ADR-0037: D3 step 3 `:277-279` (BPU = 7 masks every b_i), D4 step 3 `:450` (EHB "BPU = 6"), the C-DN3 row `:914`;
   - ADR-0053: `:134`, `:188`, `:390` (C-DN3's mask and "¬HOMOD ∧ BPU = 6" restated);
   - ADR-0039: the C-CX6 row `:260`.
4. **Tests, amended where they live:**
   - `tests/machine/test_bitplane_dma.c`: the oracle helper `expected_plane` (`:360-361`); group 8 (`:1319-1332`), both CHECKs, the second asserting `bpl_dat[0]` stays 0;
   - `tests/machine/test_denise_playfield.c` (`:1951-1968`);
   - **new cases:**
     - CPU-written BPL5DAT and BPL6DAT under BPU = 7 lores, for HAM, EHB and DPF;
     - a collision case with planes 5 and 6;
     - the three mid-line edges;
     - hires BPU = 7.
5. **Mutants:**

| mutant | killed by |
|---|---|
| planes 5 and 6 fetched (clamp-to-6) | group 8 rewritten (pointers 5 and 6 frozen; DMA slots) |
| planes 5 and 6 masked | the HAM, EHB and DPF cases |
| hires BPU = 7 fetching | the hires case |
| EHB not enabled at BPU = 7 | the EHB case |
| HAM disabled at BPU = 7 | the HAM case |
| the mid-line 7 → 6 not restarting | the mid-line case |

### A2.5 — Acceptance (Gate 4) [G2 C7 (b), C8, C12, C13]

**Host:**
- README step 6: the three titles regenerated with the patched Reference and compared with `golden/`; then the Oracle, machine against the patched Reference.
- **A host Oracle run on *Spooky Town*** (frames and audio), machine against the patched Reference.
- **Counters per title:** BPLCON0 writes with BPU = 7 (expected 0 on the three titles).

**Board** (one visit, shared with ADR-0036 A4; R0549, R0551 and R0553's precedent):
- ***Spooky Town*, the shipped image — his eye and ear:**
  - the three BPU = 7 stretches (t ≈ 100-110, 155-165, 200-210), against his pictures 4, 5, 6 and 9, and **his ear inside them**;
  - the four LINE scenes (t ≈ 121-127, 136-150, 252-264, 283-296), against his pictures 1, 2, 7 and 8;
  - `ratio`, `throttled` and the core waits read inside the stretches [G2 C12].
- **The three acceptance titles:** F images (his eye), and the H board Oracle on *Capricorn One* and *Workbench 1.3*. The shipped image changes for every title.

**The audio inside the stretches changes** [G2 C13].
- The mechanism, corrected: a four-plane lores fetch uses only slots the 68000 never had (ADR-0026 `:182-183`, F-AG3). The fetch therefore moves the 68000 only indirectly, through the Copper's and the blitter's competition for those slots.
- F3 tagged the mechanism [inferred], and his ear judges it.

**Coupling with R0555** [G2 C12]. R0556 changes *Spooky Town*'s Denise work: six-plane HAM in the stretches; drawn and filled objects in the LINE scenes. R0555's *Spooky Town* readings (K and F) are re-taken on the integrated tree. Recorded in both Release Documents.

### A2.6 — Alternatives

- **Conventions kept:** black stretches.
- **Clamp-to-6 on the fetch:** refused by the photograph.
- **A new ADR:** not needed; two conventions are re-decided in place, as R0549 and R0551 did.

### A2.7 — The §2.3.1 reading, and the cycle-level checks (the ratification line) [G2 B2, C1]

**§2.3.1:** the Reference changes "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1)". The AHRM defines BPU only over 000-110 and calls 111 "Value not used", so the current rendering (nothing fetched, nothing shown) is not shown wrong by it.
- The reading is **R0551's** (A1.7: photographs of a real A500, hypothesis-grade, admitted by his decision) for the EHB case. It is **weaker** for the HAM, DPF and collision cases, which rest on the program's intent and the emulator hypothesis.
- It is put to him as the ratification line.

**Cycle-level checks (§28.5, §31.4):**
- The remap is read per slot (Agnus) and per colour clock (Denise) from the same clock's `bplcon0`.
- A lores four-plane fetch uses the slots of a BPU = 4 fetch, so the DMA pattern equals a BPU = 4 screen's.
- No new state, and the barrier hash's fields are unchanged (`am_machine.c:1318`).
- On *Spooky Town*, the stretches stop being quiet (`den_pf_quiet` held while nothing was fetched). That is a cost (Denise's work), not a determinism change [G2 C12].

## Amendment A3 (R0580) — Denise's display window is a flip-flop on Denise's own line counter: a window past the line's end stays open across the wrap

*Text as ratified (revision 5); the release's copy is `releases/R0580_Right_Edge/docs/gate1/adr_0037_a3.txt`. Applied here at R0580's Gate 3 (2026-12-05, Opus 5.5), headings one level down, with the in-place annotations marked "Amendment A3 (R0580)" at the Status, D1, D3 step 4, D3's Line boundary, the window-to-511 parenthesis and D10. The draft's title bracket was: [DRAFT, Gate 1, revision 1; revision 3 after Gate 2 round 1: B1, m-3, m-4; revision 4: B1 answered, his a; revision 5 after Gate 2 round 2: MA-1, MA-2, MA-3, m-2, m-8, m-9].*

**Status: RATIFIED by Francesco 2026-12-04, verbatim: "a: ratifico (Recommended)"** (the fourteen points of `releases/R0580_Right_Edge/specs/right_edge.txt` section 11, revision 5.1, and the texts of the amendments and annotations in `docs/gate1/`; record: `releases/R0580_Right_Edge/docs/gate2/risposte_ratifica.md`).

*(Before, the draft's status:)* Status: DRAFT FOR GATE 2 (blind, Opus) and for Francesco's ratification (Manifest 6.3). Written by Sonnet 5.5 at Gate 1, 2026-12-04. Not applied to docs/adr/0037-denise-playfield.md: at
Gate 3's first step, after ratification, headings one level down, with in-place annotations marked "Amendment A3 (R0580)" at D1, D3 step 4, D3's Line boundary paragraph, D10 (as
A1 and A2 did). Section numbers A3.n below refer to this amendment. A1 (BPLCON1's delayed load) and A2 (BPU = 7) stand.
Marks used on every statement: [SOURCED] AHRM, quoted at Gate 0 (docs/gate0/research.txt) | [ADOPTED] his decision of 2026-12-04, verbatim "a: adotto come ipotesi (Recommended)"
(R0579 D3, docs/gate0/risposte.md on branch r0579-gate0): the emulators' explanation as a recorded hypothesis, reopenable by a real-A500 test | [DECIDED] a design choice this release
proposes where sources and hypothesis leave a freedom | [UNSETTLED] no admitted source settles it.
Release: R0580, a Reference-correcting release (Manifest 28.5, 31.4; ADR-0023 A1; reference/README.md "The procedure"): the ninth correction, tag frozen-reference-r0580.
Specification: releases/R0580_Right_Edge/specs/right_edge.txt (RE-n.m cited below). Gate 0 record: docs/gate0/research.txt.
REVISION 4 (2026-12-04, Opus 5.5, the escalated Gate 2): D-A3.9, C-DN16, A3.5 (c3)/(c4) and A3.7 settled on his answer to B1, "a: come gli emulatori (Recommended)"
(docs/gate2/risposte_b1.md); option b's wording is in docs/gate2/domanda_b1.md. Record: docs/gate2/revision4_record.txt.
REVISION 5 (2026-12-04, Opus 5.5, the escalated Gate 2, answering docs/gate2/round2_review.txt): MA-1 (D-A3.9, A3.7: the point at the load is WinUAE's alone), MA-2 (D-A3.2, D-A3.9,
C-DN16: today's interval scoped to HSTART >= AM_DEN_PICTURE_END_P), MA-3 (D-A3.3, D-A3.4, A3.4, A3.6, A3.8 brought to the specification's revision-4/5 text), m-2 (C-DN16, A3.9: band 4d),
m-8 (D-A3.10, the NTSC note; A3.9), m-9 (A3.6). His answers are not reopened. Record: docs/gate2/revision5_record.txt.

### A3.0 What it decides, in one paragraph
  D3 step 4 compared every period's lores position p with an interval [HSTART, HSTOP) inside one line; ADR-0037's header text said "a window may legally extend to lores position 511,
  past a 454-position line ... the window simply stays open to the line's end". A3 replaces the interval by what the adopted hypothesis says the hardware does: the horizontal window is a
  FLIP-FLOP set when Denise's own counter equals HSTART and cleared when it equals HSTOP, the counter running 2..455 and restarting each line. A window whose HSTOP is 454/455 closes in
  the next Agnus row's first colour clock; a window whose HSTOP is 456..511 never closes by itself and stays open across the wrap. The picture line ends at blanking (a vertical state
  carried into the next row's first periods up to the picture-end position), not at the counter's wrap. The pixels the serializer already shifts into that region (hidden by the border
  today) become visible. Everything else in Denise is unchanged.

### A3.1 Why
  Observation, not a theory: State of the Art's DIWSTOP low bytes are $C7 (HSTOP 455) on 925,541 line ends and $D1 (465) on 2,837,970 of the golden run (Gate 0 6.2), i.e. 3,763,511 line
  ends with HSTOP > 453; Amiberry and WinUAE show the right strokes of its pictures, Aminds cuts them (his photographs of 2026-12-03; research-visible-area, findings.txt, right_edge.txt).
  The AHRM says the signal is not yet blanked there (node004C: horizontal blanking $0F..$35, "in PAL, they are all 227 long") and that HSTOP may be up to 511 (node0071), and does NOT say
  what Denise's window comparator does past the line's end (Gate 0 2.5). Two emulators (WinUAE drawing.cpp:7196-7202, 5253-5295, 2606-2623; vAmiga Denise.cpp:1430-1439, 1457-1462, and the
  counter 2..$1C7 in Denise.h:108-120) implement a comparator-driven flip-flop on a counter that restarts each line. By the project's rules they are ONE witness (Gate 0 5, B-iii: both rest
  on community measurements); he adopted it as a recorded hypothesis, knowing no A500 is at hand (R0507 2026-10-01, R0547 2026-10-31).

### A3.2 The decisions
  D-A3.1 (counter) [ADOPTED range and restart; DECIDED alignment]: Denise's counter c takes 2..455 per line and restarts each line; derived per period, never stored:
         c = (hpos == 0) ? 454 + (q >= 2) : 2 x hpos + (q >= 2). c = p (today's lores position) wherever both exist; 454 and 455 are the previous Denise line's last two positions and fall in
         hpos 0 of the next Agnus row. The alignment c = p is an inference cross-checked by vAmiga's own beam mapping and Amiberry's frame edges (Gate 0 4.1), not sourced [UNSETTLED U-A].
         A line strobe reaching Denise in the first refresh slot is SOURCED (node0042, node0060); no strobe is modelled as a bus cycle or slot (CC-24 not fired).
  D-A3.2 (flip-flop) [ADOPTED]: new Denise state den_hdiw, carried across lines. Per period, before the in-window decision: c == HSTART sets it, c == HSTOP clears it (HSTART <= 255 < 256 <= HSTOP:
         never both). in_window = vertical && den_hdiw (REVISION 3: && den_pgate, D-A3.9). Registers are read as they stand at the period (C-DN1 unchanged). A window with HSTART in [AM_DEN_PICTURE_END_P, 255] and HSTOP <= 453 behaves exactly as the
         interval did; one whose HSTART lies inside the left blanking (2..AM_DEN_PICTURE_END_P - 1) waits for its first BPL1DAT load (D-A3.9; specs RE-2.6 (d)). (REVISION 5, MA-2: was "A
         window inside 2..453 behaves exactly as the interval did".)
  D-A3.3 (vertical carry) [DECIDED, source for the type of boundary: node004C]: ADR-0037 D8's vertical rule stays (am_den_vertical_open, one spelling). A period of row v+1 whose lores position p is
         below AM_DEN_PICTURE_END_P takes line v's vertical state, latched at line v's last colour clock (den_vlast, copied to den_vprev at the row rotation); every other period its own
         line's. The value of AM_DEN_PICTURE_END_P is R0579's (B1, the frame of node004C's blanking sentence, adjudicated; his D1' a): 15 (period 30; R0579's BLANK_START_PERIOD 938), A5 RATIFIED 2026-12-04 (specs 1.5 (b); REVISION 5, MA-3: revision 2 said "conditional on A5's ratification;
         fallback 30"); 30 (period 60; Gate 0's V-b, node004C's $0F put into the model's counter: the frame mix-up B1 corrected) survives only as a decomposition build and as the answer if A5
         were re-opened; measured candidate 36 (period 72; vAmiga, dissent); measured effect on State of the Art WITHOUT the gate (Gate 1): 3 F lines of 12,800 between 15 and 30 (all in row 0,
         sprites), none between 30 and 36; with the gate the 15/30 difference is Gate 3's measurement (specs/right_edge.txt section 1, 1.5 (d), RE-11.5). The rule's value follows R0579's ratified A5 text by a checked coupling (RE-3.3, section 1.5).
  D-A3.4 (reset) [DECIDED, from Gate 0's reading of WinUAE drawing.cpp:3611]: den_hdiw, den_vlast, den_vprev and den_pgate (D-A3.9) reset to 0, by am_denise_reset on both
         RESET entry kinds and by the Reference's chipset reset (REVISION 5, MA-3: den_pgate added). THE RESET WINDOW (DIWSTRT = DIWSTOP = 0) IS CLOSED, where D3's reset
         paragraph said "During those twenty reset ticks the window is open". vAmiga sets its flop at every vertical sync with its own "// ???" (Denise.cpp:1616): dissent recorded, not
         adopted (U-V); it would matter only before a program's first HSTART match.
  D-A3.5 (not changed) : the serializer, den_hold, HAM, COLOR00 in and out of the window, the colour selection, rows as Agnus lines (908 units on PAL; ADR-0066 D3's row and ADR-0069's hash
         unchanged), the barrier hash (Denise's fields are outside it, am_machine.c:1529).
  D-A3.6 (the quiet run) : ADR-0054 A2 (a separate amendment).  D-A3.7 (sprites): ADR-0038 A1.  D-A3.8 (collisions): ADR-0039 annotation.
  D-A3.9 (the picture line's gate) [REVISION 3, Gate 2 round 1 B1; DECIDED as the witnesses' mechanism restricted to held lines; REVISION 4: HIS ANSWER a, docs/gate2/risposte_b1.md]: new Denise
         state den_pgate (one byte, reset 0), CLEARED at the first period of each row whose p equals AM_DEN_PICTURE_END_P (the picture line's start), SET by every BPL1DAT load
         (den_load_words, its existing callers) and by the HSTART equality of D-A3.2; in_window = vertical && den_hdiw && den_pgate. WHY: with the flip-flop alone, a line whose
         flip-flop is held across the wrap (HSTOP 456..511) is in window from the picture line's start, HSTART has no effect on it, and the left border opens for sprites, collisions and
         data. Both witnesses pair the flip-flop with a BPL1DAT gate [emu, hypothesis grade, Gate 0's pinned commits: WinUAE ab7baa3a drawing.cpp:7243 ("denise_hdiw && bpl1dat_trigger"),
         :3751-3760 (hstart_new clears the trigger and hides sprites at blanking start), :3811-3833 (the first BPL1DAT unhides them, :3811-3821, and sets bpl1dat_trigger, :3822-3833), :7302; vAmiga 6691bdd8 Denise.cpp:1448-1454 ("needs both a
         set flipflop and a BPL1DAT write to open"), :1543 (collisions skip border pixels), DeniseRegs.cpp:430-435 (spriteClipBegin and bplDatBegin set by the first write; REVISION 5.1, O-5: was ":430-434", bplDatBegin is set at :435), Denise.cpp:1688-1697
         (both reset per line)]. The gate adopted is theirs on held lines (the left border closed until the first load) and leaves the ordinary window to D3 (HSTART also opens it, so a
         line opened by its own HSTART match at p >= AM_DEN_PICTURE_END_P is today's interval byte for byte; REVISION 5, MA-2: a window starting inside the left blanking, HSTART
         2..AM_DEN_PICTURE_END_P - 1, matches before the clear and so waits for its first data, as both witnesses, specs RE-2.6 (d)). Consequences, graded: on a held line data and sprites show from the first BPL1DAT load, as in both
         witnesses, even left of HSTART [ADOPTED with the hypothesis, his answer a to B1: measured to change presented pixels of Toki (plane data, 446 fields) and Turrican (sprite pixels, 825 fields), b1_measurements.txt]; left-border sprites and collisions
         before the load stay hidden [ADOPTED, both witnesses; today's behaviour too]; [HSTART, first load) on any line stays in window [DECIDED: D3's, the witnesses' full gate is U-D].
         REVISION 4: HIS ANSWER, "a: come gli emulatori (Recommended)" (docs/gate2/risposte_b1.md), is this text. Its residue against the witnesses (REVISION 5, MA-1): at most one point at the
         load on a held line, against WinUAE only (its one-lores sprite lead, drawing.cpp:3979-3996, :3811); vAmiga applies one latency to both ("no lead and no lag", Denise.h:443-471,
         SPRITE_LATENCY = BPLDAT_LATENCY; its DeniseRegs.cpp:430-433 comment is stale against it), so against vAmiga none at lores granularity. Not modelled: one window for playfield, sprites
         and collisions, D3 step 4; specs RE-2.6 (e), U-D. (Revision 4 said "one point at the load on a held line (their sprite/bitplane latency ...)", of both witnesses.) Option b's wording is in
         docs/gate2/domanda_b1.md.
  D-A3.10 (NTSC long lines; REVISION 5, m-8; specs RE-1.4) [DECIDED, U-N]: out of the Roadmap's scope (PAL A500 only); the rule is applied as written, no refusal (R0557's S3 precedent):
         on a 228-colour-clock line hpos 227 has c = 454 + (q >= 2) from p, and hpos 0 of the next row again 454/455. One defined behaviour, tested only as a determinism and tree-equality
         smoke (T-DIFF's NTSC program, T-WIN W12); no picture is asserted. Register row R-DIW-NTSC.

### A3.3 D10, the conventions register (rows added; each with the trigger that reopens it)
  C-DN13 (new) The window is a flip-flop on Denise's counter c (2..455, restarting each line, c = p, 454/455 at hpos 0 of the next row): set at c == HSTART, cleared at c == HSTOP; HSTOP 456..511
         never closes it, HSTART 0 and 1 never open it. ADOPTED (his D3; reopened by a real-A500 capture of a window with HSTOP > $C7, R-DIW-WRAP-HW). The alignment c = p: UNSETTLED U-A, same trigger.
  C-DN14 (new) A row's periods below AM_DEN_PICTURE_END_P take the previous line's latched vertical state. DECIDED; boundary type SOURCED (node004C), value coupled to ADR-0058 A5's blanking
         start (R0579); trigger: a hardware capture of where the picture ends at the right (R-PA-TUBE's trigger) or a change of A5's blanking constant.
  C-DN15 (new) After reset the window is closed and CLXDAT reads $0000 until a program opens one. DECIDED consequence of C-DN13 and of the MODEL'S reset value (WinUAE's; vAmiga sets the flop at
         every vertical sync, Denise.cpp:1616, "???": under it the continuous bit would reappear after the first vsync), not a hardware claim (REVISION 3, m-5); trigger: C-DN13's.
  C-DN16 (new, REVISION 3, B1) The picture line's gate (D-A3.9): cleared at AM_DEN_PICTURE_END_P, opened by the line's first BPL1DAT load or its own HSTART match (his answer a to B1,
         2026-12-04, risposte_b1.md). On a line held across the wrap the left border is closed until the gate opens; a window whose HSTART lies inside the left blanking (2..AM_DEN_PICTURE_END_P - 1)
         matches before the clear and waits for its first BPL1DAT load, as both witnesses (specs RE-2.6 (d); REVISION 5, MA-2). DECIDED (the witnesses' mechanism restricted to held lines);
         trigger: R-DIW-WRAP-HW's band 4b (a sprite left of HSTART on a held line before the first load), band 4d (on a held line the first data shown from the load, left of HSTART: a
         capture that starts it at HSTART reopens his answer a; REVISION 5, m-2) and R-DIW-BPL1DAT (the witnesses' full gate on every line, U-D).
  C-DN1 annotated: registers are read as they stand at the period, so a write that moves a comparison value behind the beam does not act on the current line (it did not before, either; the
         interval now carries state, so it is stated).

### A3.4 What changes, and the texts amended
  1. The Reference: one patch (specs section 4), two files, tag frozen-reference-r0580; the Reference's own Denise lives in am_chipset.c (it has no am_denise.c).
  2. The machine: am_denise.c (den_window's header, den_tick's rotation and step 4, den_sprites' match, den_quiet_run, am_denise_reset); am_denise.h (four bytes in both layouts; REVISION 5, MA-3: was three).
  3. ADR-0037 amended in place: D1's state list (REVISION 3: FOUR scalars: den_hdiw, den_vlast, den_vprev, den_pgate), D3 step 4 (the compare), D3's "Line boundary" reset sentence, and the parenthesis "(A window may
     legally extend to lores position 511 ... simply stays open to its end)" which becomes "a window past the line's end stays open across the wrap (A3)"; D10 (C-DN13..15, C-DN1 note).
  4. ADR-0038 A1, ADR-0039 annotation, ADR-0054 A2, ADR-0066 annotation (separate drafts).
  5. Tests amended in place by name (specs RE-10.2): tests/machine/test_denise_playfield.c, test_denise_sprites.c, test_denise_collisions.c, test_denise_quiescence.c (the "WIDE OPEN" fixture
     DIWSTRT $0000 -> HSTART >= 2; the reset window; CLXDAT $0001 after reset; byte goldens of Denise state; a window closed and reopened mid-line; Copper writes on the first colour clocks);
     R0551's test_scroll_delayed_load.c (and _ref); R0556's test_spooky_pictures.c (and _ref); R0557's test_sprite_ctrl_line.c (and _ref); the seven check_reference_correction_r05xx scripts.
  6. Mutants (specs 7): 49 at revision 3 (39 at revision 2); each killed by the test named there.

### A3.5 Alternatives considered (Manifest 7.5)
  (a) V0, every period its own row's vertical state: simplest, but the last window line's tail is never shown; contradicts the adopted explanation for that line (REVISION 3, m-4: D3's text, R0579
      docs/gate0/domanda.md:82 at 3442fe2b, "la figura continua fino allo spegnimento del segnale"; his answer, risposte.md:18, "a: adotto come ipotesi (Recommended)"; revision 2 quoted Gate 0's
      paraphrase "the picture continues into $00..$0E after the wrap", which is neither). Measured: 8,816 F lines (against 8,832 at B = 15, 8,833 at B = 30). Rejected: Gate 0 3.1.
  (b) V-a, only colour clock 0 takes line v's state: shows 2 lores of the last line's tail and then the border; no source for the boundary. Measured: cuts the playfield tail (1,107 F lines from
      rows 0 and 308 against the picture-end rules). Rejected.
  (c) REVISION 3 (B1): the emulators' BPL1DAT gate, measured on every title the project runs (24: the three acceptance titles, Spooky Town, Eon, R0565's nineteen games; B = 15; the probe,
      docs/gate2/evidence/b1_measurements.txt; F lines and presented fields against today):
      (c1) NO gate (revision 2's text, option (i)): the left border of held lines opens; Turrican shows 11,000 sprite periods in the presented left border
           (band M changes in all 993 of its changed fields, band H in 992); no witness shows it. REJECTED (Gate 2 B1). (Eon's one changed field, 3055, is the flip-flop itself under
           every option: the Copper moves HSTOP from 414 to 449 at hpos 222 of row 213, behind a window already closed at 414; today's interval reopens it and shows one lores pixel at
           445, the flip-flop - and both witnesses - keep it closed: D-A3.2, C-DN1's note, T-WIN W5.)
      (c2) the gate on held lines opened by BPL1DAT only (option (ii-a)): hides a sprite today shows at p >= HSTART before the first load (State of the Art field 3992, Samurai field 1300). Not taken:
           it changes D3's ordinary [HSTART, first load) on held lines only, a split no witness makes.
      (c3) D-A3.9 as written (option (ii-b)): RECOMMENDED to him as a; HE CHOSE IT (REVISION 4, risposte_b1.md). (c4) the gate opened by HSTART only
           (option (ii-c)): put to him as b, not chosen (the left edge of held lines would stay at HSTART where both witnesses start at the first load).
      (c5) the full gate on every line (option (iii), U-D): changes presented pixels of ten of the 24 titles measured (by R0565's list names: state_of_the_art, spooky, pang, dd_keys, dd_joy, bomb_jack, altered_beast, giana, samurai, pegasus)
           where today a sprite shows between HSTART and the line's first load; it is a change of D3's
           ordinary window and of D8's vertical rule's meaning, out of this release's scope. Not adopted (U-D), register row R-DIW-BPL1DAT with these figures.
      Revision 2's text of (c) ("would REPLACE D8's vertical rule ... sprites and collisions only") covered ordinary windows only; the held-open case had not been analysed (Gate 2 B1).
  (d) vAmiga's flip-flop set at every vertical sync: the emulator marks it "???" itself; Aminds' reset is all-zero. Not adopted (U-V).
  (e) Store c as a counter in Denise state: more state (a u16 carried and a hpos-0 reset) for a value that is a pure function of (hpos, q); rejected for No Hidden State (Manifest 16.3).
  (f) Re-publish rows as Denise lines, or lengthen row v past 908 periods (the slot bound is 912; the tail needs up to 48): changes every row's units, every golden of every title, ADR-0066's
      row contract and R0579's ratified composition. Rejected.
  (g) Model the strobe as an Agnus bus slot: CC-24's trigger would fire for no observable gain; Denise's restart is the effect, not the cause. Not done.
  (h) Do not correct (his option c at R0579 D3): the right strokes stay cut. He chose (a).
  (i) Wait for a real A500 (his option b): the correction waits for a photograph. He chose (a).

### A3.6 Evidence classes
  SOURCED: blanking, not the counter wrap, ends the picture line, $0F..$35 (node004C); HSTOP up to 511 is legal (node0071); a line strobe reaches Denise every line (node0042, node0060); the
  serializer is not reset by the line (node0023); sprites and window share one axis (node00B1, node006F); a sprite outside the window is not visible (node01CD); COLOR00 is the border (node0067).
  ADOPTED: the counter's range 2..455 and its restart each line; the horizontal window as a flip-flop set and cleared by equality with it; REVISION 5 (MA-3): on a line held across the wrap,
  the picture line's gate, cleared at the picture line's start and opened by the line's first BPL1DAT load, as both witnesses (D-A3.9; his answer a to B1).
  DECIDED: c = p alignment; the vertical carry's rule and latch; reset 0 and the closed reset window; rows stay Agnus lines; the closed-form quiet run; REVISION 5 (MA-3): the gate also opened
  by the line's own HSTART match, so [HSTART, first load) stays in window on every line (D3's; the witnesses' full gate is U-D); a window starting inside the left blanking waits for its first
  load (specs RE-2.6 (d)); the witnesses' latency at the load not modelled, one gate for playfield, sprites and collisions (at most one point against WinUAE, none against vAmiga; RE-2.6 (e));
  the NTSC behaviour of D-A3.10.
  UNSETTLED: the hypothesis itself (U-H); the alignment (U-A); the picture-end boundary's position on a real screen (U-B, R0579 B1); NTSC long lines (U-N); the counter in lines 0-8 (U-S: both
  emulators say STREQU does not reset it; not modelled); collisions outside the window (U-C). REVISION 5 (m-9): node004C's sentence after "In PAL, they are all 227 long", "The display sees all
  these lines as 227 1/2 color clocks long", is read as the display's average of NTSC's alternating 227/228 lines; it does not say whether PAL is meant, and 227 1/2 colour clocks are 455 lores
  positions, one more than 2..455's 454 values: it does not settle the range, which stays ADOPTED from the emulators (U-A, U-N); the real-A500 test's HSTOP 456 band discriminates.

### A3.7 The section 2.3.1 reading (the ratification line)
  The Reference changes "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth". The AHRM does not state the window's behaviour past the line's end, so today's
  rendering is not shown wrong by it. REVISION 3 (m-3): the reading is WEAKER than R0551's A1.7 (35 photographs of real A500s, ADR-0037:1183) and than R0556's main case (a photograph); the closest
  precedent is R0556's HAM/DPF/collision sub-cases (program intent and emulators, ADR-0037:1346). Here: hypothesis-grade evidence alone, admitted by his decision (the emulators, one witness, adopted
  2026-12-04 with a hardware trigger), plus the SOURCED half (the picture line ends at blanking); NO hardware observation at all. It is put to him as the ratification line in those words. After
  B1, what the correction introduces that the witnesses lack (REVISION 4: his answer a; question_check_b1.txt F4): no mechanism (D-A3.9: on held lines both witnesses' gate, on ordinary
  lines D3's existing window, whose divergence from them, [HSTART, first load), U-D, predates R0580); one residue of D3's single window, on held lines: at most one point at the load, against
  WinUAE alone. WinUAE lets sprites in one lores pixel before the bitplanes on a held line (drawing.cpp:3979-3996; :3811); vAmiga applies one latency to both, "no lead and no lag" (Denise.h:443-471,
  SPRITE_LATENCY = BPLDAT_LATENCY; its DeniseRegs.cpp:430-433 comment is stale against it); R0580 opens playfield, sprites and collisions together at the load (specs RE-2.6 (e)): against WinUAE
  a residue of about one lores pixel at the load on a held line, against vAmiga none at lores granularity (the witnesses' own latencies are offsets in their own frames, not compared with the
  model's at sub-lores precision). (REVISION 5, MA-1: revision 4 said "one point at the load, where both witnesses let sprites in one lores pixel before the bitplanes (WinUAE
  drawing.cpp:3811; vAmiga DeniseRegs.cpp:430-434)".) (Revision 3 said "nothing under option a"; option b's wording is in docs/gate2/domanda_b1.md.)
  (Revision 2 said: "The reading is R0551's A1.7 and R0556's A2.7".)

### A3.8 Acceptance (Gate 4) and cost
  Host: README step 6 on State of the Art (8,828 of 12,800 F lines at B = 15, MEASURED on the probe with the gate, docs/gate2/evidence/b1_measurements.txt; 8,785 fields change on screen,
  band T; each changed field explained in row periods 0..29 only, a change in periods 30 and after unexplained: specs RE-11.2, RE-11.4; B = 15 is the value, A5 ratified; B = 30 is a
  decomposition build whose figure Gate 3 measures with the gate, RE-11.5); Capricorn One, Workbench 1.3 and Spooky Town identical; every title run on the host equal to its mode-4 cell of
  b1_measurements.txt, and no other change (specs RE-11.3); the Oracle at epsilon = 0 on four titles (frames and audio), the cores Oracle; check_reference_frozen.sh "plus 9
  correction(s)"; check_cck_structure.sh PASS expected (Denise is not in the bus process's colour-clock loop). Board (his): the board Oracle on State of the Art; a look at the right strokes
  on the F image after R0579; the Spooky Town rule-L leg, MANDATORY on the F image and on the RP2040 image, with the attribution rule (specs RE-L.2b, RE-L.3b; section 9). Cost: core 1 only;
  on the host Gate 3 prints the callgrind instruction count (Ir) of the Denise replay, base and R0580, for information, never as a gate (specs RE-L.2b: an exact metric of a change that adds
  work rises by construction); the cost that decides is the board's, read at the sitting. (REVISION 5, MA-3: revisions 1-4 said "8,832 of 12,800 F lines at B = 15, the value conditional on
  R0579's A5; 8,833 at the fallback B = 30; ... none from period 64 on", "a Spooky Town rule-L leg as the run sheet requires" and "measured at Gate 3 (busy_real)".)

### A3.9 Register
  Opened: R-DIW-WRAP-HW (U-H, U-A; the real-A500 test, docs/gate1/hypothesis_register_row.txt, with bands 4b, 4c and 4d for D-A3.9; REVISION 5, m-2: 4d added, the band that can reopen his answer a),
  R-DIW-NTSC (U-N; D-A3.10, REVISION 5, m-8), R-DIW-STREQU, R-DIW-BPL1DAT (U-D, U-V; REVISION 3: the full gate's measured cost, ten titles, A3.5 (c5); REVISION 5: the point at the load on a
  held line, against WinUAE only, MA-1; vAmiga's claimed photographs of the BPL1DAT edge, ECS/AGA, not admitted, specs section 12, m-11), R-DIW-PICEND-COUPLING. FIRED and carried: R-PA-ROW-ORIGIN (R0579's ADR-0058 A5.6, ratified 2026-12-04: R0580 changes what periods
  0..29 carry; REVISION 3, m-10: revision 2 named R-WINDOW-COUPLING, which is fb_on_line's row, ADR-0072 A1, not extended). Extended: C-CX1's trigger (U-C), R-ENGPROF-STALE (am_ep_den_class_hv
  reads the interval). Carried, owner R0580: U-PHASE (R0579's research 11.3; REVISION 3, m-11). Unchanged: R-DNHIST-REF.
