# R0458 — Kickstart 1.3's pre-hand screens: a Copper MOVE to a protected register halts the Copper

**Status:** **FROZEN 2026-09-11 (Gate 5).** Merged to `main` as `132f71e1`.
- **Target-validated by Francesco** in the final session, boot A: the
  pre-hand screens are clean, the hand arrives at about 4 s, and
  `max_step_cck` is 248.
- **The history** is in `docs/adr_history.md`.

The record below is the release's history as written.

*Earlier status:*
- OPENED 2026-09-11, from R0454 boot 3's finding G4T-V1.
- **Gate 0 is complete:** `docs/research_gate0.md`, a deep investigation
  run on Fable 5.1.
- **Gate 1:** ADR-0027 Amendment A1, PROPOSED 2026-09-11.
- **Gate 2 attempt 1** (blind, Opus): FAIL on three citation defects. The
  engineering was endorsed by independent reproduction.
- **Revision 2** applies it.
- **Gate 2 attempt 2** (focused verification): FAIL on one citation. It was
  repaired at `1bde9d6e`.
- **Gate 2 attempt 3: PASS WITH CONDITIONS,** applied.
- **RATIFIED by Francesco 2026-09-11 ("Ratifico tutto"),** with WinUAE and
  vAmiga admitted as secondary chipset cross-checks, and his A500
  recollection (no green artefacts) on the record.
- **Gate 3** (the main session) follows.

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
Kickstart 1.3 points the Copper's second list three times at memory that
begins with an illegal MOVE. The `$4C0` case alone carries the argument.
Under CC-18 the Copper walks up to 68 KB of chip RAM per frame, and later
executes garbage.

Correcting it changes a validated machine behaviour, which is §28.3's
criterion. It needs an amendment of ratified text and new acceptance
tests, so it is its own release.

## Scope

- **ADR-0027 Amendment A1:** CC-18 is replaced by the halt: the Copper
  stops until the next COPJMP1/2 strobe or the vertical-blank reload.
- **The model:** `src/machine/am_chipset.c` (`cop_execute`, `cop_tick`)
  and `include/aminds/am_chipset.h` (one new `cop_state` value).
- **Tests** (A1.5, as executed at Gate 2 attempt 1):
  - `tests/machine/test_copper.c`: four group-3 assertions flip, including
    the MOVE to $040 without CDANG;
  - `tests/machine/test_denise_collisions.c`: group 6's positive control is
    re-shaped;
  - new cases: HALTED off the bus (the CPU's exact even-slot count), a
    COPEN toggle keeps HALTED, the VB reload clears HALTED with COPEN off,
    a CPU read strobe resumes it, and a satisfied SKIP over a protected
    MOVE does not halt;
  - annotations in `test_agnus_skeleton.c` and in `am_bus.c`'s comment;
  - `am_ep_cop_class` and the header and `cop_execute` comments.
- **The register pass and the ADR annotations:** every item ADR-0027 A1's
  Amends list names: the rows, the ratified ADR passages, and R0449's Gate
  0 record. That includes
  ADR-0052 A1.6 and ADR-0056's Context, D3, and Alternatives (A) and (J).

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
   - **The base.** Gate 0 measured both figures at `96cd5df3`, and Gate 2
     measured them again at `4cf368c3`. The `src/` and `include/` diff
     between the two is empty. If the base moves before Gate 4, the
     figures are re-derived against the A1-off control built at the same
     base, and the tuple sequence must match the prediction.
3. The reference corpus and MCL68: unchanged, ALL FIVE 254,887 and
   `ALL_DONE` at 1,611,724. The CPU is not touched, and no corpus case
   uses the Copper.
4. **Real time** (the standing every-component-release rule): the frozen
   R0375 measurement on the target, within **3.40–3.46×**. The band is this
   session's observed 3.42–3.44×, widened by ±0.02×. The boots read:
   - 3.42× (R0456 `gate4_target_boot1.md:42`);
   - 3.43× (R0454 `03-R0454a1_boot3_ks_target.log:54`);
   - 3.44× (R0454 `04-R0454a1_boot4_rpo_target.log:54`).

   The Copper is not exercised there, so no change is expected.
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
    the configuration that ships. This applies by analogy the instruction
    R0377 records for its campaign (R0374–R0377, the target bring-up).
  - R0458's acceptance 5 is read on the Kickstart image.
  - R0454's G3-F1 tolerance rests on R0454 boot 3's first window. It is
    not read vacuously on an image where the Copper no longer holds the
    bus.
- **Gate 5:** a `--no-ff` merge; the ADR history moves to
  `docs/adr_history.md`.

**R0449's freeze waits for this release** (Francesco's rule: no freeze
until the on-screen result is clean).
