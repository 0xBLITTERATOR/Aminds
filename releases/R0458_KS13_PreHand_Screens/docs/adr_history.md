# R0458 — ADR-0027 Amendment A1 history: found, investigated, reviewed, ratified, target-validated, shipped

- **The finding (G4T-V1, 2026-09-11).** During R0454's boot 3 on the Pi,
  Francesco saw "a white screen, then grey, and green artefacts" before
  the Kickstart 1.3 hand, and asked for them to go.
- **Gate 0** (`research_gate0.md`, `gate-deep-investigation` on Fable
  5.1):
  - The host model reproduced the sequence.
  - The root cause is ADR-0027's convention **CC-18**: a refused Copper
    MOVE is suppressed and the Copper continues. Kickstart 1.3 twice points
    COP2LC at memory that begins with a MOVE to $000 (`copinit + $A0`, and
    a NULL `LOFCprList` → `$276`), so the Copper walked 68 KB per frame and
    executed garbage.
  - The AHRM is silent on what follows a refused MOVE; every secondary
    source halts.
  - A scratch patch put the hand at f212 instead of f394, with no green and
    no bands.

## Gate 2 — three reviews (Opus)

- **Attempt 1 (blind): FAIL.** Three citation defects:
  - B-1: WinUAE 5.0.0 was cited for a strobe exit it does not implement;
    it resumes only at the VB;
  - B-2: node00AC's boundaries were misstated;
  - B-3: a recollection that was not on the record was cited.

  The engineering was endorsed by independent reproduction. Revision 2
  applied B-1 to B-3, C-1 to C-9 and m-1 to m-5:
  - R0411 F-3 answered;
  - the emulator sources pinned at commits;
  - the SKIP divergence recorded;
  - the test count corrected;
  - the acceptance made readable.
- **Attempt 2 (focused verification): FAIL on NB-1.** ADR-0056 A2 was
  cited for "waits the HAL does not own", but ADR-0056's Context calls
  those waits HAL-owned. The repair also applied NC-1 to NC-6 and n-1 to
  n-13:
  - the VB exit sourced to node002A and D5;
  - the bands attributed to the `$276` walk;
  - WinUAE 5.0.0 pinned to commit `975a167c`.
- **Attempt 3 (focused verification): PASS WITH CONDITIONS.** C3-1 and
  m3-1 to m3-7 were applied.

The reviews are `gate2_review_attempt1.md` to `gate2_review_attempt3.md`.

## Evidence added along the way

- **`evidence_fsuae_2026-09-11.md`:** Francesco's FS-UAE run, a
  WinUAE-derived core, showed the predicted sequence. It is graded as
  corroboration of that source.
- **Francesco's recollection** (the admitted class): "Il mio ricordo
  dell'amiga 500 non ha quegli artefatti verdi all'avvio della rom"
  (his A500 shows no green artefacts at the ROM's start).

## Ratification

**RATIFIED by Francesco in writing, 2026-09-11 ("Ratifico tutto")**, with
A1.6's decisions:
- WinUAE and vAmiga source code are admitted as hypothesis-grade secondary
  cross-checks for chipset behaviour ("Ammetto winUaE e vaniva come
  riscontro secondario"). This is recorded in
  `docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
- his recollection is on the record.

## Gates 3–5

- **Gate 3 and host Gate 4** (`gate3_notes.md`, branch
  `release/r0458-copper-halt` `3a1d9a7a`):
  - `AM_CHIPSET_COP_HALTED`;
  - `test_copper` group 3 rewritten and group 3b added;
  - `test_denise_collisions` group 6 re-shaped;
  - `verify` exit 0;
  - Kickstart 1.3 on the host: the hand at f212, no frame with `$4C0`,
    `$780` or `$380` (94 before), the longest step 248 CCK (68,239
    before), f600 pixel-identical;
  - the corpus unchanged.
- **Gate 4, target** (Francesco, the final session's boot A,
  `releases/R0454_Audio_DMA_Delivery/docs/gate4_target_bootA_final.md`):
  - "Tutto come previsto": black, grey, lighter grey, white, the hand at
    about 4 s, with no green and no bands;
  - the hand photographed clean;
  - `max_step_cck=248`, the host figure exactly;
  - R0375 at 3.40× (both boots), inside the pre-declared 3.40–3.46×.
- **Gate 5:** merged to `main` as `132f71e1`, 2026-09-11. The merged code
  is byte-identical to the verified branch. The Amends list's annotations
  (ADR-0027, ADR-0052 A1.6, ADR-0056's Context, D3, and Alternatives (A)
  and (J), and R0449's Gate 0 record) and the register pass were done at
  the same time.
