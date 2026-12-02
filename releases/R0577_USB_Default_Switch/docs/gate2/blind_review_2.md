# R0577 Gate 2: blind narrow re-review 2 (Opus 5.5)

VERDICT: PASS WITH CONDITIONS. Revision 2 closes B-1 and C-1..C-10 in substance. Four conditions remain (C-1..C-4), each a narrow textual fix that needs no re-review of the design.
- C-1 and C-4 can make a healthy boot 2 read INVALID, or let the reader drift from its own row list, if Gate 3 implements the text literally.
- C-2 is a false factual premise in text he would ratify, about what the quiet phase separates.
- C-3 is a false identity statement introduced by C-2 (c)'s fix.

None needs his decision.

## Reviewer's statement

**Model.** Opus 5.5. The review was blind and narrow: it read only what changed between 50925d2a and c5b00c1d. I worked read-only in `/home/francesco/aminds-build/r0577-gate0-wt` (branch r0577-gate0, head c5b00c1d). Nothing was edited, committed or pushed, and the board was not touched.

**What I read.**
- `git diff 50925d2a..c5b00c1d`, in full for the release folder.
- `docs/gate2/blind_review_1.md` and `docs/gate2/response_1.md`.
- The probes in `response_1_probes/`: README, log_facts, s_cw_probe.py and its output, rev2_scratch.diff, cfg_probe_rev2.sh and its output, and the checks_output.txt lines for R8/B11/B12.
- Spec revision 2: the change list, sections 2-5, 7-16, 18 and 19.
- The three ADR drafts (draft 2) and sitting_plan.txt revision 2.
- The firmware behind the `[BI]` printers and the mechanism text:
  - `src/hal/am_input_record.c:118-171`, the format and the domain;
  - `src/hal/am_input_port.c:310-367`, port_key/port_reset/port_pointing (every pop recorded);
  - `src/hal/am_input_bridge.c:100-170`;
  - `src/hal/usbhid/am_kbd_state.c` and `usbhid/am_mouse_report.c`, the floor at :128-140;
  - `src/hal/rpi4/usb_ptr.c:150-215`, `:370-410` and `:712-748`, the mounts, the floor and the repeat (with P.first);
  - `src/hal/rpi4/kbd_input.c:140-240`, g_wire_live, the record sink and its bind;
  - `main.c:2790-2820`, the init order;
  - `main.c:3320-3330` and `:1955-1963`, the DF0 and df1 request lines;
  - `main.c:3949-4024`, the menu opens with no refusal path;
  - `board_hash.h`, the drop rule (DAMAGED, not divergent);
  - `tools/refexport/refexport.h:20-31`, which replays `key status` and `pad status`.
- The readers:
  - R0574 `read_s3b.py`: every row name, and :399-445, :474, :534-581 and :584-596;
  - R0576 `read_s4.py:290-335`, RING_NAMES and drain_idle;
  - R0572 `read_sitting_r0572.py`: the row names.
- `tests/check_cores_default.sh` CD7 (:526-573).
- `src/hal/rpi4/CMakeLists.txt`: :255-262, :280-316, :340-362, :754, :765-777.
- ADR-0086 A5.8 (`docs/adr/0086-disk-menu.md:256`, :1012) and ADR-0091 A1.3 (:272).
- R0575 `gate5_freeze.txt:40-43`.
- Board logs, read-only:
  - `/home/francesco/projects/Aminds/logs/r0576_s4_f.log` and `r0574_s3b_f.log`, the status lines from t=5 s to t=15 s and the `[USBH]` record kinds;
  - the delivery directory's `kernel8-r0575-shipped/` and `kernel8-r0575-f/` (sha256 only).

**What I ran.** Everything ran in `/home/francesco/aminds-build/r0577-gate2b-scratch/`.
- **The tree.** `gtree/` is a `git clone --shared` of the worktree at c5b00c1d, with the Gate 1 probe's `cmake_scratch.diff` and `main_scratch.diff` and the response's `rev2_scratch.diff` applied. That is the revision-2 CMake design (the term AMINDS_FLIP_CUT and R0568-4's forced-wait term), plus the main.c call.
- **The two rejected rows (C-4).** `tests/check_smp_release.sh` and `tests/check_smp_barrier.sh` ran on gtree under `flock -x .timing.lock nice -n 19` (`smp_release.out`, `smp_barrier.out`). Results:
  - R8: PASS (rc 0);
  - B12: PASS;
  - B11: FAIL "src/hal/rpi4/main.c ... src/hal/rpi4/CMakeLists.txt: R0539's declared hunks do not reverse-apply" (rc 1), as section 7 item 16 says.
- **S's closed world (DS-3.9).** I ran the response's `s_cw_probe.py` on gtree's CMakeLists: 32 inputs, 18 terms, 14 exempt, none unclassified, none stale.
- **My own sweep of S's identifiers.** `all_ids.txt` lists 43 AMINDS_* identifiers. The 11 that are not inputs are:
  - KS_SIZE, KS_SHA256 and KS_HEADER, set internally;
  - ROOT, SRC and OUT;
  - IMAGE_CONFIG (the frozen string);
  - LAYOUT_PIN and KICKSTART, which are compile definitions;
  - GIT_EXECUTABLE (find_program);
  - the header guard HAL_RPI4_KICKSTART_IMAGE_H.

  None is a configuration input, so 32 is complete.
- **The exemption reasons.** I checked them against the file:
  - AMINDS_SMP: refusal (14) at :765 and the cores default at :282;
  - AMINDS_SMP_CORES: refusal (15) at :768 and the flip default at :305-307;
  - the K dependents;
  - the name strings and parameters, as CD7 states them.

  All hold.

## Scope check, item by item

| item | closed? | how verified |
|---|---|---|
| B-1 (DS-5.12, 5.13, 10.9, 11.2 (8), 11.4 (a), A6.6 (F), plan) | yes, subject to C-1 | The kinds match the printers exactly (`am_input_record.c:151-170`). `unsupported` is the only "other form" (out of domain or AM_INREC_OTHER) and ends Q conservatively. The floor emits `mouse btn <held buttons>` (am_mouse_report.c:138-139), so it is `mouse btn 0` only while no button is held. The repeat is always `DEV_STATUS(ATTACHED)` = `pad status 1` (usb_ptr.c:744). The pad's mount is `pad status 3` (:188), sent once for the first pad. The keyboard's is `key status 1` (am_kbd_state.c:27). The pad's SW_STATE is sent only on a change from pd_sent=0 (usb_ptr.c:124-140). So an idle Competition Pro makes no `[BI]` line: S4 shows `pd: chg=0` for minutes. Mount frames published before `kbd_input_init` wait in the 512-byte wire ring (kbd_input.c:144-147). The record sink is bound right after it (main.c:2790, :2819), so the mount lines reach the record at the first boundaries. The host replays both status kinds (refexport.h:20-31). No input line is misclassified as idle in a way that moves Q's end or the coverage: `mouse btn 0` and `joy sw 0` releases always follow a user line. A held button's floor lines are user-kind `mouse btn 1`; that only inflates M's count. A healthy boot 2 reads PASS under the intended reading. Under one literal reading it reads INVALID twice: see C-1. |
| C-1 | yes | section 7 item 15 |
| C-2 (a)-(d) | yes, but (c)'s new sentence is false: C-3 | rev2_scratch.diff; S-CW re-run above |
| C-3 | yes | B11 FAIL on main.c with the call, re-run above; section 2 and item 2 now carry main.c |
| C-4 | yes; the R8/B12 rejection is CORRECT | R8 compares mmu.c, mmu.h, boot.S, link.ld and uart0.c/.h (check_smp_release.sh:681-704). B12 compares the untouched set plus config.txt, smp_layout.h and substrate_probe.* (check_smp_barrier.sh:968-1160). R0577 edits none of them (DS-1.3, section 2). Both PASS on the revision-2 design tree (my run). |
| C-5 | the rename and "neither row clears core 3" are right; the premise added to support them is false: C-2 | S4 and S3b logs |
| C-6 | yes | DS-11.2 (2) and the plan's row :125 say what `read_s4.py:301-333` does. Between the two status lines no ring record of any kind may appear, epst included, as the code requires. `[BH]`/`[BI]`/`[BF]` do not match `RING`. |
| C-7 | mostly; the list is incomplete: C-4 | RULE-L is removed by name (DS-9.2, DS-11.5) and injected (DS-11.4 (d)). The boot-1-path reason is verified (read_s3b.py:417-419). |
| C-8 | yes | All 16 + 7 questions are positive. q3 and q5 are new. A healthy board cannot FAIL MENU-KEYS, MENU-NO-CHOICE or RESET-KEYS: the menu opens on F12 with no refusal path (main.c:3949-3987); the plan closes the menu by Enter, never by F12 (plan :39, :42); the reset combo fires once per hold, order-independent (am_kbd_state.c:57-65). |
| C-9 | yes (decision sound; one reason overstated: N-3) | DS-4.2, DS-6.2, A6.4, plan :67-68 |
| C-10 | yes | W+U refused by R0568-4's new term (cfg_probe_rev2_output.txt). Refusal (10) at :754 confirms W always has the hash, so the term covers every W. (g) is added to DS-8.4. |

## BLOCKERS

None.

## CONDITIONS

### C-1: The mouse's mount line has the same text as the repeat; "the LAST of the three mount lines" is undefined for it

**Where:**
- `specs/usb_default_switch.md:302-303`: "THE QUIET LENGTH is the number of fields from the LAST of the three mount lines to the first user-kind line";
- `:304-305` (MOUNT-RECORD "each once", with the information clause naming only `key status 1` and `pad status 3`);
- `:313-315` (DS-5.13 (ii));
- the DS-10.9 coverage row;
- `sitting_plan.txt:119-120`.

**Problem.** The mouse's mount line `pad status 1` (usb_ptr.c:387) and the repeat (usb_ptr.c:744) print identically (`am_input_record.c:170`). The repeat runs about once a second until the first user line. Consider a reader that takes, for each mount text, its last occurrence before the first user line, the natural reading of "the last of the three mount lines". It measures a quiet length of at most about 50 fields, and a healthy boot 2 reads INVALID ORACLE-COVERAGE twice and goes to him.

There is also a second effect. MOUNT-RECORD cannot see a lost mouse mount line: the first repeat, one second later, satisfies "`pad status 1` in the record". So the input-path defect the row exists for is masked for the mouse.

MD-R1 will not catch either problem if the synthetic log and the reader share the reading.

**Narrowest fix:**
1. In DS-5.12, define the mouse's mount line as the FIRST `pad status 1` of the record. It must precede the first `mouse btn` line of any n. The floor and the repeat start one period after a mount (`usb_ptr.c:716-720`, P.first), and a mount is published before the pipes are armed (`:376-393`), so nothing `mouse`-kind can precede it.
2. Define each mount line as the first occurrence of its text.
3. Measure the quiet length from the latest of those three first occurrences.
4. MOUNT-RECORD: the mouse's mount line is absent if no `pad status 1` precedes the first `mouse btn` line.
5. Add two T-READ3 injections:
   - (a) the healthy log with repeats up to the first user line reads PASS, with the quiet length measured from the first `pad status 1`;
   - (b) the first `pad status 1` removed while the counters show the mouse mounted reads FAIL MOUNT-RECORD.

### C-2: "With the devices idle ... no report reaches usbh_dma" is false for the Competition Pro; phase Q does carry report DMA

**Where:**
- `specs/usb_default_switch.md:285-288` (DS-5.11: "with the devices idle their interrupt endpoints are answered NAK inside the controller, so no report reaches usbh_dma and no transfer event is written; report DMA and event-ring writes happen when reports arrive, in phases T, M and J ... separates ONLY a perturbation PRESENT WITHOUT REPORT TRAFFIC");
- `:319-325` (the PERTURBED suspects; AFTER-INPUT);
- `docs/adr_0090_a6_draft.txt:67-72` (A6.6 (F): "report DMA and event writes happen only when reports arrive");
- `sitting_plan.txt:122`;
- `docs/gate2/response_1.md`, C-5 "verified".

**Board fact.** On the same devices and sockets as boot 2, the Competition Pro reports continuously at about 122 reports a second while untouched:
- `r0576_s4_f.log`: `pd: rep=609 chg=0` at t=5 s, 1219 at t=10 s and 1830 at t=15 s;
- the xHCI's per-slot event counter `x=...,3:609` / `3:1219` / `3:1830` (slot 3 = vid 0x0079, the pad);
- with `kb: rep=0` and `pt: rep=0` throughout;
- `r0574_s3b_f.log` is the same: `pd: rep=610/1220/1831 chg=0`, `x=...,3:610/1220/1831`.

Only the keyboard and the mouse NAK when idle. So report DMA into usbh_dma and transfer events run through the whole of Q, about 6,000 by the end of a 50-second quiet length.

**Consequences.**
- Neither FAIL row wrongly clears core 3. The rows themselves are not misleading about clearing.
- The argument text is wrong about what Q covers. Q in fact also tests a perturbation coupled to report traffic, the pad's. AFTER-INPUT then leaves unseparated only the keyboard's and the mouse's report traffic and the guest's response to input.
- The PERTURBED row's list of suspects omits report DMA, the residue (i) itself.
- He would ratify a false mechanism.

**Narrowest fix:**
- In DS-5.11, A6.6 (F) and the plan's row :122, replace the NAK sentence with the board fact and its citation (S4/S3b status lines; usb_ptr.c:124-140: no SW_STATE without a change, hence no `[BI]`).
- Restate what Q contains: core 3's presence, enumeration DMA, the idle events, and the pad's continuous report DMA and transfer events. State what it does not contain: the keyboard's and the mouse's report DMA, and the input's effect.
- Add "the pad's report DMA" to PERTURBED's suspects.
- Keep "neither FAIL row clears core 3" and AFTER-INPUT's "not separated" as they are.
- In `response_1.md`'s C-5 row, the word "verified" should cite the logs, or be dropped.

### C-3: "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is R0569's image, byte for byte" is false since R0575

**Where:**
- `docs/adr_0091_a2_draft.txt:16-20` (A2.3, "A1.3 then reads ...");
- `specs/usb_default_switch.md:98` (section 2 (d): the new :353 comment);
- `:159` (DS-3.5, "The UART image without the drives (R0569's)");
- `:164-166` (DS-3.6);
- `:433` (DS-8.2, "R0569's image as ...");
- AT-3;
- section 18 row 5b (`:697`).

**Problem.** ADR-0086 A5.8 (R0575, RATIFIED and FROZEN) says: "The literal identity of an AMINDS_EXT_DRIVES=OFF build with the R0569 image ... holds up to R0572's commit; from R0575 an EXT=OFF build carries the frame and 78 columns" (`docs/adr/0086-disk-menu.md:256`, `:1012`). R0575's freeze says the same: "An AMINDS_EXT_DRIVES=OFF build is no longer the R0569 image" (`releases/R0575_Menu_Frame/docs/gate5_freeze.txt:42-43`).

On the P6 tree, `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` is the drive-less form of the RP2040 image (r0575's), not kernel8-r0569-shipped.img (daf1645b...). The amendment would put a false identity statement into ADR-0091 and into a source comment.

T-ID's actual comparison (== B's `-DAMINDS_EXT_DRIVES=OFF`) is right; only the label is wrong.

**Narrowest fix:** in every place above, replace "R0569's image, byte for byte" with: "the base's drive-less UART image, byte for byte (T-ID: == B's -DAMINDS_EXT_DRIVES=OFF); the literal identity with kernel8-r0569-shipped.img ended at R0575 (ADR-0086 A5.8)".

The option's description string at `CMakeLists.txt:361` ("OFF = today's image byte for byte") should be brought to the same words in section 2 (d).

### C-4: DS-11.5's "by name" lists miss rows the boot-1 path raises

**Where:** `specs/usb_default_switch.md:589-599`.

**Rows of the private instance's boot-1 path that are in neither KEPT nor REMOVED.**
- From read_s3b.py:
  - USB-START (`:444`, FAIL when `boot start` is not `=1`; the list names NO-USB-BOOT, the INVALID at `:428`, but not this FAIL);
  - NO-REPORT (`:474`);
  - NOTE-PTT and NOTE-PTSTAGE (`:534`, `:536`);
  - HP2 (`:581`, FAIL: the Competition Pro switched identity, vid 0x0738). This one matters on boot 2: the same pad is attached.
- From R0572's `read_sitting_r0572.py`:
  - SD-ERROR, WRONG-CARD, COPY-CARD-ERROR and MENU-REFUSED;
  - its own Oracle rows COMPARE-FAIL, COMPARE-REFUSED and CAPTURE-DAMAGED. If they are loaded, they must be removed for boot 2, whose Oracle row is R0577's DS-5.13.

**A gap in the KEPT list.** It keeps MOUSE-NOT-MOVED and PAD-NOT-MOVED. These are INVALIDs driven by R0574's answers a11/a12 (read_s3b.py:676-680), but the ANSWER-* mapping is removed, and nothing says which h-answer feeds them.

**Narrowest fix.**
- Add each name to KEPT or REMOVED with its reason.
- State that MOUSE-NOT-MOVED reads h6 and PAD-NOT-MOVED reads h7.
- T-READ3 keeps "a row per name", so the list must be the complete set of row names the loaded modules can raise.

## NOTES

**N-1 (C-4 rejection).** Verified. On the revision-2 design tree R8 and B12 PASS and B11 FAILs on both files. This matches section 7 items 16 and 22.

**N-2 (DS-3.9 S-CW).** Verified independently: 32 inputs, 18 terms, 14 exemptions, none unclassified or stale. The 11 other AMINDS_* identifiers are internal (see the statement). The reasons for AMINDS_SMP and AMINDS_SMP_CORES hold through refusals (14) and (15) and the flip default (CMakeLists.txt:305-307, :765, :768).

**N-3 (DS-4.2 reason (2), A6.4, section 15 R-RP-IMAGE).** The delivery decision is sound. Two of the reasons given for it are not:
- "One sha256, one name" is contradicted by the delivery directory itself. `kernel8-r0575-f/kernel8-r0575-f.img` already holds sha256 854bb47b..., the same bytes as `kernel8-r0575-shipped.img`. DS-6.2 also keeps `kernel8-r0577-f/` beside `kernel8-r0577-shipped/`, again the same bytes.
- "Its banner name r0575-f matches the file's name" is not literal. The banner is r0575-f and the file is kernel8-r0575-shipped.img: the release matches and the role differs, as for every shipped folder since R0575.

Reword the reasons as "no NEW name for these bytes"; reason (3), his D2 a, is enough.

**N-4 (quiet-length margin).** The bound of 2,500 fields rests on his "minute". Spooky Town's S2 hash capture ran at ratio 85-100. Plan :55 should say "ASPETTA ALMENO UN MINUTO (guarda l'orologio)", as boot 1 step h does. Otherwise a quick Shell boot and a short minute land near the bound, which gives INVALID, not FAIL.

**N-5.** An optical mouse's drift, or a bumped desk, in Q makes a user-kind `mouse dx/dy` line. That ends Q early, which gives INVALID, not FAIL. One sentence in step a: "non toccare il tavolo".

**N-6.** DS-11.4 at `specs/usb_default_switch.md:581` (the revision-1 text) still lists the Oracle fixture outcomes as "PASS, PERTURBED, INPUT-PATH, DAMAGED, REFUSED". Rename it AFTER-INPUT so that T-READ3's fixture names match DS-5.13. DS-11.4 (a) already uses the new name.

**N-7.** MENU-NO-CHOICE maps "the `menu opened` of steps b, e, f" by order. An extra F12 shifts the mapping. Have the reader anchor each step on its own lines instead: DF0's `[R0479] disk change requested:` (main.c:3328) against DF1's `[R0479] df1 disk change requested:` (main.c:3325 with ks_xd_tag). This changes no verdict on a healthy run.

**N-8.** In H+U the mount frames wait in the wire ring until `kbd_input_init`. The pre-init stall is reported as information (read_s3b.py:702-704). The pad's mount DEV_STATUS can be dropped only if the ring is full at E16, and that is a FAIL through `pd_drop` (DS-10.9), not a silent MOUNT-RECORD. S3b and S4 show `pd drop=0` and `kbd_present=true` from t=5 s. No change is needed.

**N-9.** The positive form, the FAIL rows and the healthy-board check of boot 1's questions are all clean (see the C-8 row above). h7 remains compound, which is acceptable as before.
