# R0577 Gate 2: blind architecture review 1 (Opus 5.5)

VERDICT: FAIL. There is one blocker, and its fix is narrow and textual. The architecture is sound: the computed default and its chain, the H+U configuration, and the six-part argument. But the boot-2 verdict table, as written, cannot read PASS on a healthy board. Revision 2 should close B-1 and C-1..C-10. A re-review can then be limited to the sections that changed.

## Reviewer's statement

**Model.** Opus 5.5. The review was blind: I read no coordinator or session conclusions about these drafts. I worked read-only in the worktree `r0577-gate0-wt` (branch `r0577-gate0`, head `b588e276`). Nothing was edited, committed or pushed, and the board was not touched.

**What I read.**
- `specs/usb_default_switch.md` rev 1, in full.
- The three ADR drafts.
- `docs/gate1/sitting_plan.txt`.
- The Release Document.
- `docs/gate0/risposte.md` (D1-D5 are taken as given).
- `docs/gate1/host_probe/`: both diffs, both outputs and the README.
- Background reading:
  - CLAUDE.md;
  - NATIVE_USB_INPUT_MILESTONE_STATE.md (the acceptance, U8);
  - EXTERNAL_DRIVES_MILESTONE_STATE.md;
  - ADR-0091 A1.2/A1.3;
  - `src/hal/rpi4/CMakeLists.txt`, lines 255-420, 560-580 and 690-960;
  - the status line and init paths of `main.c` and `guest.c`;
  - `smp_entry.S:240-270`;
  - `usb_boot.c` (`usb0_after_status`);
  - `usb_kbd.c`, `usb_ptr.c` (mount paths) and `usb_xhci.c` (IMAN/INTE);
  - `am_input_bridge.c`, `am_input_port.c` and `am_input_record.c`;
  - `uart0.c` (the wait hook);
  - `tests/r0542_frozen_view.py`.
- R0576's `read_s4.py` docstring and its two blind reviews.
- Real board logs:
  - `/home/francesco/projects/Aminds/logs/r0572_c2b_h_wb13.log` and its `.cmp.out`;
  - `r0564_c3_h_wb13.log`;
  - R0572's `gate4_record.txt` (boot 4: H with DF1).

**What I ran.** Everything ran in `/home/francesco/aminds-build/r0577-gate2-scratch/`, configure-only, with no image built.
- **Trees:**
  - `tree/`: `git archive b588e276` plus the probe's two patches (`cmake_scratch.diff`, `main_scratch.diff`);
  - `tree_c/`: the CMake patch alone;
  - `base/`: the unmodified archive;
  - `gtree/`: a `--shared` clone of the worktree, checked out at `b588e276`, with the patched files copied in (for the git-reading checks).
- **The repository's own checks on the P6 tree:**
  - `check_cores_options.sh`: 3 FAIL;
  - `check_usbh_refusals.sh`: 8 FAIL (PASS on base);
  - `check_ext_drives_default.sh`: DF1 and DF2 FAIL;
  - `check_cores_default.sh` CD1/CD2/CD4/CD5/CD7: CD1 FAIL only;
  - `check_smp_barrier.sh`: B11 FAIL on main.c and CMakeLists. With the CMake patch alone it fails on CMakeLists only, and on base it PASSes;
  - `check_smp_flip.sh` F3: FAIL;
  - `check_usbh_structure.sh` (a) and `check_usbp_structure.sh` (a): FAIL;
  - `check_smp_release.sh`, `check_substrate_probe.sh`, `check_usbp_refusals.sh` and `check_kbd_capture_order.sh`: PASS.
- **Frozen-view check:** `r0542_frozen_view.off_view()` on the base and patched main.c gives identical text. So main.c's B11 failure comes from the declared-patch chain, not from the OFF view.

The outputs are in the scratch directory: `*.p6.out`, `*.base.out`, `cores_options_p6.out`, `cores_default_p6.out`, `usbh_struct.g.out`, `usbp_struct.g.out` and `smp_flip.g.out`.

## BLOCKERS

### B-1: Phase Q, the Oracle's coverage and the PERTURBED/INPUT-PATH split rest on a "first [BI]" that the firmware emits at enumeration, before any input

**Where:**
- spec:202-205 (DS-5.12: Q runs "from the first barrier to the first `[BI]` line ... no input at all");
- spec:207-211 (DS-5.13: PASS needs "n covering the whole of phase Q"; PERTURBED means "k below the field of the first `[BI]`");
- spec:356 (coverage: "phase Q at least 3,000 fields");
- spec:378 (DS-11.2(8): the phase split "from the fields of the first `[BI]` line of each kind");
- adr_0090_a6_draft.txt:51 (A6.6 (F) "designed to separate perturbation from input-path");
- sitting_plan.txt:54, 95, 108-110.

**Mechanism (code).** Core 3 publishes a status packet when each device mounts at enumeration, with nobody touching anything:
- the keyboard: `usb_kbd.c:229` `am_kbd_mcu_attached`, then `am_kbd_state.c:27` emits `AM_PKT_STATUS` ATTACHED;
- the mouse: `usb_ptr.c:387` `AM_PKT_DEV_STATUS` ATTACHED;
- the pad: `usb_ptr.c:404` and `:744` `DEV_STATUS(SWITCH|ATTACHED)`.

The bridge turns these into `AM_KBD_EV_STATUS` and `AM_PTR_EV_DEV_STATUS` (`am_input_bridge.c:118-130`, `:145-153`). The port records them as `AM_INREC_KEY_STATUS` and `AM_INREC_PAD_STATUS` (`am_input_port.c:335`, `:365`). They are printed as `[BI] f:l key status 1` and `[BI] f:l pad status n` (`am_input_record.c:155`, `:170`).

All three devices are attached before power (plan step 5). So the first `[BI]` of boot 2 lands within the first second or so of machine time. The UART-fed H boots never showed this: `r0564_c3_h_wb13.log` has 190 `[BI]` lines, all key make/break, because the Pico's own status packets predate the Pi's boot.

**Consequences on a healthy board:**
- "Phase Q at least 3,000 fields" is unattainable: Q comes to about 50-100 fields. The result is INVALID, then INVALID again, then the boot goes to him. Boot 2 can never PASS.
- PERTURBED becomes unreachable. Any divergence during the plan's quiet minute, which lies after those status lines, is labelled INPUT-PATH. That is the opposite of what step a promises ("se il confronto sbaglia gia' qui, e' il core 3").
- The spec contradicts itself even without this. spec:334 calls phase Q "the minute untouched after the Shell prompt", while DS-5.12 says Q runs from the first barrier to the first `[BI]`.

**Narrowest fix** (in DS-5.12, DS-5.13, spec:356, DS-11.2(8), A6.6 (F) and the plan):
1. Define the user kinds as key make/break, mouse dx/dy/btn and joy.
2. Phase Q runs to the first `[BI]` of a user kind.
3. Expect the mount status lines (key status 1, and pad status for the mouse and the pad) inside Q, and make their presence part of U-IDLE.
4. State that a divergence at or after a mount status line is not "no input". Either classify it with INPUT-PATH, or give it its own row (FAIL ATTACH).
5. Measure the 3,000-field bound from the last mount status line to the first user `[BI]`.
6. Add the case to T-READ3 (DS-11.4): a synthetic healthy H+U log with the three mount lines must read PASS.

## CONDITIONS

### C-1: `check_cores_options.sh` (verify-enabled) fails on the P6 tree and is missing from section 7

**Where:**
- `releases/R0542_Denise_Core1_Board/tests/host/check_cores_options.sh:154` (M), `:155` (F) and `:156` (the default Kickstart image);
- registered at CMakeLists.txt:5535 (verify);
- spec:245-272 (section 7).

**What I saw.** The script compares the image's exact set of `AM_CORES*=1` definitions. The P6 default, F and M now add `AM_CORES_USB`, `_KBD`, `_PTR` and `_PAD`. This was run, with output in `cores_options_p6.out`.

**Fix.** Add it to section 7 as an item amended by name: the default and F rows expect the four USB definitions and the `usb-*` tokens. Settle M's row together with C-2.

### C-2: Spellings the predicate includes change bytes silently, and three ratified identity statements become false

**Where:**
- DS-3.5 (spec:109-115) lists only "-DAMINDS_USB_HOST=ON typed" as a combination whose meaning changed;
- DS-8.2 (spec:281-283) says "the images that DO change are exactly: the default F and F-with-the-four-typed-ON, and H+U";
- adr_0090_a6_draft.txt:29 (A6.1.3);
- adr_0091_a2_draft.txt A2.3 ("A1.3's identity statement ... is untouched");
- CMakeLists.txt:353 ("-DAMINDS_EXT_DRIVES=OFF is today's image, byte for byte").

**What changes.** S has neither `AMINDS_FLIP_CUT`, `AMINDS_DISK_MENU` nor `AMINDS_EXT_DRIVES` as a term, so each of these spellings now gains core 3's worker and the wire, with no refusal and no failure:
- `-DAMINDS_FLIP_CUT=OFF`: the M and G recipes (`build_flip_images.sh:171`, `:177`) and the M row above;
- `-DAMINDS_DISK_MENU=OFF`: `build_identity_r0575.sh:61` and `bss_hotloop_r0571.sh:45-48,66`;
- `-DAMINDS_EXT_DRIVES=OFF`: ADR-0091 A1.3's proof recipe, `build_shipped_r0572_off.sh` and `hotloop_r0570/r0572.sh`.

The last one is the important case. After P6, "R0569 recipe + -DAMINDS_EXT_DRIVES=OFF" builds a drive-less USB image, not R0569's file. A1.3 and the comment at :353 therefore become false, and A2.3 says the opposite.

**Fix:**
- (a) Recommended: add `AMINDS_FLIP_CUT` as a term of S (it is the cut-carrying shipped configuration, and the core-0 probe already needs the cut). The M image then stays what it was.
- (b) Enumerate in DS-3.5 and DS-8.2 the included spellings that now carry USB (`DISK_MENU=OFF`, `EXT_DRIVES=OFF`, typed `FLIP_CORE`/`SMP_CORES=ON`). Recipes that meant the UART path add `-DAMINDS_USB_HOST=OFF`.
- (c) Rewrite A2.3 and the :353 comment as "with -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF".
- (d) Give T-DEFAULT a closed-world row for S in CD7's form: every `AMINDS_*` input is a term of S or a named exemption with its reason (DS-3.2 claims "none unexplained" but nothing checks it).

### C-3: main.c does need a frozen-view layer; spec:254 is wrong

**Where:** spec:254 ("main.c needs NO layer: [the call] is under AM_CORES_USB ... resolves OFF").

**What I saw.** `tests/check_smp_barrier.sh` (verify) gave B11 "src/hal/rpi4/main.c: R0539's declared hunks do not reverse-apply" with the probe's main.c edit. With the CMake edit alone the main.c line goes away, and on base B11 PASSes. `off_view` itself gives identical text for the two main.c files. The failure therefore lies in the declared-patch chain: the new hunk sits next to R0568's own `AM_CORES_USB` hunk at main.c:2864-2870, which is pinned with zero fuzz.

**Fix:**
- R0577_DECLARED carries `src/hal/rpi4/main.c` as well as the CMakeLists;
- `recut_declared_r0577.sh` cuts both;
- DS-3.8, the section 2 row and MD8's description are updated to match.

### C-4: Section 7's list is incomplete

**Frozen-view and declared-chain consumers.** Each failed on the P6 tree and each was amended by name at R0576. The list should name:
- `check_smp_barrier.sh` B11/B12;
- `check_smp_flip.sh` F3;
- `check_smp_release.sh` R8;
- `check_usbh_structure.sh` (a);
- `check_usbp_structure.sh` (a);
- `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh`.

**`check_usbh_refusals.sh`.** Besides item 4's rows, these also fail:
- T0, T1, T2 and T3: their banner regex expects `usb-host=on disk=`, and now carries kbd/ptr/pad and `ext-drives=on`;
- R7 (`USB_KBD` without `USB_HOST` now configures, because the host defaults ON);
- I7, I8 and I9: the parent must now be typed OFF.

Name each of these rows with its re-spelling.

**`check_audio_loop_split.sh`** (R0559, verify): its "F" configuration is the default configure. It now silently builds the pair. That is desirable, but record it (see N-1).

**Descriptions that do not match the scripts:**
- Item 3: DF3 of `check_ext_drives_default.sh` is the banner-order rule, which passes. The refusal row is DF2's `xd-with-usb-host`.
- Item 1: CD2 does not read the `R0568 usb host:` witness. It passes unchanged on the P6 tree, so "re-derived" means new rows or nothing; say which.

### C-5: FAIL INPUT-PATH does not separate a traffic-coupled perturbation; the text claims it does

**Where:** DS-5.11-5.13 (spec:198-216), A6.6 (F), sitting_plan.txt:109-110 and :134-135.

**Mechanism.** With the devices idle, the xHCI's interrupt endpoints NAK inside the controller. Report DMA into usbh_dma and event-ring writes happen when reports arrive, that is in phases T, M and J. Enumeration DMA happens early in Q.

So a misbehaving DMA tied to transfer completions would first diverge after the first user `[BI]`, and would be labelled INPUT-PATH ("a defect of the transport"). That is exactly the label under which he would be offered "the Oracle on the RP2040 hash image, the USB path host-only".

**Fix:**
- rename the row "FAIL AFTER-INPUT (the input path, or a perturbation coupled to report traffic: not separated by this boot)";
- reword A6.6 (F) to "separates only a perturbation present without report traffic";
- in DS-5.13 and section 14, state that neither FAIL row clears core 3.

**Also.** Cite R0572's boot 4 (H with DF1 = ARKANOID.ADF, `PASS over 33,678 fields`; R0572 `gate4_record.txt:51`) in DS-5.7. It is the evidence that the DF1 profile on a hash image is not itself a cause of a phase-Q divergence. No H with input and DF1 has ever been compared; R0564's c3 H boot had input but no DF1.

### C-6: LOG-NOT-DRAINED on boot 2 must count only `[USBH]` ring records

**Where:** spec:370 (DS-11.2(2): "two status lines with no record of any kind between them") and sitting_plan.txt:113 ("senza nessun record tra loro").

**Problem.** In a hash log, `[BH]`/`[BI]`/`[BF]` lines (ADR-0070 calls them "the record") stream between every pair of status lines. A literal reading never finds an idle drain, so a healthy boot 2 would read INVALID.

**Fix:**
- write "no `[USBH]` ring record (epst aside)" in both texts;
- add an injection: a drained H+U log with `[BH]`/`[BI]` lines between the status lines reads idle;
- require the synthetic healthy logs of both boots to be drain-faithful, re-flowed through the 16-record/512-byte drain. This is R0576's `blind_review_s4` BLOCKER-1 lesson, where `inject_s4.py:163` emitted records at event time.

### C-7: Which inherited rows read boot 2 is not specified

**Where:** DS-11.1 to 11.3 (spec:366-383).

**Problem.** The text says boot 1 is read with `read_boot()` and boot 2 with "the hash rows and the Oracle row". The table at spec:342-357 also applies the keyboard, Competition Pro, receiver, TORN, stk and drain rows to boot 2.

The H status line carries `lead_min_us` and `ratio=` (`r0572_c2b_h_wb13.log`: `ratio=100 ... lead_min_us=1316`). So an unfiltered `read_boot()` would evaluate rule L on a hash image, against R-DM-PROBE-L and DS-9.2. It would also evaluate the swap/reset/menu rows, the flip-mbox WARNING and R0572's drive rows.

**Fix.**
1. For boot 2, list the rows applied and the rows removed by name: rule L, swaps, resets, menu, flip-mbox, KEPT-WARNING and the unplug count (boot 2 expects px_mount - px_unmount = 1).
2. Place U-IDLE, the Oracle-coverage INVALID, DAMAGED-below-coverage and REFUSED in DS-11.2(5)'s order.
3. Build the T-READ3 healthy boot-2 log from a real H status line, with the ` usb:` field spliced where main.c:2868-2870 prints it (after ` vs: off`, before ` aw:`).

### C-8: A USB keyboard that cannot drive the menu (HP2's subject) reads INVALID, never FAIL

**Where:** sitting_plan.txt:74 (q4 "no: NON VALE: e' il dischetto o l'ordine, non la tastiera") and spec:345 (the menu row: "FAIL MENU-REFUSED / INVALID order").

**Problem.** If F12, F1, Up/Down or Enter from the wire do not reach the menu, there is no `[R0564] menu opened` or `disk change requested` line, and q4 is "no". The result is INVALID twice. HP2 is a criterion (spec:404) but has no FAIL path. A broken board cannot PASS here, but it is mislabelled.

**Fix:**
- add the positive question "premendo F12 il menu si e' aperto";
- a "no" there, together with no `menu opened` line in the log, is FAIL MENU-KEYS;
- q4/q11 stay INVALID only when the menu lines are present and the name or order is wrong.

### C-9: The RP2040 image's provenance in delivery

**Where:** DS-4.2 and DS-6.2 (spec:131-134, 230-236) and sitting_plan.txt:63.

**Assessment.** The bytes argument is sound. It follows R0572's own precedent: its freeze checked that the same recipe named r0571-f differed in one byte. D2 a is satisfied only by the r0575-f name.

**Problem.** The freeze then puts those bytes into a new file, `kernel8-r0577-rp2040.img`, whose banner says `r0575-f`. That contradicts R0460's rule that the banner names "what the operator will call the file" (CMakeLists.txt:392-398). Two folders with the same sha256 would then carry different names. Any future reader of a rollback boot must also expect `r0575-f`. The name `kernel8-r0577-rp2040/` is also used twice: once for the T-DELIVER build and once for the freeze copy.

**Fix (narrowest):**
- deliver the RP2040 image as the existing, unchanged `kernel8-r0575-shipped/` folder;
- CLAUDE.md item 1 names it "the RP2040 image (854bb47b)";
- T-RP keeps proving that the P6 tree rebuilds it;
- if a new folder is kept instead, its config.txt comment and R-RP-NAME say, verbatim, that the banner reads r0575-f.

### C-10: Two gaps in the H+U configuration's checks

**W+U is admitted without a word.** DS-5.2's new R0568-2 admits `BOARD_HASH + SMP_CORES + CORES_FORCE_WAIT + USB` (W with the host). No refusal fires: refusal (10) needs the hash, and refusal (16) is about the flip core. State whether it is allowed or refused, and add the row to T-HU-REFUSALS (DS-8.3).

**T-HU-ELF misses core 0's side.** DS-8.4 covers core 3 (part (A)). It omits `check_usbh_structure.sh --elf` (g) on the H+U ELF. That check verifies that core 0's per-line roots reach no usbh_/usb0_ function, and that `usb0_status_field` is reached only from `ks_on_status`, now through the no-flip branch. Add it.

## NOTES

**N-1 (rule L, Q6).** The evidence makes a PASS likely, but it is selective.
- R0572's sitting read the drives F at **-2,375 us** worst (75 windows; `gate5_freeze.txt:44`). That is the worst figure of the drives family; cite it beside -1,805/-1,795/-1,898. The margin is still about 2.6 ms.
- The pair's layout is new: .bss grows from 18.5 to 19.4 MB. The R0559 class of failure (a loop split, -28 to -37 ms) is guarded by `check_audio_loop_split.sh`, which now builds the pair. Record its LS1-LS4 on the pair in `gate3_record.txt`.
- The failure path is defined: FAIL RULE-L means a corrective release and no switch. The 30-second window matches R0576's.

**N-2.** spec:356 says "R0572's c2b read 27,280 fields in a run of about four minutes". Its status lines read `ratio=100`, and 27,280 fields at 50 Hz is about 9.1 minutes. The hash image is paced to real time, so "a minute" gives about 3,000 fields with no margin. After B-1's fix, use 2,500 fields or a 90-second quiet phase.

**N-3.** DS-5.7's "every H since" is evidence without input: R0572 c2 and c2b and R0565 c2 all had `script 0 events`. Say so. R0564's c3 H boot (190 key lines, UART) is the only cores-hash comparison with input.

**N-4.** DS-3.3 says "-DAMINDS_USB_KBD=OFF leaves the host alone (the USB-host image of R0568)". It now also carries the drives, so it is not R0568's image.

**N-5.** The comment at smp_entry.S:252-253 ("AMINDS_SMP_BARRIER is refused with AMINDS_FLIP_CORE, so never with this") rests on a false premise in H+U. The conclusion still holds, through refusal (2). The file is not to be edited, so record it in A6.3.

**N-6.** A build directory configured before P6 keeps `AMINDS_USB_HOST=OFF` and silently builds the RP2040 image. The fresh-directory rule covers this; say so in the new CMake comment.

**N-7.** DS-4.6 says the strict check's base "may be the RP2040 image's". DS-9.5 says the base moves to the pair at the freeze. Say which one governs after the freeze. Note also that nothing then guards the RP2040 image's structure; that is R-RP-NAME's trigger.

**N-8.** In the Release Document, the pair's size is 1,132,404 B in the findings and 1,132,396 B in the spec and probe. Its Gates table still says Gate 0 "his answers pending".

**N-9.** In a hash image the UART ring is busier; c2b shows `tx_max_fill=4096` and `tx_stalls=3583` during boot. That makes `read_s4.py`'s residual more likely: a drain that finds less than 1,024 bytes free prints nothing and looks idle. Gate 3 should quantify it.

**N-10 (A-F, Q3).** What I confirmed:
- (A) the probe's output shows 23 [PASS] on the H+U ELF;
- (B) the record fires at the port's pop, after the bridge;
- (D) the strict check H vs H+U reads PASS;
- (E) holds: the UART wait hook `hal_wait_cb` (main.c:426-430) does not call `bh_drain`, so `[USBH]` prints cannot split a `[BH]`/`[BI]` line;
- no interrupts: INTE=0 and IMAN.IE=0 (`usb_xhci.c:730-755`).

(C) is sound as an argument class: core 3 adds timing to cores 0 and 1 only, the same class as W's delays, and the input's entry point is recorded. (F) is a sample, not a proof: one 10-minute boot. That is acceptable as acceptance; R-HU-DMA stays as a watch. Also, H+U runs core 3 without core 2, so the shipped mix of two workers is never hashed. That is D15.3's design; state it.

**N-11.** The questions are all positive. h7 is compound, which is acceptable because either "no" means INVALID. Boot 1 has no question for step h; LOG-NOT-DRAINED from the log decides that, which is consistent. "FAIL before INVALID", the cut last line (including a cut `[BH]` tail, which `board_compare` already reports as "cut tail, not compared"), TORN-DENSE and rates from `ratio=` are carried correctly, subject to C-6 and C-7.

**N-12.** R0568-4's new form admits the keyboard-alone hash image. That is consistent with alternative (c).
