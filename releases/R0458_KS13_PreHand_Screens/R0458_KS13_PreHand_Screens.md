# R0458 — Kickstart 1.3's pre-hand screens: a Copper MOVE to a protected register halts the Copper

**Status:**
- OPENED 2026-09-11, from R0454 boot 3's finding G4T-V1.
- **Gate 0 is complete:** `docs/research_gate0.md`, a deep investigation
  run on Fable 5.1.
- **Gate 1:** ADR-0027 Amendment A1, PROPOSED 2026-09-11.
- **Gate 2 attempt 1** (blind, Opus): FAIL on three citation defects. The
  engineering was endorsed by independent reproduction.
- **Revision 2** applies it. A focused verification pass follows, then
  Francesco's ratification.

## Why this release exists (§28.3)

Francesco reported, on the Pi (2026-09-11): "before the Kickstart screen I
see a white screen, then grey, and green artefacts. I would like them to
disappear." The host model reproduces it in every run:
- a 3 s white, with the CPU denied about 97 % of its slots;
- a green HAM frame;
- olive and dark-green bands;
- the hand at 7.9 s.

**The cause is the model's convention CC-18** (ADR-0027 D4): a Copper MOVE
to a register it may not write is suppressed, and the Copper continues.
Kickstart 1.3 points the Copper's second list twice at memory that begins
with an illegal MOVE. Under CC-18 the Copper walks up to 68 KB of chip RAM
per frame, and later executes garbage.

Correcting it changes a validated machine behaviour, which is §28.3's
criterion. It needs an amendment of ratified text and new acceptance
tests, so it is its own release.

## Scope

- **ADR-0027 Amendment A1:** CC-18 is replaced by the halt: the Copper
  stops until the next COPJMP1/2 strobe or the vertical-blank reload.
- **The model:** `src/machine/am_chipset.c` (`cop_execute`, `cop_tick`)
  and `include/aminds/am_chipset.h` (one new `cop_state` value).
- **Tests** (A1.5, as executed at Gate 2 attempt 1):
  - `tests/machine/test_copper.c`: four assertions flip (the three in
    group 3, and the MOVE to $040 without CDANG);
  - `tests/machine/test_denise_collisions.c`: group 6's positive control is
    re-shaped;
  - new cases: HALTED off the bus (the CPU's exact even-slot count), a
    COPEN toggle keeps HALTED, the VB reload clears HALTED with COPEN off,
    a CPU read strobe resumes it, and a satisfied SKIP over a protected
    MOVE does not halt;
  - annotations in `test_agnus_skeleton.c` and in `am_bus.c`'s comment;
  - `am_ep_cop_class` and the header and `cop_execute` comments.
- **The register pass** (research record §4.4): CC-18, the
  unbounded-denial row narrowed to legal MOVE runs, G3-F1 (the Kickstart
  boot's 68,241-CCK steps were CC-18's), the step-granular field boundary,
  and R0449's superseded flicker hypothesis.

## Acceptance (pre-declared at Gate 1, for Gate 4)

1. `verify` green; `test_copper.c` asserts:
   - an illegal MOVE halts the Copper after consuming its two slots;
   - a COPJMP strobe resumes it;
   - the VB reload resumes it;
   - a legal MOVE run still starves the CPU (group 9 unchanged).
2. **Host, Kickstart 1.3 from reset, 600 frames.**
   - **"State"** is the tuple (COP2LC, COLOR00–03, BPLCON0, DMACON) read at
     each frame's end. It changes at f1, f17, f61, f62, f109, f110, f115,
     f169, f173 and f212 only.
   - **The hand at f212,** and at f600 **pixel-identical** to the CC-18
     build's hand at f600.
   - No frame with COLOR00 `$4C0`, `$780` or `$380`.
   - The longest CPU step ≤ 248 CCK.
   - **The base** is `main` at `4cf368c3`, where both figures were measured
     by Gate 0 and again by Gate 2. If the base moves before Gate 4, the
     figures are re-derived against the A1-off control built at the same
     base, and the tuple sequence must match the prediction.
3. The reference corpus and MCL68: unchanged, ALL FIVE 254,887 and
   `ALL_DONE` at 1,611,724. The CPU is not touched, and no corpus case
   uses the Copper.
4. **Real time** (the standing every-component-release rule): the frozen
   R0375 measurement on the target, within noise of its record (3.42–3.44×
   in this session's boots). The Copper is not exercised there, so no
   change is expected.
5. **Target (Francesco's alone):** the Kickstart image shows black, grey
   `$444`, grey `$888`, white, then the hand, **with no green and no
   bands**. The hand is photographed, and appears about 4 s after the
   Kickstart stage starts.

## Gate plan

- **Gate 2:** blind Opus review of A1. Gate 0 found no new mechanism: one
  enum value and the inversion of a convention the ADR marked as awaiting
  evidence. The review is escalated because it amends a ratified model
  convention on secondary evidence.
- **Ratification** is Francesco's.
- **Gate 3:** the main session.
- **Gate 4:** host acceptance 1–3, then target acceptance 4 and 5, in one
  sitting with R0454's A2 re-read.
  - **The images:** `kernel8-r0454a2-ks.img` and `kernel8-r0454a2-rpo.img`
    carry this amendment if Francesco ratifies it (ADR-0056 A2.3). That is
    the configuration that ships, per his standing instruction quoted in
    R0377.
  - R0458's acceptance 5 is read on the Kickstart image.
  - R0454's G3-F1 tolerance rests on R0454 boot 3's first window. It is
    not read vacuously on an image where the Copper no longer holds the
    bus.
- **Gate 5:** a `--no-ff` merge; the ADR history moves to
  `docs/adr_history.md`.

**R0449's freeze waits for this release** (Francesco's rule: no freeze
until the on-screen result is clean).
