# R0550: Gate 2 Architecture Review, attempt 1 (blind), of ADR-0058 Amendment A3 (PROPOSED), `specs/presented_area.md` and the Release Document

**Recommended verdict: PASS WITH CONDITIONS (C1-C9).** Four conditions are BLOCKING (C1-C4). Gate 2 counts as passed only when they are discharged in the documents, before Francesco's "R0550 A3: sì" and before Gate 3. None of them reverses a decision of his (Q0 a, Q2 a, Q4 a, Q5 a, Q6 a, Q7 c) or changes the geometry. Three are text or specification defects found by reading the specification against the code. One is a labelling defect under Manifest §6.4. The approval is Francesco's to give; this is a recommendation.

**Model and effort.** Sonnet (`claude-sonnet-5-5`), by Gate 0's escalation decision for R0550 (`gate0_research.md` 9: Sonnet for every Gate). No Fable or Opus substitution, so no rule-14 deviation to record. The review is blind: I read the sources and the code myself and used the authors' documents as claims to test. The project's `.claude/settings.json` holds no model pin.

**Tree and posture.** Worktree `/home/francesco/projects/r0550-wt`, branch `r0550-gate0`, HEAD `7234fde8`. I edited nothing except this file, built nothing and committed nothing. Everything below is by reading and by arithmetic. Where I say "by reading" the claim was not executed.

## 1. What is genuinely new

1. **The presented rectangle stops being the model's standard window.** It becomes a platform-authored superset (periods 242..913) that is wider than the data the machine publishes (908 periods). For the first time the sink's rectangle extends past the end of the line, so the C-PC1 short-line rule becomes a standing 6-column fill on every PAL line (`am_fb_rpi4.c:768-775, 818, 840`).
2. **Per-boot geometry.** `am_fb_rpi4_t` gains run-time state (`margin_periods`, `geom_fallback`). The image decides its rectangle from what the firmware grants, where until now the rectangle was a compile-time constant.
3. **A second mailbox allocation after a granted one** (the `UNDERGRANT` leg of the ladder). The project has no precedent for it. The bring-up images re-run `am_fb_rpi4_init`, but with an unchanged geometry.
4. **The end of a ratified reproduction promise** (`-DAMINDS_FLIP_CORE=OFF` reproduces R0543 byte for byte; ADR-0084 D8.5).

Nothing is new in the machine, the barrier, the flip core's protocol or the Oracle.

## 2. The Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4) and the barrier (§17.3):** untouched. The change is in `src/hal/rpi4/`. The one machine-facing parameter is the copy range declared once through `guest_set_present_window` before `guest_run_kickstart`. `am_bus_present_window` is refused afterwards (`am_bus.c:1597-1613`).
- **Historical Fidelity:** the release shows more of what the machine draws, in the direction a user saw on the board (the "p"). What is claimed as *sourced* overreaches (C1). The number, 8 lores, is sourced; that it is the PAL A500's visible face is not.
- **Architectural Correctness:** HAL-only, a single spelling of the new constants, one helper family. The init ladder has three defects of specification (C2-C4), all fixable without a decision.
- **Performance (third in v2.0):** +5 % stores and +5 % clean by my arithmetic (§4). The copy range adds 30 periods a row on the bus-process side, which the cost table does not list (C8, non-blocking).
- **Maintainability, Reproducibility:** see C6 (promises that end) and C7 (stale statements in the Release Document).

## 3. Boundaries

| boundary | touched? | how |
|---|---|---|
| Layer Responsibility §14.2 | no | The model keeps `AM_CHIPSET_PAL_STD_WINDOW_*` (`include/aminds/am_chipset.h:1403-1406`). The platform authors its own rectangle in the HAL header. D6.8's "the model authors it, the HAL consumes it" is about the standard window and is not contradicted. |
| No Leakage §14.3 | no | No machine type crosses. The sink reads `line->colour[]` and `line->units`, as now. |
| HAL (ADR-0008, §14.4) | yes, inside it | Only `src/hal/rpi4/{am_fb_rpi4.h,am_fb_rpi4.c,main.c}` (plus annotation-only `flip_cal.c`). I found no `src/machine`, `include/` or `reference/` reference to `AM_FB_RPI4_*`. A grep of `src` and `include` for the bare literals 242, 672, 666, 913, 914 found no code hit, so check (3b) is feasible as specified. |
| State Ownership §15.6 | yes, small | `margin_periods` and `geom_fallback` are written by `am_fb_rpi4_init` and read by the sink and the helpers. The statics `g_req_wide` and `g_fc_virt_req` are single-writer inside the same translation unit. |
| Component Isolation §16.2, No Hidden Coupling §16.3 | yes, visible | The copy range (what the log delivers) and the sink's crop are coupled by arithmetic: the sink reads up to period 907 and the range is 242..911. Static asserts and T-COPY pin it. The coupling is named in A3.2 and A3.7. |
| ADR-0058 D4 (replica equals sink) | tightened | T-REPLICA is a byte-equality test across the three sinks. This is stronger than the present text-only guard (`check_display_window_spelling.sh` (4)). |
| ADR-0084 (flip core, mailbox ownership) | yes, before the handover | See §5, point 4. |
| Board hash / Oracle | no | `bh_frame_row` is the first statement of `fb_on_line` (`am_fb_rpi4.c:715-721`), before the ready and window returns. H and W declare no window (`main.c:3977`). |

## 4. Arithmetic, re-derived against the code

| claim | result |
|---|---|
| standard window 258 / 640 / 44 / 256 | `am_chipset.h:1403-1406`, as stated |
| border 8 lores = 16 periods; periods 242..913, 672 columns | 258-16 = 242; 640+32 = 672; 242+672 = 914, last period 913. Correct. |
| centred | 242+336 = 578 = 258+320. Correct, on the standard window. |
| machine data 0..907 | 227 × 4 = 908 (`am_timing.h:111`, `AM_TIMING_LINE_CCK_SHORT 227u`). Columns with data 0..665; 666..671 black (914-908 = 6). Correct. |
| copy range (242, 670) | 242+670 = 912, accepted by `am_bus.c:1613` (`> 912u` refuses). (242, 672) = 914 is refused. The sink reads at most period 907, inside 242..911. Correct. |
| bytes | 672 × 512 × 4 = 1,376,256 = 21 × 65,536 (and a multiple of 64). Pitch 2,688 = 42 × 64. Five buffers 6,881,280. Six asked 3,072 × 2,688 = 8,257,536. Double buffer 2,752,512. Correct. |
| byte-cap case | ⌊6,553,600 / 2,688⌋ = 2,438 rows, ⌊2,438 / 512⌋ = 4 buffers. Correct. |
| stores and loads | 256·672·2 = 344,064 (×1.050); 256·666 = 170,496 (×1.041). Correct. |
| discarded per line | 242 of 908 (was 258+10 = 268). Correct. |
| panel | 720 / 512 = 1.40625; 672 → 945; 640 → 900; 6 columns → 8.4 px. Correct. |
| Capricorn orange scene | panel 97, logo 105, "p" 123 against a left edge of 121: cut 24, 16, clearance 2 lores. Matches `docs/research/r_capri_leftcol/findings.md:15, 32-33`. |
| clean | 21 × 60-82 µs = 1.26-1.72 ms; 14.0 + 1.72 = 15.7 ms. Arithmetic correct; the inputs are R0548's. |

No arithmetic error found.

## 5. What I checked, and findings

### 5.1 Sources (§6.4)

I re-read node006F, node0085 and node0067 in `/home/francesco/ahrm_adcd21/txt`. Every quotation in A3.1 is exact.

**What node006F carries.**
- Its lines 49, 52 and 59 give "the same both for NTSC and for PAL" for the *starting positions*, "part of the display may not be visible", and "A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window".
- That carries the number 8, the centring around a normal-size window, and ($81,$2C) for both standards.
- Does it carry 16 periods each side at PAL? The first two steps do. The text puts the 8 lores pixels around the window, and the line is stated for "the first horizontal position normally used". Lores = 2 periods, so 16 each side is arithmetic from the source plus the model.
- It does **not** carry that the 336-lores strip is *what a PAL tube showed*. The sentence sits beside an NTSC 320 × 200 figure.
- Which border is the 8? I traced Figure 3-9. The outer box carrying the "visible screen boundaries" label encloses the `#` band, and the beam's own area (the "(0,0)" corner) lies outside it. On that reading the 8 pixels run from the window to the visible edge, and A3's reading is the natural one. The ASCII figure is not unambiguous, and A3.1 never says how the figure was read.

**A3.3 labels items 1 and 2 as decided and inferred.** That is correct and good practice. But A3.D7 (`adr_0058_a3.md:84`) then writes into the ADR: "the area is now a sourced statement ... it is node006F's, a sourced statement". That contradicts A3.3 item 1, which says applying the sentence to PAL "is his decision (Q0 (a)), not a statement of the AHRM about PAL". It also undoes the honest residual R-PA-TUBE in A3.8. ADR-0058 D1 had *rejected* exactly this sentence as insufficient. Reversing that on the grounds that the area is now "sourced" would be a §6.4 and §7.2 labelling defect carried into a ratified text.

**The hypothesis-grade counter-evidence.** The findings (`findings.md:44`) record the YouTube capture showing about 107.6..448.3 lores, which is wider than 121 on the left. Francesco doubted it was a real Amiga. It is hypothesis-grade and not a source. It does not support A3's symmetric 8 either, because its right edge is the standard window's. A3 mentions none of this. §6.4 and the Gate 0 protocol's Family B ask that counter-evidence be recorded with its weight, and R-PA-TUBE is the natural place.

**Result:** C1 (BLOCKING). The citation carries its number and its centring. The amendment's headline sentences must stop at that.

**node0085.** The "368 low resolution pixels" limit and "These numbers are the same both for NTSC and for PAL" are quoted correctly. A3.3 item 2 reconciles 336 < 368 as [inferred], which is honest. D1's old "24 a side" reading is a different inference from the same table, and replacing one inference with another is acceptable when labelled.

### 5.2 Architecture and boundaries

Consistent with the table in §3. The decision to put `PRES_*` in the HAL header rather than redefine `AM_CHIPSET_PAL_STD_WINDOW_*` (Gate 0 §7.2 option beta) keeps `include/` and `reference/` untouched and leaves R0461's `test_display_window.c` true. I agree.

The zero-means-today convention for `margin_periods` holds for every hand-built `am_fb_rpi4_t` I could find. R0546's `test_fb_flip_core.c:34` and `test_publish_nohook.c:32`, R0488's `test_interlace_presentation.c:46`, R0528's `pict.c:83` and `flip_cut_pict.c:149/184` all `memset` the struct to zero first.

### 5.3 The ladder against ADR-0084

- **Mailbox ownership (D3.2, D3.3).** `fc_start` runs later in `ks_on_start` and sets `g_fb_mbox_closed`. Core 0 owns the mailbox until then. `am_fb_rpi4_init` is called from `kernel_main` before the Kickstart stage (`main.c:3966`). A second request inside init, placed before the boot clear at `am_fb_rpi4.c:619-638`, is within D3 as ratified. It adds no mailbox caller, so the closed-world check D3.5 is unaffected.
- **Ordering against D3.8.** The new rows precede the D3.8 rows. "Std at 3,072 rows before the 1,024-row re-request" keeps the flip core alive, which is what Q4 (a) asks. The table is complete: six cells, at most three requests, with the termination argument in T-LADDER.
- **Not covered, found.** The spec's init glue mishandles three states (C2, C3), and no specified test reaches it (C4).

### 5.4 Smallest Correct Change and No Magic

- Every new constant traces: 8 (node006F), 16 (2 × 8), 242, 672, 670 (clip to 912), 666 and 6 (908).
- The helpers' clamp `margin <= 16` is defensive, not magic, and harmless.
- The `912u` literal in `main.c:3973` is replaced by `AM_CHIPSET_DEN_LINE_PERIODS` in the new asserts. This is a small tidy-up inside code the release already edits and I do not object.
- **The end of the `-DAMINDS_FLIP_CORE=OFF` reproduction promise** is justified. The geometry is no longer an option, the identity scripts are already `DISABLED TRUE` (`CMakeLists.txt:3694, 3804, 3939, 3966`), and the object-level identity row replaces them. The justification borrows ADR-0058 (H) ("a switch is not a decision", `0058:358`), but (H) rejected a *user-selectable* mode, not a build option. The citation holds by analogy and should say so (C6).

### 5.5 Tests, mutants and the reading rule

Tests are specified before code and run red first. The pass rule is declared before capture (§8). Nothing the board must settle is claimed settled on the host: the firmware cap, the second allocation (R-PA-REGRANT), the scale and the cost are all named as unsettled in §10. The frozen checks are amended where they live (§3), and the P39 re-point is stated as an in-place amendment. The weaknesses are C4 (the glue is untested) and C5 (attribution under a joint image).

## 6. Conditions

### C1 (BLOCKING). A3.D7 and the headline claim "sourced" overreach node006F; §6.4 labelling

- **Evidence.** `adr_0058_a3.md:84` ("the area is now a sourced statement ... it is node006F's, a sourced statement") against `adr_0058_a3.md:40-48` (A3.3 items 1-2: PAL application is "his decision", the reconciliation with node0085 is "[inferred]") and `adr_0058_a3.md:127` (R-PA-TUBE: "node006F's figure is NTSC and schematic"). The title and A3.0 say the area "is AHRM node006F's". `node006F.txt:49-59`.
- **Fix.**
  - Rewrite A3.D7's replacement sentence so that the *number* (8 lores) and the *centring on the normal window* are sourced, and the application to the PAL A500's visible face is a decision of Francesco's (Q0 (a)), as A3.3 already says.
  - Trim the title and A3.0 the same way.
  - Add to A3.3 how Figure 3-9 was read (which border the 8 is).
  - Add the YouTube observation (107.6..448.3, hypothesis-grade, Francesco's doubt) to A3.3 or A3.8's R-PA-TUBE as evidence neither for nor against the symmetric 8.
- No decision changes.

### C2 (BLOCKING). The boot line can state something false: it prints the second grant's numbers, and `geom_fallback` is overwritten

The boot line is the instrument that tells Francesco and the reading rule which rectangle is presented, and it is the only record of the firmware's cap (R-PA-FW), the one unsourced fact the release exists to learn. Three states break it.

1. **Wrong digits after an undergrant.**
   - Spec §1.4 line 76 says the digits come from "the grant already stored (`fb->fc_virt_h`, `fb->fc_nbuf`)".
   - On the UNDERGRANT leg init jumps back to `fc_request`, and each pass re-assigns those fields (`am_fb_rpi4.c:597, 604`).
   - At boot-line time they hold the **second** (640-wide) grant: typically 2,560 and 5.
   - The line `the firmware granted virt_h=<v> for 672 x 512, <k> buffers` would therefore print the 640 grant. That is exactly the figure the line exists to record.
   - **Fix.** Save the wide grant's `virt_h` and buffer count in new fields (for example `geom_wide_virt_h` and `geom_wide_nbuf`) before the jump, and print those.
2. **`geom_fallback` is overwritten.**
   - Spec §1.2 line 49 sets `fb->geom_fallback = (g_req_wide ? 0 : 1)` on every REFUSED leg.
   - On the path wide granted short → std 3,072 refused → std 1,024, the last assignment is 1.
   - The boot line then says `the 672 x 512 request was refused`, when it was granted short and the 640 request was the one refused.
   - **Fix.** Set it once and never lower it: keep the first cause, and print the second event separately or add a value.
3. **A granted width below 672 prints the wide line.**
   - A3.D5's last row takes the margin from the granted width, so a grant of 660 gives margin 0.
   - `geom_fallback` stays 0, so §1.4 prints `presented area: 672 x 512 (periods 242..913 ...)`.
   - **Fix.** Select the line from `margin_periods` (and the granted width), not from `geom_fallback` alone, and add a fourth literal, or a field, for this case. T-BOOT and `check_presented_area.sh` P5 must cover it.

### C3 (BLOCKING). A zero width readback in a fallback request defaults to the *wide* width

- **Evidence.**
  - `am_fb_rpi4.c:560`: `fb->width = (granted_w != 0u) ? granted_w : AM_FB_RPI4_REQ_WIDTH;`
  - The spec redefines `AM_FB_RPI4_REQ_WIDTH` to 672 (§1.1 line 26) and edits `:560-561` only to set the margin (§1.2 line 50).
  - After a fallback, the request was 640 (`REQ_WIDTH_STD`). A readback of 0 would then set `fb->width` = 672 and, through `margin_for_width(672)`, margin 16.
  - The sink would write 672 columns into a buffer the firmware gave at 640 wide (pitch 2,560).
  - Each row would spill 128 bytes into the next, and the last row of the last buffer would overrun the allocation.
- This is the same "never assume the request for a readback of 0" principle ADR-0084 D3.8 applied to N. A zero width readback is unlikely but is the code's own stated defensive branch, and the ladder is the new thing that makes the default wrong.
- **Fix.** The default must be the width *of the request just made*: `g_req_wide ? REQ_WIDTH : REQ_WIDTH_STD`. Add a case to T-GRANTW or T-LADDER for the zero-readback default. If the helper is pure, T-LADDER can test it.

### C4 (BLOCKING). The init glue, the one place the ladder lives, is verified by nothing the spec names; MA14 cannot be killed by its named test

- **Evidence.**
  - Spec §2 says the host tests reach "no mailbox call". T-LADDER and T-GEOM test pure functions only.
  - MA14 ("margin taken from the request, not the granted width", killed by "T-GEOM (`margin_for_width`)") is an edit at the *call site* in `am_fb_rpi4_init`. T-GEOM calls `margin_for_width(...)` directly and never exercises init, so the mutant survives.
  - Likewise nothing pins that the UNDERGRANT jump happens after `fc_nbuf` is set and before the boot clear, that `g_req_wide` is reset at init's top, or that the three boot-line fields are set as C2 requires.
- **Fix.** Pick one of the following, and say which in the spec.
  - (a) A mailbox seam for the host test. Keep `mbox_post` behind a pointer that the host build replaces, as the R0546 harness already substitutes `cntpct_el0`. Drive init through fake responses: refused, short, zero readback, full.
  - (b) A structural check in `check_presented_area.sh`, with its own mutants, that pins the call sites: `margin_for_width(fb->width)`, the position of the jump, the init resets, and the single assignment of `geom_fallback`. State plainly that init's behaviour is board-verified only (it already is for the second allocation).
- MA14 must name a test or check that really kills it.

### C5 (not blocking). Row 6's attribution fails under a joint image

- **Evidence.** Spec §9.1(iii) lets P1-P3 (and so P4) run on the integrated image (R0551 + R0550) while P5 stays R0549's shipped image. Row 6 (`presented_area.md:213`) says P5 all 0 and P4 any > 0 means "STOP: R0550 introduced the loss".
- On an integrated image the difference between P4 and P5 includes R0551's Denise change, so the sentence over-attributes.
- **Fix.** State in row 6 that, if P4 runs on an image that is not R0550 alone, the attribution reads "this image introduced the loss", and the session reports without naming R0550. Add one sentence in §9.1 saying that this is what the joint sitting costs. Also say what "applies" means for rows 6 and 7 (rows with a non-deciding bullet continue to the PASS test).

### C6 (not blocking). Annotation list and a citation by analogy

- A3.7 annotates ADR-0084 D4.1, A-1, A-2 and D3.8 only. The promises that end are also stated at `0084-flip-core.md:344` (Consequences: "for `-DAMINDS_FLIP_CORE=OFF` after it, the shipped image is R0543's, byte for byte") and in D8.5 and D16.
- ADR-0082 D3 (`-DAMINDS_SMP_CORES=OFF` reproduces the pre-flip image) and the `CLAUDE.md` item 1 statements about `AMINDS_FLIP_CORE` are in the same family.
- **Fix.** Add them to the annotation list, with R0546/R0543's identity scripts named as retired history.
- A3.5's "Rejected under ADR-0058 (H)" should read "by the reasoning of ADR-0058 (H), which rejected a user-selectable mode".
- A3.D5's insertion of rows ahead of ADR-0084 D3.8 is an amendment of a ratified table, not an annotation. A3.9 and `domande_ratifica.md` should say that his "R0550 A3: sì" ratifies it.

### C7 (not blocking). Stale statements in the Release Document and A3

- The Release Document "Kind" paragraph (`R0550_Presented_Area.md`, "Kind") says A3 amends "D6.7, and A2's row origin". A3.D9 and the spec say D6.7 and A2 are **not** changed.
- The A3 header and A3.7 list D6.1 among the amended decisions, but A3.4 gives no D6.1 text.
- The Release Document's scope, options and "What he decides" sections still describe Q1-Q3 as open.
- **Fix.** Bring them in line, or mark them history.

### C8 (not blocking). Two cost and request observations

- **The copy range** grows from 640 to 670 periods a row, +4.7 % of the log's per-row copy on the bus-process side. It is not in A3.D4's cost table. It is small, but the table claims to be the cost, so add it.
- **The sixth buffer** is unusable. ADR-0084 A-1 and A-2 measured that offsets above 2,048 are not honoured, so N_max = 5. Asking for 3,072 rows at 672 (8,257,536 B) therefore buys nothing and raises the risk of a refusal at a size no one measured. Requesting 5 × 512 = 2,560 rows (6,881,280 B) would serve the same purpose, but R0546's ratified request is 6 buffers and changing it is Francesco's call.
- **Recommendation.** Note it in A3.D5, as a possible choice for him, not a silent change.

### C9 (not blocking). Smaller points

- **Frozen-checks list.** `tests/check_flip_mbox.sh`, `check_board_hash.sh` and `check_interlace_gating.sh` are named in the spec as "run at Gate 3". Make that a Gate 4 acceptance row with the expected result "unchanged", so a hunk that moves an anchor is not discovered at the freeze.
- **T-REPLICA.** The awk extraction (`^static void <name>(` to the first `^}`) will silently stop short if a replica's body ever contains a column-0 `}`. Add an assertion that the extracted text ends with the function's closing brace and contains the three helper names.
- **Grammars.** T-GRAM is a good idea. By reading, `check_flip_log_grammar.sh` matches only `[R0546] flip core: ` and status prefixes, and `check_cores_log_grammar.sh` matches its own prefixes, so a `[R0550]` line is ignored. I did not execute them.
- **Boot line timing.** The `[R0550]` line prints before `fc_start`'s `[R0546] flip core: grant` line. That is consistent with FG5's ordering rule (the grant line only has to precede the started line).

## 7. The ADR question

**No new ADR. An amendment (A3) of ADR-0058 is the right instrument**, as Francesco chose (Q5 a):
- It changes decisions of ADR-0058 itself (D1, D3, D4, D6.2, D6.5, D6.6, D6.8, D7), and its D6.2 trigger is what fired.
- No new architectural mechanism or component interface appears. The HAL boundary of ADR-0008 is not widened.
- The ladder amends ADR-0084's D3.8 refusal table by inserting rows. A3 and its annotation say so, and C6 asks that the text name it an amendment.

A new ADR would be warranted only if the fallback grew into a general runtime-geometry service. It does not.

## 8. Scope and specification: anything to send backward?

Nothing in Gate 0. The geometry, the vertical decision and the board plan stand. Gate 1 needs the corrections C1-C4 above. After they are made, the spec's own Gate 2 attack list (§10, items 1-8) is answered by this review as follows.
- (1) A3.3 items 1-2: honest as labelled, overreached at D7 (C1).
- (2) Six-column rule against D3 "adds nothing": the amendment rewrites that sentence explicitly, and the rule is C-PC1's existing one. Sound.
- (3) `request_next` against D3.8: ordering correct, termination argument sound, glue defective (C2-C4).
- (4) No frozen test changes meaning, and the P39 re-point: confirmed by reading (§5.2).
- (5) T-REPLICA extraction: C9.
- (6) Reading rule: C5.
- (7) Merge against R0551's actual sheet: cannot be checked, since that sheet does not yet exist.
- (8) The 2,438-row arithmetic and the 242+670 clip: confirmed (§4).

## 9. Gate 2 verdict

**PASS WITH CONDITIONS** (recommendation to Francesco; not a completed gate-pass).

- **BLOCKING, to discharge before ratification and before Gate 3:**
  - C1: reword A3.D7, the title and A3.0 to "sourced: the 8-lores number and the centring; decided: its application to the PAL face", record the figure reading and the YouTube observation.
  - C2: make the boot line true: save the wide grant's digits, stop overwriting `geom_fallback`, select the line from the margin.
  - C3: default a zero width readback to the width just requested.
  - C4: give the init ladder a test or a structural check, and give MA14 a test that can kill it.
- **Non-blocking, to take at Gate 3 or Gate 4:** C5-C9.

Final approval rests with Francesco.
