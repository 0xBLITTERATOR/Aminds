# R0562 instrument (core 0 probe), Gate 2 review, attempt 1

Model: Sonnet 5.5. Worktree `/home/francesco/aminds-build/r0562-wt`, branch `r0562-gate0`, head a27c4a4d. Read-only; nothing committed. One cheap run: `r0562_map.py --selftest` passes (ALL PASS).

**Verdict: BLOCKED** (2 BLOCKING, 8 non-blocking).

## BLOCKING

**1. Vehicle: the S1 precedent required an ADR-0085 amendment; a release spec alone is not enough.**
`specs/core0_probe.md:118-120` (section 11) argues no amendment is needed, but names the escape hatch itself. ADR-0085 Amendment A3 (`docs/adr/0085-denise-behind-by-the-queue.md:503-509`) was ratified for exactly this class (a research option on the flip/K core images, PMU brackets on core 0) and it did four things the probe also does:
- it extended D8;
- it annotated ADR-0057 D2.3;
- it classified the option under ADR-0082 D1 / CD7;
- it declared the CMake hunk as a frozen-view layer.

The probe repeats all of these without ratification:
- `tests/check_cores_default.sh` gains an eighth layer and a CD7 EXEMPT entry (diff lines +76..+90, +394). CD7's own text (ADR-0082 line 72) says the exemption list is edited "in a file a reviewer reads", and every earlier entry cites a ratified amendment.
- `tests/check_smp_barrier.sh:1033-1037` adds `am_paula.c` to B12's R0541 exception list. The earlier additions (`am_present.h`, `am_memory.c`) were ratified at R0555. This one is a frozen check amended on the session's authority.
- The probe is the first option deliberately not a deny term of the cores default (spec §2.1). That inverts the closed-world intent of ADR-0082 D1 (C4: an option that "follows the default to ON without anyone deciding it"). Deciding it is the point of the probe, but it is a decision about a ratified rule.
- The two `src/machine` hooks under section 6.3. Machine files now declare HAL-defined symbols (`am_denise.c:2073-2076`, `am_paula.c:471-474`). That is a HAL-boundary crossing, even under a macro.

His "Q2 a" authorises the measurement ("a research option, off by default, one boot"). It does not ratify these structural edits or amend the frozen checks. Spec section 11 already says the board waits for ratification if Gate 2 reads D8 / ADR-0057 as requiring the amendment. I do.
Action: draft ADR-0085 Amendment A4 from spec sections 1-8, covering the CD7 classification, the B12 and CD1 edits, the `AM_CORES_C0P` hook pair (or its removal, see 6) and the ADR-0057 D2.3 annotation. Then he ratifies it. **The board run waits for that ratification.** The image does not need to change for this.

**2. Nesting error: the clean runs inside `bound`, not `field`, on the shipped path. Spec and reader assume `field`.**
- Spec table `core0_probe.md:41-42` nests `clean` in `field`, and `:47` says "`field` is inclusive of `clean`". The reader does `field_n = net_field - (n_clean + n_pace) * full` (`r0562_map.py:76`) and `field_x = (field_n - clean - pace)/L` (`:81`).
- In the shipped image the publication is drained at the first line boundary after the cut. `main.c:2928-2938` (`ks_boundary`, R0555 D7.1) calls `am_fb_rpi4_fc_publish_closing` under `g_fc_active`, and `guest.c:1093-1098` brackets that as `bound`. The field hook's publication (`main.c:1425-1428`, via `ks_field`) returns early at `am_fb_rpi4.c:1425` when `nclosing == 0`, so it is normally a no-op.
- The spec's own `bound` row (`:40`) says it includes "the flip's publication of a closing buffer". So it contradicts its own `clean` row.
- Gate 0 (`gate0_findings.md:60`) put the clean in the governor, which was pre-R0555.
- Effect:
  - The clean median, and so the B decision, is unaffected (the bracket is the loop itself).
  - The printed `bound` column includes the clean (about 2 k a line or more).
  - `field_x` is wrong, negative by about the clean.
  - `loop_glue` and `cck` are unaffected, because the two errors cancel.
  - The selftest's timeline model (`synth`, `r0562_map.py:145-146`) encodes the same wrong nesting, so it cannot catch this.
- Fix (text and reader only, no image change): state that `clean` is inside `bound` or `field` depending on the hook that publishes. In the reader, either print `bound + field` minus `clean` and `pace`, or subtract `clean` from `bound` by default. Move the clean in the selftest model to `bound`, and add a case for each placement.

## Non-blocking

**3. Off-by-default and identity: holds.**
- Sha256 values in `/home/francesco/aminds-build/r0562-g4-images/r0562_images.txt` re-computed on disk and match: D0 and D1 `kernel8.img` 31c04a01..., ELF 805f0418...; P 942,100 bytes f5a30870.... The manifest is identical to the committed copy.
- Identity was measured from two clean clones (`build_r0562_images.sh:35-60`, `cmp` of both the image and the ELF).
- `git diff --stat b0b36cb6..a27c4a4d -- src include reference CMakeLists.txt tools` is empty, so the identity measured at b0b36cb6 carries to the head.
- Probe sources are guarded under `AM_CORES_C0P`; the root `CMakeLists.txt`, `include/` and `reference/` are untouched. No leak into the host build or the Oracle.
- Caveats:
  - `main` has moved (87a4bca7, ledger only), so no consequence.
  - The identity is "same name, base vs head", not literally the delivery file.
  - `check_component_observation.sh` (it reads `am_denise.c` / `am_bus.c`) is not in the list of frozen checks re-run (spec §2, notes §3). Add it, or state why it is out of scope.

**4. Brackets: the rest are as claimed, with three small items.**
- `pres` exclusive via `--wrap` (`core0_probe.c:25-32`): sound. The sinks are pushed to the log and called inside `am_bus_present` (`am_bus.c:1713/1741`, `bus_pres_push_sample`), so nesting draw and sink inside `pres` is correct.
- Digest hooks inside the function bodies (`am_denise.c:2082/2095`, `am_paula.c:488/503`): the ELF reads table confirms two reads each. Closes are on core 0 only (`am_bus.c:1353-1362,1472`), so no cross-core race on `g_c0p`.
- The `clean` bracket (`am_fb_rpi4.c:1431/1445`) wraps exactly the `dc cvac` loop plus its two `dsb sy`, after the early return (nclosing = 0 never counts). Correct. This is placed inside the loop of work and not inside a hook.
- (a) Two inline `am_bus_present` calls in `am_bus.c:1513/1516` are not wrapped (notes §6.4). A draw or sink inside them still adds to `n_draw` / `n_sink`, so `pres_x` is over-subtracted by about `d` per call, and the inline drains' own time lands in `cck`. Print `inline_drains` (already a log counter) per window so the size is known.
- (b) Spec line numbers are slightly stale: `am_fb_rpi4.c:1044-1050` is 1042-1049, `am_audio_rpi4.c:447-453` is 445-452. P7 counts sites, so this is only cosmetic.
- (c) `cck` is described as a residual, and the spec cross-check says "tens of thousands is credible". That is a loose window (10 k to 200 k reads as defect). Tighten to S1's known O_P of about 100 k minus the listed brackets, as a stated expectation.

**5. Overhead: sound for the decision; over-conservative as a gate.**
- `in` and `full` are measured on an idle, hot pipeline, with one slot's data in L1; production brackets interleave with cold work, so `full` is an under-estimate (spec §9.1 admits this).
- For the clean the perturbation is negligible: one bracket per about 600 k cycles, and the one-sided `isb` skew is at most about 100 cycles of 600 k. The `isb` placement does not bias the clean figure.
- But N6 (10 % share) voids whole windows because of `pres` at one bracket per step. At 25-35 steps a line this is 60-80 brackets a line, about 4-8 % at about 100 cycles each, which is close to 10 %. Spooky's steps a line is unknown. A void takes the clean decision with it even though the clean is unperturbed.
- Recommend a pre-declared fallback: if N6 voids too many windows, also print the clean median over the N6-voided windows, labelled "clean only, perturbation negligible", with the decision still his. Do this before the visit, in the spec, so it is not an after-the-fact reinterpretation.

**6. `src/machine` hooks (§6.5, §6.3) and the merge with proposal A.**
- The digest figures (`digd`, `digp`) serve neither B's decision (the clean) nor A's ratification (already done, on estimates). They are "printed, no threshold" (spec §8). They buy the only `src/machine` edits, one frozen-check exception (B12) and the A merge conflict below. §6.5 favours dropping them. If kept, A4 (finding 1) must cover them.
- The linker-wrap failure under LTO is real and well documented (ELF evidence), so the hooks are the only route if the figures are wanted.
- Merge conflict with `r0562-a-gate3`: that branch is currently at ee466a89, an ancestor of this head, so there is no code yet. A's plan (ADR-0066 A2 draft §1) edits `bus_rec_close` (`am_bus.c:1353`, which the probe does not touch) and adds `am_den_record_seal` "beside `am_den_record_close`" in `am_denise.c` (plus `am_denise.h`). The probe's hunk ends at `am_denise.c:2096`; the seal definition lands directly after it, so the hunks are adjacent and git will conflict textually. `check_smp_barrier.sh` is the other shared file (probe: B12 list at :1033; A: `R0541_CCO_PIN` at :1013); these are far enough apart to merge cleanly.
- Resolution: merge the probe first (it is default-identical), then rebase A on it, keeping the probe's `#ifdef` blocks and putting `am_den_record_seal` after the closing `}` of `am_den_record_close`. A leaves `am_den_record_close` and `am_pa_record_close` bodies unchanged, so the hooks survive. Then re-run the identity build, since A changes the default image and the base moves.
- Semantic point: after A merges, the probe's `digd` / `digp` read n = 0 on any image without a hash line. The board probe image must therefore be built from the pre-A tree (as the current one is, b0b36cb6), otherwise it cannot size A's saving. Record this in the spec.

**7. Decision rule: faithful to his rule; extras are not labelled as session choices in the spec.**
- Median under 2,000 strict gives WITHDRAWN; exactly 2,000 gives KEPT. That reads his "sotto 2 mila a riga" faithfully. The median over at least 20 windows at t >= 30 is a defensible way to state "a line".
- The following are not his and appear as such only in notes §6.5, not in spec §8: the 10 % share (N6), the 2 % tiling (N5), the quartile CONTESTED band, MIN_VALID = 20. State them in the spec as session choices, flagged for his review. Note the CONTESTED band can override a median far from 2,000 (median 3,000 with p25 = 1,999 gives CONTESTED).
- Tiling (N5) is sound: the status line's `pcy` and the probe's `now` bracket the same print region, and the TX ring is 4,096 bytes (`uart0.c:113`), well above the status line plus `[C0P]` lines (about 900 bytes), so no synchronous stall enters either window.

**8. Null conditions: mostly defined; two gaps.**
- A missing banner token gives NULL (N1, `r0562_map.py:91`, with a selftest case): good, this covers the R0558 row 1 case. Missing `cal`, a bad `cal`, and an unparseable `[C0P]` line also give NULL, with selftest cases.
- Gap: N3 makes the whole capture NULL for one garbled `[C0P]` line out of 76 windows. A single UART error should void that window only (count it, NULL only above a stated number). Otherwise a visit can be wasted by one flipped byte.
- Gap: a capture that starts after the banner (UART attached late) reports NULL on N1 even though `cal` and all windows are present. Declare it, but print the read table anyway, marked not decisive.
- Also: t labelling is the same expression as the status line (`guest.c:1244` and `:1371`, R0454). Good.

**9. §6.4 citations: one wrong anchor, the rest carry their claim.**
- Spec line 12 cites `s1_map_reading.txt` for `ticks=246205602` / `cyc=6839044472`. Those numbers are in `r0558_s1_spooky.log`, the `[CK] 40 P` line, not in the reading file. They check out (ratio 27.78). Fix the file name.
- `am_pmu_rpi4.h:147` (`isb; mrs; isb` precedent) is the declaration region at lines 140-147, which matches. The A72 `isb` cost is correctly flagged `[unsourced]`.
- Gate 0 numbers (3,638 at t = 40, 100,088 `O_P`) are in `gate0_findings.md:11,33`.

**10. Test coverage gap.**
The reader's selftest cannot detect a wrong nesting, because the independent model repeats the author's belief (finding 2). After the fix, add a model variant where the clean is published in `bound`.

## Summary of what must change before PASS
1. Provide ADR-0085 A4 (or an equivalent ratified vehicle) and wait for his ratification before the board run (finding 1).
2. Correct the `clean` nesting in spec section 4, the reader and its selftest (finding 2).
3. Everything else is non-blocking and can be applied in the same revision.
