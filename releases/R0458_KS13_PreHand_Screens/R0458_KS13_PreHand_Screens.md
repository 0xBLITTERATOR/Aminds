# R0458 — Kickstart 1.3's pre-hand screens: a Copper MOVE to a protected register halts the Copper

**Status:**
- OPENED 2026-09-11, from R0454 boot 3's finding G4T-V1.
- **Gate 0 is complete:** `docs/research_gate0.md`, a deep investigation
  run on Fable 5.1.
- **Gate 1:** ADR-0027 Amendment A1, PROPOSED 2026-09-11. A blind Gate 2
  (Opus) is next, then Francesco's ratification.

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
- **Tests:**
  - `tests/machine/test_copper.c`, group 3: three assertions flip, and the
    halt/resume cases are added;
  - annotations in `test_agnus_skeleton.c` and in `am_bus.c`'s comment.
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
2. **Host, Kickstart 1.3 from reset, 600 frames** (the Gate 0 probe's
   measure):
   - the state changes at f1, f17, f61, f62, f109, f110, f115, f169, f173
     and f212 only;
   - **the hand at f212**, with a pixel histogram identical to today's hand
     at f600;
   - no frame with COLOR00 `$4C0`, `$780` or `$380`;
   - the longest CPU step ≤ 248 CCK.
3. The reference corpus and MCL68: unchanged, ALL FIVE 254,887 and
   `ALL_DONE` at 1,611,724. The CPU is not touched, and no corpus case
   uses the Copper.
4. **Target (Francesco's alone):** the Kickstart image shows black, grey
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
- **Gate 4:** host acceptance 1–3, then target acceptance 4, in one sitting
  with R0454's A2 re-read.
- **Gate 5:** a `--no-ff` merge; the ADR history moves to
  `docs/adr_history.md`.

**R0449's freeze waits for this release** (Francesco's rule: no freeze
until the on-screen result is clean).
