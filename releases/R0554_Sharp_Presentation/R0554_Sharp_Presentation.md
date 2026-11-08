# R0554 — Sharp presentation: 1080p 50 Hz, no interpolation in the firmware's scaler

**Status: FROZEN 2026-11-08 (Gates 0-5 complete); merged to `main` at the freeze, after R0553.**
- ADR-0058 Amendment A4 is RATIFIED 2026-11-08. His words, verbatim: *"0554 A4: ratifico; R3 a."*.
- The board scans out at 1080p 50 Hz with `scaling_kernel=8`.
- Full verify PASS at `bf12f242`.
- Gate 4: `docs/gate4_reading.md`. R-PROBE-FWREV is read and does not trigger; R-PA-1080-LOG is closed.
- The freeze: `docs/gate5_freeze.md`.

**Milestone.** It runs beside R0553 inside *SIMD Paths*, as a Platform Output change. Platform Output closed 2026-09-13; its residuals are held by the active milestone, as R-PA-720P was. The change has nothing to do with SIMD, and it is not a Roadmap edit: ADR-0058 D6.6's trigger fired, and R-PA-720P's owner was "the next release that edits the presented area". This release closes that row.

**Concurrency.** R0553 is open (Gate 3, branch `r0553-gate3`).
- R0554 touches `src/hal/rpi4/config.txt`, the B12 pin in `tests/check_smp_barrier.sh`, ADR-0058, ADR-0084 and the state file.
- R0553 touches none of these except the state file, which each release edits in its own row.
- The integration is serialized at each freeze (`CONCURRENT_RELEASE_PROTOCOL.md`).

**Model.** Opus 5.5, the session in force (rule 14 deviation). Gate 2 runs on Sonnet, the policy default.

## Gate 0 — what was asked, what was tried

**His words, verbatim and in order, 2026-11-08:**
- *"Facciamo un ragionamento parallelo, vorrei valutare degli algoritmi di upscaling e dei filtri"*
- *"1.immagine morbida, 2 TV 1080p , non so se accetta i 50Hz. 3. Fissi, sceglierei il Migliore."*
- *"dove trovo i vari file di config?"*
- *"OK config-c-1080p50-nearest.txt"*, then *"ok"*
- To two questions: *"Sì, provate, C migliore"* and *"Tutto ok"*.

**The reasoning I gave him, in short.**
- At 720p50 the picture is scaled twice: by the firmware (512 to 720) and by his 1080p TV (720 to 1080).
- The order to follow is geometry first, then looks. Filters that change the drawing (pixel-art upscalers) were advised against, and CRT filters were offered only as an option. He chose "fissi, il migliore".

**The sources.**
- The Raspberry Pi legacy `config.txt` documentation gives CEA 31 as 1080p 50 Hz (`docs/adr_0058_a4.md` A4.2).
- `scaling_kernel` is not documented. It was offered to him as an experiment, labelled as such in the file he loaded.

**The variants.** Three `config.txt` files in `/home/francesco/aminds-target-images/`, with sha256 in `SHA256SUMS`:
- `config-a-720p50-oggi.txt` (byte-identical to `src/hal/rpi4/config.txt`);
- `config-b-1080p50.txt`;
- `config-c-1080p50-nearest.txt`;
- the instructions, `LEGGIMI-config.txt`.

The kernel was the shipped `kernel8-r0551-shipped.img`, unchanged.

**His reading:** C is the best. Picture, sound and no tearing as usual. No log and no photograph were received.

## Gates

| Gate | state |
|---|---|
| 0 | DONE 2026-11-08 (above; the board trial was his) |
| 1 | DONE 2026-11-08: `docs/adr_0058_a4.md`, revision 1 |
| 2 | DONE 2026-11-08: blind review 1 (Sonnet), PASS WITH CONDITIONS (`docs/gate2_blind_review_1.md`); discharged by revision 2 |
| ratification | **done 2026-11-08**: *"0554 A4: ratifico; R3 a."* |
| 3 | DONE 2026-11-08 (`docs/gate3_implementation_notes.md`): `config.txt`, B12's declared hunk (mutation-checked), the source re-read, the annotations, the mutation runners' copy lists; full verify PASS at `bf12f242` |
| 4 | DONE 2026-11-08 (`docs/gate4_reading.md`): his reading of the variants ("C migliore", "Tutto ok") and, at the one sitting with R0553, the probe identical to R0534's and the 1080p50 boots clean |
| 5 | DONE 2026-11-08 (`docs/gate5_freeze.md`): merged to `main` after R0553 |

## Gate 2 blind review 1: the discharge (revision 2)

| finding | discharged by |
|---|---|
| 1 BLOCKING (the hash citation) | D4-A4 cites `am_fb_rpi4.c:901-907` and ADR-0081 D8.4 (H and W images only), and names the shipped kernel's sha256 |
| 5 (relayed reading) | A4.2 labels it; Gate 3 re-fetches it into `docs/sources/` |
| 6, 7 (unsourced behaviour, the title) | D2-A4 says "requested"; the behaviour on another firmware is "not known", observed once |
| 10 (B12's code) | A4.5 item 2: a second step on `unflip`'s output; `:970` and `:1048` amended |
| 11 (R-PROBE-FWREV) | A4.5 item 7 and his R3 |
| 12 (missing annotations) | A4.7 extended with the header, D6.6's first sentence, the Amends line, ADR-0084 `:330`, ADR-0074 and the register |
| 13 (active time) | A4.7's ADR-0084 row |
| 14 (uneven columns) | D3-A4 |
| 15 (nothing measured at 1080p50) | A4.5 item 6, register row R-PA-1080-LOG |
| 16, 17 (framebuffer, overscan) | D4-A4; A4.6's precondition |
| 3, 18 | already tagged; the model line now cites the harness and the settings |
