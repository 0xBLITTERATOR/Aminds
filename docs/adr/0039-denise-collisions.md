# ADR-0039 — Denise, part 3: collision detection (CLXCON / CLXDAT)

> **Implementation amended in place 2026-09-08 by ADR-0051 (R0443, ratified) —
> IMPLEMENTATION ONLY, no decision or convention changed.** `den_collide`
> applies this ADR's collision rules via a precomputed LUT
> (`hits = hits_lut[(cpf_lut[code]<<4) | sp_lut[present]]`, the tables derived
> from the plane/sprite/combination logic below and rebuilt eagerly on every
> `clxcon` change including reset) instead of a per-pixel branchy computation.
> CLXDAT is bit-identical at every colour clock; this ADR's decisions,
> conventions (C-CX1..C-CX8, F-CX2..F-CX5), the window rule and the
> unprogrammed-CLXDAT=$0001 fact are unchanged. Rationale: `den_collide` was
> measured ~50% of the model run (Q-DN-COST). See ADR-0051.

- **Status:** **RATIFIED by Francesco, 2026-09-04** **Annotation (R0580), ratified with R0580 by Francesco 2026-12-04 ("a: ratifico (Recommended)"): C-CX1's window is ADR-0037 A3's (flip-flop, vertical carry, gate); the reset window is closed, so CLXDAT reads $0000 after reset (was $0001); no decision of this ADR re-decided; see the end of this document.** — his reply
  "continua" to the ratification summary that presented this ADR as the
  only pending decision after attempt 3's PASS WITH CONDITIONS (the
  same form as his ADR-0037 and ADR-0038 ratifications; recorded
  verbatim so the reading is his to correct). **Gate 3/4 annotations
  (2026-09-04, rule 14, in place — this ADR is ratified and is not
  rewritten):** the re-run sweep returned 872 hits, not the 378 recorded
  beside the command (attempt 3's C3 widened the terms after the count
  was taken; every listed site exists; D-1); a THIRD false-positive
  family, the CPU addressing-mode sense of "side effect" (ADR-0019's
  subject, ADR-0017, ADR-0011, `tools/vecquery_sideeffect.py`), dismissed
  with its reason (D-2); eight residual hits dispositioned and left as
  written in the notes (D-3, incl. ADR-0022's dated "second citizen"
  amendment); renderings R-1–R-6, the load-bearing one R-5: a bus read of
  $DFF00E is several colour clocks long and cannot bracket one, so
  obligations 2 and 8 open with a bus clearing read and bracket each
  measured colour clock through `am_chipset_custom_read_effect` untimed
  — the only rendering under which "the period's own result, not
  accumulation" is satisfiable; R-6: `am_machine_init` does not run
  reset's twenty colour clocks (`clxdat` 0), `am_machine_reset` does
  ($0001), which is what obligation 9(ii) says. Full account:
  `releases/R0429_Denise_Collisions/docs/gate3_implementation_notes.md`.
  Gate 3 ran on Opus within D5's bounds. History: Gate 1 draft
  2026-09-03; **Gate 2 attempt 1
  (blind Opus, `releases/R0429_Denise_Collisions/docs/gate2_review_attempt1.md`)
  returned FAIL with bounded remediation — two blockers B1–B2 (the D5
  site list enumerated not swept; the reset-state consequence never
  turned into a number), ten conditions C1–C10, the mechanism D1–D4
  endorsed — all applied in this revision, marked "*Gate 2 attempt 1:
  Bn/Cn/On*"**; **Gate 2 attempt 2 (blind Opus, `gate2_review_attempt2.md`)
  returned FAIL with bounded remediation — two blockers B1–B2 (the sweep
  still incomplete; the $0001 fact not propagated to the frozen suites
  and to four oracles), seven conditions C1–C7, the mechanism verified
  in every particular incl. the $0001 reset state by probe — all applied,
  marked "*Gate 2 attempt 2: Bn/Cn/On*"**; **Gate 2 attempt 3 (blind
  Opus, `gate2_review_attempt3.md`): PASS WITH CONDITIONS — zero
  blockers, eleven conditions C1–C11, all applied and marked "*attempt 3
  Cn*"; attempt 2's items verified closed item by item; the sweep, the
  fifteen bits, the $0001 reset state and the Copper gate re-derived
  independently.** Ratified as above (Manifest §4.1, §6.3).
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
in-machine reader; the values are identical wherever ADR-0037 D3 step
6's bound guard admits the store — which it always does, the guard being
the declared-unreachable one — *attempt 2 C7*). Growth: 4 bytes of
payload; the struct figure is the COMPILER's, written at both sites
that carry it — `src/hal/rpi4/main.c`'s `_Static_assert` and
`src/hal/rpi4/mmu.h`'s prose figure (*C9*; 1,318,984 today).

### D2 — Registers

| offset | register | class | effect |
|---|---|---|---|
| $098 | CLXCON | WRITE | `clxcon` := value; Copper-writable (≥ $80, F-CX4) |
| $00E | CLXDAT | READ_EFFECT | returns `clxdat`, then `clxdat` := 0 — "This address reads (and clears)" (F-CX3); `am_chipset_custom_read_effect` gains a second accepted select (its DSKBYTR-only guard becomes a two-case switch). The Copper cannot reach it because `cop_move_allowed` refuses EVERY offset below $040 (*C5* — the mechanism is the offset gate, not the class; node0060's "*" is the SOURCE fact the gate reproduces; every read row the OCS model CLAIMS lives below $040 — node0060's one read row above it, DENISEID `~07C`, is ECS and unclaimed, *attempt 2 C2*) |

A CLXDAT read is the machine's second read with a side effect
(DSKBYTR's precedent, ADR-0031 Decision 6's class); the same
const/non-const split applies: `am_chipset_custom_read` never touches
it. (*O2*: any bus read of $DFF00E clears the register — a debugger or
trace instrument that reads custom registers through the bus would
consume collisions; DSKBYTR's existing exposure, not a new one; the
const path is the ownership-respecting way to inspect.)

### D3 — The evaluation, per hires period, inside `den_tick` after `den_sprites`

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) — a SECOND
> NAMED CALL SITE, re-decided rather than evaded.** `den_collide` is now
> called from exactly TWO sites, both inside Denise: `den_tick`'s
> per-period tail, after `den_sprites` (this decision's ordering reason,
> unchanged and still checked), and `den_quiet_run`, ONCE PER RUN with
> `code = present = 0` by construction. In the quiet run the ordering
> reason is VACUOUS — no sprite phase runs — and the OR is idempotent
> over an operand that depends only on `clxcon`, which cannot change
> inside a run because a CLXCON write is a flush. Check 12's expected
> site list and its own sed whitelist both name `den_quiet_run`; check 14
> (`clxdat` has exactly two writers) is UNTOUCHED, because the quiet run
> ORs through `den_collide` and never writes `clxdat` itself. And C-CX3's
> "as of the end of the last completed colour clock" is preserved by
> making the CLXDAT read a flush site: every pending clock IS a completed
> clock. See ADR-0054 D2/D3.


For the period, with `code` (R0427's six-bit planar code — 0 in the
border), `present` (R0428's eight presence bits — each channel's own
code ≠ 0) and `in_window` already computed:

*[Annotation (R0580): the window of step 1 is ADR-0037 A3's — N1 and N4 at the end of this document.]*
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
   cpf1 := AND over each plane i with ENBPi set of (code bit i−1 ==
   MVBPi); vacuously TRUE with no odd plane enabled. Likewise cpf2 over
   the EVEN planes (2, 4, 6). The corpus states only the ALL-disabled
   case ("collisions will be continuous"); the per-playfield vacuous
   case — ENBP1 alone leaves PF2 present everywhere, so bits 5–8 fire
   wherever a sprite is — is a DERIVATION from node0026's "Playfield 1
   is all odd-numbered ENABLED bitplanes" plus the AND structure,
   labelled as convention **C-CX8** (*attempt 3 C10*). (Spelled
   cpf1/cpf2 — *attempt 2 O3*: `den_tick` already has `pf1`/`pf2` for
   `den_colour`'s dual-playfield codes, a different thing.) Note this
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
4. **The bits (F-CX3).** `clxdat` |= bit 0 if cpf1 ∧ cpf2; bits 1–4:
   cpf1 ∧ sp_k for k = 0..3; bits 5–8: cpf2 ∧ sp_k; bit 9: sp_0 ∧ sp_1; 10: sp_0
   ∧ sp_2; 11: sp_0 ∧ sp_3; 12: sp_1 ∧ sp_2; 13: sp_1 ∧ sp_3; 14: sp_2 ∧
   sp_3; bit 15 never.

Every period is evaluated (hires periods included): a "pixel position"
is the playfield's finest pixel; a sprite's lores pixel spans two
periods and is present in both (F-CX6 e). The evaluation is pure —
reads the period's values, writes `clxdat` only — and its position after
`den_sprites` makes the sprite presence of the same period available
(D6 of ADR-0038: `den_sprites` is the one site that computes it). A bit
set in a period is readable from the next CPU access (C-CX2). **The
ordering of a CPU read against collisions is quantised to the colour
clock (C-CX3 as restated by *attempt 3 C2*):** `den_tick` evaluates a
colour clock's four periods atomically and every CPU access lands after
the whole tick, so a read of CLXDAT sees the bits as of the end of the
last completed colour clock and clears them there — never mid-clock.
Real Denise sets bits per pixel and a read falls at a pixel position;
this is a disclosed divergence of granularity, not a race (the Gate 1
wording "a later overlap in the same colour clock" described a scenario
the architecture forecloses).

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3, applied in place
> — this ADR is ratified and is not rewritten).** D3's per-period
> evaluation gains, INSIDE `den_collide` and after the `in_window` test,
> the CLOSED FORM of the `code == 0 && present == 0` case:
>
> ```c
> hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
>          & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u)
>        ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
> ```
>
> It is **not a gate but a simplification of the same function**: it
> runs whether or not either quiescence flag is set, and it computes the
> SAME answer the six-plane loop, the four pair tests and the fifteen
> ORs compute for those operands. The derivation is D3's own: with
> code = 0 every plane bit is 0, so the loop clears cpf1/cpf2 exactly
> for the enabled planes whose MVBP bit is 1, and `cpf1 && cpf2` is
> therefore true iff no CLXCON-enabled plane has its match value set;
> with present = 0 every `sp[k]` is false, so no sprite row can
> contribute. There is still ONE `hits` variable and ONE store at the
> end, so check (14)'s two-writers count is untouched, and the named
> constants keep 6 and 0x3F to one spelling each (Gate 2 attempt 2's
> C-10). Gate 3 walks all 4,096 ENBP/MVBP combinations against the rule
> computed independently from node0025 and node0026 in the test's own
> words.

### D4 — Conventions (owner R0429/this ADR; trigger)

| id | convention | trigger |
|---|---|---|
| C-CX1 | collisions register only where the display window is open; sprite–sprite overlap in the border does not (D3) | hardware capture of two sprites overlapping in the border *[Annotation (R0580): "the display window" is ADR-0037 A3's (N1, N4); trigger also covers WinUAE's border convention, dissent, not adopted.]* |
| C-CX2 | a bit is set in the period the overlap occurs and readable from the next CPU access (D3) | hardware trace |
| C-CX3 | collision/read ordering is quantised to the colour clock: a CPU read sees and clears the bits as of the end of the last completed colour clock, never mid-clock — a disclosed divergence of granularity from per-pixel hardware (D3; *attempt 3 C2*) | a hardware trace showing a CLXDAT read landing between two pixel positions of one colour clock |
| C-CX4 | reset: CLXCON = CLXDAT = 0 (D1) | a source stating otherwise |
| C-CX6 | a plane above BPU has no "bits present" for collision (R0427's masked code; C-DN3's family) (D3) *[ADR-0037 Amendment A2 (R0556), RATIFIED 2026-11-08: with D-A2, planes 5 and 6 are within the shown count in lores BPU = 7, so they are present for collision (a hypothesis, pinned by a test)]* | hardware capture of a collision against a plane outside BPU whose latch holds data |
| C-CX7 | attachment does not alter collision: each channel by its own bits under ENSP (D3) | hardware capture of an attached pair against a playfield with ENSP clear |
| C-CX8 | a playfield with NO enabled planes is vacuously present on its own (the per-playfield reading of the all-disabled rule — a derivation from node0026's "enabled" plus the AND) (D3) | a hardware capture with one playfield's planes enabled and the other's all disabled |

**Register rows (*C10*, *attempt 2 C3/C4*):** this release ANSWERS the
live register's C-DS4 row's trigger ("R0429's Gate 0 decides the window
question" — decided by C-CX1) and RE-ROWS C-DS4 as the live convention
it remains (presence per channel, attach or not — obligation 3 tests it),
with a hardware trigger (a capture of an attached pair's presence under
collision) and the milestone release flow as owner; it CLOSES the
"F-SP11 after R0428" row (CLXCON/CLXDAT claimed by D2 — the list is
complete); it OPENS C-CX1, C-CX2, C-CX3, C-CX4, C-CX6, C-CX7, C-CX8 with
the owners and triggers above, and rows the two standing facts of the
Consequences in the register's own idiom for such facts — "trigger:
none — a standing fact any future whole-chipset memcmp across time must
respect; owner: the milestone release flow" — for the reset-state
`$0001`, and "trigger: none — a fidelity requirement; owner: the
milestone release flow" for the no-early-out rule.

C-CX5 of the record (odd/even split whatever DBLPF) is sourced, not
conventional, and is D3 step 2. **C-CX1 and Annex A.1's "rectangle
test" (*attempt 3 C11*):** A.1 forbids REPLACING the bit test with a
bounding-box test; C-CX1 GATES a bit-exact test by the display window —
the test itself stays pixel-exact planar overlap; the two are not in
conflict.

### D5 — Gate 3 bounds and Gate 4 obligations

>
> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified).** Check 12
> is re-decided from one call site to TWO NAMED ones (see D3 above);
> checks 13 and 14 are unchanged. The `clxcon`/`clxdat` declaration rule
> this decision recorded — new Denise state is declared AFTER `den_hist`
> so the prefix determinism memcmps keep their meaning — is followed by
> R0446's own pending-run and landing-log fields, for the same reason and
> with the same wording at the declarations. See ADR-0054 D1.


Gate 3 (Opus, `gate-new-mechanism-implementation`) — bounds complete as
of HEAD 1df446f and re-derived at Gate 3 by re-running the recorded
sweep (*attempt 3 C8*):

- `include/aminds/am_chipset.h`: the two scalars; the CLXCON field macros
  (ENSP shift, ENBP shift, MVBP mask) and the CLXDAT bit names; the two
  selects in the custom enum; the release chronicle's R0429 entry;
- `src/machine/am_chipset.c`: reset lines; the two decode rows (WRITE,
  READ_EFFECT); the CLXCON write case; `am_chipset_custom_read_effect`'s
  guard becomes a switch with the CLXDAT case (read-and-clear) — the
  "A select this entry point does not own" comment edited is the
  READ-EFFECT guard's (inside `am_chipset_custom_read_effect`), not the
  strobe default's nor the beam read's — three such comments exist
  (*O4*, *attempt 2 C6*); one static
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
- **the claim sites R0429 falsifies — SWEPT (*attempt 1 B1; attempt 2
  B1* completed it). The sweep, run at HEAD 8f57918 and to be RE-RUN at
  Gate 3 before the edits:**
  `LC_ALL=C /bin/grep -rn -a -i -E "clxcon|clxdat|collision|R0429|READ_EFFECT|DSKBYTR|read.and.clear|side.effect" src include tests tools docs/adr`
  (*attempt 3 C3* widened the terms: claims about the READ_EFFECT class
  phrased as "read and clear" / "side effect" / DSKBYTR were invisible
  to the first list) — and, as a standing rule in the R0428 lesson's
  shape, **every function whose body this release edits has its own
  header comment re-read, whether or not the sweep matched it.** The
  first command's 378 hits (*Gate 3 D-1: the WIDENED command returns 872
  at HEAD 4fe271c — the count below is the first command's; the third
  family D-2 names, the addressing-mode "side effect", accounts for the
  bulk of the difference*): 84 in this ADR (the record lives under
  `releases/`, outside the swept paths — *C7*; the live register's 22
  hits are the C-DS4/F-SP11 rows D4 owns, a decision not a gap); **168
  in one false-positive family, the CPU/dispatch sense of "collision"** (`am_cpu.h`,
  `am_cpu.c`, the `test_cpu_*` suites incl. `test_cpu_dispatch_index.c`
  and `test_cpu_move_matrix.c`, `test_chipset_slot_grid.c`, `am_bus.h`,
  `test_machine_skeleton.c`, ADR-0015, ADR-0018 — opcode/dispatch
  collisions, dismissed as a family); the remaining 126 dispositioned
  here. Plus a read of every function-header reads/writes comment in
  the Denise block (the R0428 lesson). Complete as of that HEAD, not
  "exhaustive" for ever — Gate 3 re-runs the command and dispositions
  any new hit in its notes.
  **Live assertions (edited — claim corrections, scope unchanged; *B2*
  corrected both dispositions):** `tests/machine/test_denise_playfield.c`
  — TWO checks in the "FIVE NEIGHBOURS STAY UNCLAIMED" block: the
  `ecs_clean` decode check (`$098`/`$00E` no longer decode CLASS_NONE →
  RED on the first build) becomes the three ECS neighbours + `$1F6` plus
  a positive decode assertion for `$098` (WRITE) and `$00E`
  (READ_EFFECT); and the check immediately below it, whose
  `bus_read16(REG_CLXDAT) == 0` conjunct is FALSE after R0429 (the group
  composes without writing DIW, so the reset window is open and `clxdat`
  is already `$0001` when the read lands — a probe: 536 periods emitted)
  and whose `bus_write16(REG_CLXCON, $FFFF)` conjunct now programs every
  ENBP and MVBP — reworded to the three ECS registers only, with
  CLXDAT/CLXCON moved to the new suite; `tests/machine/test_denise_sprites.c`
  — the "collision stays unclaimed" check (`bus_read16(CLXCON) ==
  bus_read16(CLXDAT)`) goes RED, not green: the suite's timed bus
  cycles tick Denise before the read (probe: eight periods emitted at
  hpos 1–2, window open), so `$00E` returns `$0001` against `$098`'s
  wrong-direction 0 — turned positive (the write lands in `clxcon`;
  `$00E` reads `$0001` then clears); `tests/machine/test_sprite_dma.c` —
  the header sentence, line-wrapped, "Collision alone still does not
  exist (F-SP11's fourth element, R0429)" → claimed (witness site).
  **Comment sites (reworded):** `am_chipset.c` — the decode-table comment
  "CLXCON and CLXDAT stay on the placeholder" → claimed; the second
  decode-table site, R0427's "FIVE NEIGHBOURING OFFSETS STAY UNCLAIMED"
  block ("$098 CLXCON and $00E CLXDAT are COLLISION, which is R0429's
  (ADR-0037 D9), so they keep the placeholder for one more release and
  not for ever") → claimed (*attempt 2 B1a* — the Gate 1 draft quoted a
  phantom pre-R0427 wording here); the DSKBYTR row comment "the table's
  first READ_EFFECT row - the only class in this enumeration that
  answers a read AND changes the chip while doing it" → TRUE AS WRITTEN
  ("the only" attaches to the class, and DSKBYTR stays the first row in
  table order — *attempt 3 C4*; an optional clarifier "(CLXDAT $00E
  joins at R0429, lower in the table)" may be inserted, the class
  clause kept intact); the four "the FIRST register in this model with
  both a readable value and a read effect" statements (`am_memory.c`,
  `am_chipset.h`'s class comment, `test_disk_dma.c` twice) stay AS
  WRITTEN — true for ever — and only the descriptions of the ROUTE and of
  the class's membership are reworded (*attempt 3 C5*);
  `am_chipset_custom_read_effect`'s own HEADER ("what follows is
  node0193's Table 8-7, field by field, and nothing else") → the class's
  two cases (*attempt 3 C3a* — the function D2 extends); R0418's
  port-rows comment "the corpus's only 'read and clear' is CLXDAT $00E,
  which is not ours" → dated to R0418 with "(claimed at R0429)"; the
  read-effect guard's "A select this entry point does not own" → the
  two-case contract; `den_colour`'s header "so R0429 needs the planar
  form" → present tense; `den_sprites`'s STEP 2 body comment "that
  choice is R0429's to make" → "made by ADR-0039 D3"; the Denise block
  header's reads/writes sentences → extended. `am_chipset.h` — the class
  enum's READ_EFFECT comment (in DSKBYTR's terms) → two members; the
  "pure-Denise CONTROL register … CLXCON/CLXDAT stay absent until R0429"
  sentences → claimed; the `den_code` doc line "is what R0429's
  collisions read" and the `den_spr` doc line → present tense with C6's
  local-value precision; the accessor's "R0429's collision logic runs
  INSIDE the machine and reads `den_spr` directly" → "reads the period's
  presence inside `den_tick`" (*C6*). `am_memory.c`'s two READ_EFFECT
  comment blocks → two members. **Left as written, with the reason:**
  `tests/machine/test_ports.c` — its comment "the corpus's only
  documented 'read and clear' is CLXDAT $00E, which is not ours" and its
  CHECK that POTGOR is not READ_EFFECT: scoped to `$016`, "not ours" =
  not a port register — true for ever (*attempt 2 B1b*);
  `tests/machine/test_disk_dma.c`'s seven-row decode table naming
  DSKBYTR as READ_EFFECT: asserts nothing about the class's cardinality
  — true; the header's R0427/R0428 chronicle entries naming R0429 as
  future — dated history (ADR-0038's chronicle precedent);
  `am_chipset.c`'s SERDATR comment ("deliberately NOT the READ_EFFECT
  class its neighbour DSKBYTR … belongs to") and `den_sprites`'s quoted
  node0157 grouping sentence — true for ever (*C7*). **Suite headers
  edited (*attempt 3 C3b/c*):** `test_denise_sprites.c`'s "WHAT IS
  DELIBERATELY NOT ASSERTED" entry "COLLISION. CLXCON $098 and CLXDAT
  $00E stay on the window's placeholder; R0429 reads den_spr and
  den_code (ADR-0038 D7). This suite asserts that the placeholder is
  still there." → all three clauses corrected (claimed at R0429; the
  period's local presence; the suite now asserts the positive decode) —
  so that file is edited in ONE assertion and ONE header entry;
  `test_denise_playfield.c`'s header "ANY SPRITE PIXEL, PRIORITY OR
  COLLISION. R0428 and R0429 (ADR-0037 D9)" → one clause — TWO
  assertions and ONE header entry in that file. **A second false-positive
  family (*C7*):** ADR-0026's three "collision" hits are F-BP6's
  DMA-SLOT collision (BPLCON1 scroll vs sprite 7), unrelated to CLXDAT —
  dismissed as a family. **`docs/adr/` hits, each annotated in place,
  dated, never rewritten** (*attempt 1
  C7; attempt 2 B1c/d*): ADR-0037 D1's `den_code` row ("what R0429's
  collision logic … read"), D2's register-table row, D5's A.1
  disposition, D9's deferral row, Future implications; ADR-0038's
  Amends, Context, D1 (`den_spr`'s purpose), D3 step 2, D5, D7, the
  C-DS4 row, Future implications; ADR-0026's Future implications line;
  **ADR-0028 D6's R0428 annotation ("CLXCON and CLXDAT stay deferred to
  R0429") AND its C-13 rule — "a pure-Denise CONTROL register with no
  Agnus writer (BPLCON1/2, CLXCON/CLXDAT) stays deferred" and the
  ADR-0033/R0418 amendment block's "BPLCON1/2 and CLXCON/CLXDAT stay
  deferred exactly as before"** — annotated as rule text whose example
  list is now entirely historical (BPLCON1/2 claimed at R0427,
  CLXCON/CLXDAT at R0429; the rule itself — Agnus-written registers are
  modelled when Agnus writes them, pure-Denise controls when a Denise
  release consumes them — stands); ADR-0033 D8's two lines (the quoted
  C-13 clause, inheriting the same annotation; the port-clause exclusion
  of CLXCON/CLXDAT — still true, one clause says so); ADR-0032's
  alternative (D) "SERDATR as READ_EFFECT — rejected" — a class-
  membership statement still true (the class has two members, neither
  SERDATR), one clause says so; ADR-0028's original F-SP11 list and its
  two forward pointers, and ADR-0037's Amends/Ground-truth/Context/D4–D5
  mentions of R0429 — dated forward references, covered by the D6/D5
  annotations already prescribed, left as written (*C7*);
- ADR annotations in place, every target named (*C7*): ADR-0028 D6
  (F-SP11 closed); ADR-0037 D2 (the table row), D5 (A.1 condition 1
  discharged — from the period's code, the value `den_code` stores), D9
  (the deferral row), Future implications; ADR-0038 Amends/D1/D3/D5/D7,
  the C-DS4 row (answered by C-CX1), Future implications; ADR-0026's
  Future-implications line; ADR-0031 Decision 6 (the class's second
  member).

Gate 4 acceptance (white-box, CLXDAT read through the bus so the
read-effect path is exercised):

1. **Continuous (F-CX2):** CLXCON = 0 (all planes disabled): after a
   clearing read of $DFF00E (*attempt 2 B2c* — bit 0 is already set from
   reset), bit 0 sets on the next in-window period whatever BPU is
   (BPU = 0 included: the rule is "any in-window period", not "any
   displayed pixel"); with the window closed for whole lines (DIWSTOP's
   vertical half below the current line) a clearing read is followed by
   $0000 across those lines (C-CX1).
2. **Polarity and enable** (each case preceded by a clearing read):
   ENBP1 with MVBP1 = 1 vs 0 against a plane-1 pattern and a sprite-0
   pixel: bit 1 set exactly where plane 1 matches under a present sprite
   0 (positions bracketed by clearing reads so the period's own result
   is measured, not accumulation); ENBP2/MVBP2 likewise for bit 5 (even
   planes); a plane above BPU never matches its MVBP = 1 (C-CX6).
3. **Pairs and ENSP** (each case preceded by a clearing read): sprite 1
   alone over plane 1: bit 1 clear with ENSP1 = 0, set with ENSP1 = 1;
   sprite-to-sprite bits 9–14 for each pair combination; an attached
   pair's odd channel counts by its OWN bits (C-DS4, C-CX7).
4. **Read-and-clear** (*attempt 3 C1*): with CLXCON programmed so that
   at least one playfield is ABSENT (ENBP1 set, MVBP1 = 1, no plane-1
   bits, no sprite armed — which is what suppresses the continuous bit),
   two consecutive bus reads of $DFF00E: the second returns 0 (the
   second read's own colour clocks set nothing); with CLXCON = 0 the
   second read returns $0001 again — the continuous rule, measured; bits
   set again after further pixels; `am_chipset_custom_read` (the const
   path) never clears it (structural).
5. **Mode independence (node015C):** the same bitplane data with DBLPF
   = 0 and = 1, HAM and EHB: identical CLXDAT.
6. **Copper:** a Copper MOVE to $00E changes nothing — refused by
   `cop_move_allowed`'s below-$040 gate (*C5*: the message names the
   offset gate, not the class); a MOVE to $098 lands in `clxcon`.
7. **Window (C-CX1):** after a clearing read, two sprites overlapping
   in the border with the window closed for that line: bit 9 stays
   clear (bit 0 too, the window being closed); the same overlap inside
   the window: bit 9.
8. **Hires:** a hires plane pattern against a lores sprite, bracketed by
   clearing reads so a position and not an accumulation is measured
   (*attempt 3 C1*): the bit set where any of the sprite pixel's two
   periods matches.
9. **Invariance, as four checkable claims (*B2*):** (i)
   `test_timing_master_clock.c`'s prefix memcmp up to
   `offsetof(am_chipset_t, den_hist)` still holds over 100 NOP steps and
   *[Annotation (R0580): (ii) is now $0000 — N2 at the end of this document.]*
   `den_units` is still 880; (ii) **`clxdat` == $0001 immediately after
   `am_machine_reset` on an unprogrammed machine** — reset leaves
   DIWSTRT = DIWSTOP = 0, which is an OPEN window (HSTART 0, HSTOP 256,
   VSTART 0, VSTOP 256 by the V8 = ¬V7 rule), CLXCON = 0 disables every
   plane, so PF1–PF2 is "continuous" from reset's own twenty colour
   clocks — and still exactly $0001 after 100 NOP steps (no other bit
   can set with no sprite armed); (iii) two machines driven by the same
   script are byte-identical after a PAL frame (`test_ports.c`'s
   whole-chipset idiom keeps passing because both accumulate the same
   bit); (iv) the only pre-R0429 suites edited are the three D5 names —
   `test_denise_playfield.c` in TWO assertions and ONE header entry,
   `test_denise_sprites.c` in ONE assertion and ONE header entry,
   `test_sprite_dma.c` in one header sentence (*attempt 2 B2; attempt 3
   C3*).
10. **Structural:** `den_collide` at one site after `den_sprites`; the
    two reset lines; `clxdat` written only by `den_collide` and the
    read-effect path.

> **Annotation, 2026-09-04 (R0433 Gate 3, ADR-0042 D3 and its
> Consequences, applied in place).** The live-register row **"No
> early-out on the continuous collision path"** — the ~908 evaluations
> per line accepted under Manifest §7.3 — is **DISPOSED, and the
> disposition is narrower than the row's title suggests**. What survives
> untouched is the FIDELITY REQUIREMENT the row exists for: with CLXCON
> = 0 the bit is still set on EVERY in-window period, so CLXDAT still
> reads $0001 from reset and still re-sets on the period after each
> read (C-CX3's granularity, unchanged, and asserted directly at Gate
> 3). What is removed is the six-plane loop that computed an answer
> three operations give. **The write survives; the loop that computed a
> constant does not.** The source comment "recorded here so nobody
> later 'improves' it" is amended in place to say exactly that, so the
> warning now guards the write rather than the arithmetic. *(The
> live-register row's own text in `CUSTOM_CHIPSET_MILESTONE_STATE.md`
> §3d is Gate 5's edit, not Gate 3's; this annotation is the ADR's.)*

## Alternatives considered and rejected

- **Evaluating collisions from the Display Representation buffers after
  the line** — a second pass and a copy of the window state; the
  per-period evaluation reads what is already in hand. Rejected.
- **Recording collisions per period in a third buffer** — nothing reads
  it; CLXDAT is the only observable. Rejected.
- **Window-independent evaluation (sprite–sprite in the border)** —
  possible under the model (presence is recorded everywhere); the corpus
  is SILENT (node015B's "on the screen" qualifies its display sentence,
  not its collision sentence — *attempt 2 C1*); the playfield operands
  are structurally absent in the border and nothing is displayed there
  (node006F, about display); the narrower rule is chosen with a hardware
  trigger (C-CX1). Rejected as the default.
- **A plain READ class with the clear done in the tick** — would clear
  on a schedule the hardware does not have; the READ_EFFECT class exists
  for exactly this ("read and clear"). Rejected.

## Consequences

- `am_chipset_t` grows by 4 bytes; the READ_EFFECT class has two members;
  `den_tick` gains a per-period AND/OR of a dozen bits.
*[Annotation (R0580), ratified 2026-12-04: after `am_machine_reset` CLXDAT now reads **$0000** — the reset window is closed (ADR-0037 C-DN15, a consequence of the model's reset value, not a hardware claim); the bit sets on the first in-window period after a program opens a window. Obligation 9 (ii) and R-6's "($0001)" read the same way; the pinned tests are amended where they live (N2).]*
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
  the Copper's field alternation more than Denise. — **SHIPPED as R0431
  (ADR-0040), 2026-09-04, and the estimate held.** It touches Denise
  not at all: no engine, no buffer and no register decode moved. The
  mechanism is the master clock's (three flops), the input path is the
  bus's (a new step (0) amending ADR-0015 Decision 4), and the Copper
  needed no change — node005C's field alternation is software's, and
  the per-field COP1LC restart R0411 already ships fires once per field
  of either length. What Denise sees is one extra published line, `vpos`
  312, which its own `den_done_vpos` already carried.
- Every trigger above joins the hardware-trace track.

## Annotation (R0580) — C-CX1's window is ADR-0037 A3's; the Consequence "CLXDAT $0001 after reset" becomes $0000

*Text as ratified (revision 5); the release's copy is `releases/R0580_Right_Edge/docs/gate1/adr_0039_annotation.txt`. Applied here at R0580's Gate 3 (2026-12-05, Opus 5.5), headings one level down, with the in-place notes marked "Annotation (R0580)" at the Status, D3 step 1, the C-CX1 row, obligation 9 (ii) and the Consequence on the reset value. The draft's title bracket was: [DRAFT, Gate 1, revision 1; revision 3 after Gate 2 round 1: B1, m-5; revision 4: B1 answered, his a].*

**Status: RATIFIED by Francesco 2026-12-04, verbatim: "a: ratifico (Recommended)"** (the fourteen points of `releases/R0580_Right_Edge/specs/right_edge.txt` section 11, revision 5.1, and the texts of the amendments and annotations in `docs/gate1/`; record: `releases/R0580_Right_Edge/docs/gate2/risposte_ratifica.md`).

*(Before, the draft's status:)* Status: DRAFT FOR GATE 2 and for Francesco's ratification. Written by Sonnet 5.5 at Gate 1, 2026-12-04. An ANNOTATION, not an amendment: no decision of ADR-0039 is re-decided, the text
of C-CX1 stays as written; two statements that were true of the interval window are corrected where they stand, marked "Annotation (R0580)". Frozen text is only annotated (the milestone's rule).
Marks: [SOURCED] | [ADOPTED] | [DECIDED] | [UNSETTLED].

N1 C-CX1 ("collisions register only where the display window is open; sprite-sprite overlap in the border does not", D3 step 1, the convention row at :256, the table row C-CX1)
   Annotation: "the display window" there is now the window of ADR-0037 A3 (the horizontal flip-flop on Denise's counter and the vertical carry), not the interval of D3 step 4. Consequences:
   the playfield tail periods in row v+1 and the periods a held-open window covers (HSTOP 456..511) count as in-window; the periods of a closed window do not. The wording of C-CX1 and its
   trigger (a hardware capture of two sprites overlapping in the border) are unchanged; the trigger now also covers WinUAE's different convention [UNSETTLED U-C]: WinUAE registers
   sprite-to-zero-bitplane collisions "under the border" (drawing.cpp:5262-5265), recorded as dissent and not adopted.
   [SOURCED] node015B: "Collisions are detected when two or more objects attempt to overlap in the same pixel position" carries no window qualifier; C-CX1 remains "a convention over a silence".

N2 The reset fact (the Consequence and the header's "the unprogrammed-CLXDAT = $0001 fact are unchanged"; Obligation 9 (ii); R-6: "am_machine_init does not run reset's twenty colour clocks (clxdat 0),
   am_machine_reset does ($0001)")
   Annotation: the $0001 came from the twenty reset ticks with the window OPEN (DIWSTRT = DIWSTOP = 0, ADR-0037 D3: p 0..255 open), which set the "continuous" PF1-PF2 bit (F-CX2: CLXCON = 0,
   all planes disabled, collisions continuous) in any in-window period. Under ADR-0037 A3 the reset window is CLOSED (the flip-flop resets to 0 and HSTART 0 never matches), so after
   am_machine_reset CLXDAT reads $0000, equal to what am_machine_init leaves; the bit sets on the first in-window period after a program opens a window. [DECIDED, a consequence of ADR-0037 C-DN15,
   whose hypothesis is ADOPTED.] The pinned tests are amended where they live: tests/machine/test_denise_collisions.c and test_denise_quiescence.c (and, read, test_sprite_dma.c at the "$00E
   returns $0001 against $098's" case, expected unchanged, Gate 3 sorts it). No title is affected: Gate 0 measured no title whose CLXDAT read depends on the bit (rows identical; the four
   titles' pictures identical).
   REVISION 3 (m-5): $0000 is a CONSEQUENCE OF THE MODEL'S RESET VALUE (the flip-flop resets to 0, WinUAE's drawing.cpp:3611), NOT a hardware claim. vAmiga sets its flop at every
   vertical sync (Denise.cpp:1616, marked "???" by its author), under which the continuous bit would reappear after the first vsync (U-V). "No title is affected" is MEASURED at Gate 3
   (spec RE-5.2: CLXDAT reads per title, Kickstart's boot included, and their values, old tree against new), not inferred from identical rows.
   F-CX2's own bracket remains: a clearing read of $DFF00E followed by an in-window period sets bit 0 whatever BPU is (the window must now be open on the period read).

N3 D3's accumulate-only rule and the quiet run: the in-window collision in a quiet run is applied through den_collide once per run, as before; what changes is how "in window" is computed for the run
   (ADR-0054 A2's closed form). ADR-0039's check "clxdat has exactly two writers" (check 14) is untouched: no new den_collide call site.

N4 REVISION 3 (B1): the window C-CX1 reads now carries ADR-0037 A3's GATE (D-A3.9): on a line whose flip-flop is held across the wrap, periods before the line's first BPL1DAT load and before
   its HSTART (REVISION 4: his answer a to B1, docs/gate2/risposte_b1.md) are OUT of window, so no collision registers there (both emulators: WinUAE's sprite collisions only where sprites are not hidden, drawing.cpp:7302-7309, and its playfield
   collisions only under "denise_hdiw && bpl1dat_trigger", :7243-7259; vAmiga skips border pixels, Denise.cpp:1543). Revision 2's text below counted the sprites at row periods 34..59 as "newly
   visible in the tail"; they were line v+1's own left-border sprites exposed by the held flip-flop (Gate 2 round 1, B1), and under the gate they are not in window. Revision 2's N4 follows.
   (revision 2) Sprite collisions in the tail: a sprite pixel newly visible in the tail (State of the Art, row periods 34..59, 2,068-2,110 periods) collides with a playfield pixel there as it would anywhere in
   the window (C-CX6, C-CX3). Collision bits are the replay's, read through CLXDAT's read-time wait (Manifest v2.2): the same collision keys, produced over the new window.

N5 Acceptance: T-WIN W9 (a sprite-playfield overlap in the tail with the window set is registered; with it closed, not; the continuous bit after reset); mutants RM21, RM22 (specs 7.1).
