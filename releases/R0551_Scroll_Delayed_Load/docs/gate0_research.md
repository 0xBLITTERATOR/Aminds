# R0551 - Gate 0 research record: BPLCON1's scroll as a delayed load (R-CAPRI-LINE, ADR-0037 D3)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 0 (rule 11); no deviation. Settings were read, not assumed: `.claude/settings.json` carries no model pin.

**Tree:** `main` at `da528858`. Research only: nothing in `src/`, `tests/`, `tools/`, `docs/adr/`, `reference/`, the Manifest or the Roadmap was edited, no commit, the board never touched. The ROM and the ADFs were read in place. No ROM or ADF bytes and no ADF-derived pixels are in this record (hashes, names, columns, counts only). The prototype and all its output live in `/home/francesco/aminds-build/r0551-gate0/` (not committed, regenerable).

**His words.**
- Decision, 2026-11-01, verbatim: **"ordine: a con aggiunta della rimozione della linea su caprocorn on"** (the dash's removal is added to order (a)).
- Instruction for this Gate 0, 2026-11-01, as relayed by the coordinating session, verbatim: **"R0551 deve: provare la modifica su una copia di prova, per vedere se la lineetta sparisce davvero e se cambia qualcos'altro nei tre titoli."** Section 4 is that trial.

Evidence grades used below: **PRIMARY** (Authorized Technical Ground Truth, Manifest section 4.3.1), **MEASURED** (this session, on the scratch clone), **HYPOTHESIS-GRADE** (an emulator model or a third-party photograph, admitted by Francesco only as a cross-check), **UNSOURCED**.

## 1. Summary

- **No PRIMARY source decides the mechanism.** The AHRM says nothing about a BPLCON1 change in mid-line (section 2).
- **One piece of original-hardware evidence was found, HYPOTHESIS-GRADE and not in the Ground Truth:** the *vAmigaTS* suite (Dirk Hoffmann, AGPL-3.0) has five tests that change BPLCON1 in the middle of a raster line, and each ships a **photograph of a real A500 (ECS)** screen (section 3.2). In the photograph of `timing1`, a mid-line **increase** of the scroll leaves a **solid black gap** as wide as the increase, not a repeat of pixels already shown. Our current machine, run on the same test, shows **no gap** (repeats instead). The prototype (a delayed load) shows the gap.
- **The same photograph also shows black blocks at the DECREASE point, which the prototype does not reproduce.** So the prototype is a candidate, not the model: the decrease behaviour is open (section 3.3).
- **Measured impact of the prototype (section 4):** the dash is gone in all 804 affected fields of *Capricorn One* (fields 3,673-4,689; the column-776 detector finds 726 before, 0 after). The only pixels that differ are those 16,416 pixels of the dash's line, one line per field, columns 776-799, all black after. **State of the Art and Workbench 1.3 do not change at all (0 of 12,800 and 0 of 6,000 fields); audio and timing hashes of every field of the three titles are identical.** Reference and machine stay equal (epsilon = 0).
- **The change is a Reference correction** (ADR-0023 A1) and an amendment of ADR-0037 D3 and of its convention C-DN1's BPLCON1 clause. It rests on his decision (section 6.3) with, now, one original-hardware photograph as support and two emulator models; it does not rest on a primary source, as R-BL-IDLE's rule 1 did not before the A500 video.

## 2. Question 1 - the primary sources, looked for again (Family A sweep)

**Corpus:** AHRM, ADCD 2.1 HTML, `/home/francesco/ahrm_adcd21/` (text layer `txt/`). Node lists were built with `LC_ALL=C grep -a -l -i -E` over the text layer, then context was printed per node.

| pattern | nodes returned |
|---|---|
| `BPLCON1` | 0011 0022 0060 008B 008C 0092 00A9 01AC 024B 02CC 02CD 02D1 02D2 |
| `scroll` (any case) | 0001 0022 0060 0061 0063 006F 007B 0086 0087 0088 0089 008A 008B 008C 00A9 00C2 012B 01AD 01AE 01DE 0225 0260 0265 0276 027B 027F 0281 02CC 02CD 02D1 02D2 024B |
| `delay` | the above plus 000B 000C 0092 0103 0104 0133 018F 023B 023D 023E 0291 0294 02A2 02A5 02AC 02AD 02B7 02B8 02B9 02BA 02BD |

**Dispositions.**
- **USED, quoted:**
  - **node0088**, "Horizontal Scrolling": "Delay means that an extra word of data is fetched but not immediately displayed. The extra word is placed just to the left of the window's leftmost edge and before normal data fetch. As the display shifts to the right, the bits in this extra word appear on-screen at the left-hand side of the window as bits on the right-hand side disappear off-screen. For each pixel of delay, the on-screen data shifts one pixel to the right each display field. ... You can have up to 15 pixels of delay. In high resolution mode, scrolling is in increments of 2 pixels."
  - **node008B**, "Specifying Amount of Delay": "The amount of delay in horizontal scrolling is controlled by bits 7-0 in BPLCON1. You set the delay separately for each playfield; bits 3-0 for playfield 1 (bitplanes 1, 3, and 5) and bits 7-4 for playfield 2 (bitplanes 2, 4, and 6)."
  - **node0086**: "Horizontal scrolling works differently from vertical scrolling -- you must arrange to fetch one more word of data for each display line and delay the display of this data. For either type of scrolling, resetting of pointers or data-fetch registers can be handled by the Copper during the vertical blanking interval."
  - **node008C**: "Set bits 7-0 in BPLCON1 for 0 to 15 bits of delay." **node0092**: "BPLCON1 - Bitplane Control Bits 3-0 - PF1H(3-0) Playfield 1 delay Bits 7-4 - PF2H(3-0) Playfield 2 delay."
- **consulted, irrelevant (no statement on mid-line change or mechanism):** 0089 (DDFSTRT for scrolling), 008A (modulo), 0087 (vertical), 0022/0060/0011 (register lists), 00A9 (ECS genlock), 02CC/02CD/02D1/02D2 (code examples with BPLCON1 = 0), 012B and 00C2 ("one extra data word per line must be fetched"; sprites disabled), 024B/027B/027F/0260/0276 (index pages), 0001/0061/0063/006F/007B (chapter introductions), 01AD/01AE (glossary/figure lists), 000B/000C/018F (software delay loops), 0103/0104/0133 and the 023x/029x/02Ax/02Bx nodes (bus timing, pin lists, other hardware's "delay").
- **not read:** 01DE, 0225, 0265, 0281 (returned for `scroll` but print no context; they are index or pointer pages by their neighbours; to be opened at Gate 1 for completeness, a gap recorded here as Family A requires).
- **Result: the corpus is silent on the mechanism and on a BPLCON1 change in mid-line.** "Delay ... fetched but not immediately displayed" is worded as a delay of the display of a word already fetched; it is compatible with both a tap and a delayed load (it names no register).
- **ROM Kernel Reference Manuals:** not in `/home/francesco/aminds-sources/` (which holds only `ddi0487`) nor in the repository. **UNSOURCED: not searched, not available.**
- **A Denise datasheet** ("DENISE MICROPROCESSOR", `amigawiki.org` `denise_specs.pdf`, 14 pages) was found and downloaded to scratch. Its text layer is empty (scanned glyphs), no OCR or PDF renderer is installed here, so **it was NOT read**. It is a lead for the next session (provenance unknown; if it is Commodore's own Denise specification it could be primary-grade; Francesco would have to admit it).

## 3. Questions 1 and 2 - original-hardware evidence and the models

### 3.1 Capricorn One on real hardware
- Web search (2026-11-01): pouet.net (prod 10242), ExoticA (release 10886), Amiga 500 Archive. They give the demo's identity (Cydonia, July 1995) and an ADF. **No video of the demo on a real A500 was found**; none is named on those pages. One search only: not exhaustive. **UNSOURCED for the ribbon scene.**

### 3.2 A mid-line BPLCON1 test with an A500 photograph (HYPOTHESIS-GRADE)
- **Where:** `vAmigaTS` (`https://github.com/dirkwhoffmann/vAmigaTS`), cloned in scratch at `bdbc379862f5a1de6f5e9c8c298597c0079a4942`, directory `Denise/Registers/BPLCON1/`. Its README: "`timing1 - timing5` Modifies BPLCON1 at a various positions in the middle of a rasterline." Licence AGPL-3.0 (R0421's record `releases/R0421_vAmigaTS_Evaluation/docs/licence_verification.md`).
- **Files:** each of `timing1`..`timing5` has the source (`.s`), the bootable `.adf`, and two photographs: `timingN_A500_ECS.JPG` (`timing1`'s is named `timing1_A500_ECSJPG.JPG`) and `timingN_A1200.JPG`. The A500 file is a photograph of a monitor.
- **What the test does** (`timing1/timing1.s`, copper list from line 54): one bitplane, `$AA` data (alternating pixels), COLOR01 against a COLOR00 of `$000`; per raster line the Copper waits for `$x961` and writes BPLCON1 = `$11`, waits `$x9A1` and writes `$00`, and so on, with `$22`, `$33`, ... `$77` (and in later blocks larger values). So a **mid-line increase 0 -> N at colour clock `$61`/2 and a decrease N -> 0 at `$A1`/2**, with N growing every 6 lines.
- **What the A500 photograph of `timing1` shows** (read by eye by this session; hypothesis-grade): the striped picture has **solid black blocks** that grow with N at **two places** per block: a left block (where the increase happens) and a right block (where the decrease happens, narrower in the photograph). Black is COLOR00: a run of zero pixels, not a repeat of the alternating stripes.
- **What our machine shows on the same ADF** (`refexport_new`, field 1,250, the committed `main` code, ROM Kickstart 1.3): **no black gap at either place** (stripes repeat or shift), identical in the Reference code. The prototype (section 5) shows a black wedge at the left (increase) place, growing with N, **and none at the right (decrease) place.**
- **Reading:**
  - a tap on a history register **re-shows pixels** on an increase (our D3, the dash's cause); the photograph shows **zeros** there. That contradicts D3's tap on the increase, for the photographed case.
  - for the **decrease** the photograph shows black, which neither our tap model nor the prototype (a delayed load with the delay latched at the load) shows. WinUAE's own code could (section 3.3), but this was not tested.
- **Limits:** one photograph of five viewed; the A500 there is ECS (OCS Denise is the same chip family for this function, **UNSOURCED**); I read the photograph by eye and did not measure it; `timing2`-`timing5` and the A1200 photographs were not viewed; the photograph is a third party's, admitted by nobody here as a source (Manifest section 4.3.1 lists only the three manuals). It is the strongest evidence found and it is still hypothesis-grade.

### 3.3 The two emulator models (HYPOTHESIS-GRADE, pinned, read 2026-11-01, nothing copied)
- **WinUAE 5.0.0 `975a167c7636d563db1c8b3292f690b6f30e71d2`, `custom.cpp`:**
  - 2296-2319: `toscr_delay_shifter[0|1]` hold the odd and even delay in shifter units, recomputed from BPLCON1 on a write.
  - 2966-2973: `toscr_3_ecs` shifts `outword`/`todisplay2` left by `nbits`, the vacated bits are zero (a shifter that runs out emits zeros).
  - 3087-3110: `do_delays_3_ecs`: `diff = ((delay - delaypos) & shifter_mask) >> toscr_res_pixels_shift`; the shifter runs `diff` bits, **then, if fetched data is pending (`todisplay_fetched`), copies `todisplay` into `todisplay2`** (the load), then runs the remaining bits. **The load point is the position where the free-running delay position equals the live scroll value, tested on every step: a change of BPLCON1 changes when the PENDING word loads; a word already in the shifter is never re-shown; and because of `& shifter_mask` a decrease that has already passed the load position waits for the next wrap, which leaves a gap of zeros.** This last reading is mine, from the arithmetic, and was not run.
- **vAmiga `7ae9531039c54669eb821e748220652a3854d34b`:**
  - `Core/Components/Agnus/AgnusRegs.cpp:372-395`: a BPLCON1 write recomputes `scrollOdd = (bplcon1 & 0b00001110) >> 1` and `scrollEven = (bplcon1 & 0b11100000) >> 5`, rebuilds the bitplane event table and reschedules the draw event.
  - `Core/Components/Denise/Denise.cpp:606-628`: `drawLoresOdd`/`drawLoresEven`: **if armed, load the shift registers, draw, disarm.** The armed flag is set by the BPL1DAT write.
  - Same family: a delayed load, armed per word; a late change re-shows nothing.
- **Both agree** a scroll increase after the last load shows nothing new; **our tap is the outlier.** Neither is PRIMARY.

### 3.4 Other secondary material (HYPOTHESIS-GRADE, lowest weight)
- Public GitHub pull requests of third-party forks (`FringeCoder/AmigaCD_MiSTer` #41, #43, a Minimig-derived FPGA core). As summarised by the fetch tool, not re-read verbatim (to be re-read at Gate 1): an OCS/ECS BPLCON1 write is applied "directly" to the live scroll state, "before ... the core waited for the next load boundary"; and a **delay-line model "repeats 8 pixels already in flight" when the scroll is raised between copies**, recorded there as a MEASURED mismatch against the expected stream (that is our dash, found by someone else on the same model). The pages carry no hardware photographs for this point. Weight: a pointer for Gate 1, not evidence.

### 3.5 What the sources, taken together, say about the model (Question 2)
- **Increase, mid-line:** the data already shifted out stays gone; the gap is zeros (the photograph; both emulators). **Hypothesis-grade.**
- **Decrease, mid-line:** the photograph shows black at the decrease point; WinUAE's arithmetic can produce a gap through the `& shifter_mask` wrap; vAmiga's armed-per-word model would not obviously. **Open.**
- **Odd and even playfields:** both emulators keep separate odd and even delays (`toscr_delay_shifter[2]`; `scrollOdd`/`scrollEven`); the AHRM says the same for the two playfields (node008B).
- **Lores and hires:** the unit is one lores pixel in both (node0088: "In high resolution mode, scrolling is in increments of 2 pixels"; our C-DN9). The prototype keeps it. Hires with a delay above 7 lores pixels has up to two words in flight; the prototype handles it by a queue of changes (section 5), a real model would need Gate 1's decision.
- **The "extra word fetched but not displayed" (node0088):** unchanged by the model; it is the DDFSTRT arithmetic. A constant scroll is unaffected: a delayed load with a constant delay equals the tap (the findings' claim, **confirmed by measurement**: the prototype changes 0 fields of State of the Art and Workbench 1.3, section 4).
- **DDFSTRT/DDFSTOP per line:** not modelled differently; the load follows the BPL1DAT trigger, which the fetch engine produces as today.
- **Pixels already in the shifter at a mid-line write:** in the prototype they keep the OLD delay until the next BPL1DAT load (the write takes effect at the next load); in WinUAE a write changes when a PENDING word loads. **The difference is the window between a load and the delayed copy**, a write landing inside it. Not exercised by the three titles; exercised by vAmigaTS `timing1-5` (section 3.2).
- **Smallest change:** the change is confined to a BPLCON1 change in mid-fetch. A constant-per-line scroll, and a scroll written before the line's first load (the usual per-line Copper effect), are unaffected. What does change is **when** a write takes effect (ADR-0037 C-DN1 and its test, section 6).

## 4. Question 3 - the prototype and its measured impact (MANDATORY, done)

**Method.**
- Scratch clones of `main` `da528858` in `/home/francesco/aminds-build/r0551-gate0/`: `src-base` (untouched) and `src` (prototype), built Release (`build-base`, `build-proto`: `refexport`, the Reference's exporter over `aminds_reference`, and `refexport_new`, the machine's, over `aminds_machine`).
- **The prototype** (`sp_proto.inc`, included in `src/machine/am_denise.c` and `reference/src/machine/am_chipset.c`; not in any work tree): a "delayed load" **modelled on the history tap**:
  - the tap delay of each plane parity (odd: bits 3-0; even: bits 7-4) is no longer read from BPLCON1 at every period; it is **sampled at each BPL1DAT load** (`den_load_words`, the serializer trigger);
  - if the sampled value b differs from the previous one a, **the tap changes b at `6 + 2*min(a,b)` hires periods after the load** (the moment the new word's first pixel reaches the tap if b < a, the moment the old word's last pixel has been read if b > a);
  - **when b > a the next `2*(b-a)` periods read as zero** (the gap, instead of re-reading old pixels);
  - a queue of up to eight pending changes per parity; the quiescence flag (`den_pf_quiet`) is held off while any is pending. Static state, the structs untouched (a prototype shortcut).
  - Constant scroll reads exactly as today.
  - **Limits of this prototype:** the write takes effect at the next load, not continuously; decreases are only the tap switch (pixels dropped, no gap); no WinUAE wrap. It is **not** the model, only a candidate that is exact for a constant scroll and removes the re-show on an increase.
- **Runs:** every field the three golden manifests cover, both exporters, both builds, no input script: *State of the Art* 12,800, *Capricorn One* 12,000, *Workbench 1.3* 6,000. Output manifests in `out/`.
- **Sanity:** the **base** build equals the committed `golden/` `F` lines on every field of the three titles (12,800 / 12,000 / 6,000), Reference equals machine, and the END totals `a24f1cbf52f4a301`, `15b04598f6018151`, `e1ce9bfd845c532c` are R0549's.

**Results (frame hash of each field, base against prototype, machine and Reference alike).**

| title | fields | fields whose frame differs | audio hash differs | samples/lines differ | Reference == machine with the prototype |
|---|---|---|---|---|---|
| State of the Art | 12,800 | **0** | 0 | 0 | 12,800 of 12,800 |
| Capricorn One | 12,000 | **804**, all inside 3,673-4,689 | **0** | **0** | 12,000 of 12,000 |
| Workbench 1.3 | 6,000 | **0** | 0 | 0 | 6,000 of 6,000 |

**The dash, Capricorn One fields 3,673-4,689** (frames written for fields 0-4,689 for both builds, 912 columns; the findings' own detector `find_dashes.py` of `research-capri-line/`):
- **Before:** 837 fields with some hit, **726 of them with a run starting at column 776** (the dash; 726 is also the count the register recorded for R0547's rule-1 scratch run).
- **After:** 253 fields with some hit, **0 with a run starting at column 776.** The detector's other hits (runs at columns 520-760, ribbon-edge shapes) were 697 before and 737 after. Reading, not separately verified: in a dash line the detector looks at the last two runs of the row, so with the dash removed the ribbon's own tip becomes the last run and can match its rule. The pixel comparison below shows that no pixel outside the dash's line changed, so these hits are not a new artefact.
- **The exact change, field by field** (`pdiff.py`, byte comparison of the two frame sets): **804 fields differ; in every one exactly one line differs, from column 776; 16,416 pixels in total; the run is 2-24 pixels long (ends at column 777-799); every changed pixel is black (0,0,0) after.** First field 3,673, last 4,689, in 16 stretches: 3,673-3,699, 3,716-3,773, 3,790-3,847, 3,864-3,921, 3,929-3,955, 3,972-4,029, 4,046-4,103, 4,120-4,177, 4,185-4,211, 4,228-4,285, 4,302-4,359, 4,376-4,433, 4,441-4,467, 4,484-4,541, 4,558-4,615, 4,632-4,689 (one line rising per field, as the findings' geometry says). **The dash is gone: the 804 changed lines are exactly the dash lines, and nothing else in the frame moved.** The other 78 differing fields (804 - 726) are dashes the detector's rule skips because they touch the ribbon.
- **Cause** (read from the findings' Denise dump of field 3,720 line 251, not re-dumped here; consistent with the prototype's result): the Copper's BPLCON1 write for the next line at colour clock 194 (`$0000` -> `$00FF`) lands after the line's last load; under the tap it re-reads 15 pixels back; under the delayed load nothing new is loaded, so the zero tail shows.
- **One distinct class of difference only** (the 804 lines above): no other class exists in the three titles.

**Tests the prototype breaks (existing suites run on the scratch build):**
- `test_denise_playfield`: 149 pass, **1 FAIL**: group 6's mid-line BPLCON1 test (`tests/machine/test_denise_playfield.c:1554`), "a Copper MOVE to BPLCON1 at colour clock w changes the picture from w's FIRST hires period, 4w ... the chequer's phase is stable up to 4w - 1, inverts at 4w". That is **C-DN1's BPLCON1 clause**: the prototype takes a write at the next load, not at its own period.
- `test_denise_hoists`: **8 FAIL**: its preserved reference `den_shift_reference` is the old tap; expected, to be re-derived.
- `test_denise_quiescence`, `test_denise_trace`, `test_bitplane_dma`: unchanged (137, 4, 153 pass).
- Not run here: the full `verify`, the structural checks (`check_denise_structure.sh`, `check_denise_process_structure.sh`: new state in `am_denise_t` needs reset lines and writer counts), the cores and B12/CS7 pins.

## 5. Question 4 - what moves (to be confirmed at Gate 3)

By R0549's pattern (`correction_plan.md`):
- **Code:** two files carry Denise's shifter, and they differ in form: the machine's `src/machine/am_denise.c` (`den_shift_cck`, `den_load_words`, the quiescence test, `am_denise_reset`; Denise's own struct `am_denise_t` in `include/aminds/am_denise.h`) and the Reference's `reference/src/machine/am_chipset.c` (the same logic inside the chipset, `reference/include/aminds/am_chipset.h`, whose field order is pinned by prefix-`memcmp` tests: new state must be declared AFTER `den_hist` and its other pinned neighbours or in a new place agreed at Gate 1). The correction patch touches **`reference/`'s two paths**: `src/machine/am_chipset.c` and `include/aminds/am_chipset.h`.
- **`reference/corrections/R0551_scroll_delayed_load.patch`** (one new patch, against base `8aa205e5`, strictly applied after R0530, R0531, R0549; R0549's patch touches `blt_tick`, far from Denise, expected to apply but to be checked), `reference/MANIFEST.sha256`, `reference/README.md`'s row; tag **`frozen-reference-r0551`** at the freeze.
- **Suites re-derived where they live** (each annotated "R0551 / ADR-0037 A1"): `tests/machine/test_denise_playfield.c` group 6 (the mid-line BPLCON1 test), `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (the preserved `den_shift_reference` and the self-test copy in both trees), possibly `tests/machine/test_denise_quiescence.c` (the pf-quiet predicate gains a term), `tests/machine/frozen/denise_state_pfscroll.golden` (checked: the playfield test that reads it passed on the prototype, so it may not move, to confirm), the Denise structural scripts. New cases in R0551's own `tests/host/`: increase gap, decrease, odd/even, hires, constant scroll equals the old tap (mutants).
- **Convention rows:** C-DN1's BPLCON1 clause amended; C-DN9 kept; a **new row C-DN11** (next free: C-DN1-C-DN10 exist) for the delayed-load semantics, trigger a hardware capture of a mid-line BPLCON1 increase and decrease, to be closed by the vAmigaTS photographs if he admits them.
- **`golden/`:** regenerate-and-compare. Measured now: *State of the Art* and *Workbench 1.3* `F`, `S` and `END` lines unchanged; *Capricorn One*'s `F` lines change in the 804 fields above, so its `END` total (`15b04598f6018151`) and its stage pictures need a look (a stage picture within fields 3,673-4,689, if any). Audio hashes: none change.
- **Pins:** B12 (`tests/check_smp_barrier.sh`, the untouched set), CS7 (`cores_structure_check`, `cores_off_preprocessed_identity`), RB4/RB5 (`reference_recipe_check`), R0531's guard, R0549's, the baselines of `r0543_default_flip_mutants` and `cores_mutants`; `tests/check_smp_barrier.sh:1007` lists `src/machine/am_denise.c` among R0541's exceptions: its pin would be re-cut. A blast-radius sweep (Family A corollary b) of the old END totals and `frozen-reference-r0549` as in R0549's `gate4_host.md`.
- **The board:** the shipped image and every board baseline move (the H images' board Oracle compares with the corrected Reference); the delivery directory and `SHA256SUMS`. **Timing:** the Denise process runs on core 1; a per-parity queue of up to a few entries and one extra test per period are small, but the tripwire (`T <= 96,450` on the heaviest phase) and the R0544 speedup baseline must be re-read at Gate 4 on the host (the board reading is part of the sitting).
- **Audio and timing:** unchanged by construction (Denise output only) and measured unchanged (section 4).

## 6. Questions 5 and 6 - the ADR route and the sitting

**ADR route.**
- **ADR-0037 Amendment A1** (ADR-0037 has none so far; its only annotations are ADR-0053/0054/0066 and in-place notes) with: D3 step 3 re-decided (the scroll as a delayed load of the serializer, the tap kept as the fixed 6-period latency); C-DN1's BPLCON1 clause; new **C-DN11**; the "Why a history tap and not a load queue" paragraph and the rejected alternative at line 956 annotated (the queue is not what is chosen either; a pending-change record is); consequences for ADR-0053's `den_shift_cck` and ADR-0042's quiescence predicate.
- **What Francesco ratifies**, by R0549's precedent: a short Italian ratification sheet (`domande_ratifica.md`) after Gate 1, before Gate 3: the model (increase, decrease, the pending window), whether the vAmigaTS photographs are admitted as the acceptance instrument, the side effects accepted (the test of C-DN1 re-derived), the Gate 2 on Opus.

**The sitting** (the board is his alone; nothing here simulates it).
- By R0549's precedent: three F images (shipped machine: *State of the Art*, *Capricorn One*, *Workbench 1.3*) and two H images (board Oracle on *Capricorn One* and *Workbench 1.3*; *State of the Art*'s H as the board Oracle's baseline if he wants a third).
- **What he looks at:** *Capricorn One* at about t = 75 s on the rolled tape: **the little line to the right of the ribbon is gone**; and that **nothing else changed** (the prototype changes no other pixel of the three titles). *State of the Art* and *Workbench 1.3* as usual (frames identical on the host).
- **Combined sitting with R0550** (the board's presented area, Platform Output, prepared in parallel): possible. R0550 changes the presentation only (the area presented), R0551 changes Denise's output on one line of one title; they touch different layers, so their effects can be read separately in one session: either **one integrated image set** built after both are at Gate 3 from a common branch, or **two image sets in one visit** (a Denise-corrected one on the current area, then the integrated one). The choice is his and is asked in `q_domande.md` (Q7).
- **Write test:** register row R-WRITETEST-R0549 (`COMPONENTS_ON_CORES_MILESTONE_STATE.md:371`): the floppy write test has not been run on the shipped image since R0549 moved the blitter's timing, because R0549's plan built no kernel for it ("test scrittura no"). R0551 does not move the disk or the blitter. If he wants it at this sitting, the plan needs its own `wbtest.adf` kernel (R0531's method); asked in Q8.

## 7. Question 7 - the escalation decision (once)

Concurrent Release Protocol / Gate Model Policy rules 10-14. R0549 ran every Gate on Opus as a recorded deviation. On the merits for R0551:
- **Gate 0 here: Sonnet** (this record), no deviation.
- **Gate 1 (design): Sonnet.** The model's open points (section 3.5) are settled by questions to Francesco and by the vAmigaTS photographs, not by deeper reasoning.
- **Gate 2: escalate, `gate-architecture-review` on Opus (blind), because Gate 0 finds genuinely new architecture:** a new state machine inside Denise (a delayed-load stage with pending events) replacing a ratified mechanism (D3's tap), in **two code bases of different form** (machine and Reference), with struct-layout pins, and an evidence base that is hypothesis-grade. The review should run **before** Gate 3 (R0549's recorded deviation N9 was that it ran after; here it is a precondition).
- **Gate 3: escalate, `gate-new-mechanism-implementation` on Opus**, the same trigger, after Gate 2 passes.
- **Gate 4 (host tests, Oracle, sitting preparation) and Gate 5 (freeze): Sonnet.**
- `gate-deep-investigation` (Fable) only for a specific finding (for example the decrease behaviour if WinUAE's wrap and the photograph disagree). Decided once; not re-decided per Gate.

## 8. Recommendation (not a decision)

1. **Proceed with R0551, with the model as a candidate to be settled at Gate 1**, not the prototype as it stands: increase shows zeros (supported by the photograph and both emulators); the decrease and the pending-window semantics need the vAmigaTS photographs (timing1-5) as the instrument.
2. **Ask him to admit the vAmigaTS A500 photographs** as the acceptance instrument for this change (Q2). If he does not, the change rests on the two emulators' models and his decision, as the findings allowed.
3. **Re-baseline the three titles on the Reference after the change**; the prototype says only *Capricorn One*'s 804 lines move.
4. Combined sitting with R0550 is feasible; put it to him (Q7).

## 9. What could not be established

- A real-hardware recording of *Capricorn One* (none found).
- The decrease behaviour (open; the photograph and WinUAE's arithmetic suggest a gap, not tested).
- The Denise datasheet's content (not readable here).
- Photographs `timing2`-`timing5` (not viewed), and the measured correspondence between the `timing1` photograph and a rendered frame beyond the qualitative reading (no quantitative comparison).
- The full `verify` on the prototype; the structural scripts; the board's `T` reading with the change.
- ROM Kernel Reference Manuals (not available).
