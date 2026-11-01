# R0548 - Clean Without Hook: no audio wait hook inside any framebuffer cache clean (level 2 of the B1-HANG fix)

**Status: NOT OPENED AS A RELEASE, by Francesco's decision of 2026-11-01, verbatim: "R0548 Q0: a; boot tastiera alla prossima seduta sì".** Q0 (a), as put to him (`docs/q_domande.md`, and his request for a fuller explanation answered in the session the same day): R0548 is not opened as a release, and level 2 becomes a register row carried to the *Components on Cores* closure audit (R-HOOK-L2), which fires if a wait hook stops in any image. Q1-Q7 lapse. The identifier R0548 stays recorded and is not reused (§10.1). This Gate 0 record is kept as the evidence the row rests on. The keyboard boot (R-KBD-SOTA) goes to the next sitting.

*(Before his decision: "Gate 0 written 2026-11-01; questions to Francesco pending. Gates 1-5 not started.")*

**The orchestrating session's review (Opus 5.5, 2026-11-01):** it checked the central finding in the code. In the shipped image (F), once `fc_start` has run, `gov_present_gated` publishes through `am_fb_rpi4_fc_publish_closing` (no hook, under `AM_CORES_FLIP_CUT`) and returns (`src/hal/rpi4/main.c:1393-1400`); `vs_flip_now` and its `am_fb_rpi4_flip` are not compiled in a flip image (`main.c:1179`). The premise of his decision of 2026-10-31 has therefore changed: that day the shipped image was R0543's, flip-off, cleaning with the hook every field. The session added **Q0** to `docs/q_domande.md`: open R0548 as a release, or carry level 2 to the closure audit as a register row. It recommends the latter. It also proposed a keyboard boot of the current shipped image on *State of the Art*, independent of level 2.

**Model in force for this step: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default (Concurrent Release Protocol rule 11). `.claude/settings.json` carries no model pin. The model decision for the release is in `docs/gate0_research.md` section 8: Sonnet for every Gate.

**Kind:** an HAL change in `src/hal/rpi4/am_fb_rpi4.c` (a deletion of a call and the rewrite of its checks), a possible new ADR (ADR-0085, to be written at Gate 1 if Q3 is (a)), and a board sitting that is Francesco's alone. Nothing in `src/machine`, `include/` or `reference/`.

**Branch:** `r0548-gate0` (worktree `/home/francesco/projects/r0548-wt`), from `main` `ec02089b`. Not committed.

## Why now

Francesco, 2026-10-31, verbatim: "R0546: correzione D9; poi release per il livello 2". Level 1 (R0546 part C, frozen 2026-10-31) took the wait hook out of the publication's clean in the images with the cut, because core 0 stopped inside the hook called from that clean (finding B1-HANG). The access that never completes was not named. Level 2, as put to him and received: no audio wait hook inside any framebuffer clean, in every image including the shipped one, with an audio measurement sitting; the ledger adds that the hook stays in the long device waits (SD, UART). His order after R0549 (D4): R0548, then the Components on Cores closure audit proposal; R0550 (the presented area widened) after R0548.

## Result of Gate 0 (details and evidence: `docs/gate0_research.md`)

1. **In the shipped image, level 2 changes almost nothing at run time.** After the flip core's handover core 0 runs no hook-carrying clean and no mailbox spin. What is left in F is `am_fb_rpi4_init`'s whole-allocation clear, once at boot (100 hook calls of 64 KiB; the Kickstart stage's second init; the first init runs before the hook is installed). The binary changes; the board's behaviour during play does not.
2. **The real change lands in images that are not shipped**: the flip-off images (S, H, bench; 20 hook calls per present, every field) and the flip-core-no-cut images (G, M; 20 per closing buffer). No flip-off image stays byte-identical, because the hook leaves `fb_clean_lines`.
3. **"Framebuffer cache clean" covers `fb_clean_lines`** (init, the flip, the no-cut publication) **and not the mailbox spins (`mbox_call`) or the hash image's buffer wait.** The boundary is his (Q1).
4. **Numbers.** Audio on the DMA path: the chain is at least 5 fresh segments, about 23 ms [computed from `min_fresh_segments=5` and 41.6 ms per 2,304 samples]; the longest producer gap on the shipped F is 14.0 ms; a hook-free buffer clean is about 1.2 to 1.6 ms on a non-drawing stage [computed from R0456's 60-82 us per 64 KiB]; positive margin, with the caveats in 3.2. **On the polled fallback the hook-free clean exceeds the 577 us FIFO**: level 2 starves the fallback by construction (Q2). Keyboard: 16-byte FIFO [UNSOURCED depth, carried by R0474 and corroborated by its sitting]; 25.6 ms at the firmware floor, 8.6 ms with the mouse moving [computed]; `State of the Art` already makes 11.7-14.0 ms gaps [measured], and no capture with input traffic exists on that title. A pass/fail keyboard margin cannot be computed from the repo.
5. **ADR route (recommendation):** a new short ADR-0085 amending ADR-0056 D7 and ADR-0052 A1.1 (with in-place annotations and ADR-0084's note). He ratifies before Gate 3.
6. **Sitting:** the new shipped-configuration image on the three titles and the current shipped image (`kernel8-r0549-shipped.img`) as the control on *State of the Art* with the same input script: four boots; pass rule P1-P5 in `docs/gate0_research.md` 5.4, declared before capture.
7. **Residual:** level 2 does not name the failing access. It removes the clean as the place the hook is called from, not the hook from the tree.
8. **Escalation:** none. Sonnet for Gates 0-5; Fable only for a named finding.
9. **Interactions:** R0550 re-derives the margins on its wider window; the closure audit follows; three new register rows proposed.

## Scope (recommended; subject to Q1-Q7)

- `src/hal/rpi4/am_fb_rpi4.c`: `fb_clean_lines` loses its hook call and counter; `fb_clean_lines_nohook` and its guard fold into it (one clean routine, the loop of level 1); `am_fb_rpi4_set_wait_hook` and `mbox_call`'s spins stay (Q1 (a)). Comments corrected in place (the stale "18 calls").
- ADR-0085 (Q3 (a)); in-place annotations of ADR-0056 D7, ADR-0052 A1.1, ADR-0084's note.
- The static check and the host test of R0546 part C rewritten where they live (`check_publish_clean.sh`, `run_publish_nohook_test.sh`), plus new checks in this release's own `tests/host/`.
- A rule file and two readers for the sitting, declared and committed before the capture.
- The images rebuilt (F', and the control kept as the current shipped image), a board sitting by Francesco.

## Out of scope

- Naming the failing access (a future finding; register row proposed).
- `uart0.c`, `am_sd_rpi4.c`, `board_hash.c`: the hook stays in the long device waits; `uart0.c` is pinned to the base by B12 and R8.
- The polled fallback's redesign (Q2 (c)).
- R0550's window; the write test (R-WRITETEST-R0549); R-CAPRI-LINE.

## Dependencies and order

- **After R0549** (frozen). **Before** the closure audit proposal and **before R0550** (both his orders). R0550 shares `am_fb_rpi4.c`; integration is serialised.
- Gate 3 needs the toolchain (`aarch64-none-elf-gcc`, absolute `CMAKE_TOOLCHAIN_FILE`) and builds in `/home/francesco/aminds-build/`; the board images go to `/home/francesco/aminds-target-images/` for the current sitting only.

## Gates

| Gate | state |
|---|---|
| 0 | **DONE 2026-11-01** (Sonnet 5.5): `docs/gate0_research.md`, `docs/q_domande.md` |
| 1 | pending Q1-Q7: ADR-0085 draft (if Q3 a), `specs/clean_without_hook.md`, the rule file for the sitting |
| 2 | Sonnet; a blind read of the ADR's wording against `docs/gate0_research.md` 3 (no architecture review: section 8) |
| 3 | Sonnet; the edit, the rewritten checks with mutants, `verify`, the Oracle at epsilon = 0, the images, the image-difference row |
| 4 | host part, then Francesco's sitting (four boots), two readers |
| 5 | freeze on Sonnet; merge on his decision, as R0546 and R0549 |

## Questions for Francesco

`docs/q_domande.md` (Italian). Summary: Q1 the boundary of "framebuffer clean" (cleans only / the whole driver); Q2 whether to proceed given the shipped image barely changes, and what the polled fallback does; Q3 the ADR route; Q4 the sitting's boots; Q5 whether the RP2040 can be driven in the sitting; Q6 the pass rule; Q7 whether the shipped image gets a new instrument.

## His decisions

(None yet for this release. The words that open it are quoted under *Why now*.)
