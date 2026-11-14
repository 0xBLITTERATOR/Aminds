# R0558, Gate 5: the freeze, 2026-11-15

The session ran this freeze on Opus 5.5 (`claude-opus-5-5`); Gate 5 runs on Sonnet by default, so this is a deviation recorded under rule 14. Gate 0 and Gate 3 ran on Sonnet 5.5 agents.

## 1. His words, verbatim

- *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (2026-11-14).
- *"R0558: L1 c0, L2 5, A3 a"* (2026-11-14): rule L restated (`lead_min_us >= -5000` in every window, `ratio=100`, `throttled=0`, his ear; strict `late` printed); no governor change; ADR-0085 A3 narrowed to S1 and RATIFIED.
- On the sitting: *"ma a cosa servono le righe 2-5 se abbiamo chiuso la 558?"*; *"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"* (the pictures and sound, not the kernels); *"ok la riga 1 è stata completata"*; *"completata anche la riga 2"*; *"fatto"* (the SD's disk copied to the PC).
- The freeze: *"ok procedi"*, then *"R0558 congela, R0559 apri"* (2026-11-15).

## 2. What the freeze rests on

- **ADR-0085 A2** (R0555-KSW: `sw` counted only on a class change) and **A3 S1** (the pace-wait `pw`, `tmaxf`, `nb=N@96450`, counter 1 = `L2D_CACHE_REFILL` under `AM_CORES_K_PROBE` only), both RATIFIED.
- **Gate 3, host:** tests first (`test_ksw.c`, `test_probe.c` with 7 mutants, `check_r0558_structure.sh` with 8, `test_fields_ordinal.c`), the rule L reader and the S1 reader with selftests in verify; **clean-clone `verify` of `3ee7fce8` exits 0, 33,378 PASS** (`tests/host/verify_record.txt`; one load-sensitive flake of `test_bf_e2e` recorded there, not reproduced, no file of this release involved).
- **Identity:** with the option off, every image is byte-identical to the build before A3; the F and H images, rebuilt under R0557's names (H with R0557's commit id), are byte-identical to R0557's (`r0558_images.txt`). **The shipped image does not change: it stays `kernel8-r0557-shipped.img`.**
- **Gate 4, board** (`tests/target/sitting_2026-11-15/`), images from a clean clone of `3ee7fce8`:

  | row | image | reading | his words |
  |---|---|---|---|
  | 1 | S1 *Spooky Town* | Clean (no `FATAL`/`WARNING`, `throttled` = 0). `W_P` = 0 in every window; core 0's own work `O_P` up to 100,088 a line at t = 40 (103.8 % of B), about 101 % in the credits, t = 120 a burst (73 intervals over B); L2D refill 113-135 a line, flat (S1(c) readable, not void); Denise at most 93,343. **Deviation:** the capture starts after the banner, so `s1_map.py` says NOT MADE; the image is identified by the S1-only tokens (`reading_row1.md`). | *"ok la riga 1 è stata completata"* |
  | 2 | H *Workbench 1.3* | **Board Oracle PASS over 7,349 fields**, after a first refusal: the SD's `Wb13_1.adf` had changed since R0555's sitting (`6952ad1b5f02555c` against `6f70cef5124ae25b`); run with the SD's file as it stood (`reading_row2.md`). | *"completata anche la riga 2"*, *"fatto"* |
  | — | R0557's F *Capricorn One*, F *Workbench 1.3*, H *Capricorn One* | Not run, by his rule (PC output identical to a version already passed on the board, or covered by row 2's Oracle). | *"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, *"a"* |

## 3. What closes, what passes on

- **Closed:** R0555-KSW (A2); R0557-BOARD (row 2).
- **R-SPEED-SPOOKY stays OPEN** and passes to **R0559** (the lazy audio countdown, R-BUS-LAZY re-opened audio first by his Q1 b and Q2 audio): the map says core 0 is short by at most 3.8 % of a line, with no waiting to remove; Gate 0's board estimate for the lazy audio is 5-8 % of B (ESTIMATED).
- **R-SPOOKY-CATH-AUDIO** (his crackle at t = 130 with no late field) stays open; S1 added nothing to it.
- **The R0556 +3.5-4.5 % cost of `bpl_tick`** stays for the next release that opens `am_chipset.c`.

## 4. Merge and delivery

Merged to `main` at this freeze. No Reference correction, no tag. The sitting images are removed from the delivery directory; `kernel8-r0557-shipped.img` stays.

## 5. Deviations

1. Gate 5 on Opus (rule 14).
2. Row 1's capture lacks the banner (read by tokens, not repeated).
3. Row 2's Oracle ran on the SD's modified disk, not the PC's original.
4. The sitting was cut from five boots to two by his rule.
