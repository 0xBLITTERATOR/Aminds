# R0458 — Gate 3 notes (2026-09-11, main session, Opus 5)

**Authority:** ADR-0027 Amendment A1, revision 2, RATIFIED 2026-09-11
("Ratifico tutto"). **Branch:** `release/r0458-copper-halt`, from `main`
`dd91174d`.
**Model:** Gate 0 found no new mechanism, so the Gate Model Policy's
default (Sonnet) would suffice. This Gate ran on the session's model and
is recorded under rule 14.

## The model change (A1.3)

- `include/aminds/am_chipset.h`:
  - `AM_CHIPSET_COP_HALTED`, added after WAKEUP. FETCH1 stays pinned to 0;
  - the "THERE IS NO HALTED STATE" comment is replaced by CC-18′;
  - `cop_state` now has five values.
- `src/machine/am_chipset.c`:
  - `cop_execute`: a MOVE `cop_move_allowed` refuses sets HALTED and
    returns. The allowed path is unchanged: FETCH1, then the write, which
    keeps advance-then-commit for self-strobes.
  - `cop_tick`: HALTED returns after the VB reload and the DMA gate, and
    before the WAIT comparison and the slot rule, so it is off the bus.
  - `am_ep_cop_class`: HALTED is class 0, nothing to do.
  - The decode comment is rewritten for CC-18′.
- `src/machine/am_bus.c`: the retired bounded-denial comment gains one
  sentence. Legal MOVE runs only.
- **No new exit code.** The VB reload in `cop_tick` and
  `am_chipset_custom_strobe` already set FETCH1 and reload the PC.

## Tests (A1.5)

- **`tests/machine/test_copper.c`, group 3,** rewritten for CC-18′:
  - a refused MOVE to $000 halts, with the PC past the pair;
  - the halt lands on the IR2 colour clock an allowed MOVE's write lands
    on;
  - a list cannot grant itself CDANG, and the attempt halts;
  - $40–$7E halts without CDANG and runs with it;
  - $100 is always allowed.
- **Group 3b (new):**
  - HALTED is off the bus for 400 CCK (no claim, no fetch);
  - a COPEN toggle keeps it HALTED;
  - the VB reload clears HALTED with COPEN off;
  - **a CPU read of COPJMP1 through the bus resumes it at COP1LC**;
  - a satisfied SKIP over a refused MOVE does not halt (the recorded
    divergence).
- **`tests/machine/test_denise_collisions.c`, group 6:** the positive
  control now runs first, and the refused MOVE to $00E second. The
  assertion that $00E lands nowhere is unchanged; that it halts is
  added.
- `test_agnus_skeleton.c`'s `park_the_copper`: unchanged, and it passes.
  The manual's stop idiom is still the documented way.

## Results (host Gate 4, acceptance 1–3)

- **`verify`:** exit 0, 0 `[FAIL]`. `test_copper` shows 137 PASS and
  "ALL TESTS PASSED". MCL68 reaches `ALL_DONE` after 1,611,724
  instructions. The R0457 wrap check passes.
- **Acceptance 2,** Kickstart 1.3 from reset for 600 frames. The probe is
  a scratch program, never committed; the ROM is read in place.
  - **The state tuple** (COP2LC, COLOR00–03, BPLCON0, DMACON) at frame end
    changes at **f1, f17, f61, f62, f109, f110, f115, f169, f173 and f212
    only**, exactly as predicted.
    - f110: COP2LC `$4C0`;
    - f115: COP2LC `$276`;
    - f173: COP2LC `$B888`, the strap's list;
    - f212: the hand's palette (`FFF/000/77C/BBB`).
  - **No frame shows COLOR00 `$4C0`, `$780` or `$380`.** The CC-18 build
    at the same base shows 94 such frames.
  - **The longest CPU step is 248 CCK.** The CC-18 build reads 68,239.
  - **Frame 600 is pixel-identical** (`cmp`) to the CC-18 build's frame
    600, which is the hand.
- **Acceptance 3:** the corpus reads ALL FIVE 254,887 / 317,500 and EXACT
  DIFFERS 7,930, identical to R0457.
- **Cross builds:**
  - default: 530,204 B; profile: 533,216 B;
  - only the four known `freestanding.c:113` warnings;
  - the boot-image check gives 16 PASS and 0 FAIL.

## Owed at Gate 5 (on `main`, after the merge)

- The annotations in ADR-0052 A1.6 (the step-granular field boundary's
  G3-F1 300-row case) and in ADR-0056 (Context, D3, Alternatives (A) and
  (J), on G3-F1 being CC-18's). These are done on `main`, because
  ADR-0056's Amendment A2 is being revised there concurrently.
- The register pass: every row A1's Amends list names, by title.
- Moving the ADR history to `docs/adr_history.md`.

## Target (acceptance 4 and 5, Francesco's alone)

These are read on the Kickstart and R-PO images of the next sitting,
together with ADR-0056 A2's re-read (A2.3).
