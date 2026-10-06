# R0530 — Workbench 1.3 hangs on the reboot after a write (R-WB1)

**Model in force for this step: Opus** (`claude-opus-5-5`), run as the `gate-deep-investigation`
subagent with an explicit `model: opus`. **Recorded deviation (rule 14):** the agent's frontmatter model
is **Fable**; its first invocation on 2026-10-05 failed with a Fable usage limit (HTTP 429), so this is
the recorded fallback to Opus. **Effort: high**, read from the settings files (`~/.claude/settings.json`:
`modelSettings.claude-opus-5-5.effortLevel = "high"`; the project's `.claude/settings.json` sets no model
and no effort).

**Gate 0 opened and done 2026-10-05.** Research only: no `src/`, `include/`, `tools/`, `tests/`, ADR,
Manifest or Roadmap edit; `reference/` untouched; nothing committed; ADFs and ROM used only as scratch
copies, no content byte quoted; logs `logs/r0530_*`. Tree: HEAD `71db5e0a`, host tools `build-r0529/`.
Full evidence: `docs/gate0_research.md` (S1–S8); instruments `docs/gate0_scratch/`.

**The finding** (R-WB1, `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:141`; R0529's sitting,
`releases/R0529_Disk_Swap_Amiga_Time/docs/gate4_board_sitting.md`): after a session that wrote to its
diskette, Workbench 1.3 stops at the AmigaDOS window, drive at cylinder 47 with the motor on; reproduced
on the host on the new machine and on the Frozen Reference with `card_wbtest_hang.adf` (`cd013e91…`).

## Result

1. **Where it hangs (S2).** Not in a loop: the CPU sits in Exec's idle `STOP` (`$FC0F94`) with every task
   waiting, in the middle of the startup-sequence (the constant frame is the AmigaDOS window the golden
   also shows from field 1,773 to 3,177). **`trackdisk.device` is blocked in Exec `WaitIO` on a
   `timer.device` `TR_ADDREQUEST` (2,869 µs) that is never answered**; the File System, the CLIs and `CON`
   wait on trackdisk; the motor stays on because trackdisk never reaches its motor-off.
2. **Why the timer never answers (S2).** At field 2,502 a **CIA-A timer B underflow lands inside Exec's
   level-2 server chain** — after the CIA-A server has read the ICR, after `timer.device` started a
   ≈ 131 µs one-shot from that same chain, before Exec clears INTREQ PORTS at the end of the chain as
   RKM node030C says the system does. The model sets PORTS **only on the falling edge** of CIA-A's /IRQ
   (ADR-0023 D5, interpretation **I-4**; `reference/src/machine/am_chipset.c:10443-10455`, the same text
   in `src/machine/am_chipset.c:7953-7964`); the edge fell while PORTS was already set, Exec's clear
   erased it, and /IRQ — released only by an ICR read — stays low for ever. No level-2 interrupt is ever
   taken again: timer B, and with it `timer.device`'s microsecond queue (and the keyboard), are dead.
3. **Which block causes it (S3): none, in the sense asked.** Restoring the root (880) alone, or the
   `Expansion` directory (1357) alone, makes the stock Reference boot; every other single block keeps the
   hang. The changed blocks only move *when* the boot reads what, and so when `timer.device` arms its short
   one-shot: the diskette is a **timing trigger**.
4. **The diskette is faithful and consistent (S4).** Full OFS walk: no checksum, key, parent, hash, chain,
   size or bitmap error; the bitmap matches the tree exactly; every file closed (header size = data).
   **Correction:** in the original, block 1573 is the **bitmap**, not `Expansion/.info`; the guest created
   a **new** 16-byte `Expansion/.info` there (complete), rewrote `Utilities/.info` at the same size, and
   made `A` and `B`; block 1587 is a free, stale bitmap generation. Who wrote the two `.info` files cannot
   be attributed (session 1's starting copy is lost) and it does not matter to the cause. The write path
   is exonerated. The `Cbis` diskette (`5056324d…`) boots.
5. **Would a real A500 hang? Most probably not [inferred] (S5; its source grade was raised at Gate 2 — `docs/gate0_research.md` Addendum A: AHRM nodes 029F/02B1 describe the lines as level-sensitive, wired-OR inputs).** The AHRM (node0168) is transition-worded
   and silent on a clear while INT2\* is still low. But the documented system design — a shared INT2\*
   line (node0163), a server chain that may end early when a server claims the interrupt (RKM node030B),
   the clear done by the system after the chain (node030C) — is safe only if PORTS/EXTER follow the line's
   level. WinUAE 5.0.0 (`975a167c`) and vAmiga (`899da5dd`) both re-assert PORTS/EXTER after any INTREQ
   write while the CIA's IRQ is active (hypothesis grade, independence not established).
6. **The decisive experiment (S6).** The Frozen Reference with only that rule changed to level (scratch
   copy) **boots the written diskette to the Workbench quiescent frame** and reproduces **all three
   acceptance goldens' F lines byte-identically** (Workbench 1.3, *State of the Art*, *Capricorn One*).
7. **Verdict: (a), a model defect** — the edge-only PORTS/EXTER latch, I-4 — with the honest qualifier
   that I-4 was a disclosed interpretation and no primary source states the latch's re-assert; the evidence for level
   is the primary description of the lines (Addendum A) plus inference from the documented system design plus the two cross-checks plus S6. The defect is in the
   **Frozen Reference** as well as the new machine, and it can strike any board session (a CIA-A event in
   that window silences timer and keyboard). The September occurrence of R-WB1 is plausibly the same
   [inferred].
8. **Architecturally significant → Gate 2.** The fix reverses a ratified decision (ADR-0023 D5) and
   touches the instrument everything is measured against. Also found: I-4's residual has **no live register
   row** (owner, trigger); this release is its trigger.

## Questions that are Francesco's

1. **Adopt the level-sensitive PORTS/EXTER latch** (an ADR-0023 amendment replacing I-4), on the evidence
   above — or require hardware evidence first (this ADF on an original A500, if one is available to him)?
2. **The Frozen Reference.** It carries the same defect. Amend `reference/` (and re-tag; the three goldens
   do not change, S6) — or leave it frozen and let the new machine diverge from it on this point (the
   Oracle's acceptance set would still pass at ε = 0, but any run that meets the race would differ)? This
   touches Manifest §2.3.1 and is his alone.
3. Whether the amendment also states the re-assert timing (in the same colour clock as the clearing write,
   as both emulators do, or at the next one, as the S6 experiment did) — a detail Gate 1 must propose; no
   source gives it.

## Francesco's decisions (2026-10-05)

His words: *"1. Adotta la correzione su questa base. 2 correggi il riferimento"*.

1. **Adopt the level-sensitive PORTS/EXTER latch on the Gate 0 evidence** (no
   hardware test first) — an ADR-0023 amendment replacing I-4.
2. **Correct the Frozen Reference too** (`reference/`, re-tagged), as Manifest
   §2.3.1 allows "to correct a behaviour shown wrong against the Authorized Technical
   Ground Truth" (and Roadmap v2.1: "a release correcting a behaviour proved wrong against
   ground truth"). **The grade of that "wrong" (Gate 2 C1, A1 revision 2):** an admitted
   primary source (AHRM nodes 029F, 02B1) describes INT2\*/INT6\* as level-sensitive,
   wired-OR interrupt inputs, node0168 is consistent with it, and the model's reproduced
   hang contradicts the documented system design; the hang is the **model's** failure, not
   independent ground truth, and the INTREQ latch's re-assert after a clear written while
   the line is low, and its timing, remain an interpretation (R-0023-I5, R-0023-TIMING).
   The three goldens do not change (S6), so the Reference and the new machine stay comparable.
3. (Gate 0's Q3, the re-assert timing, is a technical detail Gate 1 proposes
   and the amendment's ratification settles.)

## Gates

| Gate | Status |
|---|---|
| 0 | **DONE 2026-10-05** (Opus, rule-14 fallback from Fable, effort high) — the findings above; `docs/gate0_research.md` (S1–S8), `docs/gate0_scratch/` (probe, trace, OFS walk, task decoder, bisect, the level-latch experiment patch), logs `logs/r0530_*` |
| 1 | **DONE 2026-10-05** (Sonnet 5.5) — `docs/adr_0023_a1.md` (Amendment A1 to ADR-0023, **Proposed**: PORTS/EXTER follow the CIA `/IRQ` level, I-4 withdrawn and I-5 adopted, re-assert at the next colour clock in revision 1 — proved equal to the same-clock form on four workloads; **revision 2 adopts the same-clock form, see row 2** — `irq_prev_*` kept, the Reference corrected as base `8aa205e5` + `reference/corrections/R0530_level_latch.patch` with `check_reference_frozen.sh` retargeted and a new tag `frozen-reference-r0530` (old tag kept), `golden/` untouched; six points for Francesco) and `specs/irq_level.md` (the two-condition change in both trees, T-LEVEL on both builds, T-CHAIN as guest code, T-HANG on a copy of the hang diskette, T-GOLD/T-BAR, structure checks, ten mutants in revision 1 (thirteen in revision 2), Gate 4 list, a short board item for the next batched sitting). Gate 1 scratch differential (`docs/gate1_scratch/`, nothing outside this folder touched): on the three titles the corrected machine's complete barrier stream equals the unchanged machine's byte for byte and the Reference reproduces the goldens; the hang diskette boots on both machines; `ctest` 204/205, the one failure being three order-A checks of `machine_interrupts` (the I-4 observable), to be rewritten where they live |
| 2 | **RATIFIED by Francesco 2026-10-06 ("ratifico A1 ad ADR-0023, 1–6 sì", revision 2, tree `86ac9aee`)** — attempt 1 PASS WITH CONDITIONS (C1–C5, Opus, a recorded rule-14 deviation), applied as revision 2; his six answers: the same colour clock; `irq_prev_*` kept; `golden/` unchanged; the Reference corrected (base plus recorded patches); tag `frozen-reference-r0530`, old tag kept; freeze on host evidence, the board repeat at the next batched sitting. History: `docs/adr_history.md`; the ratified text is appended to `docs/adr/0023-interrupt-backbone.md` as Amendment A1 (R0530) (2026-10-06, Sonnet). `docs/gate2_blind_review_1.md` (verbatim, with the dispositions); revision 2: `docs/adr_0023_a1.md`, `specs/irq_level.md`, `docs/gate0_research.md` Addendum A (the corpus-wide sweep, C1: AHRM nodes 029F/02B1 describe INT2/INT6 as level-sensitive, wired-OR inputs; the re-assert and its timing stay an interpretation), the timing now the same colour clock with T-COP (C2), the Reference governance base-plus-patch with a README list the guard checks (C3), the edge-wording sweep completed (C4), the clear-then-read cost and tests L13, L14 (C5). Escalation to Opus was the orchestrator's choice (Gate 0 finds no new machine state; a reversed ratified decision inside the Frozen Reference) |
| 3 | **DONE 2026-10-06** (Sonnet 5.5) — the level latch with the same-colour-clock re-assert in `src/machine/` and, by the ratified base-plus-patch procedure, in `reference/` (`reference/corrections/R0530_level_latch.patch`, sha256 `f2baed22…`, applies strictly to `8aa205e5`; MANIFEST regenerated; `check_reference_frozen.sh` fails on tampered copies); the hang diskette boots to the golden quiescent frame on both machines; the three goldens byte for byte; barrier streams unchanged; 13/13 mutants killed; ctest 214/214; `verify` 0 `[FAIL]`; images 40/0; orchestrator mutation (EXTER write-path re-assert removed) killed by T-LEVEL — `docs/gate3_implementation_notes.md` |
| 4 | **DONE 2026-10-06** on the committed tree `3ebcf283` (tag `frozen-reference-r0530`): R0517 `acceptance.sh` — Oracle frames and progress PASS at ε = 0 on the three titles, BARRIERS identical at 3,993,600 / 3,744,735 / 1,872,000; `check_reference_frozen.sh` PASS; `verify` 30,848 `[PASS]` lines, 0 `[FAIL]`; images `r0530-hash` (910,920 B, `6971ba1660278287…`, id `3ebcf283…` clean) and `r0530-bench` (889,124 B, `9467c787014fd9ab…`, `disk=wbtest.adf`), boot check 40/0 each. Board: the write-then-reboot repeat joins the next batched sitting (Francesco's decision 6) |
| 5 | **FROZEN 2026-10-06** — R-WB1 closed on the host (the diskette boots on both machines; reopens if the board's repeat hangs: R-WB1-BOARD); R-0023-I5 (confirmation on an original A500, owner Francesco) and R-0023-TIMING (the same-colour-clock convention) open with their triggers; the Frozen Reference corrected and re-tagged `frozen-reference-r0530`, `frozen-reference` kept |

**Model recommendation for Gates 2–3 (Gate 1, for the orchestrator):** rule 13's trigger (new architecture or new CPU state) is **not** met — no new state, two conditions — so by the policy both stay Sonnet; but because the change reverses a ratified decision inside the Frozen Reference, **recommend Gate 2 (the blind review) on Opus as an explicit, recorded rule-14 deviation (the R0529 precedent), Gate 3 on Sonnet** (two conditions, comments, a patch and tests, all specified).
