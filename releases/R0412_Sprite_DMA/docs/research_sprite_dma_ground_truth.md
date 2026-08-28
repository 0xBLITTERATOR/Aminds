# R0412 — Sprite DMA — Gate 0 Research Record

**First record written under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`**
— the sweep is shown first (A-i), every returned node carries a
disposition (A-ii), and every conflict resolution names its authority
(B-ii). Source: the complete 745-node AHRM cache (closure verified at
R0409's re-attempt; A-iii satisfied by that standing verification —
no new fetch occurred this release). No pages entered the corpus
without a text layer this release (A-iv vacuous). Model and effort:
per `.claude/settings.json` (no pin) — session default.

## The sweep (A-i)

`grep -lai` across ALL 745 nodes, never filtered by chapter:
**sprite: 110 nodes.** Register names, WITH the exact patterns (the re-attempt's C-23 —
a count is reproducible only with its pattern): alternation
`SPR0POS|SPRxPOS|SPRPOS` = 13 (the broader `SPR.{0,2}POS`,
catching SPR1POS etc., = 14); `SPRxPT|SPR0PTH|SPRPT` = 10 (broad
`SPR.{0,2}PT` = 11); SPRxCTL-family 14, SPRxDATA 8, SPRxDATB 8,
SPREN 3, VSTART 15, VSTOP 12, HSTART 14, "attach" 26 — all
re-executed and reproducing exactly.
**The register-name sweeps are NOT contained in the "sprite" 110**
(the rev-1 claim said they were; the Gate 2 reviewer executed the
diff and this revision re-executed it): five register-name nodes
fall outside — node0070, node0071, node0083, node0084 (the PLAYFIELD
display window's own VSTART/VSTOP/HSTART vocabulary — DIWSTRT/
DIWSTOP territory, R0410's registers, consulted and irrelevant to
sprite DMA) and node0285 (an index) — and nine "attach" nodes fall
outside (node0006, node00D7, node00E7, node00F2, node01AB,
node0211, node0227, node022F, node024A: peripheral/audio/connector
senses of the word and glossary/index matter, consulted and
irrelevant). With those fourteen dispositioned here, the union is
fully enumerated.

## Disposition of all 110 nodes (A-ii)

| node | disposition |
|---|---|
| node0000 | CONSULTED, irrelevant here - manual TOC |
| node0001 | CONSULTED, irrelevant here - front matter |
| node0004 | CONSULTED, irrelevant here - ch.1 custom-chip overview |
| node0005 | CONSULTED, irrelevant here - ch.1 memory system |
| node000A | CONSULTED, irrelevant here - ch.1 about examples |
| node000B | CONSULTED, irrelevant here - ch.1 guidelines |
| node0011 | CONSULTED, irrelevant here - ch.1 DMA overview mention |
| node0022 | CONSULTED, irrelevant here - BPLCON0-3 summary (known since R0410) |
| node0025 | CONSULTED - Denise-side (CLXCON summary); deferred to the display/collision release |
| node0026 | CONSULTED - Denise-side (CLXDAT summary); deferred to the display/collision release |
| node002A | CONSULTED, irrelevant here - COPINS summary (R0411) |
| node002F | CONSULTED, irrelevant here - DMACON summary (R0409) |
| node003F | USED - App A SPRxCTL/POS: addresses $142/$140, W, A D; full bit table; CTL write disables comparator |
| node0040 | USED - App A DATA/DATB $144/$146, W, D; A-buffer write arms; beam==H outputs |
| node0041 | USED - App A PTH/PTL $120/$122, W, A; 18-bit address, VB re-init required |
| node0047 | CONSULTED, irrelevant here - ch.2 front |
| node0048 | CONSULTED, irrelevant here - ch.2 About the Copper (R0411; passing sprite mention) |
| node0053 | USED - Copper list idiom: VB MOVEs to sprite pointers; mid-frame color swap between reuses |
| node0060 | USED - App B address order: full $120-$17E stride-8 table transcribed |
| node0061 | CONSULTED, irrelevant here - App B front |
| node006B | CONSULTED, irrelevant here - bitplane sizing example |
| node006F | CONSULTED, irrelevant here - display window sizing |
| node007A | CONSULTED, irrelevant here - dual-playfield colors |
| node007B | CONSULTED, irrelevant here - dual-playfield priority |
| node0082 | CONSULTED, irrelevant here - bitplane memory allocation |
| node0085 | CONSULTED, irrelevant here - max window size |
| node0088 | USED - its own NOTE "Fetching an extra word for scrolling will disable some sprites" corroborates F-SP12's law's SHAPE without discriminating which sprites, and is NOT counted (C-1/C-26/N-11 - one spelling with F-SP12's own body) |
| node0089 | USED - SRC-1: DDFSTRT $30 "will disable sprite 7" |
| node008E | CONSULTED, irrelevant here - playfield interactions pointer |
| node0092 | CONSULTED, irrelevant here - playfield reg summary |
| node00A1 | CONSULTED - ECS content, outside Roadmap section 12 scope |
| node00A4 | CONSULTED - ECS content, outside Roadmap section 12 scope |
| node00A5 | CONSULTED - ECS content, outside Roadmap section 12 scope |
| node00AD | CONSULTED - ECS content, outside Roadmap section 12 scope |
| node00AE | USED - ch.4 main, topic map |
| node00AF | USED - eight DMA channels, 16px, reuse |
| node00B0 | USED - forming, characteristics |
| node00B1 | USED - position coords, overscan (0,0) |
| node00B2 | USED - HSTART 0-447, +64 window offset, leftmost-pixel rule |
| node00B3 | USED - VSTART 0-262, +44 offset |
| node00B4 | USED - clipping vs display window |
| node00B5 | USED - 16px wide, any height, lores pixel base, playfield-mode independent |
| node00B6 | USED - shape freedom |
| node00B7 | USED - color regs 16-31 in pairs, 00=transparent |
| node00B8 | USED - design procedure |
| node00B9 | USED - data structure Table 4-1, word aligned chip RAM |
| node00BA | USED - SPRxPOS: VSTART low8 in 15-8, HSTART high8 in 7-0 |
| node00BB | USED - SPRxCTL: VSTOP low8, ATT b7, b6-3 zero, SV8 b2, EV8 b1, SH0 b0 |
| node00BC | USED - descriptor words, high word = left digit |
| node00BD | USED - end-of-data: at vpos==VSTOP next pair -> control regs; VSTART<beam ends reuse; spaceship vector $6D60,$7200 |
| node00BE | USED - automatic mode steps; DMA-off mid-display repeats last line (Denise observable, deferred) |
| node00BF | USED - SPRxPTH high 3 / PTL low 15, bit0 ignored; dynamic pointers |
| node00C0 | USED - pointers rewritten every VB |
| node00C1 | USED - moving via VB-safe control rewrites |
| node00C2 | USED - one SPREN enables all 8; null-sprite need; Fig 6-9 warning |
| node00C3 | USED - fixed priority 0 highest (Denise-side, deferred) |
| node00C4 | USED - reuse: >=1 blank line; "only two DMA cycles per line per channel" |
| node00C5 | USED - overlap = priority only (Denise, deferred) |
| node00C6 | USED - ATT semantics, odd sprite carries bit; color effect Denise-side |
| node00C7 | USED - manual mode: DATB then DATA arms; CTL write disarms; POS anytime |
| node00C8 | USED - THE state machine: control fetch->POS/CTL, wait VSTART, 2 words/line ->DATA(1st)/DATB(2nd), VSTOP->next pair as control, VSTOP-VSTART=0 no output; fetch during horizontal blank |
| node00C9 | USED - five regs per channel |
| node00CA | USED - pointer refresh at VB |
| node00CB | USED - PTH/PTL pair per channel |
| node00CC | USED - control regs index |
| node00CD | USED - SPR0POS bits SV7-0/SH8-1; lores placement resolution; normally DMA-written |
| node00CE | USED - SPR0CTL bits; ATT odd-only; b6-3 reserved zero |
| node00CF | USED - DATA/DATB holding registers, processor-writable |
| node00D0 | USED - color tables 4-6/4-7 (Denise, deferred) |
| node00D1 | USED - interactions pointer; ECS pointer (out of scope) |
| node012B | USED - 16 cycles sprite DMA 2 words/channel; display DMA precedence over sprite; slots-open-if-unrequested |
| node0154 | CONSULTED, irrelevant here - ch.7 front |
| node0155 | CONSULTED - Denise-side (priorities overview); deferred to the display/collision release |
| node0156 | CONSULTED - Denise-side (fixed sprite priorities detail); deferred to the display/collision release |
| node0157 | USED - pairs grouping for priority/collision (Denise, deferred) |
| node0158 | CONSULTED - Denise-side (video priorities detail); deferred to the display/collision release |
| node0159 | CONSULTED - Denise-side (PF2PRI control reg); deferred to the display/collision release |
| node015A | CONSULTED - Denise-side (collision overview); deferred to the display/collision release |
| node015B | CONSULTED - Denise-side (collision determination); deferred to the display/collision release |
| node015C | CONSULTED - Denise-side (CLXDAT interpretation); deferred to the display/collision release |
| node015D | CONSULTED - Denise-side (CLXCON control); deferred to the display/collision release |
| node0170 | USED - DMACON Table 7-6: SPREN bit 5, DMAEN master gate |
| node01AC | CONSULTED, irrelevant here - hw_examples.i include |
| node01AD | CONSULTED, irrelevant here - List of Figures |
| node01AE | CONSULTED, irrelevant here - List of Tables front |
| node01BA | CONSULTED, irrelevant here - glossary attach |
| node01BC | CONSULTED, irrelevant here - glossary automatic mode |
| node01CD | CONSULTED, irrelevant here - glossary clipping |
| node01CF | CONSULTED, irrelevant here - glossary collision |
| node01D0 | CONSULTED, irrelevant here - glossary descriptor words |
| node01DF | CONSULTED, irrelevant here - glossary Denise |
| node01FF | CONSULTED, irrelevant here - glossary manual mode |
| node022C | CONSULTED, irrelevant here - glossary sprite |
| node0235 | CONSULTED, irrelevant here - glossary video priority |
| node023F | CONSULTED, irrelevant here - List of Tables |
| node0245 | CONSULTED, irrelevant here - A index |
| node0257 | CONSULTED, irrelevant here - Color index |
| node0258 | CONSULTED, irrelevant here - Color-registers index |
| node025D | CONSULTED, irrelevant here - Copper index |
| node0263 | CONSULTED, irrelevant here - DMA index |
| node0266 | CONSULTED, irrelevant here - E-H index |
| node0272 | CONSULTED, irrelevant here - L-O index |
| node0277 | CONSULTED, irrelevant here - NTSC index |
| node0278 | CONSULTED, irrelevant here - P index |
| node0279 | CONSULTED, irrelevant here - PAL index |
| node027E | CONSULTED, irrelevant here - Priority index |
| node027F | CONSULTED, irrelevant here - R-S index |
| node0284 | CONSULTED, irrelevant here - Sprites index |
| node02D2 | USED - sprite_display.asm: DMACON $83A0, null sprite one zero longword, Copper rewrites all 8 pointers |
| node02D3 | USED - sprite_move.asm: VB-synchronized control rewrites idiom |
No node carries "not read" into Gate 2: the 48 USED nodes (and 62 CONSULTED) were read
in full this session; CONSULTED nodes were read to the depth their
one-line reason states, each a deliberate scope disposition, not an
unread cache entry.

## Findings

- **F-SP1 — the channels and their slots.** Eight sprite DMA
  channels; "16 cycles for sprite DMA (2 words per channel)"
  (node012B) on the fixed grid's SPRITE region — R0395's frozen
  transcription: the sixteen ODD positions of $18-$37
  (`am_chipset_slot_class`). Fetches occur "during a horizontal
  blanking interval, far to the left of the start of the screen
  display" (node00C8) — consistent with the region's early-line
  placement. Sprite slots are odd, so they are NEVER CPU-eligible:
  sprite DMA cannot deny the CPU, the Copper (even class), or any
  ARBITRATED access. The only competitor is the bitplane engine
  (F-BP12: display DMA takes precedence over sprite DMA — node012B).
- **F-SP2 — the register map** (node0060, Appendix B, address
  order): $120-$13E the eight PTH/PTL pairs (W, Agnus); then per
  sprite x, stride 8 from $140: SPRxPOS (W, A+D), SPRxCTL (W,
  A+D(E)), SPRxDATA (W, Denise), SPRxDATB (W, Denise) — 48
  registers, all write-only.
- **F-SP3 — the encodings** (node003F, corroborated by
  node00BA/00BB/00CD/00CE): POS = SV7-0 in bits 15-8, SH8-1 in bits
  7-0; CTL = EV7-0 in bits 15-8, ATT bit 7 (odd sprites only),
  reserved-zero middle bits, SV8 bit 2, EV8 bit 1, SH0 bit 0.
  **SRC-3 (rev 2, the reviewer's C-4 — recorded, not modelled, the
  SRC-2 precedent):** chapter 4 (node00BB/node00CE) prints the
  reserved span as bits **6-3** ("make zero"); Appendix A
  (node003F) prints "06-04 X Not used" and has NO row for bit 3 at
  all. The two sources disagree on bit 3's status and the model
  does not have to choose: the raw written word is STORED (the
  engine derives only SV8/EV8/SH0/ATT and VSTOP), so both readings
  produce identical model behavior. Trigger: any release that
  consumes bit 3; owner: the milestone release flow. Nine-bit
  VSTART/VSTOP; nine-bit HSTART at lores pixel resolution.
- **F-SP4 — the state machine** (node00C8, the release's
  centrepiece): the 18-bit pointer reads TWO control words, which
  the channel writes into POS then CTL ("the pointers write these
  words into SPRxPOS and SPRxCTL"); the CTL write DISARMS the
  comparator (node003F: "writing this address disables sprite
  horizontal comparator circuit"); the channel then waits until
  vpos == VSTART; while active it fetches two words per line — the
  FIRST into SPRxDATA, the SECOND into SPRxDATB (node00C8) — and
  the DATA (A-buffer) write ARMS the sprite (node0040); at
  vpos == VSTOP the next two fetched words go to POS/CTL INSTEAD of
  the data registers (node00BD/00C8) — this is both reuse and
  termination: an all-zero pair (the recommended terminator) loads
  VSTART=0, and "if the VSTART value ... is lower than the current
  beam position, this sprite will not be reused in this display
  field" (node00BD). VSTOP−VSTART = 0 → no output; the next pair
  becomes control (node00C8).
- **F-SP5 — VSTOP semantics:** "the line AFTER the last displayed
  row" (node00BB); height = VSTOP − VSTART.
- **F-SP6 — enable** (node0170 Table 7-6): SPREN = DMACON bit 5
  under the DMAEN master gate; "when you enable sprite DMA for one
  sprite, you enable DMA for all the sprites" (node00C2). DMA
  disabled mid-display repeats the last-fetched line (node00BE) — a
  Denise-side observable, deferred with the display.
- **F-SP7 — pointers** (node0041/00BF/00C0): 18-bit, BPLxPT's exact
  composing shape (PTH high 3 bits, PTL low 15, bit 0 ignored —
  word aligned); DYNAMIC (incremented by the channel); "must be
  initialized by the processor or Copper every vertical blank time".
- **F-SP8 — reuse** (node00C4): a channel is reusable within one
  field; the bottom line of one usage and the top of the next must
  be separated by ≥ 1 scan line, "because only two DMA cycles per
  horizontal scan line are allotted to each of the eight channels" —
  the manual's own corroboration of two-slots-per-channel-per-line.
- **F-SP9 — manual mode** (node00C7/0040): write DATB then DATA
  (DATA arms); CTL write disarms; POS write moves the sprite
  horizontally at any time; works even with SPREN off. The output
  side is Denise's; the register/armed-state semantics are this
  release's.
- **F-SP10 — the manual's own worked vectors** (node00BD/00C4/00C6/
  02D2, satisfying B-i for the encodings by the sources' own worked
  examples): the spaceship at V=65,H=128 encodes as `$6D60,$7200` —
  VSTART $6D = 109 = 65+44 (the NTSC window offset, node00B3),
  HSTART = 192 = 128+64 (node00B2) with SH8-1 = $60 and SH0 = 0,
  VSTOP $72 = 114 = 109+5 lines; the attached copy flips only ATT
  (`$7280`); the reuse example's second structure `$8080,$8D00`;
  sprite_display.asm enables `DMACON = $83A0`
  (SET|DMAEN|BPLEN|COPEN|SPREN), parks unused channels on a NULL
  sprite of one all-zero longword (the FORM is node02D2's own —
  N-6; node00C2 states the REQUIREMENT: "all eight sprite pointers
  must be initialized to either a real sprite or a safe null
  sprite", "an uninitialized sprite could cause spurious sprite
  video"), and rewrites all eight pointers from the Copper list.
- **F-SP11 — deferred Denise-side semantics, named:** serial output
  and horizontal comparison display, colors 16-31 and tables
  4-6/4-7, attach COLOR interpretation, sprite priority (fixed,
  0 highest), playfield priority interaction (PF2PRI), collision
  (CLXCON/CLXDAT), the DMA-off vertical bar. ATT and all register
  VALUES are stored now; their video meaning arrives with Denise.
- **F-SP12 — SRC-1 CONFRONTED (the row's trigger fires; B-ii/B-iii
  applied).** The apparent conflict — node0089 "DDFSTRT = $0030 ...
  will disable sprite 7" vs the R0410 derivation "the window
  overlaps TWO sprites' slots" — DISSOLVES by parameterizing over
  BPU: a lores 8-CCK unit at masked-clamped start $30 claims plane
  cells inside $30-$37, and WHICH odd cells it claims depends on
  the plane count; at low depth only the highest cells are claimed
  (sprite 7's slots, under the in-order assignment I-9 below), and
  each added plane reaches further down into sprite 6's. node0089
  (a horizontal-scrolling example, depth unstated) states the
  minimal case; node012B's "one or more of the highest-numbered
  sprites, especially with scrolling" states the general law, and
  node0088's own NOTE — "Fetching an extra word for scrolling will
  disable some sprites" — CORROBORATES THE LAW'S SHAPE (a scrolling
  fetch disables sprites at all) without discriminating WHICH
  sprites, and is NOT counted (the re-attempt's C-26: B1's founding
  defect was upgrading abstentions, and this record does not repeat
  it); the derivation plus node0089 carry the resolution, and the
  two primary statements resolve WHAT. The exact steal sets per
  BPU/mode are Gate 1's derivation from R0410's frozen fetch
  pattern (one spelling, no second table). Authority: our own
  frozen grid + fetch engine (checked data) resolve WHERE; the two
  primary statements resolve WHAT; no counting was used.
- **F-SP13 — I-9, the per-sprite slot order (interpretation,
  numbered):** Figure 6-9's resolution never showed individual
  indices (H-5, R0395); the region and count are sourced, the
  ASSIGNMENT sprite 0 → lowest pair … sprite 7 → highest pair
  ($35,$37) is an interpretation — CORROBORATED by node0089
  (DDFSTRT $30 steals from the TOP of the region and disables
  sprite 7, not sprite 0) and by audio's precedent ("channels 0-3
  in order"). Register row at freeze: owner the milestone release
  flow; trigger hardware evidence or a legible re-read of Figure
  6-9 at that region.

- **F-SP14 (rev 2, the reviewer's C-5) — the reset-value search,
  SHOWN.** The sweep above could not have found a sprite-register
  reset statement (it was keyed on "sprite" and the register
  names); the node that would carry one is node0171 ("Reset and
  Early Startup Operation") — READ for this revision: it is SILENT
  on custom-register reset state. The corpus sweep in A-i's own
  shape (N-10, executed by the blind reviewer and adopted here):
  `power up|power-up|power on` across all 745 nodes returns eight
  nodes outside the union — keyboard, disk connector and
  AUTOCONFIG matter, none about custom-register reset. What the sources DO state
  adjacent (protocol A-v): node00C2's "An uninitialized sprite
  could cause spurious sprite video to appear" — the hardware does
  NOT promise a safe reset state — and node0022's "(reset on power
  up)" as the manual's own phrasing where it DOES state one
  (BPLCON0's LACE row). The sprite registers therefore fall under
  CC-13's already-decided reasoning (DMACON reset-0: genuine
  silence, convention supplies zero) rather than under a source;
  the CIA $FFFF precedent (node0153) was the cautionary tale
  checked for, and no analogue exists here.

## Scope handed to Gate 1

Agnus-side sprite DMA only: the eight-channel state machine on the
fixed slots, the 48 registers (pointers composing; POS/CTL/DATA/DATB
stored with their arm/disarm semantics), SPREN gating, bitplane
precedence over sprite slots (the SRC-1 derivation), reuse and
termination, NULL-storage bench posture. NO arbiter change (odd
slots were never CPU-eligible), NO trace change (sprites deny
nobody), NO Denise output. New ADR (ADR-0028): genuinely new
architecture — Gate 2 independent review before freeze (R0398),
Gate 3 escalation per rule 13.
