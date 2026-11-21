# R0563, Gate 1 revision 4: response to Gate 2 attempt 1 on ADR-0023 Amendment A3

**Model in force:** Opus 5.5. **Review answered:** `releases/R0563_Eon_Interrupt_Sampling/docs/gate2_a3_blind_review_1.md` (commit `2b4a3a81`), PASS WITH CONDITIONS C-1..C-8 with notes N-1..N-9. **Revision 3** is `a61d16bf`; **revision 4** is the commit that carries this file.

Every condition is applied. Each note is either taken or answered with a reason. In the changed files the places carry `[G2 C-n]` or `[G2 N-n]`.

**File names used below:**
- AD: `amendment_draft.md`
- SD: `spec_delta.md`
- AN: `analysis.md`
- DQ: `domande.md`

Nothing in `src/` or `reference/` changed. No board step was taken.

---

## Conditions

| id | the reviewer's requirement | the change |
|---|---|---|
| **C-1** (1) | Annotate ADR-0033 `:77-78` and `:108-114`, naming `den_rec` as the earlier relaxation | **AD A3.6 item 11** (new) quotes both places verbatim. Its annotation names R0518's `den_rec` (ADR-0066 D1, `include/aminds/am_chipset.h:2821-2823`) as the earlier, unannotated relaxation, and states that from A3 the chipset holds Master Machine Time as wiring. The former item 10 (header comments) is now item 12. |
| **C-1** (2) | Scope the pointer, and give `check_ipl_text.sh` a rule for it | **AD D-A3.3**, new bullet "The pointer's scope": its only reader is `ipl_note_write`, and it gives no route to `timing->standard` or the beam, so ADR-0033's START/VPOSR reasoning stands. **SD 3.4**, new bullet "The pointer's scope": `ipl_clock_src` may appear only in its declaration, `am_chipset_attach_clock`, `ipl_note_write` (for `->cck` only), `am_chipset_state_equal`'s `offsetof`/`sizeof`, and the HASH-EXCLUSIONS comment line. The last is added because `check_hash_coverage.sh` requires the exclusion row to name the member. |
| **C-1** (3) | Put the coupling change to Francesco under §6.3, with A'' as the alternative | **DQ Q5** (new): (a) accept, scoped and checked, with ADR-0033 annotated; (b) A'', writers stamp, the chipset stays pointer-free, and the direct-write tests are re-derived. Recommended (a). **AD D-A3.3** names it a coupling change and points to Q5. **AD A3.7 item 3** marks A'' as the pointer-free alternative. **AD A3.11** lists Q5. |
| **C-2** | Add the pointer to every `machine_wiring_is_sound`, with the list by grep at Gate 3, and say what NULL means | **SD 3.6**, "Expected to change": every file defining the predicate gains `&& m->chipset.ipl_clock_src == &m->timing`. This is pointer identity, ADR-0025 Consequences' form (`docs/adr/0025-agnus-skeleton.md:362-375`, `:388-392`; pattern `tests/machine/test_machine_interrupts.c:250-264`). The grep is given and its 13 files at `d55e59aa` are named; Gate 3 derives the list again. **AD D-A3.3**: NULL exists only for a standalone chipset, which no poll reads. Inside a machine it is a wiring state with no hardware analogue, and the predicate excludes it. T14's new form stays, in addition. |
| **C-3** | State the precondition, and list the harnesses | **AD A3.4**, new paragraph "The precondition, and the second class". The precondition is that the tick's `timing` is the attached clock. In `src/` it holds: the tick's one call site is `am_bus.c:130` with `bus->timing`, which `am_machine.c:83` wires to `&machine->timing`, and `timing.cck`'s one incrementer is `am_timing_tick` (`am_timing.c:166`). The harnesses that break it are listed: `test_audio_lazy_diff.c:294-295`, `test_audio_lazy_equal.c:60`, and `test_audio_dma.c:1995` (a standalone bench, NULL). They cannot observe the difference because none polls, and they hash only the eager `ipl` (`test_audio_lazy_diff.c:185`). Gate 3 re-greps. The claim is narrowed to "given the precondition". **SD 3.6**, "Expected NOT to change", carries the same reason for R0559's two tests and the bench. |
| **C-4** | Make *Spooky Town*'s and *Eon*'s slow-path counts a Gate 3 obligation | **SD 5.4** (new): an instrumented scratch copy of the real implementation, F lines equal to the uninstrumented build. It counts notes, Copper notes, slow-path polls and slow-path polls while stopped, over *Spooky Town*'s 18,500 fields and *Eon*'s 5,700, per phase. The reviewer's prototype count (46,554 / 0 / 0; 1,284 at t = 10, 1,305 at t = 120) is the prediction. A non-zero "while stopped" is a finding for Francesco. **AD A3.5** now cites the *Spooky Town* count, not the four-title one, and points to SD 5.4. |
| **C-5** | Choose (a) unless (b) is strictly better, and say in DQ that the prototype already reads above +1.0 % | **(a) is chosen.** SD 5.2's criterion becomes **REPORT-ONLY**, with the reviewer's spread (+0.65 % against -4.05 % in one regime) as the reason. **(b) is not strictly better:** a base-against-base perturbation measures the layout spread of that perturbation, not of the change under test, and it still certifies nothing about the board. The criterion is SD 5.1's static count on the delivered images against their base; the reading is rule L (SD 5.3). A figure of A2's order (above +3 %) is still a recorded finding. **SD 6 item 7** is rewritten so that the change of criterion is not read as a criterion relaxed to fit. **DQ** (summary) says plainly: period-1 +1.13 %, above the +1.0 % "that I had proposed", and why the A/B is now informative only. **AD A3.10 item 7** says report-only. |
| **C-6** (1) | `-g` identity for each delivered image | **SD 5.1**, "The images of record" item 1. For every delivered F image (R0563 alone; the stack F image if stacked), the `-g` rebuild's `kernel8.img` sha256 must equal the delivered image's, by `identity.txt`'s method. Otherwise the row fails until it matches. |
| **C-6** (2) | Compare with the base commit, not with literals | **SD 5.1** item 2 and the criteria. Each count is compared with the same recipe built from Gate 3's base commit without A3. The literals 3, 2,796 and 208 remain only as the prototype's and the shipped image's values. **SD 7** notes that R0561's rebase and R0564's stack move the base, not the criterion. |
| **C-6** (3) | Count the poll by DWARF attribution | **SD 5.1** item 3: the counts are taken by `attrib.py`'s DWARF attribution, not by address range. The reason given is the interleaved `strh` (prototype `8d9ac`). The poll criterion counts the instructions attributed to the poll's lines and `am_chipset_ipl*`, against the base's. |
| **C-7** | Make alpha(A2) equality a Gate 3 obligation in spec 4.1 | **SD 4.1**, new paragraph. Before the re-pins, an alpha(A2) build (`d55e59aa`, group 3 without the two fields) must give an AMBAR2 **byte-identical** to the real A3's on T7(b) and on the full five titles, serial (cores if cheap, with the choice recorded), with F and END equal. A difference stops the Gate. The reviewer's six digests are tabled. **AD A3.4**, new paragraph "Measured at every barrier", cites them as the measured form of the induction. **AD A3.10 item 8** lists the obligation. |
| **C-8** (1) | Q3 says the stamps cost nothing in the critical fields | **DQ Q3**: "nei passi a CPU ferma costano zero". It then states that the critical windows contain executed steps (1.76 M of 10.67 M at t = 10), at an estimated 0.5-0.8 instructions per step against A2's 11.5. The same correction is made in **AD A3.5** ("on a stopped step"). |
| **C-8** (2) | "Identical, instruction for instruction" overstates what was measured | **DQ** summary. It now lists what was measured: the poll's 3 instructions, `enter_one_cck`'s 2,796, no store per colour clock, and the rest of the stopped step being unchanged code. The overstated sentence is gone. |
| **C-8** (3) | Q1's "about one instruction per CCK" against AN's "0.8 cycles", and the 1.5 GHz assumption | **AN section 2**: about 4.8 M cycles at 1.5 GHz (`src/hal/rpi4/config.txt:37-43`, `force_turbo=1`, "1.5 GHz on the Pi 4"), so about 0.85 cycles per CCK, under one instruction at about one instruction per cycle. The earlier "0.8" is recorded as revision 3's. **DQ Q1** uses the same figure with its derivation. |
| **C-8** (4) | Q2 (a) must say it changes A2.5/A2.10 and weakens the guard | **DQ Q2 (a)**: it says the ratified sentence ("la stessa regola nelle stesse funzioni") becomes "la stessa regola, non la stessa rappresentazione", and that `check_ipl_text.sh` weakens to "uguali salvo le righe dichiarate". **AD A3.11 Q2** says the same in English. |
| **C-8** (5) | Add C-1's item and C-5's statement | **DQ Q5** (C-1) and the summary's C-5 statement (above). |

---

## Notes

| id | the note | disposition |
|---|---|---|
| **N-1** | The `initialized` premise holds for `src/` only | **Taken.** AD D-A3.4 now says "in `src/`" and names `tests/machine/test_iack_esync.c:728`'s fault injection: after the poll, with the machine reseeded (`:739-761`, `:888`), so Q1 (a) does not affect it. DQ Q1 says "nel codice della macchina". |
| **N-2** | Quote A2.5's sentence verbatim, with its bold | **Taken.** AD A3.6 item 6 quotes "- **The new machine** gets the same rule in the same functions" with its markup and line (`docs/adr/0023-interrupt-backbone.md:708`), and A2.10's sentence with `:800`. |
| **N-3** | `sizeof(void *)` against the prototype's `sizeof(a->ipl_clock_src)` | **Taken.** SD 2.3 item 5 now uses `sizeof(a->ipl_clock_src)`, `den_rec`'s form (`am_machine.c:1630`). |
| **N-4** | A `static inline` accessor would keep the poll from naming chipset fields | **Not taken.** Reading chipset fields from `am_machine.c` has precedent (the reviewer's own `:282`, `:1092`; `machine_paula_idle` reads bus and Paula fields directly). An inline accessor would be a new kind of definition in `am_chipset.h` for one call site (Smallest Correct Change). Without it, the fast path's text stays where `check_ipl_text.sh` (SD 3.4) pins it, so the guard reads one place, not two. |
| **N-5** | The "at most 1.0" board expectation is not derived | **Taken.** SD 5.3 labels it an **estimate, not a criterion**, and derives it: 16.5 % executed steps at t = 10 (the reviewer's count), times +3 to +5 per executed step (the end stamp plus 2-4 bus cycles, not measured on this title), gives about 0.5-0.8 per step, plus under 0.01 from the slow path. |
| **N-6** | On AM_CORES the members after the chipset move by -8 | **Taken as a recorded note**, SD 4.3 "Layout note": `bus`, `drive`, `denise` and `cores` move by -8 against A2 (+24 against shipped). The shared atomics are `_Alignas(128)` (`include/aminds/am_cores.h:71`; `am_denise.h:156-171`), so false sharing is unchanged; rule L arbitrates the rest. |
| **N-7** | Integration order with R0561 and R0564 | **Taken.** SD 7, "Integration": whichever merges second re-cuts CS7, the frozen view's layers and B12, under serialized integration. SD 5.1's base comparison (C-6) keeps the static criterion valid in either order. |
| **N-8** | Q2 (a) is consistent with the Oracle, and R0559 is a true precedent | **Taken.** AD D-A3.7 adds the consistency argument (no barrier hash in the Reference; the cores prefix is new against new; the cross-tree checks are output-level plus the shared-field trace). It also adds R0559's "Oracolo no" reading (`releases/R0559_Lazy_Audio/docs/domande_ratifica.md:28-36`, `:58`): no board Oracle row, the host Oracle ran. |
| **N-9** | The size and pin lists are complete | **Taken as confirmation**, SD 4.2 and 4.3: the reviewer's grep (`1486096`; the five pin values, each in exactly one file; no other barrier constant: `src/hal/rpi4/am_fb_rpi4.c:905` folds rows only, the exporter dumps no chipset struct, R0562's `test_digest_skip.c:238` snapshots one machine). |

---

## Not changed by revision 4

The design D-A3.1 to D-A3.7 is the same as revision 3's. So are:
- the expected pins and sizes;
- the prototype's evidence (`evidence/`; no new prototype run was made, since the reviewer's runs are cited by their scratch path);
- Q1 to Q4's options.

Only Q1 to Q3's wording changed (C-8).

**The citations** are checked by `verify_citations_rev3.sh`, extended for revision 4. Its result is in the commit message.
