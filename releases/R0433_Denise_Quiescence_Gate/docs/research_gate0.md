# R0433 (Denise quiescence gate) — Gate 0 research record

**Status:** COMPLETE 2026-09-04. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Real-Time
Fidelity Recovery, RTF-3 — its second release, opened in parallel with
R0432 and before the RTF-1 target session by Francesco's decision of
2026-09-04. **Owner of the design question:** the Denise ADRs
(ADR-0037, ADR-0038, ADR-0039) — this is "a chipset design question
wearing a performance costume" (Prompt 2, rule 4) and its Gate 2 is the
Denise owner's. **Model in force, read from the settings files:**
project `.claude/settings.json` — `permissions` only; user file —
`"model": "opus"`; Gates 0 and 1 configured on Opus (rule-13 deviation,
recorded under rule 14).

## Scope researched

Under what exact condition a colour clock's four hires periods of the
Denise engine produce outputs that are a constant function of a few
registers — so that the per-period pixel pipeline (six serializer taps,
colour selection, eight sprite converters, the collision test) can be
skipped and its outputs written directly, with **no observable
difference at any instant**: identical Display Representation lines
(colour, planar code, sprite presence), identical CLXDAT at every
inter-tick instant, identical HAM hold, identical serializer and
history state for the moment the display resumes.

## Sources, two families

- **Historical:** the AHRM statements the three Denise releases already
  sourced — R0427's F-DN17 (BPU = 0 "shows only a background color; no
  playfield is visible", node0068), F-DN4 (COLOR00 "is also displayed
  outside the defined display window, in the border area", node0067),
  F-DN5 (BPL1DAT loads the serializers), F-DN7/C-DN10 (the 6-period
  tap), C-DN5 (a serializer with no reload runs dry after 16 pixels
  and emits 0), C-DN2 (the HAM hold is the previous colour emitted,
  never reset); R0428's F-DS8 (no-data behaviour: the converters
  re-display the last fetched data — node00BE's vertical bar) and
  C-DS10 (a CTL write stops further loads but lets the current sixteen
  bits finish); R0429's F-CX2 ("Disabled bitplanes cannot prevent
  collisions … collisions will be continuous", node0025) and C-CX1
  (collisions register only where the window is open), C-CX3.
- **Model:** `den_tick`, `den_load`, `den_colour`, `den_sprites`,
  `den_collide`, `am_chipset_display_line`, the SPRx/COLORxx/CLXCON
  write cases, `am_chipset_custom_read_effect` (CLXDAT).
- **Measurement:** `research/RealTime_Fidelity_Recovery/attribution.md`
  §4 — `NO_DENISE` saves 42.19 ns/CCK of 62.77 (67.2%) on the host with
  the display idle; R0427/R0428/R0429 cost +16.80/+18.07/+7.32.

## The sweep (A-i)

Confirmatory, on the flattened corpus, for the idle-behaviour sentences
this release rests on:
`no playfield is visible|Shows only a background color|outside the defined display window|collisions will be continuous|most recently fetched|vertical bar`
— **5 of 745 nodes**: node0025 (CLXCON: "collisions will be
continuous" — F-CX2), node0067 (COLOR00 in the border — F-DN4),
node0068 (BPU = 0 — F-DN17), node00BE (sprites: the vertical bar —
F-DS8), node00C7 (manual mode: "most recently fetched" — F-DS8); each
already USED and quoted verbatim in the R0427–R0429 records, re-read
here; no new node. No figure is opened: the
release changes no arc of any figure-derived mechanism.

## Findings

### F-DQ1 — What one period does, from the code (the model is the source here)

Per hires period q of a colour clock: (a) on even q (or every q in
hires) the six serializers shift one bit into `den_out` if
`den_sr_left > 0`, else `den_out = 0`; (b) each plane's 64-bit history
shifts `den_out`'s bit in, and the tap `6 + 2·delay` reads plane i's
bit into `b` if `i + 1 ≤ BPU`; (c) `in_window` from the vertical
compare and `p` against HSTART/HSTOP; (d) `rgb = den_colour(b)` in the
window, `COLOR00` outside, `code` = the masked planar code (0 outside);
(e) `den_sprites`: on even q, each of eight converters reloads on a
comparator match if armed, shifts if `spr_sr_left > 0`, else
`spr_out = 0`; presence = the channels with `spr_out ≠ 0`; the merge
picks the front object; (f) `den_collide(code, present, in_window)`
ORs the period's hits into `clxdat`; (g) the three buffers take
`merged`, `code`, `present` at `den_units`; (h) `den_hold = rgb`.

### F-DQ2 — The quiescence predicate, derived

Define the Denise engine **quiescent** iff all of:
- **playfield**: `den_sr_left == 0`, `den_out == 0`, and
  `den_hist[i] == 0` for all six planes;
- **sprites**: `spr_armed[n] == 0`, `spr_sr_left[n] == 0` **and
  `spr_out[n] == 0`** for all eight channels (the third term added at
  Gate 2 attempt 1, B-2: the sixteenth shift latches the last bit pair
  into `spr_out` in the same period it zeroes the counter, and
  `spr_out` is cleared only at the next even q).

Then, for every period of every colour clock while quiescent, by F-DQ1:
(a) no shift happens and `den_out` stays 0; (b) every history stays 0
and `b = 0` **for any BPU and any BPLCON1** (the taps read zeros
wherever they point); (d) `code = 0`, and `rgb = COLOR00` both inside
and outside the window — `den_colour(0)` returns `den_color[0]` in the
single-playfield, dual-playfield, EHB (bit 5 of code 0 → full
intensity) and HAM (control bits 00 → register 0) paths alike; (e) no
converter reloads (none armed) or shifts (none loaded), `spr_out` all
0, `present = 0`, `merged = rgb`; (f) `hits` is a constant of CLXCON
alone — with `code = 0` the odd/even presence tests reduce to "every
enabled plane's MVBP bit is 0", vacuously true with none enabled, and
no sprite pair is present — so `hits_idle ∈ {0, PF1_PF2}` and it is
ORed into `clxdat` on every in-window period; (g) the buffers receive
(`COLOR00`, 0, 0) per period; (h) `den_hold = COLOR00` after the
clock. **Every output is a function of COLOR00, CLXCON, DIWSTRT/DIWSTOP
and the beam** — none of the per-period pipeline is needed to produce
it.

### F-DQ3 — What can end quiescence, and where (corrected at Gate 2 attempt 1: B-1, B-2)

- Playfield: only `den_load` — which has TWO callers (ADR-0037 D6's
  two-site rule, counted by `check_denise_structure.sh` check 3): the
  BPL1DAT write case (CPU and Copper) AND `bpl_tick`'s plane-1 landing,
  which calls `den_load` directly. *The first form of this bullet said
  all three writers land in the register case; Gate 2 attempt 1's B-1
  corrected it — the invalidation must live inside `den_load`.* BPU, BPLCON1, BPLCON0 mode bits and
  COLORxx writes do NOT end it (F-DQ2: `b = 0` whatever they hold), but
  COLOR00 changes the constant and must be read per clock.
- Sprites: only a write that arms a converter — the SPRxDATA case sets
  `spr_armed` (SPRxCTL clears it); the DMA path delivers through the
  same register write (ADR-0038 D2/D3 — Gate 2 verifies `spr_deliver`'s
  route). A converter already shifting (`spr_sr_left > 0`) finishes
  its sixteen bits (C-DS10) — it is not quiescent until it has.
- Collisions: CLXCON changes `hits_idle`; a CLXDAT read clears
  `clxdat` — neither ends quiescence, both must be honoured per clock
  (the constant re-read at CLXCON writes; the OR performed at every
  in-window clock so a read between ticks is followed, at the next
  tick, by exactly the re-set the ungated model performs — C-CX3's
  granularity, unchanged).
- Re-entry into quiescence happens only inside the (ungated) tick,
  when the serializers have drained (`den_sr_left` reaches 0, then
  `den_out` becomes 0, then 64 periods later every history word is 0)
  and every converter has finished — so the predicate is re-derived at
  the end of every ungated tick, and cleared at the two write sites.

### F-DQ4 — The equivalence, stated (*annotated at Gate 2 attempt 2, C-1: the mechanism this finding describes — one gated clock writing four entries and ORing once — is ADR-0042's rejected Alternative (G); the AGGREGATE equivalence it states stands, and the adopted mechanism is per period inside the loop and its helpers, D3*)

With the predicate true, a gated clock writes what F-DQ2 says the
ungated clock would write: the four buffer entries (`COLOR00`, 0, 0),
`den_units += 4` (bounded as before), `den_hold = COLOR00`, and
`clxdat |= hits_idle` if any of the four periods is in the window —
using the same window arithmetic the ungated clock uses (`vertical_open`
per line; `p` against HSTART/HSTOP per period, or its closed form: the
four periods of one clock take only TWO lores positions, `2·hpos` and
`2·hpos + 1` (each covering two periods), so "any in window" is one
range test). Everything else (serializers, histories, converters,
`spr_out`, `den_out`) is unchanged by both models. Reads land between
ticks and see identical state. Therefore: **identical state at every
instant.** The per-line publication at `hpos == 0` is untouched
(ADR-0037 D5, C-DN8): a line of an idle display is still published
every line, with the same `den_done_units`, from the same buffers.

### F-DQ5 — What the corpus does NOT say, and is not needed

Nothing here is a hardware question: the hardware runs its pipeline
every pixel and the model's ungated engine is its transcription; the
gate is a statement about the MODEL — that under the predicate its
pipeline's outputs are constants — proven against the model's own
prior behaviour (the Denise-state golden, below), not against the
manual. No convention is proposed; no silence is filled.

## Dependency analysis — model policy

The change touches the engine that owns the Display Representation
(three ratified ADRs) and CLXDAT's per-period semantics; it introduces
no CPU state, no participant, no arc. It is the largest single per-CCK
item in the machine and the Denise owner's design question. **Opus for
Gates 2 and 3.**

## What the ADR must decide

D1 the two derived flags (`den_pf_quiet`, `den_spr_quiet`, u8; reset:
both 1 — every serializer, history and converter is 0 at reset,
ADR-0037 C-DN6 / ADR-0038 D1) and the cached `den_hits_idle` (u16,
recomputed at CLXCON writes and reset); D2 invalidation sites (BPL1DAT
→ playfield flag cleared; SPRxDATA/DATB/POS/CTL → sprite flag cleared;
CLXCON → constant recomputed; the ungated tick re-derives both flags at
its end); D3 the gated clock (window test, four entries, hold, the OR);
D4 the proof instrument — **the Denise-state golden**: per colour clock,
`clxdat`, `den_hold`, `den_units`; per line, the three published
buffers and `den_done_units`/`den_done_vpos`; generated from main
BEFORE the edit over the R0427/R0428/R0429 suites' scenarios, the three
listings (node02CC lores, node02CD hires, node02D1 HAM, node02D3
sprite_move) and this release's own (idle frames; COLOR00 written
mid-line while idle; BPU raised mid-line after an idle stretch shorter
and longer than 64 periods; a sprite armed mid-line; CLXCON changed and
CLXDAT read while idle at every colour clock of a line; the window
closed and reopened mid-line); D5 bounds and obligations (the invariant
"flag == predicate" asserted every colour clock; the R0427–R0429 suites
unchanged and green; the host figure; the target figure owed to RTF-3's
campaign; the mutation list).
