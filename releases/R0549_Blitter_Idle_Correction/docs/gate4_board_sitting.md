# R0549 Gate 4 — the board sitting, 2026-11-01: the reading

Read by the session (Opus 5.5, `claude-opus-5-5`; Gate 4 runs on Sonnet by default, on Opus here: a recorded deviation under rule 14, the session in force). The board work was Francesco's alone; the session read the captures.

## What was booted

Run sheet `run_sheet.md`. Five kernels from `e02efdef` (`tests/target/r0549_images.txt`), placed in `/home/francesco/aminds-target-images/` with `SHA256SUMS`. All five boots were run. Capture hashes: `gate4_sitting_evidence/captures_2026-11-01.sha256`.

| boot | image | title | capture | disk loaded (sha256) | stop | `FATAL`/`WARNING` | `throttled` |
|---|---|---|---|---|---|---|---|
| 1 | F | *State of the Art* | `r0549_c1_f_sota.log` | `6eb968f6…` | `t=260` | 0 | 0 on all 52 status lines |
| 2 | F | *Capricorn One* | `r0549_c2_f_capricorn.log` | `47d891f1…` | `t=285` | 0 | 0 on all 57 |
| 3 | F | *Workbench 1.3* | `r0549_c3_f_wb13.log` | `921ccb7e…` | `t=200` | 0 | 0 on all 40 |
| 4 | H | *Capricorn One* | `r0549_c4_h_capricorn.log` | `47d891f1…` | `t=240`, 12,165 `[BH]` lines | 0 | 0 on all 48 |
| 5 | H | *Workbench 1.3* | `r0549_c5_h_wb13.log` | `921ccb7e…` | `t=65`, 3,408 `[BH]` lines | 0 | 0 on all 13 |

- The banners are `r0549-bench-f` (with `flip-core=on flip-cut=on`) and `r0549-bench-h` (with `board-hash=on id=e02efdef23fa…`), as built.
- Boot 2 and boot 4 ran past their stops. A capture that runs long is not short, so neither is invalid.
- **F boots:** `ratio=100` on every status line. On the last line `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad` and `fstall` are all 0, as at R0546's sitting (b2).

## The board Oracle (H, R0544's tool) — PASS

`tools/board_compare_exit.sh` with `refexport_new` and `oracle` of the same commit (`/home/francesco/aminds-build/r0549-board/build-r0549-cmp`); outputs in `gate4_sitting_evidence/`.

- *Capricorn One*: **12,164 fields equal**, 1 not compared (the line cut by the power-off). `EXIT 0`.
- *Workbench 1.3*: **3,407 fields equal**, 1 not compared (the same). `EXIT 0`.
- The grammar check (`tests/check_cores_log_grammar.sh`) passes on both.

The board therefore runs the corrected machine, the one the Oracle holds equal to the corrected Reference at ε = 0 (`gate4_host.md`), field for field on both titles.

## His statement

All his words are quoted in `gate4_sitting_evidence/statement_words_verbatim.txt`, in the order received. Two points needed a question; the session asked both times and did not map his words.

- ***State of the Art*.** His first words, "i fantasmi delle mani … dovrebbero mancare-> SI", could read either way; asked, he wrote **"fantasmi: no"**: the comb is gone, which is what A3 predicts and what video 6LQZejQ3t54 shows. **"la musica finisce insieme alla ballerina- >SI"**: R-SOTA-MUSIC-END's symptom is gone on the board. Tearing: "tearing no".
- ***Capricorn One*.** "immagine e suono come al solito sì, tearing. ok." He also wrote "ho notato dei problemi che ci trasciniamo dall'inizio (la linetta e poi la scheramta arancione è tagliata a sinistra si una fila di pixel)". The dash is R-CAPRI-LINE. The orange screen cut on the left is **new to the register** (row R-CAPRI-LEFTCOL, opened at this freeze); pre-existing by his account, not part of R0549.
- ***Workbench 1.3*.** "free memory 887200": the value predicted at Gate 3 (887144 before; one 56-byte IntuiMessage no longer needed, `gate3_implementation_notes.md` §5). Tearing: "tearing = no".
- **For all titles:** "scatti o lampi no, immagine in ritardo no, firmware del 6 ottobre sì."
- **Boot 4:** "un po' lento". The H image's `ratio` reads 95 on three status lines and 97 on one, with catch-up lines at 102–112; R0546's H image of the same title read 95 three times, 97 and 98. The H image hashes every field and has no flip core: it is an instrument, not the shipped image. Recorded, not judged.

## The write test — NOT DONE, by his decision

The correction plan (step 10) and the run sheet asked for "the write test as usual". **That was a defect of the session's plan:** the usual test (R0531, R0543) needs its own kernel built for `wbtest.adf` (a fresh copy of `r0531_test.adf`) and two boots, and none was built; boot 3's `Wb13_1.adf` writes nothing (`gen=0` throughout). The session told him and asked; his words: **"test scrittura no"**. So R0549 has no write test. It is recorded as not done, never as passed. The next sitting of the shipped image can carry one if he wants it.

## Outcome

No stop condition of the run sheet fired. The captures are clean, the board Oracle is PASS on both titles, and his statement is complete: the comb gone, the music ending with the dancer, Workbench's free memory as predicted, picture and sound as usual on *Capricorn One*, no stutter, no lag, the same firmware. **Gate 4 is done: Gate 5 follows.**
