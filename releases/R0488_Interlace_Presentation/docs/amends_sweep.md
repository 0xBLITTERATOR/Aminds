# ADR-0058 A2 — the Amends sweep, with its scope and every hit's disposition

Written 2026-09-23 at revision 9, after blind Gate 2 attempt 8's C-6, and
extended at every revision from 10 to 18 (attempt 9 found three sites the row-mapping
terms do not reach; attempt 10 found that option (b) had created a second
CLASS — per-field cadence statements — with no term family of its own, and
the family below was added and swept):
seven attempts had each surfaced one more site the Amends list did not
reach, because the sweep declared its terms but not its scope and kept no
per-hit record. This file is that record; the Amends list in the ADR cites
it. The discipline is `docs/guides/GATE0_RESEARCH_PROTOCOL.md`'s
(complete-corpus search, per-node disposition), applied to the repository
instead of the AHRM.

## Scope

**In scope — live text that a reader or Gate 3 acts on:** `docs/adr/`,
`src/`, `include/`, `tests/`, the repository-root live documents
(`CLAUDE.md`, `ANNEX_Latency_Budget_Platform_Output.md`,
`ANNEX_Reactivity_Mechanisms.md`, `NEXT_BENCH_SITTING.md` — added at
revision 12, attempt 11 C-1; only the latency ANNEX carries a hit), the
active state file
`PLATFORM_INPUT_MILESTONE_STATE.md`, and the one frozen release test the
Amends already names, `releases/R0461_Display_Fidelity_Mapping/tests/host/
test_display_window.c` (amended in place because the ratified rule changes
— CLAUDE.md's one permitted case).

**Out of scope, by rule:** every other file under `releases/` — release
documents, Gate records, evidence summaries and reviews are the history of
what was true when they were written, and are not amended when a later ADR
changes the rule (the same rule that keeps R0461's release document saying
"two rows"). `docs/research/` likewise. `build-*/` is never in the tree.

## Terms

`progressive`, `two rows`, `x2` / `x 2`, `win_row * 2`, `odd rows`, `1.16`,
`one-to-two`, `two columns by two rows`, `square`, `doubl` (double, doubled,
doubles, doubling), `twice`, `one by two`, `312`, `vertically`, `513`,
`each window line`, `two of them`, `both rows` — case-insensitive — the
ROW-MAPPING family; and, from revision 11, the CADENCE family for option
(b): `per field`, `per-field`, `each field`, `every field`, `once/field`,
`20 ms) after`, filtered by `flip`, `clean`, `present`, `mailbox`,
`toggle`, `back_parity`, `framebuffer`, `picture`, `drawn`, over
`docs/adr`, `src/hal`, `include`, `tests`, CLAUDE.md, the state file and the
R0461 test (A2's own text excluded) — 35 lines by the grep (the count said
36 at revision 11; two of the family's rows, `0052:384–385` and
`am_fb_rpi4.c:142`, are end-to-end-reading finds, not term finds); plus a
third family, added at revision 12 after attempt 11 found statements that
name the flip's ORDER or WORK CONTENT rather than its rate, or a cadence in
Hz: `and its flip`, `and flip`, `after the field's compute`, `Hz`, `beats
at`, `refreshes`, `\+0–20 ms`, filtered by the same presentation words —
dispositioned in their own section below.

## Method

`grep -n -i -E` with the terms above over the scope; raw hit counts on the
broad terms (`x2` 1,562, `doubl` 233, `twice` 457, `312` 1,845) are
dominated by the CPU core, the disk model and the state ledger, so the
list below is the hits that also carry a presentation word (`row`, `line`,
`vertical`, `field`, `framebuffer`, `window`, `pixel`, `height`, `store`,
`write`, `lace`, `interlace`, `progressive`) in the display-relevant files
(ADR-0040/0044/0049/0052/0056/0058/0059, `am_fb_rpi4.c/.h`, `main.c`,
`am_display_sink.h`, `am_chipset.h`, the spelling check, the R0461 test,
CLAUDE.md, the state file) — the count depends on how `x2` is spelt:
attempt 20's re-run gives 113 with the literal `x2` (which admits the six
hex-literal lines listed below and drops `main.c:336`), 108 with the regex
`\bx ?2\b`, 115 for their union; earlier revisions of this file quoted 114,
112 and 106 and got the ordering backwards (attempt 19 M-2, attempt 20
M-3). The dispositions below cover the union — plus the broad-term hits outside
those files, dispositioned as classes at the end. A2's own text
(`0058:400` onward) is excluded from the hit list, since it is the
amendment.

Dispositions: **AMENDED** (the Amends list names it and A2 states the
LACE case); **UNAFFECTED** (true under LACE and LACE clear alike — the flip's
doubled virtual height, the timing model's own line counts, the Commodore
quotation); **HISTORY** (a record of a decision or a ratification as it
happened); **GATE 3** (code the release changes); **NOT RELEVANT** (a
different "double" or "312").

## Hits and dispositions

### ADR-0058 itself (before A2)

| line | text | disposition |
|---|---|---|
| 20 | header Amends: A1.6 "the tear residual's row count, which doubles" | AMENDED (rev 8) — LACE-clear statement; A2.D1 |
| 201–211 | D4: "The reading is the R-PO stage … Its two sinks are replicas of the shipped one (Amends, above). Any drawing configuration — `+fbeff`, `+lut`, `+lut+audio` …" | AMENDED (rev 20) — the header's over-broad premise restated in D4; reached by nothing but a whole read of this ADR's body, now on the end-to-end list (attempt 19 B-1) |
| 26–29 | header: "the R-PO stage does not draw through the shipped sink, and `+lut+audio` … runs through `lut_on_line`" | AMENDED (rev 16) — the first clause over-broad when ratified: five R-PO readings draw through `&g_fb_sink` (`main.c:3106/3108/3261/3269/3289`); the `+lut+audio` clause true; corrected in place at Gate 3 (attempt 15 B-1); a reading find, not a term find |
| 53, 55 | "A PAL lores pixel is square" — Commodore's quotation | UNAFFECTED — a source, quoted; the machine's lores pixel on the tube is square when progressive |
| 84 | "he chose square pixels, 640 × 512" | HISTORY — Francesco's R0461 choice |
| 110 | D2 "A PAL lores pixel is presented square" | AMENDED — D2, A2.D1 (two columns by ONE row under LACE) |
| 147 | D3 "Vertically: ×2, exact. Each model line is written to two rows" | AMENDED — D3 the row mapping, A2.D1 |
| 165–166 | D3 "two columns by two rows — square — and a hires pixel is one by two" | AMENDED (rev 8) — D3's pixel-shape sentence, A2.D1 |
| 172 | D3 "56 of the 312 lines in every field" | AMENDED (rev 9) — the long field under LACE is 313 lines; the 57th discarded line, vpos 312, is outside the window like the other 56 |
| 176 | "The virtual height doubles for the flip" | UNAFFECTED — ADR-0052 D2's double buffer, both options keep it |
| 185, 190 | D4 table and its "312 lines" premise | AMENDED — D4, A2.D3 (rev 8 for the premise) |
| 236 | D7 grant read-back `double_buffered` | UNAFFECTED |
| 255 | D4b "bought at 1.16× the writes" | AMENDED (rev 8) — D4b, A2.D3 |
| 270 | D6.1 "the square-pixel convention (D2)" | AMENDED — named in the Amends at rev 12; a summary line that names D2 |
| 277 | D6.3 "the presentation is progressive and takes one field" | AMENDED — A2.1 |
| 306 | D6.7 "those now double … twice as many rows" | AMENDED (rev 8) — A2.D1 |
| 318–322 | D7's `double_buffered == 0` bullet — "if the firmware refuses the doubled height … the flip becomes a no-op" | AMENDED under BOTH options (rev 21) — THIS is D7's fallback branch: under (b) the gated field on the single-buffer path shows a partially evicted picture; under (a) one store into the one buffer and a field of comb at LACE transitions; rev 9–10 had this row and the next swapped (attempt 10 C-1), rev 11–20 attributed it to (b) alone (attempt 20 C-1) |
| 332 (330 before rev 12's two-line insertion at `:328`) | D7's BANDS-STAGE bullet "the rest are at doubled row height" | UNAFFECTED — the bands stage writes COLOR00 only (`main.c:2618`, `band = vpos*8/313`) and never sets LACE, so by the R-PO reasoning its doubled rows stand |
| 340 (338 before rev 12) | Alternatives "(A) Square pixels at 1 : 1 — adopted" | HISTORY — the alternatives as weighed at R0461 |
| 373, 375–376 | Consequences "1.16× the writes", "one-to-two vertically" (at HEAD; `:371, :374` when first swept, `:373, :374–375` at rev 13 — line numbers in this record are re-based when the ADR grows and can lag by a revision) | AMENDED (rev 7) |
| 384–385 | Future implication "512 rows take a 512-line interlaced picture at ×1, with no change of shape" | AMENDED — a reading find (no term matches it), named in the Amends since rev 4; the row was missing here until rev 13 (attempt 12 C-2) |
| 391 (389 before rev 12) | "Ratify ADR-0058 revision 3 … square pixels" | HISTORY — the ratification record |

### ADR-0052

| line | text | disposition |
|---|---|---|
| 60 | D2's 2026-09-12 annotation "horizontally 1:1 and vertically doubled" | AMENDED (rev 9) — LACE-clear statement; annotated in place at Gate 3 |
| 73 | "cross DRAM twice). The flip is O(1) — one mailbox message per field." | first clause NOT RELEVANT (the copy-flip alternative); second clause AMENDED (rev 10) under option (b) — one flip per field pair under LACE; with A1 `:329–330` ("per field" clean) and A1.3(ii) `:442` ("150 µs per field"), which the presentation-word filter did not reach and attempt 9 did |
| 225–235 | D6 C4 "TWO rows … write odd rows from the odd field" and its note (`:232–235`) | AMENDED — reconciled in place (rev 5) |
| 257 | Consequence "double-buffered (2× virtual height)" | UNAFFECTED |
| 580–584 | A1.6's annotation "rows DOUBLE … only the row count the eye sees doubles" | AMENDED (rev 8) — LACE-clear; annotated at Gate 3 |

### ADR-0044, ADR-0049, ADR-0040, ADR-0059

| line | text | disposition |
|---|---|---|
| 0044:69–74 | D1 "this release draws one field progressively" (`:70`) + the 2026-09-08 re-deferral (`:73–74`) "with real interlaced software as its trigger" | AMENDED (rev 9) — the trigger A2.1 declares fired; named beside `:300` |
| 0044:125 | "double-buffered with a zero-copy page flip" | UNAFFECTED |
| 0044:197 | D5 "progressive for now … one field per draw" | AMENDED |
| 0044:207–209 | D5's annotation "each window line to TWO rows … square" | AMENDED (rev 7) |
| 0044:300 | Future implication "draws one field progressively" | AMENDED |
| 0049:63 | "vpos→rows, progressive" | AMENDED |
| 0049:281 | "its double-buffer" | UNAFFECTED |
| 0049:139 | "`width×2`; the whole-framebuffer flush is over `height × pitch`" | NOT RELEVANT — an unshipped 16-bpp pitch statement (attempt 20 M-4) |
| 0040 (all 18 hits) | the timing model's 312/313 lines, C-IL2, VPOSR at vpos 312 | UNAFFECTED — A2 relies on them; nothing in A2 changes the timing |
| 0059:1308 | "two of them" (SD load/store) | NOT RELEVANT |

### Code and tests

| line | text | disposition |
|---|---|---|
| am_fb_rpi4.h:142–143 | `am_fb_rpi4_flip`'s contract "present the field" | AMENDED under (b) (rev 20) — under LACE a flip presents a woven pair; the flip's UNIT changes (attempt 19 C-3). `:9–10`, `:134–137` are R0444-stale but not falsified by A2; `:103–110`, `:177–188` survive |
| am_fb_rpi4.h:91–94 | "the governor toggles it each field and the flip presents the other half" — the header twin of `am_fb_rpi4.c:616–617`; "each field" wraps `:92–93` | AMENDED (rev 19) — false under either option under LACE; re-derived at Gate 3 (attempt 18 B-1). Found by a two-line-window re-run of the cadence family, which also returns `0052:384–385` and `0056:1416–1417`, both already here |
| am_fb_rpi4.h:35–36 | "the standard PAL display WINDOW, doubled vertically: 640 x 512" | AMENDED (rev 9) — annotated at Gate 3 with `:45–49` |
| am_fb_rpi4.h:45–49 | "Vertical is x2 — each window line drawn to two rows … square" | AMENDED — annotated at Gate 3 |
| am_fb_rpi4.c:235, 471, 492 | the flip's doubled virtual height, `double_buffered` | UNAFFECTED |
| am_fb_rpi4.c:616–617 | "when double-buffered the governor toggles back_parity each field, so the field is composed off-screen and presented by the flip" | AMENDED (rev 11) — false under LACE under EITHER option ((b): the gated field neither flips nor toggles; (a): the second store composes on-screen); re-derived at Gate 3. Rev 9–10 marked this UNAFFECTED inside a range claimed read end to end (attempt 10 B-1) |
| am_fb_rpi4.c:142 | the shipped comment quoting A1.1 "64 KiB, 18 calls per field" | AMENDED (rev 11) — per pair under LACE under (b) |
| am_fb_rpi4.c:557–559 | "Progressive for now" | AMENDED — GATE 3 |
| am_fb_rpi4.c:582 | "two columns by two rows — square" | AMENDED — GATE 3 |
| am_fb_rpi4.c:592 | `top = win_row * 2u;` | GATE 3 — becomes `2·win_row + parity` under LACE |
| am_fb_rpi4.c:639 | the second store `/* D3: x2 */` | GATE 3 — skipped under LACE |
| am_fb_rpi4.c:600–602 | the black-fill comment "would show the field-before-last's pixels, because this is the back buffer" — D3 `:158–162`'s shipped twin | AMENDED (rev 13) — restated per option with the ADR sentence (attempt 12 C-4) |
| am_fb_rpi4.c:642–645 (the `for` to the brace; `:641` is its comment) | a short line's unfillable columns zeroed in `row` AND `row2` | GATE 3, by option: under (b) `row2` is skipped under LACE; under (a) the columns are blacked in BOTH halves at the parity row, or a short line shows the field-before-last's pixels in the presented half (the failure `:641`'s comment exists to prevent) |
| main.c:1043 ff. | `gov_field_measure` calls the same `gov_present_and_track` | UNAFFECTED — the R-PO stages run guests with LACE clear, so the gated branch never fires there |
| main.c:2915, :2993 | `guest_play_scale` and `guest_play_music` flip once per field through `gov_field_paced` and never draw | AMENDED (rev 17) — a SIXTH class, flip-cadence paths that do not draw (attempt 16 B-2): under (b) the gating is keyed on `timing.lace`, which their guests never set (`tests/execution/busy.c:195`, `busy_real.c:186` are the only BPLCON0 writes, `$1200`), so their flip stays per field; stated in A2.D2 |
| main.c:3106, :3108, :3252–3254, :3261, :3269, :3289 | the R-PO stage's `+fb`, `+fb+audio`, `busy+output`, `+pacing(capacity)` and `paced` runs — five — draw through `&g_fb_sink` = the shipped `fb_on_line` — "this is the RTF-3 reading" (three of the five, and the bands stage `:2595–2596`, have no `on_field`: A2.D2's init rule) | AMENDED (rev 15) — the per-line `lace` test runs on the R-PO workload; D4's bars are re-owed in form and read in the same sitting (attempt 14 B-1; revisions 7–14 said the stage "measures the replicas") |
| 0052:392 | "Without it, lines re-written every field …" (why the clean is needed) | UNAFFECTED in substance — under (b) the back half is rewritten across the pair and cleaned before its flip; the necessity stands |
| main.c:333–336 | "R0461: 640 periods x 2 rows, not 912 x 1" — `nullfill_on_line`'s header, a third R-PO sink that copies nothing (mis-attributed to "the stage header" until rev 13) | AMENDED (rev 9) — a comment; the progressive figure stands for the R-PO stages |
| main.c:382, 464 | the replicas' `top = win_row * 2u;` | AMENDED — unchanged by decision (no R-PO guest sets LACE); a comment at each |
| main.c:2602 | "the 312/313-line PAL field" | UNAFFECTED — correct |
| main.c:2156–2163 | `gov_prime` idempotence comment | AMENDED — re-derived under (b) |
| am_display_sink.h:60–64 | the named `on_frame` rework (the sentence ends at `:64`) | AMENDED — declined, A2.D2 (range corrected at rev 9 from `:62–66`, at rev 10 from `:60–63`) |
| main.c:1023–1025 | `gov_present_and_track`'s header (its last clause, "then run the elastic audio controller once", is the one (b) keeps per field) "the per-field governor work … present the field by the zero-copy flip" | AMENDED (rev 10) — the function option (b) splits; not reached by the terms, found by attempt 9 |
| main.c:1083–1084 | ADR-0056 A3.5's lead "inside `gov_present_and_track`" | AMENDED (rev 10) — re-anchored at Gate 3 |
| am_chipset.h:81 | the model's double-buffered display line | NOT RELEVANT — the Display Representation, not the presentation |
| am_chipset.h:435, 936, 1983, 2405 | disk double-write interlock, blitter accumulator | NOT RELEVANT |
| am_chipset.h:898 | "two rows with two different owners" (serial) | NOT RELEVANT |
| am_chipset.h:1385 | DIWSTRT/STOP vertical complement rule | UNAFFECTED |
| am_chipset.h:2727, 3786 | "line 312 in a long PAL field" | UNAFFECTED — consistent with A2 |
| tests/check_display_window_spelling.sh | check 4 | UNAFFECTED — binds names, not arithmetic |
| test_display_window.c:14 | header "the rectangle is square" | AMENDED (rev 9) — with the assertion at `:112–115` and the comments `:100–101`, `:110–111` |
| test_display_window.c:107–108 | `eq(2·(299−44)+1, 511, "the window's last line is row 511")` | AMENDED (rev 10) — a second assertion of the row mapping, not reached by the terms, found by attempt 9; under LACE line 299 is row 510 (long) / 511 (short) |
| test_display_window.c:110–115 | the square-pixel assertion | AMENDED — in place |
| am_fb_rpi4.c:36, main.c:2766, :2767, am_chipset.h:956, :2579, test_display_window.c:64 | `x2` inside hex literals (`0x2000u`, `0x2800u`, `0x2C81u`, `F-CX2`) | NOT RELEVANT — spurious matches; the filtered count is 114 lines, not the 107 this file said at revision 9 (attempt 9 M-1) |

### CLAUDE.md and the state file

CLAUDE.md: no hit carries a presentation word. State file: `:102` (the
R-PO replica residual — trigger FIRED, disposition recorded) and `:216`
(R-VID1) are A2's own rows; `:106` (A1.6's "about 300 rows") is stale
against ADR-0052's 2026-09-12 amendment and is corrected at rev 9 as a
ledger repair (it now says lines and rows both); every other hit is a
ledger row about another release (SD, disk FIFO, input, R0475).

### Broad-term hits outside the display-relevant files

`src/machine/am_cpu.c` (all `doubl`/`twice`/`x2`/`312` hits — instruction
decode tables, timing tables, a "naive double loop"), `src/machine/
am_bus.c`, `am_paula*.c`, `am_disk*.c`, `include/aminds/am_bus.h`,
`am_cpu.h`, `am_paula.h`, `am_timing.h`, `docs/adr/00[0-3]*.md`,
`0041–0043`, `0045–0048`, `0050`, `0051`, `0053–0055`, `0057`, `0060`:
NOT RELEVANT as a class — none describes the framebuffer's row mapping.
Checked by filtering each file's hit list for `framebuffer`, `window
line`, `pixel`, `interlace`, `progressive`, `row(s)` (the list is
reproducible with the grep above); the survivors: dispatch-table "two
rows" (ADR-0007, ADR-0017, `am_cpu.c/.h`, `am_memory.c`, the CPU tests),
NOT RELEVANT; `test_interlace_timing.c` (48 hits — the 312/313 field
lengths, `:1162` "line 312 is outside the vertical display window"),
UNAFFECTED and consistent with A2; `test_timing_master_clock.c:596`,
UNAFFECTED; `include/aminds/am_engine_profile.h:6` "busy + physical output
1.16x" — a DIFFERENT 1.16, the RTF-3 ratio of 2026-09-06, NOT RELEVANT;
`am_timing.h:177` ("313 PAL / 263 NTSC lines"), UNAFFECTED; `am_cia.h:143`
"progressively" (SDR shifting), NOT RELEVANT.

### The cadence family (option (b)) — added at revision 11

| line | text | disposition |
|---|---|---|
| 0052:63 | D2 annotation "the per-field clean's own figure with them (see A1.1)" | AMENDED — named in the Amends at rev 12; per pair under LACE under (b) |
| 0052:73 | "one mailbox message per field" | AMENDED (rev 10) |
| 0052:176 | cost mandate "includes the per-field mailbox flip round-trip" | UNAFFECTED — the mandate is measured on the R-PO stage, LACE clear; the measurement's definition does not change |
| 0052:330 | "17,841 cache lines at 64 bytes per field" | AMENDED (rev 10) |
| 0052:384–385 | A1.1 "18 calls per field" | AMENDED (rev 11) |
| 0052:392 | "lines re-written every field" | UNAFFECTED in substance (above) |
| 0052:442 | "about 150 µs per field, for the clean" | AMENDED (rev 10) |
| 0052:485 | "the per-field clean goes to A1.4(b)" | HISTORY — R0449's hand-off |
| 0056:351–355 | C-AD1 "presented about one field (20 ms) after it is drawn … sound would trail the picture by roughly 22 ms" | AMENDED (rev 11, corrected rev 12) — under (b) the long field's picture latency is ≈ 40 ms, so the offset (audio − video) is ≈ 2 ms for it and ≈ 22 ms for the short field: asymmetric within the pair, not doubled; disclosed, not re-tuned; a Historical Validation observation with its trigger |
| 0056:1138 | "the line clean at every field phase" (host model) | NOT RELEVANT — the audio ring model |
| 0058:17–18, :186 | this ADR's header "A1.1 (the per-field clean …)" and D4's clean row | AMENDED — named in the Amends at rev 12; D4's clean row halves under (b) with LACE (rev 10) |
| 0034:729 | "the full pin state of both ports on every field tick" | NOT RELEVANT — input |
| am_fb_rpi4.h:170 | "crackles on every field with the flip" (boot 9 observation) | HISTORY |
| am_fb_rpi4.c:142 | the A1.1 quotation | AMENDED (rev 11) |
| am_fb_rpi4.c:616–617 | "toggles back_parity each field" | AMENDED (rev 11) |
| main.c:1023–1025 | `gov_present_and_track`'s header | AMENDED (rev 10) |
| main.c:3209 | RTF-3's capacity definition "zero-copy flip round-trip + the elastic controller, per field" | UNAFFECTED — defined on the R-PO busy guest, LACE clear |
| test_timing_master_clock.c:35, test_pointing_model.c:94/:201 | field-tick statements of the timing and pointing models | NOT RELEVANT |
| state file :104, :165 | A1.4(b), RTF-3 | UNAFFECTED |
| state file :70, :77, :78, :80, :189, :192, :211, :214, :215, :220, :233 | ledger rows about R0462, R0469, R0470, R0471, ADR-0034 A1, R-WB1, the R0484 sitting, R0471 Gate 3 and R0474 — "per field"/"every field" in input, disk and keyboard senses | NOT RELEVANT (each read; listed at rev 14 so the family's 35 are all here with `:216`, R-VID1, A2's own row — attempt 13 C-2, attempt 14 M-2) |
| state file :111, :113 | ADR-0056 A3's "sampling the queue at the field's compute-and-flip end" and the pitch term "after the field's compute and flip" | AMENDED (rev 12) — under (b) the gated field has no flip; the sample's lead differs between the pair's fields by the missing work; see the third family and the Amends (ADR-0056 A3.1). Rev 11 marked `:113` UNAFFECTED on a rate-only reason (attempt 11 B-2) |

### The order / work-content / Hz family — added at revision 12

| line | text | disposition |
|---|---|---|
| 0056:1416–1418 | A3.1 "samples the whole queue once per field, in `gov_present_and_track`. That runs after the field's compute and its flip" | AMENDED (rev 12) — under (b) the sample lives in the split-off per-field function and the gated field has no flip; the lead alternates within the pair by the missing clean + round-trip (≈ 150–600 µs → ≈ 5–21 `rs_step` units at 35.5/ms, `0056:1429`), at 25 Hz on laced content, in raw `fill`/`rs_step` only (`q_dl` invariant); disclosed; trigger: R-AUD1's step-range instrument showing it |
| 0056:1429, :1509, :536 | "35.5 units per ms" | UNAFFECTED — the sensitivity A2 uses to quantify the above |
| src/hal/rpi4/am_audio_rs_window.h:26–29 | "The controller samples after the field's compute and its flip … q_dl removes that term by construction" | AMENDED (rev 12, corrected rev 13) — the shipped comment of A3.1's statement; under (b) the gated field has no flip, so the sample is EARLIER by the missing work: raw `fill` and `rs_step` alternate (5–21 units), `q_dl` does not — the missing work is the late-sampling term with the opposite sign and cancels in `q_dl` by construction, so A3.5's `q_dl_dmax5` zones (`:31–35`) stand; rev 12 said the opposite (attempt 12 B-1); annotated at Gate 3 |
| 0052:48 | D1 "makes the display's refresh (typically 60 Hz) the time authority" (lock-to-display, rejected) | UNAFFECTED |
| 0052:569–573, :590–592; state :105, :106 | A1.6's triggers "a streak reappearing" and "a tear observed at the frame boundary" | AMENDED under option (a) only (rev 19) — under (a) with LACE both would fire on designed behaviour; re-worded at Gate 3 to the LACE-clear display; under (b) they stand (attempt 18 C-1) |
| state :241 | R0475's GATE 4 first-sitting row (2026-09-20) repeating `gov_prime`'s "has just left back_parity = p ^ 1" premise | HISTORY — evidence of the day; the live comment `main.c:2156–2163` is the amended site (attempt 18 C-2) |
| 0052:65–66, :81, :85–86, :146–147 | "double buffering to remove the tearing", "only tear-freeness is [affected]", "double buffering removes tearing", "a tear-free flip" | AMENDED under option (a) only (rev 18) — a SEVENTH class, TEAR-FREENESS (attempt 17 B-2): family 1's `doubl` matched `:65` and `:85` but the presentation-word filter lacked `tear`, `draw`, `scan-out`; the end-to-end read of `:56–75` had them and did not disposition them. Under (b) all four stand |
| 0024:732, am_sd_rpi4.h:510, state :186 | "flips the relation" (E-clock), an EMMC clock in Hz, an ADR-0034 ledger row | NOT RELEVANT |
| 0058:136 | BT.601 "13.5 MHz for a 4:3 picture" | NOT RELEVANT — the sampling standard D2 cites |
| state file :71, :74, :78, :241 | ledger rows (R0463, R0466, R0470, R0475) matching `Hz`/`refreshes` in other senses | NOT RELEVANT |
| (run) | the third family's grep — its terms, the CADENCE family's filter words (`flip`, `clean`, `present`, `mailbox`, `toggle`, `back_parity`, `framebuffer`, `picture`, `drawn`) — over its scope returns 14 lines (rev 12 said 12); all 14 are in this table or are R-VID1 (`:216`, A2's own row); state `:113` is AMENDED in the cadence table. READING finds in this table, not term finds: `ANNEX:62` (no filter word on the line), `0052:48`, and the two derived-aggregate / budget rows (`ANNEX:66–68, :71–72`; `ANNEX:113–115, :130–136` with `ANNEX_Reactivity_Mechanisms.md:23–26`) | — |
| 0052:83–88 | M1 "50 Hz PAL fields on a ~60 Hz scan-out beats at 10 Hz (two refreshes, some for one)" | AMENDED (rev 12) — under (b) laced content is presented at 25 Hz: 2.4 refreshes, a 5 Hz beat; M1's figure is the progressive one |
| 0052:88 | M1's close "eliminating it would require lock-to-display, which D1 rejects" (D1's own rejection `:47–50`) | UNAFFECTED |
| ANNEX_Latency_Budget_Platform_Output.md:62 | "Display buffering … Tight double: +0–20 ms" | AMENDED (rev 12) — +0–40 ms for laced content under (b); annotated in place at Gate 3 |
| ANNEX_Latency_Budget_Platform_Output.md:66–68, :71–72 | the sums "+8–35 ms ≈ +0.5–1.5 PAL frames" and "sits at or under the threshold" | AMENDED (rev 13) — a fourth class, DERIVED AGGREGATES of an amended figure (attempt 12 C-3): +8–55 ms for laced content under (b) — ≈ +0.4–2.75 PAL frames by exact division (the ANNEX's own "+0.5–1.5" follows no reproducible rule and is not extended), above the 20–50 ms band's top; annotated in place at Gate 3 with the exact-division figure |
| ANNEX_Latency_Budget_Platform_Output.md:113–115, :130–136; ANNEX_Reactivity_Mechanisms.md:23–26 | the +10 ms stretch objective "conservative", the §5 budget "+25 ms … allocated per stage as in §3's engineered column", and its restatement | AMENDED (rev 15) — a FIFTH class, the BUDGET/OBJECTIVE stated as an allocation of the amended table (attempt 14 B-2): for laced content under (b) the display-buffering stage alone is +0–40 ms, the +25 ms cap is exceeded at the top of the range and the stretch is out of reach; both ANNEXes are non-normative, stated for the progressive case, annotated with the laced exception at Gate 3 |
| ANNEX_Latency_Budget_Platform_Output.md (table rows other than :62) | quantisation, publication, physical display, 50 Hz mismatch | UNAFFECTED — none depends on the flip's cadence |
| 0058:328 | D7 "(`main.c:1072`, `band = vpos * 8 / 313`)" | stale citation in ratified text, found by this sweep: the expression is at `main.c:2618`; corrected in place at rev 12 with the reason (attempt 11 M-4) |
| 0058:158–162 | D3's black-fill rationale "the back buffer holds the field-before-last's pixels" | AMENDED (rev 12) — LACE-clear reason; the rule stands |
| 0058, A2.D3's "Recommendation, recorded" paragraph (cited by heading, not line — A2's own text moves every revision) | A2.D3's own rank-1 weighing | restated at rev 12 to carry (b)'s two audio-side consequences |

## What the sweep cannot do, recorded after attempt 9

A term sweep finds text that names the old rule in the old words. Attempt
9 found three sites that state the rule in other words — an assertion in
arithmetic (`test_display_window.c:107–108`), a function header that says
"per field" (`main.c:1023–1025`), and a cadence sentence whose line the
filter matched on its first clause (`0052:73`). Those are found by reading
the ARTEFACTS the amendment changes (the sink, the governor's per-field
function, the frozen test, ADR-0052's D2/A1) end to end, which this record
now also claims to have done for: `am_fb_rpi4.c:553–650`, `main.c:1018–1100`
and `:2150–2170`, `am_fb_rpi4.h` whole (added at rev 19), ADR-0058's own ratified body `:1–399` whole (added at rev 20 — its R-PO statements are `:24–32`, `:201–211`, `:235`, `:327–333`, `:396`), `test_display_window.c` whole, ADR-0052 D2 (`:56–75`), A1
(`:320–345`), A1.3 (`:436–446`), A1.6 (`:576–590`), D6 C4 (`:220–236`).

## The wrapped-phrase run, added at revision 19

Attempt 18 showed that a line-based grep misses a phrase broken across a
line (`am_fb_rpi4.h:92–93`, "each ⏎ field"). A two-line-window run over the
whole scope for the phrases `each/every/per ⏎ field`, `tear ⏎ free`, `two ⏎
rows`, `each ⏎ window`, `once ⏎ per`, `one ⏎ field`, `per ⏎ pair` (the
first word at a line's end, the second at the next line's start after any
comment prefix) returns 22 wrapped hits (this said 18 at revision 19: four `src/machine/`
hits were dropped from the count — `am_timing.c:33` "toggled once ⏎ per
line", `am_chipset.c:1243` "the one ⏎ field both sources agree about",
`:6799` "evaluated ONCE ⏎ per word", `:9853` "true exactly once ⏎ per line"
— all NOT RELEVANT; attempt 19 C-1). Four are presentation statements
and all four are already dispositioned above: `am_fb_rpi4.h:92–93`,
`0052:384–385`, `0056:1416–1417`, `0044:208–209`. The other eighteen are
the four `src/machine/` hits above, POTGO (`0033:513`), keyboard (`0034:788`, `:805`, `kbd_input.c:107`), the
blitter (`0036:1088`), the timing model (`0040:455`, `test_agnus_skeleton.c:194`,
`test_interlace_timing.c:1172`), SD (`0059:1513`), the disk slot sequence
(`am_chipset.h:2456`), the guest rewind (`guest.c:903`), `gov_prime`'s
re-anchor rule about TIME (`main.c:1994–1995`), the bands stage's one-field
band length (`main.c:2600–2601`) and a Denise idle sample (`test_denise_quiescence.c:642`)
— NOT RELEVANT, each read.
