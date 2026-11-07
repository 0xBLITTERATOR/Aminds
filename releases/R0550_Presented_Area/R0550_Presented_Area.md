# R0550 — Presented Area: the area the board presents widened for shifted or wide windows (R-CAPRI-LEFTCOL, ADR-0058 D6.2)

**Status: Gate 4 board part DONE 2026-11-07 (Opus 5.5; `docs/gate4_board_visit.md`): the joint visit's set 2 read PASS (row 8), both readers agreeing; Amendment K1 (spec 8.K1, before the repeated P4 and P5) and Amendment B1 (spec 8.B1, Francesco's decision R0550 Q-BORDO, after the captures); R-KBD-SOTA: no loss seen. Gate 5 next.**

**Status (before): RATIFIED 2026-11-02. Francesco verbatim: "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"** (the closing guillemet is his, as received). ADR-0058 Amendment A3 is RATIFIED as written in `docs/adr_0058_a3.md` (with the specification, the sitting's reading rule and the run sheet blocks, §8-§9, which `docs/domande_ratifica.md` put to him with it); D1 (a): columns 908..913 black by C-PC1; D2 (a): the "`-DAMINDS_FLIP_CORE=OFF` reproduces R0543's image byte for byte" promise ends; D3 (a), as proposed; D4 (a): the wide request keeps R0546's 3,072 rows (`AM_FB_RPI4_WIDE_ROWS` = 3072). **Gate 2 is passed. Gate 3 next (Sonnet):** A3 applied to `docs/adr/` and the annotated ADRs, then the code in `src/hal/rpi4/` and the tests.

**Status: Gate 0 answered 2026-11-02. Francesco verbatim: "R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c".** As put to him (`docs/q_domande.md`):
- Q0 (a): the presented area is the standard window centred, with a border of eight lores pixels each side (lores 121..457 horizontally), **the number and the centring being AHRM node006F's and their application to the PAL face being his decision** (Gate 2 C1: the node does not say what a given PAL monitor showed). This settles Q1 and Q3 as the session told him ("Q1 e Q3 si risolvono da soli").
- Q2 (a): no vertical extension; the rows stay at lines 44..299.
- Q4 (a): if the firmware grants fewer than five buffers, the image returns by itself to today's 640 x 512 area and says so at boot.
- Q5 (a): an Amendment A3 of ADR-0058, with annotations in ADR-0084 and in the ADRs that 0058 already amends.
- Q6 (a): five boots: the new image on the three titles, plus the keyboard boot (*State of the Art*, the RP2040 connected, the mouse moved during the music) on the new image and on today's shipped image as the control.
- Q7 (c): decide when R0551 is ready. His R0551 Q7 (a), given the same day, describes one visit with two image sets, the Denise correction alone first and then the image integrated with R0550. The session confirms that reading with him when the run sheet is drawn.

**Gate 1 written 2026-11-02** (`docs/adr_0058_a3.md`, `specs/presented_area.md`, `docs/domande_ratifica.md`): the presented area is periods 242..913 x lines 44..299 (672 x 512); the machine publishes periods 0..907, so columns 908..913 are black by the existing C-PC1 rule unless he answers otherwise (D1). **Gate 2 blind review 1 (2026-11-02): PASS WITH CONDITIONS C1-C9; Gate 1 revised the same day to discharge them (table below); D4 (the wide request's rows) added for him; his "R0550 A3: sì" and D1-D4 are next.**

*(Before: Status: GATE 0 DONE 2026-11-01 (draft, awaiting his answers `docs/q_domande.md`; not opened as a release until he answers). Nothing in `src/`, `tests/`, `tools/`, `docs/adr/` or `reference/` has changed; no commit; no board action.)*

**The orchestrating session's review (Opus 5.5, 2026-11-01).** Checked in the code and records: the board hash folds every delivered row before the crop (`src/hal/rpi4/am_fb_rpi4.c:715-721`); the firmware granted `virt_h=2560` of 3,072 rows requested (`releases/R0546_Flip_Core/docs/gate4_sitting_a.md:35`); *State of the Art*'s DIWSTRT `$1C71` is this Gate 0's measurement. **The session added Q0 to `docs/q_domande.md`.** AHRM node006F, quoted in the research (3.1) but not carried into the options, says the standard window "centers a normal size display, leaving a border of eight low resolution pixels around the display window". That gives a sourced presented area: the standard window plus 8 lores pixels each side (lores 121..457), centred. The session had told Francesco, before his "LEFTCOL: a", only that part of the display "may not be visible": an incomplete account, now corrected to him. Q0 offers (a) the sourced area (the session's recommendation: it shows the "p" whole and leaves the logo cut as on a monitor so adjusted), (b) everything the machine draws (the agent's Q1 b), or (c) no change.

**Model in force for this step: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default (Concurrent Release Protocol rule 11). **Decision for the release (`docs/gate0_research.md` 9): Sonnet for every Gate.**

**Kind:** a **Platform Output** release (ADR-0058's owner): a presentation change in the HAL. **It amends ratified ADR-0058** (D1, D3, D4, D6.1 by reference, D6.2, D6.5, D6.6, D6.8, D7; **D6.7 and A2's row origin are NOT changed**, A3.D9, as Gate 1 found; an earlier draft of this paragraph listed them), **amends ADR-0084's D3.8 refusal table by inserting two rows** (A3.D5) and annotates ADR-0084 (buffer size, the ending reproduction promise D8.5 and `0084:344`), ADR-0082 D3 and the other ADRs of A3.7, so it needs **Francesco's ratification** before Gate 3 (§6.3). It does **not** touch the machine, the Frozen Reference or the Oracle.

**Branch:** `r0550-gate0` (worktree `/home/francesco/projects/r0550-wt`), from `main` `da528858`.

## Why now

R-CAPRI-LEFTCOL (state file, 2026-11-01): in *Capricorn One* at about t = 230 s the orange screen is cut on the left. The research record (`docs/research/r_capri_leftcol/findings.md`) located it: the demo opens a window starting at lores 97 (DIWSTRT `$1B61`), the machine and the Reference draw it whole, and the board presents only lores 129..448.5 (ADR-0058 D1), so the first 32 lores pixels are discarded. **ADR-0058 D6.2's trigger fired** ("a program in scope that opens a window wider, taller or shifted relative to the standard one; or Francesco seeing content cut off").

His words, verbatim, 2026-11-01: **"LEFTCOL: a dopo R0548"**, option (a) as put to him: *a separate presentation release that widens the area the board presents, at least so that windows like Capricorn One's are shown whole, with an ADR-0058 amendment.* The order (R0550, then R0551, then the closure audit) is his, from the state file's ledger ("ordine: a con aggiunta della rimozione della linea su caprocorn on").

**What Gate 0 added** (`docs/gate0_research.md` 2): the cut is wider than the finding: ***State of the Art* opens an overscan window for its whole run** (HSTART 113, VSTART 28, HSTOP truncated by the line end at lores 454, VSTOP 318/308) **and draws content in all four cut bands**; *Capricorn One* also opens a scene one line-band above the crop (VSTART 34, fields 8,849-9,892); *Workbench 1.3* loses only border colour. **The machine's line ends at period 907** (every row of lines 29-311 has 908 units, measured), so a rectangle covering lores 97 is **not centred on the standard window** without padding the platform would invent.

## Scope (as written at Gate 0; Q0-Q7 are answered and Gate 1 has superseded the options below where marked; the text of record is `docs/adr_0058_a3.md` and `specs/presented_area.md`)

- **ADR-0058 Amendment A3** (draft by Gate 1 after his answers): the new rectangle, the geometry and cost figures, D6.2 closed for the measured windows, D6.5's sentence "nothing depends on blanking" amended (the left edge is a measured decision, not a sourced fact), D6.6 re-stated for 1280 x 720 @ 50 Hz, the rule for N < 5, the single spelling of the new constants. Annotations in ADR-0044 D5, ADR-0052 (D2, A1.1, A1.2, A1.6), ADR-0084 (D4.1, A-1, A-2), ADR-0072 A1.D3 (the copy range is the rectangle; no machine change).
- **The constants and their consumers** in `src/hal/rpi4/` (`am_fb_rpi4.h`, `am_fb_rpi4.c`, `main.c`: the shipped sink, the two R-PO replicas, the guest's copy range, the static asserts). **Recommended placement (Gate 0, 7.2): the new presented-rectangle constants in the HAL header, the model's `AM_CHIPSET_PAL_STD_WINDOW_*` untouched**, so `include/` and `reference/` stay byte-identical (Gate 1 settles; his ratification covers it).
- **The tests and guards amended where they live** (`docs/gate0_research.md` 7.3): `check_display_window_spelling.sh`, `check_component_observation.sh` R17 (e), R0546's `test_fb_flip_core.c` (literal 6 x 512 x 2,560), `flip_cut_pict.c`, R0532's window tests; new tests in this release's own `tests/host/`.
- **The grant rule** (his Q4): what the image does if the firmware grants fewer than five buffers at the new size.
- **The board sitting** (Francesco alone): `docs/gate0_research.md` 8, including the keyboard boot he already approved (R-KBD-SOTA).

## Out of scope

- **Anything in `src/machine`, `include/` (under the recommended placement), `reference/`, `golden/`, `tools/refexport` and `tools/oracle`.** The machine, the Reference and the host Oracle do not change; the Oracle's board half is **not affected** by construction (the frame hash is taken on whole rows before the crop, `am_fb_rpi4.c:719`, `board_hash.h:85`; `docs/gate0_research.md` 1.2).
- **R-CAPRI-LINE** (the dash right of the ribbon): R0551, a Reference correction.
- **Level 2 of B1-HANG / R-HOOK-L2** (R0548, not opened): the cleans keep their hooks where they have them; R0550 only re-derives their durations (`docs/gate0_research.md` 5.2).
- **A border or a centred picture invented by the platform beyond the line end.** *(Superseded by Q0 (a): the rectangle is centred on the standard window and its last six columns, periods 908..913, have no machine data and are black by C-PC1, ratification question D1.)*
- **Sprites, interlace or NTSC** beyond what the row formula already carries (ADR-0058 A2).
- **Scanline treatment, pixel aspect, scaling filters** (ADR-0058 D2, D5; the firmware's scale is read in the sitting, not changed).

## The options, with geometry and cost (`docs/gate0_research.md` 4.1) — HISTORY: none of A-F was chosen; Q0 (a) chose the standard window plus node006F's 8 lores each side (672 x 512, periods 242..913), see A3.2

| option | periods (lores) | lines | W x H | bytes/buffer | stores vs now | clean (floor) |
|---|---|---|---|---|---|---|
| now | 258..897 (129..448.5) | 44..299 | 640 x 512 | 1,310,720 | 1.000 | 1.2-1.6 ms |
| A | 194..897 (97..448.5) | 44..299 | 704 x 512 | 1,441,792 | 1.100 | 1.3-1.8 ms |
| **B** (recommended) | 194..907 (97..453.5) | 44..299 | 714 x 512 | 1,462,272 | 1.116 | 1.3-1.8 ms |
| C | 172..907 (86..453.5) | 44..299 | 736 x 512 | 1,507,328 | 1.150 | 1.4-1.9 ms |
| D | 258..897 | 29..311 | 640 x 566 | 1,448,960 | 1.105 | 1.3-1.8 ms |
| E | 194..907 | 29..311 | 714 x 566 | 1,616,496 | 1.233 | 1.5-2.0 ms |
| F (= Alternative D's 368 x 283) | 172..907 | 29..311 | 736 x 566 | 1,666,304 | 1.271 | 1.5-2.1 ms |

Cost figures are computed, not measured (the clean's cost on a drawing stage has never been measured; the capacity effect is ADR-0058 D4's projection scaled: about +1 point for B, +2 for E or F). The board hash is not affected by any of them.

## Dependencies and order

- **Before:** R0548 is not opened (his Q0 (a)); R0549 is frozen. Base: `main` `da528858` or later.
- **Beside:** **R0551** (Denise scroll, a Reference correction) is prepared in parallel in `/home/francesco/projects/r0551-wt`. The two share no file under the recommended placement (R0550: `src/hal/rpi4/`, tests, ADR; R0551: `src/machine`, `reference/corrections`, `golden/`, ADR-0037). Integration is serialised (Concurrent Release Protocol). **A combined board sitting is possible and is his to propose or refuse** (Q7); the sitting is designed so that it can be one boot list on one final image or two (`docs/gate0_research.md` 8).
- **After:** the Components on Cores closure audit proposal (his order). R0550 changes the shipped image again (R-ACC-REPEAT, ADR-0083 D1.9): the audit states which image its acceptance reading was taken on.
- **The firmware's grant is the one dependency that cannot be resolved on the host** (`docs/gate0_research.md` 4.4): the first minute of the first boot reads it.

## Gates

| Gate | state |
|---|---|
| 0 | **DONE 2026-11-01** (Sonnet 5.5): `docs/gate0_research.md` (the inventory; the titles' windows measured; the sources and Alternative D's reasons; the options; costs; the ADR route; identity and tests; the sitting; the escalation decision; what could not be established), `docs/q_domande.md` (seven questions, in Italian) |
| 1 | **WRITTEN 2026-11-02** (Sonnet 5.5, `claude-sonnet-5-5`; no `src/`, `tests/`, `tools/`, `docs/adr/`, `reference/` change; no commit by the writer): `docs/adr_0058_a3.md` (the amendment text, PROPOSED), `specs/presented_area.md` (code sites, tests and mutants, frozen checks re-derived, identity, image recipe, the reading rule declared before any capture, the run sheet draft in Italian in mergeable blocks), `docs/domande_ratifica.md` (D1 the six columns beyond the line end, D2 the end of the pre-flip reproduction promise, D3 a refused second request, **D4 added by Gate 2 C8: the wide request's rows**; ratification line "R0550 A3: sì"). **Geometry: periods 242..913 (672 columns), lines 44..299 (512 rows); columns 908..913 have no machine data.** |
| 2 | **Blind review 1 DONE 2026-11-02: PASS WITH CONDITIONS C1-C9** (`docs/gate2_blind_review_1.md`; Sonnet, Gate 0's decision for every Gate; the reviewer read the sources and the code and used the authors' documents as claims; final approval is Francesco's). Gate 1 revised the same day (table below). **Gate 2 counts as passed when the four BLOCKING conditions are discharged in the documents, as they now are, and he says "R0550 A3: sì" with D1-D4; a second blind review of the revised ladder (spec 10, item 3b) is the session's to decide with him.** **Gate 3 does not start before his word.** |
| 3 | **DONE 2026-11-02, host part** (Sonnet 5.5; record `docs/gate3_implementation_notes.md`). A3 applied to `docs/adr/` (ADR-0058 whole; annotations in ADR-0044, 0052, 0072, 0081, 0082, 0084 with D3.8's two inserted rows); the constants, helpers, ladder, boot line and consumers in `src/hal/rpi4/` (4 files, +360/-40; nothing in `src/machine`, `include/`, `reference/`); tests T-GEOM..T-BOOT, T-INIT I1-I10, T-REPLICA, T-HASH, T-COPY, T-GRAM, P1-P11 and MA1-MA23 (all killed, M0 passes) in `tests/host/`; frozen checks amended where they live (spelling, R17 (e), R0532 P39, and, found by verify, `check_smp_barrier` B11/B12 through a fifth layer of the frozen view); `verify` and the Oracle: see the record; three board images `r0550-bench-p` built, the object-level identity row run (only the declared functions differ). **Not done at Gate 3: the reading script with its second reader and mutants, and the final run sheet (`tests/target/`)**; they are the first work of Gate 4. The board part remains Francesco's alone. |
| 4 | **Host part DONE 2026-11-02** (Sonnet 5.5; `docs/gate4_host.md`, evidence in `docs/gate4_host_evidence/`): `verify` whole in one run on a clean clone at `6e353808` (about 58 min, no failure; T-WAKE-LAT p90 334 ns), the Oracle at epsilon = 0 on the three titles (31 PASS, exit 5 = the rcm host finding as before), the 3,200-field exports `cmp`-identical to the base, the machine diff empty, the frozen checks 7a-7c unchanged, the three images rebuilt from HEAD byte-identical to Gate 3's; the reading tool with its second reader and 35 mutants (all killed) and the draft run sheet "Parte P" (Italian, not placed) written. **Board part: Francesco alone, at the joint visit with R0551's Parte R** (`docs/gate0_research.md` 8) |
| 5 | NOT STARTED. Freeze; registers (R-CAPRI-LEFTCOL, R-KBD-SOTA), `CLAUDE.md` item 1, the delivery directory |

### Gate 2 blind review 1: the conditions and how each was discharged (2026-11-02, Sonnet)

Every condition was checked against the code and the sources by the revising session before acting (`src/hal/rpi4/am_fb_rpi4.c:560` for C3, `:595-605` for C2, `:222-263`, `:353-357` for the seam, `main.c:434-494, 518-573` for C9; node006F lines 44-62 for C1). All nine were found as the review states them.

| # | | condition | discharge |
|---|---|---|---|
| C1 | BLOCKING | A3.D7, the title and A3.0 call the area "sourced" beyond node006F | **Discharged.** Title, A3.0, A3.3 item 1, A3.D7 and R-PA-TUBE reworded: **sourced** = the eight-lores border of a normal display, its centring, and the same horizontal starting position in PAL and NTSC (node006F, read in place); **decided by him** (Q0 (a)) = that this strip is what a PAL A500 or any PAL monitor showed (the node: "part of the display may not be visible"; Figure 3-9 is NTSC). A3.1 records how Figure 3-9 was read (the label's target is ambiguous in the ASCII; the sentence decides; the figure is schematic). A3.3 item 6 records the YouTube capture `X9lltOGiVLw` (about 107.6..448.3, hypothesis-grade, his doubt) and Amiberry (97..448) as evidence neither for nor against |
| C2 | BLOCKING | the boot line can print the wrong grant, overwrite the cause, and print the wide line for a narrow grant | **Discharged in the specification** (1.1, 1.2, 1.4, A3.D5): the wide grant's `virt_h`, buffer count and width are saved (`geom_wide_*`) before the jump and printed from those fields, the grant in force is appended; `geom_fallback` is the first cause and is never overwritten (the later refusal is named in a tail); the line is selected from the margin and the fields, a granted width below 672 prints a fourth form; the line is built by one function (`am_fb_rpi4_geom_print`) so the real strings are tested. Tests T-BOOT, T-INIT I2-I5; mutants MA18-MA20; checks P5, P10 |
| C3 | BLOCKING | a zero width readback in a fallback defaults to 672 | **Discharged in the specification** (1.1, 1.2): `am_fb_rpi4_req_width(g_req_wide)` is the default and the request's width; T-INIT I6 (ii), T-LADDER; MA17, P11 |
| C4 | BLOCKING | the init glue is tested by nothing; MA14 unkillable | **Discharged in the specification, option (a) with (b) as backstop** (2): `test_init_ladder.c` (T-INIT I1-I10) runs the real `am_fb_rpi4_init` against a fake firmware through a seam made by one scratch-copy substitution of `mbox_call` (no production `#ifdef`); `check_presented_area.sh` P7-P11 pins call sites and order. **MA14 is killed by T-INIT I5**, and MA17-MA23 are new. The host-side facts the seam needs (the `mmap` at 0x20000000, `dc cvac` in user mode) are Gate 3's to confirm; if the address is refused T-INIT fails, it is not skipped |
| C5 | non-blocking | row 6 over-attributes on a joint image | **Discharged** (spec 8 row 6, 9.1): on the integrated image the finding reads "this image introduced the loss" and names neither R0550 nor R0551; the joint sitting's cost is stated once; "applies" is defined (deciding bullets only; non-deciding bullets continue to the PASS test) |
| C6 | non-blocking | annotation list; (H) by analogy; D3.8 insertion is an amendment | **Discharged** (A3.5, A3.7, A3.9, D2): `0084:344`, D8.5, D16, ADR-0082 D3 and the `CLAUDE.md` item 1 sentences added with the retired identity scripts named as history; (H) "holds by analogy only"; the two inserted rows named an amendment of a ratified table, ratified by his "R0550 A3: sì" |
| C7 | non-blocking | stale Release Document text; D6.1 listed without text | **Discharged**: Kind, Scope, Out of scope, options (marked HISTORY), "What he decides" and residuals brought in line; D6.7 and A2 stated unchanged; D6.1 given A3.D12 (amended by reference, a dated note) |
| C8 | non-blocking | copy cost missing; the 3,072-row request buys nothing | **Discharged / put to him**: the copy-range row (640 -> 670 periods, +15,360 B a field, 1.047x, computed) is in A3.D4; the request is **ratification question D4** (keep 3,072 or ask 2,560); consequences under a row cap and a byte cap in A3.6; recommendation: keep 3,072 (one variable changes at the first boot); the spec is written for both values (`AM_FB_RPI4_WIDE_ROWS`) |
| C9 | non-blocking | frozen checks at Gate 3 only; T-REPLICA extraction; grammars read, not run | **Discharged**: the three frozen checks are Gate 4 acceptance rows 7a-7c (spec 4); T-REPLICA asserts the extraction (ends with a column-0 `}`, exactly one, balanced, long enough, contains the two helper names; measured line ranges recorded); the grammar checkers were **run** on `[R0550]` lines (four forms, two positions) in `/home/francesco/aminds-build/r0550-gate2/`: R0546's checker passes all eight, and R0535/R0539/R0542/R0543/R0546 give the same verdicts as without the line (spec 3). Not yet run: the lines with the tail and the real function's output (Gate 3) |

**Not discharged, by design:** nothing in the documents; what only code can show (T-INIT running, the seam's host facts) waits for Gate 3, and the answer to D4 changes one constant.

## What he decides

**Answered 2026-11-02 (`docs/q_domande.md`):** Q0 a, Q2 a, Q4 a, Q5 a, Q6 a, Q7 c (Q1 and Q3 were resolved by Q0). **Ratified 2026-11-02, verbatim: "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»".** *(Before: still his, for the ratification (`docs/domande_ratifica.md`):)* D1 the six columns beyond the line end (black, repeat or stop at the line), D2 the end of the pre-flip reproduction promise, D3 a refused second request, **D4 the wide request's rows (keep R0546's 3,072 or ask 2,560 = five buffers only)**, and the line "R0550 A3: sì".

## Residuals this release registers or leaves

- **The horizontal position of blanking** stays unsourced (ADR-0058 D6.5); the left edge becomes a measured decision with its own trigger (a title that opens a window to the left of it).
- **The firmware's cap on the virtual framebuffer** (rows or bytes): unsourced, measured by the first boot.
- **Vertical bands** not covered if Q2 is (a): D6.2 stays open for height.
- **Whether lores 121..457 (the standard window and node006F's eight each side) was what a PAL tube showed** is not in any admitted source (node006F: "part of the display may not be visible"; Figure 3-9 is an NTSC figure); the release shows that strip by his decision, it does not claim the tube did (R-PA-TUBE; the YouTube capture `X9lltOGiVLw`, about 107.6..448.3, and Amiberry, 97..448, are hypothesis-grade comparisons, A3.3 item 6).
