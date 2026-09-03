# ADR-0039 — Denise, part 3: collision detection (CLXCON / CLXDAT)

- **Status:** **Proposed** — Gate 1 draft 2026-09-03, awaiting the blind
  Opus Gate 2 review and Francesco's ratification (Manifest §4.1, §6.3).
  Model: drafted on the session's model; Gate 0's dependency analysis
  escalates Gates 2 and 3 to Opus. Release document:
  `releases/R0429_Denise_Collisions/R0429_Denise_Collisions.md`.
- **Date:** 2026-09-03.
- **Release:** R0429 (Denise collisions). Gate 0 record:
  `releases/R0429_Denise_Collisions/docs/research_gate0.md` — every
  F-CXn and C-CXn cited below is defined there; F-DNn/C-DNn are R0427's,
  F-DSn/C-DSn R0428's.
- **Amends:** ADR-0028 D6 (F-SP11's last open element, CLXCON/CLXDAT, is
  DISCHARGED — the list closes; annotated in place); ADR-0038 D5/D9
  (`den_spr`'s consumer arrives; C-DS4's open question — does the window
  matter for collision — is decided by C-CX1; annotated in place);
  ADR-0037 D5 (Annex A.1 condition 1, "held open by this release", is
  discharged; annotated in place); ADR-0031 D9's READ_EFFECT class
  gains its second member (ADR-0031 annotated: DSKBYTR is no longer
  the class's only row). ADR-0015/0026/0036: not touched (no bus, no
  memory access, no DMA).
- **Ground truth:** AHRM chapter 7's collision nodes (015A–015D),
  Appendix A (0025, 0026), Appendix B (0060) with its legend, node0157;
  no figure, no listing exists for the mechanism. Emu68/WinUAE not
  consulted.

## Context

R0427 made the machine emit a planar code per hires period and kept it
in the Display Representation "for R0429"; R0428 added each sprite
channel's presence per period for the same reason. Collision detection
is what those two buffers exist for: the one consequence of pixel
generation that software can read (F-DN15), the reason Exec
Architecture v1.4 §18.3's boundary was decided as option (b), and Annex
A.1's condition 1 ("collision detection is pixel-exact … honouring the
hardware's collision-control configuration") held open by ADR-0037. The
mechanism is small — two registers and a per-period AND/OR over data the
machine already has — and it is new architecture in one respect that
justifies the escalation: it is the machine's first software-readable
state derived from pixels, and the Denise window's first read-and-clear
register (F-CX4: the READ_EFFECT class R0416 created for DSKBYTR gains
its second member).

## Decisions

### D1 — State: two scalars, reset 0

| scalar | width | what it is |
|---|---|---|
| `clxcon` | u16 | CLXCON as written (F-CX2): bits 15-12 ENSP7/5/3/1, 11-6 ENBP6-1, 5-0 MVBP6-1 |
| `clxdat` | u16 | the accumulated collision bits (F-CX3's fifteen), cleared by a CPU read; bit 15 never set |

Reset 0 (C-CX4). No per-period buffer is added: the inputs are R0427's
`den_code` and R0428's `den_spr` as computed for the period, consumed in
the same tick before they are stored. Growth 4 bytes; the RPi4 static
assertion moves by the compiler's figure (D5).

### D2 — Registers

| offset | register | class | effect |
|---|---|---|---|
| $098 | CLXCON | WRITE | `clxcon` := value; Copper-writable (≥ $80, F-CX4) |
| $00E | CLXDAT | READ_EFFECT | returns `clxdat`, then `clxdat` := 0 — "This address reads (and clears)" (F-CX3); `am_chipset_custom_read_effect` gains a second accepted select (its DSKBYTR-only guard becomes a two-case switch); the Copper cannot target it (a READ-class row; node0060's "*") |

A CLXDAT read is the machine's second read with a side effect
(DSKBYTR's precedent, ADR-0031 D9's class); the same const/non-const
split applies: `am_chipset_custom_read` never touches it.

### D3 — The evaluation, per hires period, inside `den_tick` after `den_sprites`

For the period, with `code` (R0427's six-bit planar code — 0 in the
border), `present` (R0428's eight presence bits — each channel's own
code ≠ 0) and `in_window` already computed:

1. **Only inside the window (C-CX1).** If not `in_window`: nothing is
   set (F-CX1's "pixel positions on the screen"; `code` is 0 there in
   any case, and sprite–sprite overlap in the border is the corpus's
   silence, decided as "no").
2. **Playfield presence (F-CX2, F-CX3).** For the ODD planes (1, 3, 5):
   pf1 := AND over each plane i with ENBPi set of (code bit i−1 ==
   MVBPi); vacuously TRUE with no odd plane enabled ("collisions will be
   continuous"). Likewise pf2 over the EVEN planes (2, 4, 6). Note this
   is NOT R0427's colour code: a plane above BPU contributes 0 through
   the masked code, and the display mode (single, dual, HAM, EHB) plays
   no part — "collision detection does not change when you select
   either single- or dual-playfield mode" (node015C).
3. **Pair presence (F-CX5).** For pair k = 0..3: sp_k := present bit 2k
   OR (ENSP(2k+1) AND present bit 2k+1) — the even sprite always, the
   odd one only if enabled.
4. **The bits (F-CX3).** `clxdat` |= bit 0 if pf1 ∧ pf2; bits 1–4: pf1 ∧
   sp_k for k = 0..3; bits 5–8: pf2 ∧ sp_k; bit 9: sp_0 ∧ sp_1; 10: sp_0
   ∧ sp_2; 11: sp_0 ∧ sp_3; 12: sp_1 ∧ sp_2; 13: sp_1 ∧ sp_3; 14: sp_2 ∧
   sp_3; bit 15 never.

Every period is evaluated (hires periods included): a "pixel position"
is the playfield's finest pixel; a sprite's lores pixel spans two
periods and is present in both (F-CX6 e). The evaluation is pure —
reads the period's values, writes `clxdat` only — and its position after
`den_sprites` makes the sprite presence of the same period available
(D6 of ADR-0038: `den_sprites` is the one site that computes it). A bit
set in a period is readable from the next CPU access (C-CX2); a read
clears at its own cycle, and overlaps later in the same colour clock set
bits after the clear (C-CX3: the read lands between ticks, as every CPU
access does).

### D4 — Conventions (owner R0429/this ADR; trigger)

| id | convention | trigger |
|---|---|---|
| C-CX1 | collisions register only where the display window is open; sprite–sprite overlap in the border does not (D3) | hardware capture of two sprites overlapping in the border |
| C-CX2 | a bit is set in the period the overlap occurs and readable from the next CPU access (D3) | hardware trace |
| C-CX3 | a CPU read clears at its cycle; a later overlap in the same colour clock sets bits after the clear (D3) | hardware trace |
| C-CX4 | reset: CLXCON = CLXDAT = 0 (D1) | a source stating otherwise |

C-CX5 of the record (odd/even split whatever DBLPF) is sourced, not
conventional, and is D3 step 2.

### D5 — Gate 3 bounds and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`), bounds exhaustive:

- `include/aminds/am_chipset.h`: the two scalars; the CLXCON field macros
  (ENSP shift, ENBP shift, MVBP mask) and the CLXDAT bit names; the two
  selects in the custom enum; the release chronicle's R0429 entry;
- `src/machine/am_chipset.c`: reset lines; the two decode rows (WRITE,
  READ_EFFECT); the CLXCON write case; `am_chipset_custom_read_effect`'s
  guard becomes a switch with the CLXDAT case (read-and-clear); one
  static helper `den_collide(...)` called from exactly one site in
  `den_tick`, immediately after `den_sprites`; the swept claim sites
  (below); nothing else — `den_sprites`, `den_colour`, `bpl_tick`,
  `spr_tick`, `blt_tick`, the accessor: untouched;
- `src/hal/rpi4/main.c`, `mmu.h`: the `sizeof(am_machine_t)` figure (the
  compiler's);
- `tests/machine/test_denise_collisions.c` (new, in CMake and `verify`);
  `tests/check_denise_structure.sh` extended with `den_collide`'s single
  site and the two reset lines;
- **the claim sites R0429 falsifies, swept across `src/`, `include/`,
  `tests/`, `tools/` for "R0429", "CLXCON", "CLXDAT", "collision",
  "READ_EFFECT … only" and function-header comments (the R0428 lesson),
  each with a disposition:** `am_chipset.c` — the decode-table comments
  "CLXCON and CLXDAT stay on the placeholder" / "keep the window's
  placeholder until the display release decides them" → claimed; the
  DSKBYTR "the table's first READ_EFFECT row — the only" comment → "the
  first of two"; the `am_chipset_custom_read_effect` header ("A select
  this entry point does not own") → the two-case contract; the
  `den_sprites` header's presence sentences ("what R0429 reads") →
  present tense; the Denise block header's reads/writes sentences →
  extended (the R0428 D-1 lesson applied in advance); `am_chipset.h` —
  the "pure-Denise CONTROL register … CLXCON/CLXDAT stay absent until
  R0429" sentences → claimed; the `den_code`/`den_spr` doc lines ("what
  R0429's collisions will read") → present tense; `test_sprite_dma.c`'s
  header "Collision alone still does not exist (F-SP11's fourth element,
  R0429)" → a claim correction (witness site, its scope unchanged);
  `test_denise_sprites.c` is NOT edited (its assertions on `den_spr` are
  R0428's; any "R0429 will" message in it is dated to R0428's scope,
  stated so);
- ADR annotations in place: ADR-0028 (F-SP11 closed), ADR-0037 (Annex
  A.1 condition 1 discharged), ADR-0038 (C-DS4's question answered by
  C-CX1; `den_spr`'s consumer), ADR-0031 (READ_EFFECT's second member).

Gate 4 acceptance (white-box, CLXDAT read through the bus so the
read-effect path is exercised):

1. **Continuous (F-CX2):** CLXCON = 0 (all planes disabled): bit 0 set
   after any displayed pixel with the window open; not set with the
   window closed on every line (C-CX1).
2. **Polarity and enable:** ENBP1 with MVBP1 = 1 vs 0 against a plane-1
   pattern and a sprite-0 pixel: bit 1 set exactly where plane 1 matches
   under a present sprite 0; ENBP2/MVBP2 likewise for bit 5 (even
   planes); a plane above BPU never matches its MVBP = 1 (masked code).
3. **Pairs and ENSP:** sprite 1 alone over plane 1: bit 1 clear with
   ENSP1 = 0, set with ENSP1 = 1; sprite-to-sprite bits 9–14 for each
   pair combination; an attached pair's odd channel counts by its OWN
   bits (C-DS4).
4. **Read-and-clear:** two consecutive bus reads of $DFF00E — the second
   returns 0; bits set again after further pixels; `am_chipset_custom_read`
   (the const path) never clears it (structural).
5. **Mode independence (node015C):** the same bitplane data with DBLPF
   = 0 and = 1, HAM and EHB: identical CLXDAT.
6. **Copper:** a Copper MOVE to $00E is refused as every READ-class
   offset is (no state change); a MOVE to $098 lands in `clxcon`.
7. **Window (C-CX1):** two sprites overlapping in the border: no bit;
   the same overlap inside the window: bit 9.
8. **Hires:** a hires plane pattern against a lores sprite: the bit set
   where any of the sprite pixel's two periods matches.
9. **Invariance:** every pre-R0429 suite green and unmodified except the
   witness-site claim corrections; `test_denise_playfield.c` and
   `test_denise_sprites.c` untouched; a machine that never writes CLXCON
   and never reads CLXDAT is byte-identical except for `clxdat`
   accumulating (which obligation 1 makes explicit: an unprogrammed
   CLXCON is "continuous" — a standing fact rowed in the register);
   two machines byte-identical after a PAL frame.
10. **Structural:** `den_collide` at one site after `den_sprites`; the
    two reset lines; `clxdat` written only by `den_collide` and the
    read-effect path.

## Alternatives considered and rejected

- **Evaluating collisions from the Display Representation buffers after
  the line** — a second pass and a copy of the window state; the
  per-period evaluation reads what is already in hand. Rejected.
- **Recording collisions per period in a third buffer** — nothing reads
  it; CLXDAT is the only observable. Rejected.
- **Window-independent evaluation (sprite–sprite in the border)** —
  possible under the model (presence is recorded everywhere) but
  node015B speaks of pixel positions "on the screen"; chosen the
  narrower rule with a trigger (C-CX1). Rejected as the default.
- **A plain READ class with the clear done in the tick** — would clear
  on a schedule the hardware does not have; the READ_EFFECT class exists
  for exactly this ("read and clear"). Rejected.

## Consequences

- `am_chipset_t` grows by 4 bytes; the READ_EFFECT class has two members;
  `den_tick` gains a per-period AND/OR of a dozen bits.
- **An unprogrammed machine accumulates CLXDAT bit 0 continuously** (all
  planes disabled = continuous PF1–PF2 collision) wherever the window is
  open — like R0427's "the tick is no longer a no-op", a standing fact
  for any whole-chipset memcmp across time; rowed in the register.
- F-SP11 closes; the Denise phase's three releases complete the video
  model up to and including the one machine-visible effect; Annex A.1
  condition 1 is discharged in the machine.
- Kickstart 1.3 and the graphics.library's sprite/playfield collision
  uses become computable when the Historical Boot milestone reaches
  them.

## Future implications

- The interlace-timing release (LACE, LOF, I-6) is the Denise-adjacent
  item left in the phase's order; it touches Agnus's frame length and
  the Copper's field alternation more than Denise.
- Every trigger above joins the hardware-trace track.
