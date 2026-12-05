R0579 - Visible Area: the presented area widened, and the columns past the line taken from the next row (ADR-0058 A5)
========================================================================================================================
(Converted by the coordinator from `release_document_draft.txt`, 2026-12-04.)

**Status (2026-12-04, Gate 5): FROZEN 2026-12-04** (his "Congela e unisci (Recommended)", `docs/gate4/risposte_congela.txt`; record `docs/gate5_freeze.txt`): the sitting S1 PASS (784 columns, five buffers, rule L 35 of 35), the verify on a clean clone of the merged head `31501125` VERIFY_EXIT=0 (36,739 [PASS], 0 FAIL, 4 [SKIP]; one load flake of r0542_bf_e2e in run 1, PASS alone twice), the image rebuilt from the merged head cmp-identical to `kernel8-r0579-f` (3ecee0f0...), delivered as `kernel8-r0579-shipped`; D6.2's horizontal half closed, R-PA-FW read at 784, R-PA-PICO-LAG open until R0580. The status that stood before follows.

**Status (2026-12-04, Gate 3): RATIFIED 2026-12-04 ("a: ratifico (Recommended)"); Gate 3 DONE on the host (Opus 5.5), not frozen.** Tests first with
their base runs (`docs/gate3/base_fail/`), the implementation, ADR-0058 A5 placed RATIFIED; main (R0578 frozen and merged, 992bc2e0) MERGED into the
branch (018681f7); the clean-clone verify of the merged head e32609de `VERIFY_EXIT=0` at its first run; the host Oracle (oracle_r0555.sh) epsilon = 0 on
four titles; T-ID against the new base: only the declared functions differ; `kernel8-r0579-f` built (3ecee0f0..., not delivered by Gate 3), the P image
kept. Record: `docs/gate3/gate3_record.txt`; his questions F9-1 .. F9-3 before the sitting S1 (`docs/gate3/run_sheet.txt`).
*(The status below is the Gate 2 status, kept.)*

**Status (2026-12-04, revision 4): Gate 0 DONE (his answers D1 a, D2 a, D3 a, `docs/gate0/risposte.md`); Gate 1
DONE (`docs/gate1/`); Gate 2 round 1 FAIL (`docs/gate2/round1_review.txt`: B1, M1-M3, m-1..m-10); revision 2 written
(`docs/gate2/revision2_record.txt`); his D1' "a: zona del manuale, centrata (Recommended)" (= W-a, 784 x 512, lores 93..485) and P "a: non adesso (Recommended)" received
(`docs/gate2/risposte.md`) and substituted (revision 3, `docs/gate2/revision3_record.txt`); Gate 2 round 2 (Opus) PASS WITH CHANGES (`docs/gate2/round2_review.txt`: MA-1, m-1..m-8) applied (revision 4, `docs/gate2/revision4_record.txt`); next: his ratification of A5 (`docs/gate2/domanda_ratifica.txt`).** Branch `r0579-gate0` from `main`
`4c841948`.
*(2026-12-04, m-1: this status said the questions were not yet put and Gate 1 not started, true only until Gate 0's answers.
Fixed, not worked around.)*

**Milestone:** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), which holds Platform Output's rows (R-PA-VERT, R-PA-TUBE,
C-PA1, R-PA-FW, R-PA-REGRANT; owner "the next release that edits the presented area (ADR-0058)"). Roadmap v2.4: Platform
Output's scope; no Manifest change (the Oracle's compared quantity is not touched, ADR-0058 A4 D4-A4). The release number is
the next in the one sequence.

## What opens it
His words, 2026-12-03, as received: *"Io a video vedo molto meno di quanto mostra Amiberry o un A500 reale. Potresti
verificare?"*, then four photos of his TV. That message is R-PA-VERT's trigger ("his word, or a title judged cut at the top
or bottom") and ADR-0058 D6.2's ("Francesco seeing content cut off"). Exploratory research (Roadmap 6) on branch
`research-visible-area` (`docs/research/visible_area/findings.txt`, `right_edge.txt`, head `ad153b46`) preceded this Gate 0.

## What it is
The presentation half of his report (research.txt 0.1 (P)): ADR-0058 Amendment A5.
- The presented rectangle widened by his choice (domanda D1; recommended: lores 108..470, 724 x 512, centred on the
  standard window, the left edge at the AHRM's horizontal blanking end, node004C), and in height if he chooses (D2;
  recommended: unchanged, 256 lines, node0063's "normally visible").
  *(2026-12-04, revision 3: his D1' a chose W-a, 784 x 512, lores 93..485, centred on the standard window, the 16 lores past 469 black; 256 lines stand.)*
  *(2026-12-04, Gate 2 round 1 B1: "108, the AHRM's blanking end" was a frame-mixed reading; node004C in its own frame
  gives the unblanked band lores 93..469 relative to the picture. The width is put to him again as D1'
  (`docs/gate2/domanda_d1bis.txt`; `docs/gate0/research.txt` 11). Fixed, not worked around.)*
- C-PA1 replaced: the columns past period 907 are taken from the NEXT published row's first periods (where the hardware
  puts the end of the picture line, node004C), instead of being black.
- The grant ladder's first fallback becomes today's rectangle (672 x 512), not the standard window.
Not in it: the machine half (research.txt 0.1 (M)): Denise's window past the line wrap and the Frozen Reference's ninth
correction, which is the next release ("Right Edge"), opened at its own Gate 0 on this research and his answer to D3.

## Findings that shape it (docs/gate0/research.txt)
- His TV crops nothing; the cut is Aminds' rectangle (336 x 256) plus the machine's right edge (1, S5).
- The AHRM places horizontal blanking at colour clocks $0F..$35, after the wrap (node004C; cross-checked by node00C8,
  Figure 6-9, node0085 and the PAL standard) (3.1). Earlier records said the position was unsourced (2.6): ADR-0058 D6.5 /
  A3.D7 are corrected by A5.
- PAL: 256 lines "normally visible" (node0063), 283 the most displayable (node0085) (3.4).
- The firmware's cap is on rows, not bytes: 2,560 rows granted at 640 and at 672 wide; whether fixed or five times the
  height is UNSETTLED (U3); any height above 512 rows may give four buffers (7).
- Only State of the Art opens a window past lore 454; Capricorn One and Workbench never do (1, S7).

## Gates
| Gate | what | model | state |
|---|---|---|---|
| 0 | research (Families A and B), dependency and options, the questions | Opus 5.5 (rule 14 deviation: the default is Sonnet) | DONE 2026-12-04 on the host; the questions put and answered (his D1 a, D2 a, D3 a; `docs/gate0/risposte.md`) |
| 1 | ADR-0058 A5 draft (D1, D3, D4, D6.2, D6.5, C-PA1, Alternative (D), A3.D5's ladder); the annotations (ADR-0072 A1.D3, ADR-0084 D3.8/A-3, ADR-0044 D5, ADR-0052); if D2 = b, ADR-0084 and ADR-0086 A5 amendments and the probe boot first; the specification; the sitting plan | Sonnet | DONE 2026-12-04 (revision 1); revision 2 after Gate 2 round 1 (Opus) |
| 2 | blind architecture review (gate-architecture-review), his ratification | Opus | round 1 FAIL 2026-12-04 (B1 the left edge; M1 rule-L cost; M2 the RP2040 image; M3 the grant's width unseen); revision 2 written; D1' a and P a answered, revision 3 written; round 2 (Opus) PASS WITH CHANGES: MA-1 (a rule-L failure at t = 120 not attributable), m-1..m-8; revision 4 written; his ratification next |
| 3 | tests first (in this release's own tests/), then code: the rectangle's constants, the next-row tail in fb_on_line and both replicas (T-REPLICA), the copy range, the ladder, the boot line; the full host verify; the two images built | Opus (gate-new-mechanism-implementation) | not started |
| 4 | the sitting, his alone: the shipped USB image on State of the Art, Capricorn One, Workbench 1.3 (photos; the boot's grant line; rule L on Spooky Town, L1 c0), one boot (a second, of the base image, only if rule L fails NOT ATTRIBUTED at t = 120: MA-1); no Pico boot (his P a: R0580's) | - | not started |
| 5 | freeze, merge, delivery | Sonnet | not started |

## Model
**Decision (rule 10, once, at Gate 0): ESCALATE per rule 13 - Gates 2 and 3 on Opus; Gates 1 and 5 on Sonnet.** Why:
genuinely new architecture at the presentation boundary: a presented row composed from two machine rows (row v and the
first periods of row v+1), which ADR-0058 Alternative (D) rejected for exactly that reason; the sink then keeps state across
rows, the copy range's meaning changes, and the flip core's buffer accounting must be shown to hold for a tail that arrives
with the next row (`docs/gate0/dependency_and_options.txt` 6). A singleton release. If D2 adds lines, the same escalation
covers ADR-0084's buffer count (not re-decided). Gate 0 itself ran on Opus 5.5, a recorded rule 14 deviation.

## Dependencies and regions
- Builds on frozen releases only (R0550's A3, R0554's A4, R0575's menu frame, R0577's shipped image).
- Open releases: R0578 (integrates first; shares only `tests/check_component_observation.sh`, non-adjacent subs) and R0561
  (held; disjoint). Gate 3's code starts from `main` after R0578's merge or rebases onto it (rule 4).
- Declared regions (expected): `src/hal/rpi4/am_fb_rpi4.h` (rectangle constants; the panel's assert VA-7.3 regardless of D2),
  `src/hal/rpi4/am_fb_rpi4.c` (fb_on_line, the panel line functions, the ladder, the boot line), `src/hal/rpi4/main.c`
  (the two replicas, the copy-range declaration and its asserts), `tests/check_display_window_spelling.sh`,
  `tests/check_component_observation.sh` R17 (e), `tests/mutate_window_check.sh`, this release's `tests/`. Amended IN PLACE (spec section 4; each edit annotated "R0579: A5 replaced this rule"; the Concurrent Release Protocol's dependency gating reads these as declared rows): `releases/R0532_Window_Copy/tests/host/mutate_window_check.sh`, the files of `releases/R0550_Presented_Area/tests/host/` listed in spec section 4, the hand-built-struct tests of `releases/R0488`, `R0546`, `R0542`, `R0564`, `R0572`, `R0575` (their `ref/` copies are not edited); run as rows: `tests/check_board_hash.sh`, `tests/check_interlace_gating.sh`, `tests/check_flip_mbox.sh`, `tools/check_rpi4_boot_image.sh`. Nothing under
  `src/machine`, `include/aminds`, `reference/`, `golden/`, `tools/refexport`, `tools/oracle`, `config.txt`, or the R0539
  declared-hunk files.

## Identity
The machine, the Frozen Reference, the goldens and the host Oracle byte-identical; the board Oracle's compared quantity
unchanged by construction (the hash is `fb_on_line`'s first statement). Every image linking `am_fb_rpi4.c`/`main.c`
changes: the shipped USB image and the RP2040 image both (the RP2040 image is built, not delivered: his P a; R-PA-PICO-LAG).

## Risks
- V-1 the grant at the new width (R-PA-FW fires): a short or refused grant falls back (to 672 x 512 after A5's ladder);
  read in the first boot.
- V-2 rule L on Spooky Town: the added core-0 work is 0.82-0.93 % of a field's budget (W-a, his D1' a: 165-187 us a field,
  from the board's measured draw and clean rates; spec revision 4 section 2); the accumulating windows t = 10 and t = 120
  are where it adds up, and R0563's 1.5 % failed both. A REAL POSSIBILITY of failure; read at the sitting as a hard row; a
  failure returns to him with the remedies by yield. *(2026-12-04, round 2 MA-1, m-1, m-8: a failure at t = 120 cannot be attributed from one capture; one base reading precedes any remedy (spec VA-9.4); the remedies' yields are 157-166 / 71-74 / 5-14 / 21 us; if the t = 120 point is like the earlier readings, rule L fails. Fixed, not worked around.)* *(2026-12-04, M1 and m-1: this said "+36.7 % copy, +7.7 % draw" against
  "a 2.5-3.1 ms margin": wrong figures (the copy is +36.1 %) in the wrong units (a per-field cost against a single-field
  spike). Fixed, not worked around.)*
  *(2026-12-04, Gate 3: this item cited "spec revision 3 section 2" where revision 4 is meant (docs/gate2/question_check_ratifica.txt C8). Fixed, not worked around.)*
- V-3 (only if D2 = b) four buffers under a fixed 2,560-row cap (U3): a probe boot before the design; then an ADR-0084
  decision or the option dropped.
- V-4 the tail at a flip or under LACE written to the wrong buffer or row: host tests with a forced cut and a woven field.
- V-5 the columns past period 907 change their look on every title: the 30 tail columns show the next line's first periods (black -> the next line's border colour; on Workbench, blue) and the 32 pad columns stay black. *(2026-12-04, round 2 m-2: this said "the six columns", A3's. Fixed, not worked around.)*

## Register (SIMD_PATHS_MILESTONE_STATE.md)
R-PA-VERT (fired; decided by D2 a), R-PA-TUBE (open, restated), C-PA1 (replaced), R-PA-FW (fires), R-PA-REGRANT (may fire),
R-WINDOW-COUPLING (fires). New rows (A5.6): C-PA2 (the one-row-out-of-step convention), R-PA-ROW-ORIGIN (the HAL's tail rule rests on the machine's row origin), R-PA-PICO-LAG (his P a, with its closing path); the next release's hypothesis row (D3 a, R0580's). U3's row is not needed (D2 a). *(2026-12-04, round 2 m-2: the list omitted the three. Fixed, not worked around.)*

## The questions (docs/gate0/domanda.txt, draft)
D1 the width (recommended: 362 lores, centred; answered "a: 362 punti", then SUPERSEDED after round 1's B1 by D1' "a: zona del manuale, centrata (Recommended)" = W-a, `docs/gate2/risposte.md`); D2 the height (recommended: unchanged); D3 the right edge's evidence
(answered "a: adotto come ipotesi (Recommended)"; recommended: adopt the emulators' comparator as a recorded hypothesis; or a real-A500 test if he can reach one). D3 governs
the next release, not this one.
