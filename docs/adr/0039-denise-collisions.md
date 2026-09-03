# ADR-0039 — Denise, part 3: collision detection (CLXCON / CLXDAT)

- **Status:** **Proposed** — Gate 1 draft 2026-09-03; **Gate 2 attempt 1
  (blind Opus, `releases/R0429_Denise_Collisions/docs/gate2_review_attempt1.md`)
  returned FAIL with bounded remediation — two blockers B1–B2 (the D5
  site list enumerated not swept; the reset-state consequence never
  turned into a number), ten conditions C1–C10, the mechanism D1–D4
  endorsed — all applied in this revision, marked "*Gate 2 attempt 1:
  Bn/Cn/On*"**; awaiting the fresh blind attempt 2 and Francesco's
  ratification (Manifest §4.1, §6.3).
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
  (C-DS4's open question — does the window matter for collision — is
  decided by C-CX1; the presence R0428 records per period is consumed
  here as the period's LOCAL value inside `den_tick`, before it is
  stored — the `den_spr` buffer itself keeps its §21.3 publication role
  and gains no in-machine reader, *C6*; ADR-0038 D5/D7/D9 annotated in
  place); ADR-0037 D2's register-table row ("$098 CLXCON, $00E CLXDAT —
  UNCHANGED, R0429"), D5 (Annex A.1 condition 1, "held open by this
  release", discharged — from the period's planar code, the same value
  `den_code` stores, *C6*) and D9's deferral row (*C7*), all annotated in
  place; ADR-0026's Future-implications line naming R0429 (annotated,
  *C7*); **ADR-0031 Decision 6** (*C1* — not D9: D6 is the registers
  decision that created the READ_EFFECT class for DSKBYTR; D9 is its
  deferrals) gains the class's second member (annotated: DSKBYTR is no
  longer the only row). ADR-0015/0026/0036: not touched (no bus, no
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

Reset 0 (C-CX4). **Declared inside the Denise block, AFTER `den_hist`**
(*B2*): `test_timing_master_clock.c`'s R0427-era determinism assertion
compares the struct's pre-R0427 PREFIX up to `offsetof(am_chipset_t,
den_hist)`; a field declared before it would break that frozen
assertion for a reason no reader would connect to collisions. No
per-period buffer is added: the inputs are the period's LOCAL values
inside `den_tick` — the planar `code` R0427 computes and the `present`
byte R0428 computes — consumed before they are stored into `den_code`/
`den_spr` (*C6*: the buffers keep their publication role and gain no
in-machine reader; the values are identical). Growth: 4 bytes of
payload; the struct figure is the COMPILER's, written at both sites
that carry it — `src/hal/rpi4/main.c`'s `_Static_assert` and
`src/hal/rpi4/mmu.h`'s prose figure (*C9*; 1,318,984 today).

### D2 — Registers

| offset | register | class | effect |
|---|---|---|---|
| $098 | CLXCON | WRITE | `clxcon` := value; Copper-writable (≥ $80, F-CX4) |
| $00E | CLXDAT | READ_EFFECT | returns `clxdat`, then `clxdat` := 0 — "This address reads (and clears)" (F-CX3); `am_chipset_custom_read_effect` gains a second accepted select (its DSKBYTR-only guard becomes a two-case switch). The Copper cannot reach it because `cop_move_allowed` refuses EVERY offset below $040 (*C5* — the mechanism is the offset gate, not the class; node0060's "*" is the SOURCE fact the gate reproduces, and the OCS map happens to keep every read row below $040) |

A CLXDAT read is the machine's second read with a side effect
(DSKBYTR's precedent, ADR-0031 Decision 6's class); the same
const/non-const split applies: `am_chipset_custom_read` never touches
it. (*O2*: any bus read of $DFF00E clears the register — a debugger or
trace instrument that reads custom registers through the bus would
consume collisions; DSKBYTR's existing exposure, not a new one; the
const path is the ownership-respecting way to inspect.)

### D3 — The evaluation, per hires period, inside `den_tick` after `den_sprites`

For the period, with `code` (R0427's six-bit planar code — 0 in the
border), `present` (R0428's eight presence bits — each channel's own
code ≠ 0) and `in_window` already computed:

1. **Only inside the window (C-CX1) — a convention over a SILENCE
   (*C2*).** If not `in_window`: nothing is set. node015B's "on the
   screen" qualifies its DISPLAY sentence, not its collision sentence,
   which carries no window qualifier; what supports the rule is that
   the playfield operands are structurally absent in the border
   (R0427's `code` = 0 there), that no object is DISPLAYED there
   (node006F — a statement about display, not detection), and that the
   narrower rule is chosen with a hardware trigger. It answers the
   question ADR-0038's C-DS4 left open.
2. **Playfield presence (F-CX2, F-CX3).** For the ODD planes (1, 3, 5):
   pf1 := AND over each plane i with ENBPi set of (code bit i−1 ==
   MVBPi); vacuously TRUE with no odd plane enabled ("collisions will be
   continuous"). Likewise pf2 over the EVEN planes (2, 4, 6). Note this
   is NOT R0427's colour code: a plane above BPU contributes 0 through
   the masked code, and the display mode (single, dual, HAM, EHB) plays
   no part — "collision detection does not change when you select
   either single- or dual-playfield mode" (node015C). That a plane above
   BPU never matches MVBP = 1 is a consequence of R0427's BPU-masked
   code, NOT a corpus statement (node015C says "the actual bits present"
   and never says whether a plane outside BPU has bits present) —
   convention **C-CX6** (*C4*), R0427's C-DN3 family, hardware trigger.
   The evaluation is PRE-PRIORITY (*O1*): a sprite hidden behind a
   playfield still collides — "attempt to overlap", not "is displayed" —
   and the model does so by construction because `present` is written
   before the resolver.
3. **Pair presence (F-CX5).** For pair k = 0..3: sp_k := present bit 2k
   OR (ENSP(2k+1) AND present bit 2k+1) — the even sprite always, the
   odd one only if enabled. **Attachment plays no part** (convention
   **C-CX7**, *C3*): no source relates ATT to collision, so an attached
   pair's channels count by their OWN bits under the same ENSP rule —
   the only reading that does not invent a second meaning for ENSPx;
   hardware trigger.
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
| C-CX6 | a plane above BPU has no "bits present" for collision (R0427's masked code; C-DN3's family) (D3) | hardware capture of a collision against a plane outside BPU whose latch holds data |
| C-CX7 | attachment does not alter collision: each channel by its own bits under ENSP (D3) | hardware capture of an attached pair against a playfield with ENSP clear |

**Register rows (*C10*):** this release CLOSES the live register's
C-DS4 row (its trigger "R0429's Gate 0 decides the window question" —
decided by C-CX1) and the "F-SP11 after R0428" row (CLXCON/CLXDAT
claimed by D2 — the list is complete); it OPENS C-CX1, C-CX2, C-CX3,
C-CX4, C-CX6, C-CX7 with the owners and triggers above, and the two
standing facts of the Consequences (the reset-state `$0001`; no
early-out on the continuous path).

C-CX5 of the record (odd/even split whatever DBLPF) is sourced, not
conventional, and is D3 step 2.

### D5 — Gate 3 bounds and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`), bounds exhaustive:

- `include/aminds/am_chipset.h`: the two scalars; the CLXCON field macros
  (ENSP shift, ENBP shift, MVBP mask) and the CLXDAT bit names; the two
  selects in the custom enum; the release chronicle's R0429 entry;
- `src/machine/am_chipset.c`: reset lines; the two decode rows (WRITE,
  READ_EFFECT); the CLXCON write case; `am_chipset_custom_read_effect`'s
  guard becomes a switch with the CLXDAT case (read-and-clear) — the
  "A select this entry point does not own" comment edited is the
  READ-EFFECT guard's, NOT the strobe default's twin (*O4*); one static
  helper `den_collide(...)` called from exactly one site in `den_tick`,
  immediately after `den_sprites`; the swept claim sites (below);
  nothing else — `den_sprites`, `den_colour`, `bpl_tick`, `spr_tick`,
  `blt_tick`, the accessor: untouched;
- `src/machine/am_memory.c` (*B1* — absent from the Gate 1 draft's
  bounds): NO code change (its READ_EFFECT dispatch is class-driven),
  but its two comment blocks describe the route as DSKBYTR's alone —
  reworded to name the class's two members;
- `src/hal/rpi4/main.c`, `mmu.h`: the `sizeof(am_machine_t)` figure (the
  compiler's);
- `tests/machine/test_denise_collisions.c` (new, in CMake and `verify`);
  `tests/check_denise_structure.sh` extended with `den_collide`'s single
  site and the two reset lines;
- **the claim sites R0429 falsifies — SWEPT, not enumerated (*B1*: the
  Gate 1 draft's list disposed of a site that did not exist and missed
  two live assertions). The sweep:**
  `LC_ALL=C /bin/grep -rn -a -i -E "clxcon|clxdat|collision|R0429|READ_EFFECT" src include tests tools docs/adr`
  plus a read of every function-header reads/writes comment in the
  Denise block (the R0428 lesson). Every hit, with its disposition:
  **live assertions (edited — claim corrections, scope unchanged):**
  `tests/machine/test_denise_playfield.c` — the "FIVE NEIGHBOURS STAY
  UNCLAIMED" check requires `$098`/`$00E` to decode CLASS_NONE and reads
  `$00E` as the placeholder / writes `$098` as inert: it goes RED on the
  first build; it becomes the THREE ECS neighbours + `$1F6`, with
  `$098`/`$00E` moved to a positive assertion (decode WRITE /
  READ_EFFECT) — this file IS edited, in that one check only;
  `tests/machine/test_denise_sprites.c` — the "collision stays
  unclaimed" check (`bus_read16(CLXCON) == bus_read16(CLXDAT)` under a
  PLACEHOLDER message) would stay GREEN while false (a wrong-direction
  read of `$098` and an unset `clxdat` both read 0): turned positive
  (the write lands in `clxcon`; `$00E` reads and clears) — this file IS
  edited, in that one check only; `tests/machine/test_sprite_dma.c` —
  the header's "Collision alone still does not exist (F-SP11's fourth
  element, R0429)" → claimed (witness site). **Comment sites
  (reworded):** `am_chipset.c` — the decode-table comments "CLXCON and
  CLXDAT stay on the placeholder" / "keep the window's placeholder until
  the display release decides them" → claimed; the DSKBYTR row comment
  "the table's first READ_EFFECT row — the only" → "the first of two";
  R0418's port-rows comment "the corpus's only 'read and clear' is
  CLXDAT $00E, which is not ours" → dated to R0418 with "(claimed at
  R0429)" appended; the read-effect guard's "A select this entry point
  does not own" → the two-case contract; `den_colour`'s header "so R0429
  needs the planar form" → present tense; `den_sprites`'s STEP 2 body
  comment "that choice is R0429's to make" → "made by ADR-0039 D3"; the
  Denise block header's reads/writes sentences → extended;
  `am_chipset.h` — the class enum's READ_EFFECT comment (described
  entirely in DSKBYTR's terms) → two members; the "pure-Denise CONTROL
  register … CLXCON/CLXDAT stay absent until R0429" sentences → claimed;
  the `den_code`/`den_spr` doc lines ("what R0429's collisions will
  read") → present tense and the local-value precision of C6; the
  accessor's "R0429's collision logic runs INSIDE the machine and reads
  `den_spr` directly" → "reads the period's presence inside `den_tick`"
  (*C6*); `am_memory.c`'s two READ_EFFECT comment blocks → two members.
  **Dated history, left as written with the reason** (ADR-0038's
  chronicle precedent): the header's R0427/R0428 chronicle entries
  naming R0429 as future. **`docs/adr/` hits** (*C7*): ADR-0037 D2's
  row, D5's A.1 disposition, D9's deferral row and Future implications;
  ADR-0038's Amends, Context, D1 (`den_spr`'s purpose), D3 step 2, D5,
  D7, C-DS4's row and Future implications; ADR-0026's Future
  implications line; ADR-0028 D6's R0428 annotation ("CLXCON and CLXDAT
  stay deferred to R0429") — each annotated in place, dated, never
  rewritten;
- ADR annotations in place, every target named (*C7*): ADR-0028 D6
  (F-SP11 closed); ADR-0037 D2 (the table row), D5 (A.1 condition 1
  discharged — from the period's code, the value `den_code` stores), D9
  (the deferral row), Future implications; ADR-0038 Amends/D1/D3/D5/D7,
  the C-DS4 row (answered by C-CX1), Future implications; ADR-0026's
  Future-implications line; ADR-0031 Decision 6 (the class's second
  member).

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
6. **Copper:** a Copper MOVE to $00E changes nothing — refused by
   `cop_move_allowed`'s below-$040 gate (*C5*: the message names the
   offset gate, not the class); a MOVE to $098 lands in `clxcon`.
7. **Window (C-CX1):** two sprites overlapping in the border: no bit;
   the same overlap inside the window: bit 9.
8. **Hires:** a hires plane pattern against a lores sprite: the bit set
   where any of the sprite pixel's two periods matches.
9. **Invariance, as four checkable claims (*B2*):** (i)
   `test_timing_master_clock.c`'s prefix memcmp up to
   `offsetof(am_chipset_t, den_hist)` still holds over 100 NOP steps and
   `den_units` is still 880; (ii) **`clxdat` == $0001 immediately after
   `am_machine_reset` on an unprogrammed machine** — reset leaves
   DIWSTRT = DIWSTOP = 0, which is an OPEN window (HSTART 0, HSTOP 256,
   VSTART 0, VSTOP 256 by the V8 = ¬V7 rule), CLXCON = 0 disables every
   plane, so PF1–PF2 is "continuous" from reset's own twenty colour
   clocks — and still exactly $0001 after 100 NOP steps (no other bit
   can set with no sprite armed); (iii) two machines driven by the same
   script are byte-identical after a PAL frame (`test_ports.c`'s
   whole-chipset idiom keeps passing because both accumulate the same
   bit); (iv) the only pre-R0429 suites edited are the three D5 names,
   each in the one assertion D5 names.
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
- **An unprogrammed machine's CLXDAT reads $0001 from reset onward
  (*B2*):** its window is OPEN at reset (DIWSTRT = DIWSTOP = 0 gives
  HSTART 0 … HSTOP 256, VSTART 0 … VSTOP 256), CLXCON = 0 disables every
  plane, so PF1–PF2 is "continuous" and bit 0 is set during reset's own
  twenty colour clocks; nothing else can set with no sprite armed. Like
  R0427's "the tick is no longer a no-op", a standing fact for any
  whole-chipset memcmp across time; rowed in the register.
- **No early-out on the continuous path (*O3*):** the all-disabled case
  is a fidelity requirement, not a degenerate one; the per-period cost
  (a dozen bit operations × ~908 periods per line) is the same order as
  R0427's tap and is accepted under §7.3 — recorded so nobody later
  "optimises" it away.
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
