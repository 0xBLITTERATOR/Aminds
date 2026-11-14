# R0555, Gate 5: the freeze, 2026-11-14

The session ran this freeze on Opus 5.5 (`claude-opus-5-5`). The Gate Model Policy default is Sonnet, so this is a deviation recorded under rule 14. His Q6 a (2026-11-09) put Gate 3 onward on Opus.

## 1. His decision, verbatim

The session asked him (in Italian):
- **Q1:** (a) freeze R0555 as an improvement that becomes the shipped image, with R-SPEED-SPOOKY left open and R0558 opened for core 0; or (b) keep working on core 0 inside R0555 and repeat the sitting.
- **Q2:** the K instrument's rule (a) requires `W_P = 0`, but the instrument always counts the drain switch's fixed cost. Either (a) record the defect here and correct the rule in R0558, or (b) correct it now.

His reply: *"R0555: Q1 a, Q2 a; R0557 SOTA a"*. The last item belongs to R0557.

## 2. What the freeze rests on

- **Gate 3, host** (`gate3_implementation_notes.md`, sections 1-13):
  - ADR-0085 is implemented, with Amendment A1 (RATIFIED 2026-11-10, *"R0555 A1: ratifico"*).
  - Mutants: M1-M21 killed, R0541's 26 of 26, R0528's 7 of 7.
  - The Oracle at epsilon = 0 on the four titles, serial and cores. The goldens are equal on the three acceptance titles.
  - `verify` on a clean clone of `3ceb4efd`: exit 0, 334 steps, 33,212 PASS.
- **The tree.** The freeze head differs from `3ceb4efd` only in documents and the sitting's captures, none of them a build input of `verify` (`git diff --name-only 3ceb4efd HEAD`: `.md`, `.txt`, `.log` and `.out` files only).
- **Gate 4, board** (`tests/target/sitting_2026-11-14/`). The images were built from a clean clone of `3ceb4efd` (`r0555_images.txt`). Every capture has no `FATAL` or `WARNING`, `throttled` = 0 throughout, and no `flip: refused` or `torn`.

| row | image | reading | his words |
|---|---|---|---|
| 1 | F *Spooky Town* | **Rule L does not hold:** 33 of 76 windows have late fields, 3,213 late fields in all (R0556: 45 windows, 9,892 fields). Only 6 windows are more than 20 ms behind: t = 30-50, up to 0.40 s, and t = 120, 0.11 s with the ring at 324. The rest (t = 100-115, 145-215, 300-350) are 1-3.5 ms behind at `ratio=100`. | *"Primo run completato, tutto come R0556. CI sono crepitii a t=45; 115 e 130."* |
| 2 | K all-P *Spooky Town* | **Rule (a) does not hold** (`k_allp_rule_reading.txt`): `T_P > B` at t = 30-40 (101.1-103.5 %) and at t = 300-345 (up to 100.3 %); `tmax` 112,154 at t = 120. `D_1 <= B` everywhere (at most 92,940). `fq`, `ww` and `mw` are 0 everywhere, so **`fqw = 0` on the board**. `W_P != 0` in every window comes from `sw` alone (finding R0555-KSW). | *"run 2 completato"* |
| 3-5 | F *State of the Art*, *Capricorn One*, *Workbench 1.3* | `ratio=100` after t = 30. `fmis`, flip `late`, `early`, `mix`, `fskip`, `fancbad` and `fstall` at 0. *Capricorn One* ends at `cdrop` 429 and `frep` 1,283 (R-PRES-F13). | *"1.si;2.no"* |
| 6-7 | H *Capricorn One*, *Workbench 1.3* | **The board Oracle PASSES:** 15,684 of 15,684 fields and 3,525 of 3,525 fields equal (`*.cmp.out`, `EXIT 0`, tools `build-r0555-cmp` from `3ceb4efd`). | *"ok tutto eseguito"* |

## 3. What closes and what stays open

- **R-SPEED-SPOOKY stays OPEN.** His goal, *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, is not met. Denise is no longer the limit: `D_1 <= B` in every window. Core 0 (the bus process) is the limit at t = 30-45 and at the cathedral's entry. Owner: **R0558**, opened by his Q1 a.
- **R0556-BOARD is CLOSED:** rows 3-7 covered R0556's rows 2-6.
- **R-PRES-F13 is CLOSED** as a disclosed difference. His eye saw no stutter: *"2.no"*.
- **New: R0555-KSW (his Q2 a).** ADR-0085 D8.1 adds the drain switch's ticks to `W`. On the all-P image the switch's fixed per-interval cost (about 218 switches and 2,300-3,300 ticks per 5 s window, with `lag` 0) makes `W_P` nonzero in every window, so D8.3 (a)'s `W_P = 0` cannot be met by construction. The correction goes into R0558, which reads the instrument again.
- **R-PRES-LAG-FALLBACK, R-CLX-WAIT, R-EXP-INLINE and R-SPOOKY-MARGIN** stand as registered.

## 4. Deviations

1. **The model:** Gates 3-5 ran on Opus (rule 14; his Q6 a).
2. **`r0555_f_spooky.log` also held an earlier run** (image `r0555-flazy-s`, 2026-11-08), appended before this one. Only the part from the `r0555-bench-f` banner onward is kept and read.
3. **`r0555_f_sota.log` begins after the image banner.** The capture does not itself name the image. The disk entry is *State of the Art*, and the status lines carry the F image's flip block. The row was not repeated (his *"Non farmi fare prove inultili"*).

## 5. Merge and delivery

- **The merge:** to `main` at this freeze. No Reference correction, so no tag; `reference/` is unchanged.
- **The shipped image:** `kernel8-r0555-shipped.img`, the *Workbench 1.3* F image of this sitting, identical except for its name. It takes the place of `kernel8-r0556-shipped.img` in the delivery directory, and the sitting images are removed.
- **The cores schedule ships with ADR-0085:** v2.1's two waits are gone, and Manifest v2.2 now describes the shipped machine.
