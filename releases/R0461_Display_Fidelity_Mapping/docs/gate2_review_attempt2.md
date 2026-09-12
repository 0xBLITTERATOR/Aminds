# R0461 — Gate 2, Architecture Review, attempt 2 (blind, independent)

**Reviewed:** ADR-0058 **revision 2** (`docs/adr/0058-display-fidelity-mapping.md`,
at `d0e6df68`), the release document
(`releases/R0461_Display_Fidelity_Mapping/R0461_Display_Fidelity_Mapping.md`),
the Gate 0 record **revision 2** (`docs/research_gate0.md`), the two committed
source excerpts (`docs/sources/ahrm_ch3_display_window.txt`,
`docs/sources/commodore_pixel_aspect.txt`) and the deep investigation
(`docs/investigation_pixel_aspect.md`). Attempt 1's review
(`docs/gate2_review_attempt1.md`) was read and every one of its findings is
dispositioned below.

**Model and effort, as configured (§7.2; rule 14).** This review ran on
**Opus 5**, the `gate-architecture-review` subagent's frontmatter default. **No
milestone override is in force:** the Machine Timing design-phase pin is closed
(`CLAUDE.md`, that section's own header) and the Platform Output milestone
opened 2026-09-12 with no pin. Both settings files were read, not assumed:
this repository's `.claude/settings.json` carries a `permissions` block and
nothing else — no `model`, no `fallbackModel`, no `effortLevel`;
`~/.claude/settings.json` carries `permissions`, `"model":
"claude-fable-5-1[1m]"` (a session-level user choice, which subagent
frontmatter takes precedence over) and no `effortLevel`. No fallback was
observed in this session.

**Blind:** the reviewer read the repository. Attempt 1's review was read
because this task requires disposing of its findings; no author reasoning
outside the committed artifacts was consulted.

---

## Verdict, first

**FAIL** — two blocking findings. Recommended to Francesco; the Gate is his to
pass (Manifest, *Human and AI Collaboration*; Roadmap §3).

**Say the good part plainly, because it is most of the document.** Revision 2
is a large improvement on revision 1 and it disposes of all three of attempt
1's blocking findings. The central decision is now **better supported than the
one it replaced, and better than the investigation's own recommendation**:

- **D2 is right, and it is sourced.** Commodore published 44/44 for PAL lores
  and said in terms that these pixels are square; the AHRM's border sentence
  kills 1.0667's premise outright; the physical alternative ≈ 1.040 is recorded
  with its derivation and rejected on a stated, defensible ground. The 59 : 54
  misattribution to BT.601 is corrected. This is what §6.4 asks for.
- **D3 is better than what was recommended to it.** The investigation
  recommended ×3 (960 × 768) or ×4 (1280 × 1024). Both are worse: ×3 puts 1.5
  columns on every emitted period, which is a resample of hires content, and ×4
  costs 4.6×. **640 × 512 is the only geometry in the family that is exactly
  1 : 1 on the Representation's own units**, and the ADR found it. The
  interlace landing (512 rows take a 512-line interlaced picture at ×1, and a
  lores-interlace pixel is then 2 columns × 1 row, which is exactly its 44/22)
  falls out for free and is correct.
- **B-3 is disposed of the right way** — not by settling the firmware's scaler,
  but by choosing a geometry whose outcome is acceptable under both readings
  (D6.6). That was attempt 1's own third remedy and it is the one that costs no
  board time.

What fails is not the decision. It is two things around it:

- **N-1.** The release changes the shipped sink and **not the two sinks its own
  acceptance measures.** `+lut+audio` — the configuration ADR-0056 D8.6 reads —
  runs through `lut_on_line` in `src/hal/rpi4/main.c`, a replica of the shipped
  path. Left alone under a 640 × 512 grant it would draw the *wrong* 640
  periods over 312 rows and read **cheaper** than today: the bar would pass on a
  path the release does not ship. The ADR's Amends list names only the HAL
  header. This is attempt 1's C-6 (the blast-radius sweep) still not performed,
  and this time what the sweep missed is the measurement.
- **N-2.** The Gate 0 record, revised the same day, **still states 1.0667 as
  "the fact every option below turns on"** and still carries "it must be
  re-sourced before ratification" as an outstanding pre-condition, still calls
  square pixels "6.7 % too narrow", and its option table does not contain the
  geometry the ADR chose. Francesco would be ratifying an ADR that his own Gate
  0 artifact contradicts.

Both remedies are **documentary**: no new evidence, no source to fetch, no
hardware. The investigation already supplies everything N-2 needs, and N-1 is a
repository sweep and four lines of Amends list. Alongside them, twelve
conditions and nine minors are recorded, of which one — N-3, the store count —
is an arithmetic error inside the text that would be ratified.

**What this sends backward.** N-2 reaches into **Gate 0** (revision 3 of
`research_gate0.md`). N-1 and N-3…N-12 are **Gate 1** — the ADR's own text.
Nothing here reaches Gate 0's *scope*: the release is the right release, in the
right milestone, deciding the right question.

---

## Disposition of attempt 1's findings

Every finding, with the line in revision 2 that disposes of it or the reason it
does not.

### Blocking

| # | attempt 1 | disposition |
|---|---|---|
| **B-1** | D3 maps 320 columns; the sink is handed 640 hires periods | **DISPOSED.** `0058:24-29` states the units ("**640 periods × 256 lines**, periods 258..897 of the 908 a PAL line emits"), `:65-66` restates D1 in them, `:113-119` specifies horizontal 1 : 1 with no map at all. Independently re-derived: `am_chipset.h:76-78` and `:1354-1365` (four periods per colour clock), `am_chipset.c:8553-8554`'s `p = 2*hpos + (q>=2)` with hstart 129 / hstop 449 → open periods **258…897 inclusive = 640**. `research_gate0.md:3-14` corrects Gate 0, including the photograph corroboration and §4 defect 3 (`:95-98`). Exact. |
| **B-2** | 1.0667 unsourced, D6.5 misattributes it | **DISPOSED IN THE ADR, NOT IN GATE 0.** The ADR: `:30-39` rests D2 on AmigaMail V-11 with a committed excerpt and its reliability evaluated; `:101-107` corrects the 59 : 54 attribution; `:185-189` (D6.5) now discloses what is *actually* unsourced (the horizontal blanking position, 368-vs-362) and states that nothing in D1–D3 depends on it — the false attribution is gone. **The Gate 0 limb is not disposed: see N-2.** |
| **B-3** | The photograph does not distinguish continuous fit from integer scaling | **DISPOSED.** `:46-49` names the second reading explicitly ("One photograph is not a platform model … D3 is chosen so that the outcome is acceptable under both") and `:190-195` (D6.6) gives both outcomes, 1350 × 1080 and 1280 × 1024, both fitting 1920 × 1080. Arithmetic checked: 512 → 1080 is ×2.109, ×640 = 1350 ✓; ×2 = 1280 × 1024 ✓. This is attempt 1's remedy (3), and it is the right one. (One gap remains: n-3.) |

### Conditions

| # | attempt 1 | disposition |
|---|---|---|
| **C-1** | cost is a per-line ratio, not per field | **DISPOSED** in form — `:131-137` is a per-field table with three rows. **The "today" figure is wrong: see N-3.** |
| **C-2** | the per-field clean and the init clear are omitted | **DISPOSED.** `:136` (clean, 1,141,824 → 1,310,720 B) and `:137` (allocation, 2,283,648 → 2,621,440 B). Both verified: `am_fb_rpi4.c:687-691` cleans `height × pitch`, 313 × 3648 = 1,141,824 ✓ and 512 × 2560 = 1,310,720 ✓; the allocation is `2 × height × pitch`, 912 × 626 × 4 = 2,283,648 ✓ and 640 × 1024 × 4 = 2,621,440 ✓. **A1.4(b)'s trigger is still unaddressed: N-7.** |
| **C-3** | 118 not anchored | **DISPOSED by removal.** The invented threshold is gone; `:144-146` reads the two ratified bars instead. |
| **C-4** | host projection unsound | **DISPOSED, and well.** `:139-143`: "**No host projection is offered**", with all three precedents named (R0440's DMA copy, R0441's RGB565, A1.3's host/A72 disagreement) and the reason they do not transfer (DRAM traffic shared with scan-out, cache maintenance). All three verified: `0048:26-33`, `0044:150-152`, `0052:404-407`. |
| **C-5** | the fallback is under-specified and is not a concession | **DISPOSED by removal** — there is no fallback branch in revision 2. **That leaves a new hole: N-5.** |
| **C-6** | the amendment list is incomplete | **NOT DISPOSED.** `:11-15` gains ADR-0052 A1.1, A1.2, D6 C4 and `am_fb_rpi4.h` — but the sweep still misses `main.c` (two sinks, two comments) and ADR-0044 **D4**. **N-1.** |
| **C-7** | no bring-up VERIFY list; the 2× grant can fail silently | **DISPOSED.** `:202-211` (D7) is exactly the right item, and the instrument exists: `am_fb_rpi4.c:466-470` derives `double_buffered` from the granted virtual height and `main.c:1632-1636` prints `virt_height` and `double_buffered=`. (One addition: n-4, the pitch.) |
| **C-8** | the GPU's own scale is unaccounted for | **PARTIALLY DISPOSED.** `:190-195` names it as "the pipeline's last stage (§21.3) … not modelled" with both outcomes and a trigger. It still does not say whether it filters, and D3's headline claim is not reconciled with it: **N-4.** |
| **C-9** | the window's coordinates become a second spelling inside the HAL | **DISPOSED.** `:196-200` (D6.7) requires one spelling in a shared header with the AHRM citation attached, plus a repository check in the style of `tests/check_bus_discipline.sh` (which exists), and D7's second bullet adds the host check against the model's own gate — which is the guard that actually binds. (Two refinements: N-11, n-7 of §5.4 below.) |

### Minors

| # | attempt 1 | disposition |
|---|---|---|
| **m-1** | "129..449" half-open written as closed | **NOT DISPOSED.** `:22` still reads "lores pixels 129..449 — that is 320 × 256". 449 − 129 + 1 = 321. The gate is `p >= 129 && p < 449`, so the closed range is 129..448. Carried as **n-1**. |
| **m-2** | "the line-copy path" names a path that did not ship | **DISPOSED.** The phrase is gone; `:141` now cites R0440's DMA copy correctly, as a *failed* precedent. |
| **m-3** | PAL publishes 908 periods, not 912 | **DISPOSED.** `:28` says "of the 908 a PAL line emits"; `:43` and `:48`'s 912 are statements about the *framebuffer request*, where 912 is right. |
| **m-4** | the interlace residual re-homes ADR-0052 D6 C4 silently | **DISPOSED.** `:176-178` says so in terms, and `:12-13` names D6 C4 in the Amends list. Verified against `0052:190-199` (owner "the Historical Boot milestone", closed 2026-09-10). |
| **m-5** | D6.2's trigger does not cover shifted windows | **DISPOSED.** `:171-172`: "wider, taller **or shifted**". |
| **m-6** | no *Future implications* section | **DISPOSED.** `:243-251`, and it carries real content (the non-Pi HAL inherits the convention not the geometry; the interlace ×1 landing; the border at the same 1 : 1). |
| **m-7** | release document still "Gate 0 in progress"; empty `specs/` | **NOT DISPOSED.** `R0461_Display_Fidelity_Mapping.md:55` still reads "**Gate 0 in progress.**", and the release has no `specs/` directory at all. Carried as **n-2**. |

---

## New findings index

| # | class | one line |
|---|---|---|
| **N-1** | BLOCKING | the acceptance measures two replica sinks in `main.c` that the release does not change; the Amends sweep missed them |
| **N-2** | BLOCKING | Gate 0 revision 2 still states 1.0667 as fact and its re-sourcing pre-condition as outstanding |
| **N-3** | CONDITION | D4's "today" store count uses 313 lines; a PAL field delivers 312, so the ratio is 1.16×, not 1.15× |
| **N-4** | CONDITION | "adds nothing and discards nothing" is false unqualified — D1 discards 268 periods and 56 lines, and the firmware resamples under D6.6's first reading |
| **N-5** | CONDITION | no pre-declared branch if the reading misses the bar; the fallback was removed and nothing replaced it |
| **N-6** | CONDITION | the expected effect (~1 point) is inside R0460's unremoved 6.3 % image variance — the reading is a bar check, not an attribution, and must say so |
| **N-7** | CONDITION | ADR-0052 A1.3's clean-share validity clause cannot hold on this image, and A1.4(b)'s 0.02× trigger may fire; both undispositioned |
| **N-8** | CONDITION | the crop's exact rule is unwritten: the two offsets, the drop rule, and what happens when `units < 898` |
| **N-9** | CONDITION | §7.3 is never invoked, on a release that turns on two §7.3 questions |
| **N-10** | CONDITION | the ADR never cites the investigation it inherits four load-bearing claims from |
| **N-11** | CONDITION | the alternative that would remove D6.7's duplicate entirely (publish the window on the line) is not recorded |
| **N-12** | CONDITION | "it rides an already-scheduled sitting" names no sitting that exists once R0454's image is excluded |
| **n-1** | MINOR | "129..449" is half-open written as closed (carried m-1) |
| **n-2** | MINOR | release document says "Gate 0 in progress"; no `specs/README.md` (carried m-7) |
| **n-3** | MINOR | D6.6 names two scaler readings; the third (×1, no scaling) is refuted by the photograph and should be said |
| **n-4** | MINOR | D7 does not read back the granted pitch, which D4's byte counts assume |
| **n-5** | MINOR | revision history inside the ADR text, against Francesco's clean-ADR rule |
| **n-6** | MINOR | "the value the operating system reported" is 2.0+ behaviour, not the project's Kickstart 1.3 target |
| **n-7** | MINOR | the mechanism of the row double is unstated; the store count is the same either way, the cost is not |
| **n-8** | MINOR | the milestone state file's R0461 ledger row still describes revision 1 |
| **n-9** | MINOR | ADR-0052 A1.6's tear residual is stated in framebuffer rows, which now double |

---

## 1. Citation integrity (§6.4) — every quotation and figure opened

### 1.1 The quotations

| quotation | where | verdict |
|---|---|---|
| *"PAL Lores 44/44"* | `0058:32` vs `docs/sources/commodore_pixel_aspect.txt:24` | **exact** |
| *"On PAL displays, the pixels of Lores screens … are square … To draw a square 100 pixels wide in one of these PAL modes, you could simply draw a square that is 100 pixels x 100 pixels"* | `0058:32-35` vs `commodore_pixel_aspect.txt:32-35` | **exact, and the elisions are honest**: the first drops "and Hires Interlace screens" (narrowing to the mode at issue), the second drops "as they have an aspect ratio of 44/44 and 22/22, respectively" — which the ADR has already quoted as the figure. No meaning is moved. |
| `DisplayInfo.Resolution`, *"ticks-per-pixel X/Y"* | `0058:36` vs `commodore_pixel_aspect.txt:37-40` and `investigation_pixel_aspect.md:174-183` (S4, RKRM *Includes and Autodocs*, `graphics/displayinfo.h`) | **the field and its comment are exact.** The *use* the ADR makes of it overreaches by one clause — see **n-6**. |
| *"A starting position of ($81,$2C) centers a normal size display, **leaving a border of eight low resolution pixels around the display window**."* | `0058:56-59`, `:76` vs `commodore_pixel_aspect.txt:52-56` and `investigation_pixel_aspect.md:94-99` | **exact**, and the investigation quotes the surrounding three paragraphs, so the sentence is not lifted out of a context that changes it. The preceding sentence — *"the scanning beam sweeps over a larger area than the front face of the screen can display"* — is the one that makes the refutation work, and the ADR quotes it at `:219-221` for alternative (D). |
| $2C81/$2CC1 → lines 44..299, lores 129..449, 320 × 256 | `0058:21-22` vs `ahrm_ch3_display_window.txt:18-23` and `am_chipset.c:8380-8408` | **the pair and the 256 lines are sourced and match the model.** The range notation is wrong: **n-1**. |
| ITU-R BT.470-6 for the PAL active area (≈ 52 µs, ≈ 287.5 lines) | `0058:94-96` vs `investigation_pixel_aspect.md:283-289` | **carried by the investigation**, which quotes BT.470-6 Table 1-1's *"H Nominal line period (µs) … 64"* and *"a Line-blanking interval (µs) … 12"*, and Table 1-2's field-blanking *"25 H"* — 64 − 12 = 52 ✓, 312.5 − 25 = 287.5 ✓. The extraction caveat (± and + glyphs lost) is declared at `:64` and `:521-524`. **Sound, with its limits stated.** |
| *"That ratio does not appear in BT.601-7"*, which specifies 720 samples at 13.5 MHz for a 4:3 picture | `0058:104-107` vs `investigation_pixel_aspect.md:291-301` | **carried.** The investigation states positively what BT.601-7 does contain and negatively that the strings "59/54" and "59:54" do not occur in the extracted text. A negative over a machine-extracted PDF is weaker than a positive, and the investigation says so; but the ADR's claim is only that the *attribution* is wrong, which the positive half already establishes (59 : 54 is a 13.5 MHz sample's aspect, not an Amiga pixel's). **Correct, and correctly worded.** |
| the 1084S had a rear Vertical Height pot and no width control | `0058:98-100` vs `investigation_pixel_aspect.md:331-340` (S8, archive.org OCR, weighed **secondary**) | **carried, on the weakest source in the chain.** It is load-bearing for D2's decisive argument ("a number that a screwdriver changed is not the number to build on"). The ADR does not cite it at all — **N-10**. Note the investigation's own honesty: *"The OCR text I have does not state '4:3'; I do not claim it from S8."* |
| the AHRM's own tables imply 24 lores pixels a side | `0058:77` vs `investigation_pixel_aspect.md:155-160` | **correct**: 368 − 320 = 48, 24 a side ✓ |
| 368 (AHRM) vs 362 (RKRM), "a 1.6 % discrepancy" | `0058:186-188` vs `investigation_pixel_aspect.md:111-122`, `:248-254`, `:271-274` | **both sourced verbatim; 6/368 = 1.63 %** ✓ |
| the emulator sources that position blanking disagree | `0058:188-189` vs `investigation_pixel_aspect.md:408-425` | **correct**, and both are pinned commits held at hypothesis grade per Francesco's 2026-09-11 policy ✓ |
| Roadmap §Platform Output, "Named here, not decided here" | `0058:8-10`, release doc `:11-16` vs `Aminds_Strategic_Roadmap_v1.4.md:441-450` | **exact** |
| §1.5 "preservation of the original interaction experience" | `0058:90` vs Manifest §1.5 | **exact** |
| §21.3 as the pipeline whose last stage is the firmware's scale | `0058:190` vs Manifest `:2305-2326` | **sound**: the flow is Virtual Amiga Video State → Display Representation → Platform Output Layer → Physical Display, and the firmware's scale sits between the last two |
| ADR-0056 D8.6's capacity ≥ 115; RTF-3's busy+output ≥ 1.15× | `0058:144-146` vs `0056:540-548` and `0052:382-391` | **confirmed, and the pairing follows ADR-0057's own precedent** (`0057:220-222` reads exactly the same pair). Note for the record that A1.3 calls capacity ≥ 115 "RTF-3's fidelity floor" and makes the *overhead* non-binding; the ADR does not claim otherwise. **No finding.** |
| ADR-0044 D5's identity mapping | `0058:238-240` vs `0044:187-189` | **confirmed** |
| ADR-0052 D2's 2× virtual height | `0058:126-127` vs `0052:56-66` and `am_fb_rpi4.c:233-241` | **confirmed** |
| R0440 / R0441 / A1.3 as three records of off-target reasoning failing | `0058:139-143` vs `0048:26-33`, `0044:150-152`, `0052:404-407` | **all three confirmed** |

**Nothing in revision 2 is fabricated, and nothing is attributed to a document
that does not carry it.** That was attempt 1's B-2 and it is genuinely fixed.
Two provenance items remain (N-10, n-6), neither of which is a §6.4
misattribution.

### 1.2 The arithmetic

| figure | check | verdict |
|---|---|---|
| 640 periods, 258..897 | re-derived from `am_chipset.c:8553-8554` with hstart 129, hstop 449: first open period 4·64+2 = 258, last 4·224+1 = 897; 897 − 258 + 1 = **640** | **exact** |
| 640 × 512 square lores pixels | a lores pixel is two periods (`am_chipset.h:1354-1365`, `am_chipset.c:7463-7464`) → 2 columns; a line → 2 rows; 2 × 2 | **exact** |
| a hires pixel is one column by two rows | one period = one column; one line = two rows. Independently corroborated by the committed excerpt's *"Halve the X aspect for Hires modes"* → 22/44 = 0.5 (`commodore_pixel_aspect.txt:26`), which the ADR does not cite but could | **exact** |
| 2,621,440 bytes | 640 × 1024 × 4 | **exact**; today's 2,283,648 = 912 × 626 × 4 ✓ |
| clean 1,310,720 B | 512 × 2560 ✓; today 1,141,824 = 313 × 3648 ✓ (`0052:327-328` states the same figure) | **exact** |
| 1.15× on the clean and the allocation | 1,310,720 / 1,141,824 = 1.1479; 2,621,440 / 2,283,648 = 1.1479 | **exact** |
| **1.15× on the stores** | 327,680 / 284,204 = 1.1530 — **but 284,204 = 313 × 908 and a PAL field delivers 312 lines.** 327,680 / 283,296 = **1.1567** | **WRONG — N-3** |
| "a draw that costs 7–8 points of capacity" | `0048:23-25`: `none` ×3 = 125, `+fb` = 115 for the DMA path and 117/118 for the direct draw → 7–8 ✓ | **correct, uncited — N-10** |
| "the expected loss is about one point" | 7.5 × 0.155 = 1.16 (1.2 at the corrected 1.16×) | **correct as an order** |
| 1350 × 1080 / 1280 × 1024 | 1080 × 1.25 = 1350 ✓; 512 × 2 = 1024 ≤ 1080 ✓, 640 × 2 = 1280 ≤ 1920 ✓ | **exact** |
| 640 × 480 "an irregular 15/8 vertical"; 1024 × 768 "an irregular 8/5 horizontal"; 341 × 256 "discarded 47 %" | 480/256 = 1.875 = 15/8 ✓; 1024/640 = 1.6 = 8/5 ✓; 1 − 341/640 = 46.7 % ✓ | **exact** |
| (F) 1280 × 1024 is "4.6× the stores" | 1,310,720 / 284,204 = 4.61 (4.63 corrected) | **exact** |

---

## 2. The two blocking findings

### 2.1 N-1 (BLOCKING) — the acceptance measures a path the release does not change

**Evidence.**

The R-PO measurement stage does **not** draw through the shipped sink. It has
its own sinks, in `src/hal/rpi4/main.c`:

- `src/hal/rpi4/main.c:216-228` — `nullfill_on_line`, the `none` control;
- `src/hal/rpi4/main.c:238-265` — `efficient_on_line`, the `+fbeff` fill;
- `src/hal/rpi4/main.c:275-308` — `g_rpo_lut` / `lut_on_line`, **the `+lut`
  configuration**, whose comment says so: *"The local `g_rpo_lut` mirrors the
  shipped `am_fb_rpi4.c` `g_xrgb_lut` … The eight-band coherency stage renders
  through the REAL shipped sink"* (`:271-274`).

`+lut+audio` is the figure ADR-0056 D8.6 item 6 binds on (`0056:546-548`), and
ADR-0058 D4 points at exactly that stage (`0058:144-146`). Both replicas take
their geometry from the grant:

```c
    if (line->vpos >= fb->height) { return; }          /* main.c:297-299 */
    n = line->units; if (n > fb->width) { n = fb->width; }
    row = (uint32_t *)(void *)((uint8_t *)fb->base
                               + (uintptr_t)line->vpos * fb->pitch);
    for (x = 0u; x < n; x++) { row[x] = g_rpo_lut[line->colour[x] & 0x0FFFu]; }
```

So if Gate 3 changes `AM_FB_RPI4_REQ_WIDTH`/`HEIGHT` to 640/512 and rewrites
`fb_on_line` alone, `lut_on_line` will silently write **periods 0…639** —
blanking and the left two-thirds of the window, stopping 258 periods short of
its right edge — into **rows 0…311** of a 512-row buffer. Per field that is
312 × 640 = **200,320 stores against today's 283,296**: the acceptance would
read the output path getting **30 % cheaper**, pass both bars comfortably, and
certify a geometry it never executed.

**Why it is blocking rather than a condition.** D4 is the release's only cost
control, and this defeats it in the direction that passes. It is also the
second time the same rule has been missed: attempt 1's C-6 asked for the sweep,
revision 2 extended the list from recollection, and per the project's
blast-radius discipline *"SWEEP the whole repository for the affected values
and disposition every hit — never enumerate from knowledge."* The sweep would
have returned these files.

**What else the sweep returns**, all missing from `0058:11-15`:

- `src/hal/rpi4/main.c:238-265` and `:275-308` — above.
- `src/hal/rpi4/main.c:1030-1033` — *"each band is a full 912-period-wide
  stripe … the granted geometry's full extent is drawn (912x313 unless the
  firmware granted less - **the rectangle's size IS the D4 datum**)"*. The bands
  stage renders through the shipped sink, so after D1 it presents **only lines
  44..299**: the first band (lines 0…38 of 313) very nearly disappears and the
  last is clipped. **The stage's expected on-screen appearance changes**, and
  Francesco inspects these captures himself. An unannounced change here reads as
  a defect.
- `src/hal/rpi4/main.c:219` — *"the actual 912-pixel copy"*, the comment that
  defines what the `none` control is subtracting.
- **ADR-0044 D4** — the bring-up VERIFY list. D7 extends it; ADR-0049 amended
  D4 in place for the depth (`0044:158`) and that is the precedent. The Amends
  list names D5 only.
- `docs/adr/0047-e1-evaluated-denise-side-recovery.md:394` and
  `docs/adr/0048-display-dma-line-copy.md:89` state "912 × 313 × 4 bytes per
  frame" as the Platform Output cost. Historical measurements, so probably
  "cited, not amended" — but that is a disposition, and it should be written.

**Remedy.**
1. Run the sweep (`912`, `313`, `REQ_WIDTH`, `REQ_HEIGHT`, `on_line`, "full
   extent") across `src/`, `tests/`, `tools/`, `docs/adr/` and the state files,
   and disposition every hit in the ADR's Amends list.
2. State in D4 that **the R-PO configuration read must implement D1/D3**, name
   `efficient_on_line` and `lut_on_line` as in scope, and pre-declare that a
   reading taken on a stage that does not implement the crop is void.
3. State in D7 (or D4) the bands stage's changed expectation, so the next
   capture is read against the right picture.
4. Record the underlying §14.2 smell as a register row: the measurement stage
   re-implements the sink, so every future change to the sink has a second site
   that no test couples to it. It is not this release's to fix (§6.5), but it is
   what made this miss possible and it will make the next one.

### 2.2 N-2 (BLOCKING) — the Gate 0 record still carries the refuted premise, as fact and as an outstanding pre-condition

**Evidence.** `research_gate0.md` revision 2 was written *after* attempt 1 and
corrects B-1 thoroughly (`:3-14`, `:45-49`, `:95-98`, `:106-121`). It does not
touch B-2 at all:

- `:51-56` — *"**A PAL television is 4:3.** 320 × 256 filling a 4:3 frame means
  the original's pixels were **not square**: their aspect is (4/3) ÷ (320/256)
  = **1.0667** … **This is the fact every option below turns on**, and it is the
  one this record does **not** have from a primary source … **it must be
  re-sourced before ratification.**"
- `:92-94` — defect 2: *"**The aspect is wrong even for the part that is
  right.** With square pixels the 320 × 256 window appears at 1.25:1 where the
  original was 4:3 — everything is about **6.7 % too narrow**."* The
  investigation says of the identical sentence in the ADR that it is
  *"unsupported and, by Commodore's own statement, false for PAL lores"*
  (`investigation_pixel_aspect.md:382-387`). The ADR fixed its copy. Gate 0 kept
  its own.
- `:106-128` — the option table's every row is 4:3, and **the chosen geometry,
  640 × 512, does not appear in it.** `:123-128` still frames the release as
  "B keeps the tube's proportions and gives up the exact pixel grid; C keeps
  the exact pixel grid and gives up 6.7 % of the proportions … They are
  mutually exclusive" — the exact opposition the investigation dissolved.
- `:130-142` — §6 puts the question to Francesco as *"Do we preserve the pixels,
  or the proportions?"* and closes with *"Gate 1 … re-sources the two values
  this record flagged: the standard window from the AHRM itself, and **the 4:3
  assumption behind the 1.0667 pixel aspect**."*

So the release's Gate 0 artifact asserts, as the fact everything turns on, a
claim its own Gate 1 ADR rejects on a primary source; describes the decision
Francesco took as a choice against square pixels, which it is not; and still
carries a pre-ratification condition as outstanding when the ADR has in fact
discharged it. Under §6.4 that is a false statement about the original hardware
standing in the release record, and under the Gate 0 protocol it is an
undischarged pre-condition carried into Gate 2 — which is precisely the class
attempt 1 blocked on.

It is also the document that decides what Francesco is told he is choosing. The
investigation wrote the sentence for him (`investigation_pixel_aspect.md:512-516`):
*"'B' is satisfied by square pixels for PAL lores, because square is what
Commodore declared the original's proportions to be; the physical alternative is
4 % wider; 1.0667 was never either."* The ADR's Context tells that story well
(`0058:51-59`). Gate 0 contradicts it.

**Remedy — no new evidence required.** Revision 3 of `research_gate0.md`:
rewrite §1's aspect paragraph to record what the investigation established
(44/44 declared, ≈ 1.040 physical, 1.0667 refuted by the AHRM's border
sentence), mark the re-sourcing pre-condition **discharged** with the pointer to
`docs/sources/commodore_pixel_aspect.txt` and `docs/investigation_pixel_aspect.md`,
strike or correct §4 defect 2, replace §5's table with the square-pixel option
space (640 × 512, 1280 × 1024, 960 × 768, and the 4:3 family as rejected), and
restate §6's question in the terms Francesco actually answered.

---

## 3. Is the decision sound?

Taking the question the task puts, hardest first.

### 3.1 Is 1 : 1 better supported than ≈ 1.040 *for this project's purpose*? — yes, and the ADR is honest that it is a convention

Three things are true at once, and the ADR gets all three right:

1. **No primary source states a PAL lores pixel aspect.** The AHRM does not use
   the word (`investigation_pixel_aspect.md:149-151`). So neither candidate is
   *established*; both are conventions. D6.4 says so (`0058:180-182`).
2. **1 : 1 has the better citation and 1.040 the better derivation.** Commodore
   published 44/44 for this exact mode, in a document whose stated purpose was
   to tell developers the number, and told 1.3-era developers to hard-code it;
   its NTSC sibling checks out against the physics to 1.3 %, which is the
   strongest available evidence that 44/44 is considered rather than convenient.
   1.040 is three sourced numbers and one stated assumption (that a correctly
   adjusted tube shows the standard's active area as 4:3).
3. **The gap, 4 %, is smaller than the instrument.** The 1084S had no width
   control and a rear height pot; on any given set the number was whatever it
   had been adjusted to. The ADR's line — *"A number that a screwdriver changed
   is not the number to build on"* (`0058:100`) — is the correct disposal of a
   difference that the reference hardware could not hold.

**For *this* project's purpose**, §1.5's "preservation of the original
interaction experience", 1 : 1 is the better answer, and for a reason the ADR
states well at `:88-92`: the era's software was *composed* on the declared
geometry. A PAL lores circle drawn round in pixels was round because Commodore
told its author it would be. Presenting it 4 % wide preserves a tube's
adjustment, not the work.

**What the ADR does not do is show its §7.3 working** — see **N-9**. This is
rank-1-against-rank-1 (two readings of Historical Fidelity), broken by rank 2
(Architectural Correctness: only 1 : 1 admits an exact integer mapping). That
chain is the strongest form of the argument available and the ADR never makes
it.

### 3.2 Is rejecting the border (D1) right, given that a tube showed one? — yes

The tube did show a border, and D1 presents none. The ADR's grounds
(`0058:75-79`) are each verified and each sufficient on its own: the only
primary figure is one schematic sentence; it is written of an NTSC figure; it is
inconsistent with the AHRM's own tables, which imply 24 lores pixels a side
horizontally rather than 8; and its right edge lands three pixels past the
beam's line wrap (`investigation_pixel_aspect.md:427-440`, `:464-475`), so
presenting it would require stitching the next Representation line's head onto
this line's tail on the strength of a hypothesis-grade emulator constant.
**Adopting a border would import three unsourced premises to fix one aesthetic
gap.** Registering it with a trigger (D6.2) is the right call, and *Future
implications* already states the clean consequence: if it ever fires, the
rectangle grows and the aspect does not.

Two observations, neither a finding. First, D1's last bullet is correct and I
verified it: outside the program's own window the model emits COLOR00
(`am_chipset.c:8546-8554`), so a program that opens a *smaller* window than the
standard one still gets its border presented, inside the fixed rectangle. Only
the border *outside* the standard window is lost. Second, the visible
consequence — Amiga content running edge-to-edge into the display's own
letterbox, with no surround — is a real departure from the original
presentation, and D6.2's trigger ("Francesco seeing content cut off or the
picture sitting off-centre") is the right place for it to be caught.

### 3.3 Does "the platform layer adds nothing and discards nothing" survive scrutiny? — no, not unqualified (N-4)

`0058:120-125` opens **"The platform layer adds nothing and discards nothing"**
in bold and then immediately qualifies it: *"every colour the machine produced
**in the window** appears."* The qualification is the true statement; the
headline is not, on two counts.

- **Outside the window.** D1 discards **268 of the 908 periods** on every line
  and **56 of the 312 lines** in every field. That is the decision, and it is
  right — but a document whose headline says "discards nothing" one paragraph
  after deciding to discard 26 % of the field is the kind of sentence a future
  reader will quote against a later release. The *Consequences* compound it:
  `:238-240` says the mapping "is one-to-two vertically, **and a crop
  horizontally**". **It is a crop both ways** — lines 0..43 and 300..311 are
  dropped as surely as periods 0..257 and 898..907.
- **The firmware's own final scale.** D6.6 (`:190-195`) correctly names it as
  §21.3's last stage and gives both outcomes, and that is what disposes of B-3.
  But under the *first* of those outcomes — a continuous aspect-preserving fit
  to 1350 × 1080 — the firmware performs a non-integer 2.109× upscale, and if
  its scaler filters, **every pixel on the screen is a blend of colours the
  machine never produced.** The exactness D3 buys then ends at the framebuffer.
  Under the integer reading it survives to the panel. The ADR calls both
  "acceptable", which is true of the *shape* and not of the *property the
  decision is sold on*.

This does not change the decision — the aspect is right under both readings, the
stage is outside the project's control, and it is honestly registered. It
changes what the ADR may claim.

**Remedy.** Restate `:120` as *"Within the presented rectangle the platform
layer adds nothing and discards nothing"*; correct `:238-240` to say the crop is
both axes; and add to D6.6 that under the continuous-fit reading the firmware's
scale is a resample the project does not control, with the trigger extended to
"a display on which the picture is visibly softened".

---

## 4. Completeness and buildability — could Gate 3 build this without inventing anything?

Mostly yes. The mechanism items are all covered by code that adapts
automatically, which is a genuine strength of choosing 640 × 512:

| item | status |
|---|---|
| **the flip** | **no change needed.** `am_fb_rpi4.c:456-462` computes `back_off = parity × height × pitch` from the granted values. ✓ |
| **the per-field clean** | **no change needed.** `:687-691` cleans `height × pitch`. ✓ |
| **the init clear** | **no change needed.** A1.2 zeroes the whole allocation. ✓ |
| **the colour LUT** | **untouched.** `:594` indexes `g_xrgb_lut[colour & 0x0FFF]`; ADR-0050's byte-identity is unaffected, and the LUT *load* count falls from 283,296 to 163,840 per field (one load per source period, two stores). ✓ |
| **the mailbox grant** | two constants in `am_fb_rpi4.h:38-39`; the 2× virtual height is already derived (`:241`). ✓ |
| **the host check** | buildable on the R0442 precedent — `CMakeLists.txt:1116-1126` already compiles `am_fb_rpi4.c` hosted as a single TU. ✓ |
| **the crop** | **NOT specified — N-8.** |

### 4.1 N-8 (CONDITION) — the crop's exact rule is unwritten

D3 says *"Each emitted period is one column"* and *"Each model line is written
to two rows"* (`0058:114-116`). Neither sentence contains the offset. Today's
sink writes source index `x` to column `x` and `vpos` to row `vpos`
(`am_fb_rpi4.c:568-599`); under D3 it must write source period `u` to column
`u − 258` for `258 ≤ u ≤ 897`, and line `v` to rows `2(v − 44)` and
`2(v − 44) + 1` for `44 ≤ v ≤ 299`. An implementer following `:114` literally
writes periods 0…639 — the same wrong rectangle N-1 describes. Three specific
gaps:

1. **The two offsets**, −258 and −44, and the drop rule for lines outside
   44..299 (today the only drop is `vpos >= height`, `:568-570`).
2. **Short lines.** A PAL line publishes 908 periods so 897 always exists
   (`am_chipset.h:2759-2763`: "904 / 908 / 912"), but the contract should say
   what happens if `units < 898`. Attempt 1 said the leftover would be A1.2's
   black; **that is only true for the first two fields.** After that, the back
   buffer holds the field-before-last's pixels, so undrawn columns would show a
   two-field-old image, not black. The rule must be written: clamp, or fill.
3. **`vpos ≥ 300`** and the NTSC profile, where the window's line numbers are
   the same but the field is 262 lines. D1 fixes the rectangle in PAL beam
   coordinates; the ADR should say what an NTSC-configured machine presents, or
   that it is out of scope (Roadmap §12 makes A500 PAL the only target, so "out
   of scope, stated" is a complete answer).

**Remedy.** Write the mapping as three lines of arithmetic in D3, or open
`specs/` with the mapping document the ADR points at (n-2).

### 4.2 Is D7's VERIFY list sufficient to stop a silent degradation to single-buffered? — yes

`0058:203-208` requires the granted geometry read back — 640 × 512 with virtual
640 × 1024 — and names the failure exactly: *"If the firmware refuses the
doubled height, `double_buffered` stays 0, the flip becomes a no-op and tearing
returns with no message."* That is precisely the code's behaviour
(`am_fb_rpi4.c:466-470`, `:439-441`), the instrument already prints it
(`main.c:1632-1636` prints `virt_height=` and `double_buffered=`), and the
allocation is *smaller* than rev 1's 6.29 MB so the risk is lower than attempt 1
weighed. **C-7 is properly disposed.** One addition: **n-4**, read back the
granted **pitch** too — D4's clean and allocation figures assume 2560, and a
firmware that aligned the pitch up would change both.

---

## 5. Cost, acceptance and boundaries

### 5.1 N-3 (CONDITION) — the store ratio is 1.16×, not 1.15×

`0058:131` says *"today's path (which draws all 313 lines × 908 periods)"* and
`:135` puts 284,204 in the "today" column. **A PAL field delivers 312 lines, not
313.**

- `include/aminds/am_timing.h:113` — `AM_TIMING_LINES_PER_FRAME_PAL 312u`.
- `src/machine/am_timing.c:74-81` — `frame_line_count()` returns
  `base + timing->lof`.
- `src/machine/am_timing.c:195` — *"a wrap that finds LACE clear FORCES the flop
  to 0"*, so with interlace off `lof` is always 0 and every PAL field is 312
  lines.
- `src/machine/am_bus.c:135-142` — exactly one `on_line` per completed line.

The 313 in the framebuffer is the *allocation's* row count, "one PAL field's
lines plus the wrap line" (`am_fb_rpi4.h:32-36`) — correct for the clean and the
allocation rows of D4's table, wrong for the stores row.

Corrected: **today 312 × 908 = 283,296; D3 327,680; ratio 1.1567 → 1.16×.**

Small in magnitude (0.01× on a ~7-point draw is 0.07 of a capacity point) and it
does not disturb any conclusion — but it is a number inside the text Francesco
would ratify, and §7.2 does not grade errors by size. **A second reason to fix
it:** at 1.15× the cost ratio is numerically identical to RTF-3's bar, and the
ADR sets them side by side (`:135` and `:145-146`). They are unrelated
quantities — one a ratio of stores, the other a capacity floor — and the
coincidence invites a reader to think the release is being measured against its
own cost. At 1.16× the coincidence dissolves; say so either way.

### 5.2 Is refusing a host projection justified? — yes, unreservedly

`0058:139-143` is the best-argued paragraph in the document, and all three
precedents check out (§1.1). The terms that dominate — DRAM store traffic shared
with the VideoCore's scan-out, and `dc cvac` maintenance — do not exist on the
host, and this project has three recorded instances of off-target reasoning
about this exact path being wrong on the board. D4 still offers an *arithmetic*
projection from the project's own target readings and labels it as one ("a
projection … not a measurement, and the reading decides"). That is the right
division. **No finding.**

### 5.3 Is the acceptance right? — the right instrument, with three things unsaid

Reading capacity ≥ 115 and busy+output ≥ 1.15× on the existing R-PO stage is
correct and follows ADR-0057's precedent exactly (`0057:220-222`). The ADR is
also right that the reading must be on its own image and not on R0454's: A1.3's
*"The clean's own share is attributed within one image, never across images"*
(`0052:396-399`) and D8.6's image-pinned comparison (`0056:549-552`) both say so.
Three gaps:

**N-5 (CONDITION) — no branch if the bar is missed.** Revision 1 had a fallback
and attempt 1 criticised its specification; revision 2 deleted it and put
nothing in its place. D4 says only "the reading decides", without saying what it
decides *between*. The precedent for how this is done is in the ADR it amends:
`0052:427-435`, *"If the binding bar fails: R0456 ships the clear only … the
per-field clean goes to A1.4(b) …"*. Pre-declare it: on today's numbers the
expected loss is one point against a recent capacity of 122–127, so the honest
pre-declaration is probably "it passes; if it does not, the geometry stands and
a cost lever opens as its own release" — but that is a sentence Francesco should
ratify, not a decision left to whoever reads the capture.

**N-6 (CONDITION) — the reading cannot resolve this change's cost, and should
say so.** The expected effect is **about one capacity point**. R0460 measured,
and did **not** remove, an image-level variance of **6.3 %** — roughly **seven
to eight points** at these capacities — and the live register carries it as an
open row whose trigger is *"a binding capacity or RTF reading within 2 % of its
bar"* (`PLATFORM_OUTPUT_MILESTONE_STATE.md`, the R0460 row). The change is
therefore **an order of magnitude inside the noise of the instrument that
measures it.** That does not make the reading worthless — it is a bar check, and
the bar is what matters — but D4 currently reads as though the reading will tell
us what D3 cost. It will not, and a future release that quotes it as if it did
would be repeating the mistake R0460 exists to prevent.

**N-7 (CONDITION) — two ADR-0052 interactions are undispositioned.**
(a) A1.3 attributes the clean's own share only on an image whose *"`none` is
within ±1 of 137 and its busy+output within ±1 of 129"* (`0052:400-402`). D3
moves busy+output **by design**, so on R0461's image the clean's share becomes
"not attributable" by A1.3's own rule, and the binding bar alone decides. That
is fine, and it should be stated rather than discovered.
(b) The register row **A1.4(b)** carries the trigger *"a later R-PO reading
whose clean's attributed share exceeds 0.02× (R0456 boot 2 read exactly
0.02×)"*. D3 multiplies the clean by 1.15×. The trigger is odds-on to be in
play, and by (a) it may not even be readable. Pre-dispose both.

**Does anything here threaten ADR-0056 D8.6's validity rules? — no.** I checked
each clause of D8.6 item 6 (`0056:544-552`): `none` flat within ±1 is measured
on the null sink, which D3 does not touch; `throttled` = 0x0 is thermal; the
workload-identity clause (*"every `[run]` line reads `steps=26885971
cck=134784170`"*) is a property of the guest and the model, and this release
changes neither (`src/machine` untouched, and the display sink cannot affect
step or CCK counts). The informational comparison with R0449 boot 2 is already
gated on `none ≥ 136` and is image-pinned in any case. **D8.6 survives intact,
provided N-1 is fixed** — if the R-PO stage does not implement D3, the reading
is valid by D8.6's rules and meaningless by D4's intent, which is the worst of
both.

**N-12 (CONDITION) — "an already-scheduled sitting" names no sitting.** `:149-151`
says the reading *"rides an already-scheduled one, on its own image"*, and
`:259-260` says *"Nothing else needs your time now."* The only scheduled sitting
is R0454's two target boots (`PLATFORM_OUTPUT_MILESTONE_STATE.md`, the R0454
ledger row), and D4 explicitly excludes R0454's **image**. The reconciliation is
available and correct — an *additional boot* inside R0454's session, on R0461's
own image — but it has to be written, because it is the distinction between
"costs nothing" and "costs a boot", and under Francesco's scarcest-resource rule
the matrix must be designed so that one session answers everything. Say it, and
soften `:259-260` accordingly: one extra boot, its capture list (capacity,
busy+output, the granted geometry and virtual height, `double_buffered`, the
pitch, and the photograph), designed to be conclusive in one.

**The photograph clause is right and should be kept as written** (`:152-154`):
*"a fidelity release that reads a number and never looks at the screen has
checked the wrong thing."* It matches Francesco's standing rule that a capture
is scrutinised before anything is called discharged.

### 5.4 Boundaries

| boundary | touched? | how |
|---|---|---|
| **§14.2 Layer Responsibility** | **yes** | the geometry decision lands wholly in the Platform Output Layer, where it belongs; `src/machine` is untouched (verified: no model change is required by D1–D7). Correct. The one blemish is pre-existing and not this release's: the R-PO stage re-implements the sink, which is why N-1 was missable. |
| **§14.3 No Leakage** | **yes** | nothing platform-side leaks into the model. Machine semantics (the window's coordinates) leak *outward* into the HAL as constants — the safe direction, and **D6.7 disposes of it**: one spelling in a shared header with the AHRM citation, plus a repository check, plus D7's host check against the model's own gate. One clarification is worth adding: the constants must be **authored on the machine side and consumed by the HAL**, never the reverse, or the model would take its window from a platform constant, which is the inversion §14.3 forbids. And the guard that actually binds is D7's host check, not the grep. |
| **§14.4 HAL Boundaries** | **yes** | confined to `src/hal/rpi4/`, behind an unchanged `am_display_sink_t`. Portability is preserved and *Future implications* states it correctly: another board inherits the convention (1 : 1, the window) and chooses its own buffer size. Correct. |
| **§15.6 State Ownership** | **no** | `sizeof(am_machine_t)` unchanged. The live window stays Denise's, derived from `DIWSTRT`/`DIWSTOP` every colour clock; what the platform holds is a **constant copy of the standard value**, and D1's second bullet (`:68-71`) is explicit that it is not the program's current window. No ownership conflict. |
| **§16.2 Component Isolation** | **no** | no engine sees the sink; `am_chipset_display_line`'s single licensed caller (`am_bus.c:135-138`, enforced by `tests/check_bus_discipline.sh` check 5) is untouched. |
| **§16.3 No Hidden Coupling** | **yes** | the two-layer spelling → D6.7 ✓; the clean's coupling to the geometry → D4's table ✓; **the R-PO replica sinks' coupling to the shipped sink → N-1, undeclared.** |
| **§21.3 Display Pipeline** | **yes** | the pipeline order is respected and the mapping sits in the Platform Output Layer. The firmware's own scale is named as the last stage (D6.6) — an improvement on revision 1 — but D3's exactness claim is not reconciled with it (**N-4**). |
| **§7.3 Priority Order** | **yes, and never invoked** | **N-9.** |
| **§6.5 Smallest Correct Change** | satisfied | no incidental refactoring; D5's refusal to add filtering and the release document's exclusion of a configuration menu are both §6.5- and §7.2-consistent. |
| **§28.3 its own release** | satisfied | the change modifies existing architectural boundaries and requires new acceptance tests; the Roadmap reserved this decision for "the first display release" of Platform Output and this is it. |

**N-9 (CONDITION) — §7.3 is never named.** The string does not occur in the ADR.
Two §7.3 questions decide this release: *fidelity against fidelity* (1 : 1 vs
1.040 — rank 1 does not discriminate within the reference monitor's own
adjustment range, so rank 2, Architectural Correctness, decides, and only 1 : 1
admits an exact integer mapping), and *fidelity against performance* (the
presented window at the declared aspect, bought at 1.16× the writes — rank 1
over rank 5, with the cost guarded rather than allowed to decide). Both come out
the way the ADR decided. Write the chain down; it is the strongest form of the
argument the ADR already makes, and §7.5 asks for reasoning that stands
independently of its author.

**N-11 (CONDITION) — one alternative is missing, and it is the one that bears on
the boundary.** §7.5 wants alternatives *actually considered*. Alternatives (A)…
(H) are a good list, and (D)'s rejection is exactly right. Missing: **publish the
window's open range on the Display Representation** (a field on
`am_display_line_t`, or an accessor), which would remove D6.7's two-layer
spelling entirely rather than guarding it. It should be rejected — it changes
`src/machine` and the sink contract, which the release excludes, and §6.5 says
so — but it is the architecturally cleanest answer to the one boundary this
release strains, and recording why it was not taken is what makes D6.7's guard a
considered choice instead of the only idea. (Also absent, and worth one line
each: **960 × 768**, the investigation's own ×3 recommendation, rejected because
1.5 columns per period resamples hires content; and **1024 × 1024 / other
non-1.25 shapes**, excluded by D2.)

**N-10 (CONDITION) — the ADR never cites the investigation.** `docs/investigation_pixel_aspect.md`
is a committed release artifact, it carries the ADR's ≈ 1.040 derivation, its
BT.470-6 and BT.601-7 statements, its 1084S facts and its 59 : 54 correction,
and the ADR names it nowhere — the status block alludes to "a deep
investigation" (`:3-6`) without a path. The AmigaMail excerpt is properly
pointed at (`:38-39`); the rest is not. Under §7.2 and §7.4, a reader must be
able to reach the evidence from the decision. One line in D2 and one in D6.5
fix it. Likewise `:147`'s "7–8 points of capacity", which is real (ADR-0048's
`none` 125 against the direct draw's 117/118) and uncited.

### 5.5 Does anything need Francesco beyond ratification?

- **The preservation choice itself** is correctly his and correctly put
  (`:255-258`). The Context (`:51-59`) tells him honestly that his earlier
  answer — "the proportions" — turns out to *be* square pixels for PAL lores,
  and that is the single most important sentence in the document for him to
  read. Keep it.
- **The presentation conventions** (D6.1) are correctly classified as Platform
  Output conventions in his sense, and each residual has an owner and a
  concrete trigger, as the live register requires. ✓
- **One extra boot** (N-12) is a scheduling decision and belongs in "Decisions
  for Francesco", not under "Nothing else needs your time now".
- **Nothing else.** No Manifest change, no Roadmap change, no scope change, no
  bare-metal step that is not already his.

---

## 6. What is genuinely new, and does it need an ADR?

**Genuinely new:** the platform layer acquires a **presentation geometry of its
own**. Until now the mapping from the Display Representation to the framebuffer
was the identity (ADR-0044 D5: `units` → columns, `vpos` → row), and every
display release since changed the *mechanism* while preserving it — ADR-0048 the
transport, ADR-0049 the depth, ADR-0050 the conversion, ADR-0052 the timing and
the buffer count. **R0461 is the first release in which what appears is not
one-to-one with what the machine emits:** a fixed crop in beam coordinates, an
exact vertical doubling, and — new in kind, not just in degree — **a declared
pixel-aspect convention**, which is a preservation decision the platform layer
has never before had to hold. That is a new architectural surface and it
justifies both the escalation and the ADR.

**No new CPU state and no new machine state.** `sizeof(am_machine_t)` unchanged;
nothing in `src/machine` changes.

**Does it need a new ADR (§7.5)? Yes**, and ADR-0058 is the right and only
vehicle — one new surface, one document. **No second ADR is needed**: the border
(D6.2), the interlace hand-off (D6.3), the aspect alternative (D6.4) and the
unsourced blanking position (D6.5) are correctly residuals with owners and
triggers rather than decisions, and D5 correctly makes "no scanline simulation"
a decision rather than a deferral. §7.5's five required elements are all present
in revision 2 — problem, alternatives, chosen solution, consequences, future
implications — which was not true of revision 1.

---

## 7. Verdict

**FAIL**, recommended to Francesco.

**Before Gate 2 is re-attempted, these must change:**

1. **N-1** — perform the repository sweep and complete the Amends list:
   `main.c`'s `efficient_on_line` and `lut_on_line` (the paths the acceptance
   measures), `main.c:1030-1033` (the bands stage's datum and its changed
   on-screen expectation), `main.c:219`, and ADR-0044 **D4**. State in D4 that a
   reading taken on a stage that does not implement D1/D3 is void.
2. **N-2** — revise `research_gate0.md` to revision 3: record the
   investigation's finding, discharge the re-sourcing pre-condition, strike
   defect 2's "6.7 % too narrow", and restate the option space and the question
   in the terms the release actually decided.

**And these conditions in the same revision** — none of them re-litigates the
decision; they are what makes it correct on the page and buildable off it:
**N-3** (312 lines, 1.16×, and the collision with RTF-3's identical number),
**N-4** (scope the "adds nothing, discards nothing" claim; the crop is both
axes; the firmware's scale resamples under one reading), **N-5** (pre-declare
the branch if the bar is missed), **N-6** (the reading is a bar check, not an
attribution — the effect is inside R0460's variance), **N-7** (A1.3's
attribution clause and A1.4(b)'s trigger), **N-8** (the crop's exact rule, short
lines, and lines outside the window), **N-9** (write the §7.3 chain), **N-10**
(cite the investigation, and the 7–8 points), **N-11** (record the
publish-the-window alternative and 960 × 768), **N-12** (name the boot and
adjust "nothing else needs your time now"); plus the minors **n-1 … n-9**.

**What I would say to Francesco in one paragraph.** The hard part is now right.
The investigation found Commodore's own published number, the AHRM's own
sentence kills the number revision 1 was built on, and the geometry that follows
— 640 × 512 — is the only one in its family where the platform layer neither
invents a pixel nor throws one away inside the window; it is better than what
the investigation itself recommended. What still fails is around the decision,
not in it: the release changes the code that draws the screen but not the code
its own cost measurement runs, so as written the measurement would pass on a
path that never shipped; and the Gate 0 record you would read beside the ADR
still says the original's pixels were not square and that the number still needs
sourcing. Both are an afternoon of documents — no new evidence, no source to
fetch, nothing on hardware. Fix those two, correct one arithmetic slip (a PAL
field is 312 lines, so the cost is 1.16× and not 1.15×), and this is ready to
ratify.

**Authority.** This is a recommendation. Gate 2 is not passed until Francesco
says so (Manifest, *Human and AI Collaboration*; Roadmap §3).
