# R0496 — The nasty-off release rule at node012B's own unit (ADR-0036 A2)

**OPENED and IMPLEMENTED 2026-09-23**, on the ratification of **ADR-0036
Amendment A2** (Francesco, 2026-09-23: "Ok ratifico ADR-0036, confermo che
su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione"), out of
R0495's investigation. Owner: Custom Chipset erratum (recorded in the active
state file). A `src/` change outside the DTP research track, which touches
nothing here.

## Gate 0 — dependency analysis

R0495's record is this release's Gate 0 (`releases/R0495_Demo_Audio_Gaps/docs/gate0_research.md`):
the source (node012B: a memory cycle is one 280 ns colour clock), the
defect (D7 counted three CPU-eligible slots — 8 CCK per 68000 access
against a nasty-off blit), the demo's replayer that cannot meet its CIA
timer under it, the two host variants, the cross-check. **No new
architecture, no new CPU state**: a ratified convention re-decided by an
amendment already ratified; one new per-clock scalar in the pattern of
`blt_claimed`. Gate Model Policy: the common case — main session. *(Model in
force: Fable; rule 14.)*

## Gate 1 — specification

`specs/blitter_nasty_unit.md`: the count in colour clocks, the release at the
next open slot at either parity recorded in `blt_released`, the bus's
odd-slot admission on that scalar alone, the release decision below the
BLTEN/DMAEN gate, the seven test cases, the acceptance. One consequence
recorded there: inside a running blit a Copper MOVE run no longer starves
the 68000 totally (it takes released odd slots); without a blit nothing
changes.

## Gate 2

The amendment's blind Gate 2 (Opus, `gate-architecture-review`) was running
when Francesco ratified; its verdict lands in
`releases/R0495_Demo_Audio_Gaps/docs/gate2_blind_review.md` and any finding
is applied here as a rule-14 annotation. The specification was reviewed on
the main session against A2's three decisions: each maps to one clause of
§3–§4 and one test.

## Gate 3 — implementation

- `include/aminds/am_chipset.h`: `blt_released` (u8) after `blt_deny_count`;
  the D7 comment rewritten for A2; `am_chipset_blitter_released()` inline.
- `src/machine/am_chipset.c`: reset clears the scalar; `blt_tick` — clear at
  the head; the monitor at EVERY colour clock (count saturating at 3, flag
  cleared); the pause gate; D6's open test; then the release (BLTPRI = 0 and
  count ≥ 3 → count := 0, `blt_released` := 1, no claim, no step); then the
  claim. The unused `eligible` local removed.
- `src/machine/am_bus.c`: `cpu_slot_is_eligible` admits an odd slot when
  `am_chipset_blitter_released`; the `waits++` branch also calls
  `am_chipset_note_cpu_denied`; the R0426 comment that declared that branch
  "deliberately untouched" replaced, not kept beside its contradiction.
- `tests/machine/test_blitter.c:1454–1495`: group 6(b) amended where it
  lives — spent 3, `steal_wait 2 / waits 1`.
- `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`:
  the seven cases of spec §5 (43 checks). Two of my first expectations were
  wrong and the model right: case 4 must pay the first cycle's two clocks
  of debt (ADR-0015 D6, settled at the next cycle's head — 5 clocks, not
  3); case 7 must stand past the clock the blitter claimed before the pause
  write. Both recorded in the test's comments.
- `CMakeLists.txt`: executable, `add_test`, the `verify` step, the
  dependency.

## Evidence

| criterion | result |
|---|---|
| the seven cases | `test_blitter_nasty_unit`: **43 checks, 0 failures** |
| the amended group 6(b) | `test_blitter`: 214 checks, 0 failures (`ALL BLITTER CHECKS PASSED`) |
| the structure check | `tests/check_blitter_structure.sh` inside `verify`: PASS |
| host `verify` (fresh Release build `build-verify-r0496`) | **rc = 0, 29,642 `[PASS]`, 0 `[FAIL]`** (R0489's 29,568 + this suite's lines; a first run died on a `(` in the new echo line, fixed) |
| the demo, frames 3500–5000 (`docs/gate4_audiotap_3500_5000.txt`) | **0 HOLD runs ≥ 20 ms** (R0495 baseline 77, longest 159.7 ms) |
| the demo, frames 7400–9300 (`docs/gate4_audiotap_7400_9300.txt`) | **0 HOLD runs ≥ 20 ms** (baseline 42, longest 319.3 ms) |
| cross build, image `r0496-bench` (Wb13_1.adf) | rc = 0, `kernel8.img` **896,932 bytes** (+256 over R0489's 896,676) |
| boot-image check (cross tools) | **40 PASS, 0 FAIL** |

Determinism: every blitter scalar remains an `am_chipset_t` scalar, so the
cross-instance memcmp suites cover `blt_released` (they ran inside
`verify`).

## Gate 4 — the board (Francesco)

`NEXT_BENCH_SITTING.md`: boot `r0496-bench`, run the demo, listen at
t = 75–95 s and t = 150–185 s. Owed reading: **gaps or none**. Optional in
the same sitting: the R-PO stage's ladder, to measure A2.5's "one flag clear
per colour clock" on the uncontended path rather than assert it.

## Gate 5

After the board: freeze; move A2's Gate 2 history to
`releases/R0495_Demo_Audio_Gaps/docs/adr_history.md` (the ADR keeps clean
text); close the R-AUD1 demo line in the state file (the Workbench-idle
late fields remain a separate item).
