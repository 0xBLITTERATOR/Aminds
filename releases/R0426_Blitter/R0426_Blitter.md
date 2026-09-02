# R0426 — Blitter (the OCS block-image transfer engine)

**Status:** **FROZEN (Gate 5), 2026-09-03.** Gates 0–5 complete. The OCS
blitter is implemented per ADR-0036 D1–D8, merged to main at 803839a,
and full verify is green (141/141 ctest, 27,613 assertions, 0 failures;
`test_blitter` 214 checks + `check_blitter_structure.sh`). Host-side
only; no bare-metal step. Gate 3 finding F-1 (C-BL18's Copper clause)
and renderings R-1–R-6 are annotated in the ratified ADR in place (rule
14) and carried in the live register. **Date opened:** 2026-09-02
(kickoff dc16ea7). *This document was written after Gate 1: Gate 2
attempt 1's blocker B5 found it missing (Manifest §30.3 makes it the
entry point of the release); recorded here as a process defect of the
release, not hidden.*
**Milestone:** Custom Chipset — the last Agnus DMA engine, after the
Copper (R0411), sprites (R0413/R0415), audio (R0416), disk (R0418), the
UART (R0417) and the CPU prefetch queue (R0425). **ADR:** ADR-0036
(`docs/adr/0036-blitter.md`), Proposed; ratified by Francesco before any
implementation (Manifest §4.1, §6.3). **Model policy:** Gate 0's
dependency analysis flagged genuinely new architecture (a DMA participant
with no slot of its own, a yield decision about the CPU, a second storage
writer, live status bits), so Gate 2 escalates to Opus
(`gate-architecture-review`) and Gate 3 to Opus
(`gate-new-mechanism-implementation`) — decided once at Gate 0, per the
Gate Model Policy. **Ground truth:** AHRM chapter 6 and its register
nodes, Figure 6-9 and Figure 6-13 opened as images, the three chapter-6
executable listings (Manifest §4.3.1). Emu68 and WinUAE are not sources.

## Objective

Reconstruct the Amiga 500 OCS blitter as a participant of the existing
per-colour-clock machine: its registers ($040–$074), its AREA datapath
(masks, barrel shifters, minterm, area fill, zero detect), its LINE
datapath (Bresenham line draw with texture and ONEDOT), its cycle
sequence per word (Table 6-2's pipeline), its place in Agnus's DMA
priority (display > Copper > blitter > 68000) including blitter-nasty
(BLTPRI) and the three-denials yield rule, and its observables — BBUSY
and BZERO in DMACONR, the BLIT interrupt, and the Copper WAIT's
blitter-finished gate (BFD). After R0426 a program that blits sees its
memory change at the addresses, in the order and at the colour clocks
the model derives from the manual, and a program that polls, waits or
takes the interrupt sees the blit's real progress.

## Why this release, and why now

The blitter is the one Agnus engine every historical program of the
target library depends on — Kickstart 1.3's graphics.library draws with
it, and so does nearly every game and demo of the OCS era. It is also the
engine whose bus behaviour is a function of every other engine's: it has
no slot of its own and takes any open slot. That is why it comes last
among the DMA engines (every fixed-slot claimant already models its
claims) and after the CPU prefetch queue (R0425 placed the 68000's
fetches where the hardware puts them, which the blitter's contention
model must see — Francesco's ordering decision of 2026-08-26).

## Scope

IN:

- The 20 WRITE registers $040–$058, $060–$066, $070–$074 (BLTCON0/1,
  masks, four pointer pairs, BLTSIZE, four modulos, three data
  registers) as live decode targets; BLTDDAT ($000) explicitly unchanged.
- The AREA datapath per word and the LINE datapath per pixel, exactly as
  ADR-0036 D3/D4 fix them from the chapter, including fill, descending
  mode, zero detect and immediate (non-DMA) data.
- The cycle engine: one step per obtained slot, Table 6-2's per-word
  template, the destination pipeline and its flush, LINE's four slots
  per pixel (ADR-0036 D5).
- The slot model and arbitration: open-slot test, the request scalar
  `blt_claimed`, the third bus predicate, BLTPRI and the three-denials
  yield, the engine-order constraint (ADR-0036 D6/D7).
- Status and interrupts: BBUSY/BZERO composed into DMACONR, the BLIT
  interrupt (INTREQ bit 6, level 3) presented in the ending colour
  clock, the Copper WAIT/SKIP blitter-finished gate (ADR-0036 D8).
- The DMACON BLTEN/BLTPRI gates (pause semantics, ADR-0036 D5).
- The in-place annotations of ADR-0023, ADR-0025, ADR-0027, ADR-0028 and
  ADR-0031 that ADR-0036's Amends header lists, and the reword of the two
  guard texts (`check_bus_discipline.sh` check (4)'s PASS message, the
  disk channel's "only call" comment) that the second storage writer
  makes stale.

## Exclusions

- **ECS/AGA blitter extensions** — BLTSIZV/BLTSIZH ($05C/$05E),
  BLTCON0L ($05A), the DOFF bit, 20-bit pointers, blits wider than 64
  words: out of scope by Roadmap §12 (pure OCS). The three offsets stay
  on the window's accept-and-discard placeholder.
- **Per-thief attribution in the bus trace** — `steal_wait` counts a
  blitter denial like any other Agnus denial; a per-claimant breakdown
  stays deferred from R0410 (ADR-0036 D9).
- **A hardware or Visual-derived bus-trace oracle for Table 6-2** —
  every timing convention of ADR-0036 names it as its reopening trigger;
  this release does not produce it (the Visual/hardware track).
- **DiagROM's blitter tests as evidence** — Francesco's on-device track,
  never AI-reported.
- **graphics.library ownership semantics** (RKRM chapter 27) — software,
  outside the hardware model; consulted for no hardware fact.
- **Bare-metal target validation** — R0426 is host-side only. There is
  no Raspberry Pi 4 step in this release; if one ever becomes necessary
  it is Francesco's alone.
- **Register read-back of write-only blitter registers** — the window
  placeholder's owner (the display milestone) decides it for the whole
  window; the blitter registers follow.

## Constraints

- Manifest priority order (§7.3): historical fidelity first — where the
  corpus is silent the ADR chooses the rendering with the least invented
  state and records it as a convention with owner and trigger; where the
  corpus offers a worked example over a gloss, the worked example wins
  (Gate 0 protocol, Family B).
- No Fabricated Knowledge (§6.4): every hardware statement traces to a
  cited AHRM node; Emu68 may be consulted only as a secondary cross-check
  at Gates 3/4, never as a source or a code donor.
- Smallest Correct Change (§6.5): `am_bus.c` gains exactly one predicate
  test and one notification call; the fixed-slot engines gain exactly one
  `dma_slot_taken` write each; the in-tick IPL derivation block moves to
  the tail of `am_chipset_tick` and nothing else in the tick changes;
  the R0425 prefetch path is untouched. ADR-0036 D11 lists the bounds
  exhaustively.
- State Ownership (§15.6): every new scalar has one owner; the
  three-writer `dma_slot_taken` is single-writer per colour clock by the
  slot-class disjointness invariant, asserted structurally at Gate 4.
- Determinism: all blitter state is `am_chipset_t` scalars, reset 0,
  covered by the existing cross-instance memcmp suites; no dynamic
  allocation.
- C-15 invariance (ADR-0028): a machine that never writes BLTSIZE must
  produce byte-identical traces and states before and after R0426.

## Expected behaviour

- The three chapter-6 listings, assembled as programs, produce the
  manual's results: clearmem.asm (with the corpus's annotated `d1`
  correction) clears the region through chained blits; simpleline.asm
  draws a correct Bresenham line in every octant; rotatebits.asm
  transposes a raster word into bit (15 − d1) of sixteen array words.
- node0122's four worked fill words are reproduced bit-exactly; Figure
  6-4's two equivalent mask/shift forms produce identical rows.
- For each of the sixteen USE codes the per-colour-clock step sequence
  follows ADR-0036 D5's template and flush; a blit's total duration
  against `t = n × H × W / 7.16` differs by the flush's one slot.
- BBUSY is set in the BLTSIZE write's colour clock and cleared in the
  ending colour clock; BZERO reflects the result; the BLIT interrupt is
  latched and its level-3 IPL presented in the ending colour clock; a
  Copper WAIT with BFD = 0 is released one colour clock after the blit
  ends.
- Under contention with BLTPRI = 1 the CPU is denied every even slot of
  the blit's span; with BLTPRI = 0 it obtains one access per four even
  slots; a sprite, disk or audio transfer in an odd slot delays the blit
  by one colour clock and is itself untouched; display DMA lengthens the
  blit by exactly its claimed slots.

## Completion criteria

1. ADR-0036 ratified by Francesco after a PASS (or PASS WITH CONDITIONS,
   conditions applied) from a blind Opus Gate 2 review.
2. Gate 3 implementation inside ADR-0036 D11's bounds, on a branch,
   merged at green.
3. Gate 4: every obligation of ADR-0036 D11 has a passing test; the full
   `verify` target is green with the whole pre-R0426 suite unchanged
   (C-15 invariance); the structural checks (engine order,
   `blt_claimed` assignment sites, `dma_slot_taken` writer set, reset)
   pass.
4. Gate 5: release document frozen, state file updated with every C-BL
   convention's owner and trigger, the ADR annotations landed, the
   repository pushed.

## Machine configuration baseline (Manifest §10.2)

The ratified reference configuration (2026-08-24), unchanged by this
release: Chip RAM 512 KB ($000000–$07FFFF); Slow RAM 512 KB at
$C00000–$C7FFFF (A501 trapdoor, ARBITRATED, invisible to the custom
chips — the blitter's 19-bit pointers cannot reach it, which ADR-0036 D5
states arithmetically); no Fast RAM; Kickstart 1.3 (v34.5) as the
Historical Boot target. Display: PAL, OCS Agnus 8371 (Fat Agnus — the
part whose BBUSY-at-write behaviour ADR-0036 D2 adopts, node0123).

## Gate plan

- **Gate 0 (2026-09-02, complete):** `docs/research_gate0.md` under the
  two-family source discipline — 101 of 745 nodes hit, all
  dispositioned; both image nodes opened; thirteen findings F-BL1–F-BL13,
  ten conventions C-BL1–C-BL10; dependency analysis: new architecture →
  Opus for Gates 2 and 3.
- **Gate 1 (2026-09-02, complete):** ADR-0036 drafted — state, decode,
  both datapaths, cycle engine, slot model, nasty, status, conventions
  C-BL1–C-BL18 with triggers, Gate 3 bounds and Gate 4 obligations.
- **Gate 2 (2026-09-02, in progress):** attempt 1 (blind Opus) FAIL with
  bounded remediation, nine blockers B1–B9 and ten conditions c1–c10,
  the architectural thesis endorsed; all applied (see the ADR's own
  "Gate 2 attempt 1" notes and the state file); attempt 2 launched
  blind on the corrected artifacts. Then Francesco's ratification — the
  release's only pause.
- **Gate 3 (2026-09-03, complete):** Opus
  `gate-new-mechanism-implementation` on `release/r0426-blitter`:
  specification `specs/blitter_implementation.md` first, then
  `tests/machine/test_blitter.c` (214 checks) and
  `tests/check_blitter_structure.sh`, then the implementation inside
  D11's bounds (am_bus.c: exactly two changes). One finding (F-1: the
  Copper start-instant clause of C-BL18 was unreachable — D6 governs),
  six renderings of ADR silences (R-1–R-6), three bounded bounds
  departures (D-1: the `sizeof(am_machine_t)` static assertion; D-2/D-3:
  where the audio and sprite `dma_slot_taken` writes sit), five
  test-authoring bugs found and recorded. Notes:
  `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-03, complete):** independent re-run of full
  `verify` by the orchestrating session: exit 0, 27,613 pass, 0 fail,
  141/141 ctest; every D11 obligation mapped to a passing group; bounds
  audited by diff; F-1 confirmed in the code. Report:
  `tests/host/validation_report.md`. ADR-0036 annotated in place.
- **Gate 5 (2026-09-03):** FROZEN. Merged to main (803839a). The last
  Agnus DMA engine is modelled; the Custom Chipset milestone's remaining
  work is Denise-side (display) and the residuals in the live register.

## Scope boundary

IN: the OCS blitter as a bus participant and datapath, its status and
its interrupt, and the arbiter's third predicate. OUT: ECS extensions,
per-thief trace attribution, hardware bus-trace oracles, DiagROM
evidence, graphics.library semantics, and any bare-metal step.
