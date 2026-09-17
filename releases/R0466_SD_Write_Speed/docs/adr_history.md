# ADR-0059 Amendment A1 — review and ratification history

This file holds what the clean ratified text of the amendment leaves out
(Francesco's standing rule: the ratified ADR carries decisions, alternatives
and consequences; the Gate 2 history lives here). Moved out of
`docs/adr/0059-sd-storage-path.md` at R0466's Gate 5, 2026-09-17, verbatim and unedited.

**Ratified:** Francesco, 2026-09-17, *"Ratifico A1 rev 2"* then *"Ratifico"* for revision 3, revision 3.

---

  *(Original status line, for the record: PROPOSED, revision 2, 2026-09-17.)*

  **Blind Gate 2 (Opus)
  returned PASS WITH CONDITIONS — NO BLOCKERS**: seven conditions and five
  minors, every one verified by the session and applied as this revision. The
  reviewer recommended **against** a further blind attempt — *"every condition
  is textual or spec-level, none reopens a decision, a hypothesis, or an
  alternative"*. **Next: Francesco's ratification.**

  | finding | what revision 1 got wrong | revision 2 |
  |---|---|---|
  | **C-1** | the narrowing argument told the reader to run `grep -c CONV-SD5` and expect **0** — which appending A1 itself falsified (12, and 7 for CONV-SD6) | restated as the durable property: **no decision of the ratified body names either convention**; all occurrences are inside A1, from line 689 |
  | **C-2** | §4.1 step 6's response check is a **closed command list** in the frozen spec, and A1 routed CMD25 and CMD12 through it while omitting it from the supersession table — so the frozen enumeration would still have governed **the error path** | `§4.1 step 6` added, extended to CMD25 and CMD12, and the DAT-line-reset clause to CMD25 |
  | **C-3** | ratification item 2 was **known-incomplete**: the pre-CMD12 *Command Inhibit (DAT)* wait stays at 500 ms while now containing the last block's program busy — verbatim the argument raising the other three | item 2 made **conditional** on Gate 3's A2 §2.2.6 transcription, so the ratified list cannot end up narrower than its own justification |
  | **C-4** | **the one FUNCTIONAL finding on either amendment.** The spec said the seam already knows the medium's extent; it does not during a write-back. As written, every data write would have been classed a window write and the release would have delivered `runs=1761` — **the whole gain, zero** | the write-back derives the extent before arming; the arrival rule consults it under `SEAM_WRITEBACK`; Gate 3 **asserts** it is armed whenever the mode is |
  | **C-5** | H-1 claimed *"no intermediate result"*, contradicted by the finite write buffers A1 itself cites | softened to "no tuning knob", which is what is true |
  | **C-6** | the board's `runs=` criterion read a flat **2**, which a **correct** run on a fragmented copy would fail | the figure derived from the load capture: 2 contiguous, *f* + 1 for *f* fragments, readable beforehand at no board cost |
  | **C-7** | Gate 0's per-node dispositions were *"held with the record"* — i.e. gone | **declared unsatisfied, not papered over**: no PDF tooling here either, so the list is **registered as owed** rather than invented. The session's first repair promised a `§2.1` appendix it could not produce and corrected itself |
  | **M-1…M-5** | CMD11 attributed to CONV-SD5; a supersession range one line too long; ADR-0060 S3.4 cited for a D9 rule; 0.290 vs 0.288 s and "15 %" for 15.7 %; an inference presented as ratified text | all applied |

  Revision 1 was drafted after R0466's
  **Gate 1 closed** (`releases/R0466_SD_Write_Speed/specs/sd_write_speed.md`,
  2026-09-17), on that release's Gate 0 record
  (`releases/R0466_SD_Write_Speed/docs/research_gate0.md`, 2026-09-16,
  investigated on the `gate-deep-investigation` subagent under
  `docs/guides/GATE0_RESEARCH_PROTOCOL.md` and re-verified by the
  orchestrating session on the code, the pinned FatFs source and the
  committed captures). **Owed next: a blind Gate 2, then Francesco's
  ratification** — R0466's single hard stop before Gate 3.
- **Amends (§24.2 controlled redefinition, declared):** **no decision of this
  ADR changes its text.** What A1 redefines is **behaviour this project has
  already validated**, and §24.2 requires that to be done through a controlled
  release rather than silently:
  1. the **command sequence** a write-back puts on the card — 1,760 CMD24
     single-block writes become one counted CMD25 run plus one CMD12
     (validated on the board on 2026-09-16: the write-back that produced
     `sha256=cf24d764…63637`, byte-identical to the host's reproduction);
  2. the **seam's failure semantics** — `disk_write` no longer necessarily
     reaches the card inside the `disk_write` call, so a device failure can
     surface at a later flush point and is named by the phase it surfaced in
     (validated by R0463's Gate 4 host half, 141 storage checks);
  3. `disk_ioctl(CTRL_SYNC)`, whose ratified-era comment *"Nothing is
     buffered below this seam"* (`src/hal/rpi4/am_storage_rpi4.c:386`)
     **inverts and becomes real work**.

  **One honest scope note, rather than a claim of exemption:** §24.2 is
  titled *Backward Compatibility of Machine Behavior*, and the behaviour
  redefined here is **HAL platform behaviour**, not emulated machine
  behaviour — `src/machine/` is untouched by R0466. A1 declares the
  redefinition under §24.2's discipline anyway, because the behaviour was
  validated at a Gate 4 on real hardware and the alternative is redefining it
  without declaring it.

  **What is preserved, and is the point of the release:** D5's in-place
  whole-image write-back and its `f_write` / `f_sync` / `f_close` sequence
  (D4's call list is unchanged, and the deferral lives **below** the FatFs
  seam, not in it); all five guards, guard 2's per-sector whitelist included;
  the printed SHA-256's meaning; D3's stop points and N = 1; D9's placement;
  D8's acceptance; CONV-SD1, CONV-SD2, CONV-SD3; and ratification items 1–6
  above, none of which moves.
- **Evidence.**
  - The board capture that fired the trigger:
    `releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`
    — `storage: written stop=5781233us bytes=901120 fsync=0
    sha256=cf24d7646ecf2a6f…63637 generation=8`.
  - The host reproduction of the same guest write, and the `unadf` read-back:
    `releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md`.
  - The rule, in full, with every superseded R0463 section cited by line:
    `releases/R0466_SD_Write_Speed/specs/sd_write_speed.md`.

