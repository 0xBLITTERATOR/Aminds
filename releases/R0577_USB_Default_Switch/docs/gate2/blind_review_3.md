# R0577 Gate 2: blind narrow re-review 3 (Opus 5.5)

VERDICT: PASS WITH CONDITIONS. Revision 2a closes C2-1..C2-4 in substance, and the accepted notes N2-3..N2-7 are applied. Six narrow textual conditions remain (C-1..C-6). Three are places the 2a fix did not reach (C-1, C-3, C-4). Three are new defects introduced by the 2a text (C-2, C-5, C-6):
- C-5 can make a healthy boot 1 read FAIL.
- C-2 states a separation that the boot does not have, in text he would ratify.

No design change is needed, none needs his decision, and none needs a further blind round. The author can apply them and record them in a response.

## Reviewer's statement

**Model.** Opus 5.5 (claude-opus-5-5). The review was blind and narrow: only `git diff bfad90de..168a5a75` and what it cites. I worked read-only in `/home/francesco/aminds-build/r0577-gate0-wt` (branch r0577-gate0, head 168a5a75). Nothing was edited, committed or pushed, and the board was not touched.

**What I read.**
- The diff in full: spec revision 2a, the ADR-0090 A6 and ADR-0091 A2 drafts 2a, sitting_plan.txt revision 2a, and the Release Document's status line.
- `docs/gate2/blind_review_2.md` and `docs/gate2/response_2.md`.
- The firmware behind the mount-line definitions:
  - `src/hal/rpi4/usb_ptr.c`:
    - :120-145, the pad's publish only on a change;
    - :147-196, the pad's mount `SWITCH|ATTACHED` = `pad status 3`;
    - :374-411, the mouse's mount `DEV_ATTACHED` = `pad status 1` at :387, with P.first set;
    - :413-447, the detaches `pad status 0` / `pad status 2`;
    - :555-566;
    - :710-748, P.first, the floor, and the repeat `pad status 1` at :744.
  - `src/hal/usbhid/am_mouse_report.c:128-140`: the floor always emits `mouse btn <buttons>`.
  - `src/hal/usbhid/am_kbd_state.c:25-33` with `src/hal/rpi4/usb_kbd.c:229,247`: `key status 1` / `0`.
  - `include/aminds/am_packet.h:43-50`, the status bits.
  - `src/hal/am_input_record.c:118-171`, the printer: `pad status <b>`, `key status <a>`.
  - `src/hal/am_input_bridge.c:40-170`: the gap rule's clear_pointing, and DEV_STATUS passed through.
  - `src/hal/am_input_port.c:1-370`: the FIFO queue, CAP 4096, the recovery order TAKE_BTN/TAKE_SW/TAKE_DEV, and port_record on every pop.
  - `src/hal/rpi4/kbd_input.c:130-245`: g_wire_live and the record sink.
- `src/hal/rpi4/main.c`:
  - :1950-1962, ks_xd_tag;
  - :3315-3331, the DF0/DF1 request lines.
- `src/hal/rpi4/CMakeLists.txt`:
  - :340-361, the :353 comment and the :361 description;
  - :402ff, `_img_cfg`, which carries values, not docstrings.
- `releases/R0572_External_Drives_Menu/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`.
- The three readers, in full where it matters:
  - R0574 `read_s3b.py`: :160-210, :395-545, :575-600 and :664-800, the verdict order;
  - R0576 `read_s4.py`: :395-600;
  - R0572 `read_sitting_r0572.py`: all 157 lines.
- Board logs, read with `grep -a` only:
  - `logs/r0576_s4_f.log` and `logs/r0574_s3b_f.log`: the status lines from t=5 s to t=25 s and the `[USBH] dev` records;
  - `logs/spooky_h.log`: the order of the first `[BI]` lines in S2.

**What I ran.** Everything ran in `/home/francesco/aminds-build/r0577-gate2c-scratch/`.
- `names.py` collects every quoted upper-case name in the three readers and compares it with DS-11.5's text, in both directions.
- A second pass looks for names that appear in both DS-11.5's REMOVED and KEPT lists.

Results:
- Every raisable row name is named, or covered by a family or range: IP1-IP10b, IPX1-IPX5, ANSWER-*, the HP labels, the verdict labels, and why-text tokens (FP35, R0562, DAMAGE).
- DS-11.5 names no row that does not exist.
- One name is both REMOVED and KEPT: WRONG-DISKETTE (C-4).

## Scope check, item by item

| item | closed? | how verified |
|---|---|---|
| C2-1 (mount lines) | yes in DS-5.12, DS-5.13 (ii), DS-10.9 and the plan; NOT in four other places (C-1) | `pad status 1` has exactly one producer, the mouse: the mount at usb_ptr.c:387 and the repeat at :744. The pad prints 3 (attach), 2 (detach) and 6 (unsupported); the mouse's detach prints 0. The keyboard's `key status 1` comes only from usb_kbd.c:229. The mouse's mount is staged before any mouse-kind frame (:376-393; the floor and the repeat start one period after P.first, :716-722). The wire, the bridge and the port are FIFO (port CAP 4096), so on a healthy board the first `pad status 1` precedes the first `mouse btn`. Two paths can put a `mouse btn 0` first: the bridge's gap rule (am_input_bridge.c:85-99, clear_pointing) and the port's recovery (am_input_port.c TAKE_BTN). Both are already FAILs (kbd_seq_gaps in IP4; a refused port), so neither can fail a healthy board (N-1). For a late enumeration or a re-enumeration in Q, the "first occurrence" definition measures from the earliest mount of each device, which is what the quiet length means. A re-mount's `pad status 1` is labelled "repeat", which is information only. A healthy boot 2 does not read INVALID under 2a's definition. Injection (f1) pins the definition against a last-occurrence reader. |
| C2-2 (pad traffic in Q) | the board fact is right; the conclusion drawn from it overreaches (C-2) | S4: `pd: rep=609/1219/1830/2442/3053 chg=0`, `x=0:4,1:0,2:0,3:609...3053`, `kb: rep=0`, `pt: rep=0`. S3b: 610/1220/1831/2442/3052, likewise. Slot 3 = `vid=0x0079 pid=0x181c` in both logs' `[USBH] dev` records. The publish happens only on a change (usb_ptr.c:131-133 and :563). PERTURBED's suspect list is now right. |
| C2-3 (relabel) | yes in every place the review listed; MISSED in ADR-0090 A6.1 item 3 (C-3) | The :361 claim is right: line 361 reads "OFF = today's image byte for byte". The description string is not in `_img_cfg`, and R0577's declared patch is cut from the edit (section 16.2), so bringing it to the same words changes no image and no frozen view. |
| C2-4 (DS-11.5) | yes, complete by name; one name sits on both lists (C-4); MOUSE-NOT-MOVED's mapping needs one sentence (N-3) | names.py above. R0572's reader in its boot-4 form checks the same head facts that H+U's boot 2 has: board-hash=on, ext-drives=on, `external=1 profile=a500_pal_df1`, DF1's power-on line, and `[BM] df1 medium_id` (read_sitting_r0572.py:57-96). |
| N2-3 | yes | DS-4.2, R-RP-IMAGE and A6.4 are reworded. |
| N2-4, N2-5 | yes; the consequence sentence is overstated (C-6) | Plan step a and DS-10.5. |
| N2-6 | yes | DS-11.4 now says AFTER-INPUT. |
| N2-7 | the line texts are right; the new anchoring makes an operator's wrong choice a FAIL (C-5) | main.c:3324-3331: with AM_EXT_DRIVES, `ks_xd_tag("\n[R0479] ", unit)` then `disk change requested: <name>`. ks_xd_tag (main.c:1953-1961) prints `df<K> ` only for unit >= 1. So DF0's line is `[R0479] disk change requested: <name>` and DF1's is `[R0479] df1 disk change requested: <name>`. Both texts are confirmed. |

## BLOCKERS

None.

## CONDITIONS

### C-1: "the last mount line" survives in four clauses the reader and the injections are written from

**Where:** `specs/usb_default_switch.md`:
- :481-482 (DS-8.9 MD-R2: "moved before the 2,500th field after the last mount line");
- :603 (DS-11.2 (8), the reader's own rule list: "the quiet length from the last mount line");
- :609 (DS-11.4 (a), MD-R1/MD-R2: "3,000 fields after the last mount line ... 2,000 fields after it");
- :762 (section 19 item (5): "the quiet length >= 2,500 fields from the last mount line").

**Problem.** C2-1 defined the quiet length from the LATEST of the three mount lines' FIRST occurrences, and fixed DS-5.12, DS-5.13 (ii), DS-10.5, DS-10.9 and the plan. The four clauses above still carry the phrase C2-1 found undefined. DS-11.2 (8) is the list Gate 3 writes read_s3.py from. MD-R1/MD-R2 are the clauses Gate 3 writes the synthetic log from. Under the repeat, "the last mount line" read literally is the last `pad status 1` before the first key, so MD-R2's "2,000 fields after it" means nothing. Injection (f1) would catch a last-occurrence reader. The generator, however, would still be specified by the undefined phrase.

**Narrowest fix.** At the four places, replace "the last mount line" with "the latest of the three mount lines' first occurrences (DS-5.12)".

### C-2: AFTER-INPUT and DS-5.11 now claim that phase Q separates the pad's traffic and core 3's presence; it separates only what diverges within Q

**Where:**
- `specs/usb_default_switch.md:307-309` (DS-5.11: "separates a perturbation present WITHOUT a hand (including one coupled to the pad's report traffic ...) ...; what it leaves UNSEPARATED is a perturbation coupled to the KEYBOARD'S or the MOUSE'S report traffic");
- `:346-347` (AFTER-INPUT: "OR A PERTURBATION COUPLED TO THE KEYBOARD'S OR THE MOUSE'S REPORT TRAFFIC (the pad's was already present in Q)");
- `:675-676` (HP4);
- `docs/adr_0090_a6_draft.txt:75-76` (A6.6 (F));
- `docs/gate1/sitting_plan.txt:125` ("quelli del joystick c'erano gia' nella fase quieta").

**Problem.** The board fact is right. The inference drawn from it is not. Q is about 60-90 s of a boot whose compared part runs on for several more minutes, and the pad reports at about 122 a second throughout: about 7,000-11,000 transfers in Q and several times that after it. A perturbation that occurs with some small probability per transfer is more likely to diverge first after the first user event, simply because that part is longer. The same holds for any rare effect of core 3's presence or memory traffic, residue (ii). The boot is one sample (DS-5.11). AFTER-INPUT therefore cannot exclude the pad's report traffic or core 3's presence. A clean Q exonerates only a perturbation that would show within Q's length.

The verdicts are unaffected: "NEITHER FAIL ROW CLEARS CORE 3" and AFTER-INPUT's "NOT CONFIRMED and NOT CLEARED" stand. But the suspect list a corrective release starts from now omits the pad and core 3's presence, and he would ratify that mechanism. Revision 2 said "coupled to report traffic" and so included the pad. 2a narrowed it, following blind_review_2's own wording ("AFTER-INPUT then leaves unseparated only the keyboard's and the mouse's report traffic"), and that wording was wrong.

**Narrowest fix.**
- DS-5.11: "separates a perturbation present without a hand THAT DIVERGES WITHIN Q (including one coupled to the pad's report traffic) from everything after the first user event". "UNSEPARATED is a perturbation coupled to the keyboard's or the mouse's report traffic, AND any rare or late-showing perturbation of what Q already contains (core 3's presence and traffic, the pad's report DMA) whose first divergence falls after the first user event".
- AFTER-INPUT, HP4 and A6.6 (F): the same three-part list.
- Plan row :125: drop "quelli del joystick c'erano gia' nella fase quieta" and write "o un disturbo del core 3 (anche dei dati del joystick) che compare solo dopo: questo avvio NON li separa".

### C-3: ADR-0090 A6.1 item 3 still says "R0569's image is `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF`"

**Where:**
- `docs/adr_0090_a6_draft.txt:35` ("Their UART forms add `-DAMINDS_USB_HOST=OFF`; R0569's image is `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` (ADR-0091 A2.3)");
- the draft-2a header at :7, which lists A6.4, A6.6 (F) and the log but not A6.1.

**Problem.** This is the false identity statement of C2-3, left in the other amendment he ratifies. Blind_review_2's C-3 list did not name this line, but its fix said "in every place". ADR-0091 A2.3, which this line cites, now says the opposite.

**Narrowest fix.** Replace it with "the base's drive-less UART image is `-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF` (ADR-0091 A2.3; not R0569's file since R0575, ADR-0086 A5.8)". Add A6.1 to the draft-2a header and to the revision-log row. Add the line to response_2's C2-3 row.

### C-4: WRONG-DISKETTE is both REMOVED and KEPT in DS-11.5, and 2a describes R0574's removed form wrongly

**Where:**
- `specs/usb_default_switch.md:621` (REMOVED: "... WRONG-DISKETTE and NO-GAME (no menu, no swap, no reset in boot 2)");
- `:633-635` (KEPT: R0572's "WRONG-DISKETTE forms of the power-on ..., as distinct from R0574's menu-load WRONG-DISKETTE removed above");
- `:642` ("T-READ3 has a row per removed name ... and per kept name").

**Problem.** R0574's read_s3b.py has TWO WRONG-DISKETTE forms:
- `:426`, the POWER-ON form (the banner's `disk=` against the sheet's DF0), on the head path that boot 2 runs;
- `:730`, the menu-load form, in the swap block, which boot 2 does not run.

Removing "WRONG-DISKETTE" by name removes R0574's power-on form, which is the same check that R0572's :67 keeps. So the 2a sentence describing what was removed is wrong, and T-READ3's rule cannot be met for this name: an H+U log that trips WRONG-DISKETTE cannot both read "no such row" (removed) and "its injection still fires" (kept). No verdict on the board changes, because R0572's :67 still catches a wrong DF0. But Gate 3 implements the table by name.

**Narrowest fix.** Key this one entry by module and line:
- REMOVED: "R0574's menu-load WRONG-DISKETTE (read_s3b.py:730, the swap block, not run on boot 2)";
- KEPT: "R0574's power-on WRONG-DISKETTE (read_s3b.py:426) and R0572's (read_sitting_r0572.py:67, :85, :92, :96), one instance printed".

T-READ3's row for WRONG-DISKETTE is then the kept power-on injection.

### C-5: Anchoring each step on its own request line turns an operator's wrong choice into FAIL MENU-NO-CHOICE on a healthy board

**Where:**
- `specs/usb_default_switch.md:556` (DS-10.9: "FAIL MENU-NO-CHOICE (a step's own request line absent while `menu opened` lines exist, the step not declared skipped ...) / INVALID WRONG-DISKETTE (a request of that drive names another diskette than the sheet's)");
- `docs/gate1/sitting_plan.txt:113`.

**Problem.** Suppose that at step b he picks the wrong entry with Up/Down: his Workbench, or the Spooky copy `Wb13_1.adf`, instead of the Shell diskette.
- The board is healthy and prints `[R0479] disk change requested: <wrong name>`.
- Step b's OWN line is then absent while `menu opened` lines exist, which is FAIL MENU-NO-CHOICE.
- WRONG-DISKETTE either does not fire, if the wrong name is another of the sheet's diskettes, or fires as an INVALID. DS-10.7 reports the FAIL first, so the FAIL wins either way.

Before 2a, the mapping by order read this case as INVALID WRONG-DISKETTE, which is what the plan intends for "il dischetto o l'ordine" (q6, q13). A menu that works but is driven to the wrong line is not a defect of the board. N2-7 asked for an anchoring that "changes no verdict on a healthy run", and this one changes one.

**Narrowest fix.** Make the FAIL count-based and the wrong name an INVALID:
- FAIL MENU-NO-CHOICE when a drive has FEWER request lines than the sheet's choices on that drive (DF0: 3, steps b, e, f; DF1: 1, step d), the missing step not declared skipped. An extra F12 makes no request, so it changes nothing.
- INVALID WRONG-DISKETTE when a drive has its count of request lines but a step's own name is absent, meaning a request of that drive names a diskette other than that step's.
- Apply the same words in the plan's row :113.
- Add an injection to DS-11.4 (e): step b's request naming the Workbench reads INVALID WRONG-DISKETTE, not FAIL.

### C-6: The plan and DS-10.5 say a bumped desk makes the boot INVALID; it does so only if Q falls short, and the sentence leaves him unsure what to do

**Where:**
- `docs/gate1/sitting_plan.txt:60-61` ("Un tavolo urtato muove il mouse e accorcia la fase quieta: l'avvio allora NON VALE e si ripete.");
- `specs/usb_default_switch.md:542-543` (DS-10.5: "a bumped desk makes a user-kind `mouse dx/dy` line and ends Q early: INVALID, not FAIL").

**Problem.**
- A bump makes a `mouse dx/dy` line only if the sensor registers it. It ends Q at that line, and the boot is INVALID only if the quiet length is then below 2,500 fields (ORACLE-COVERAGE). A bump at 70 s after the prompt changes nothing.
- As written, the plan tells him the boot is void. He may stop, power off and restart on the spot, which is outside the sheet's procedure. Or he may carry on and not tell anyone.
- The plan's only reporting rule is for a skipped step, so the step is not unambiguous.

**Narrowest fix.** Plan: "Se urti il tavolo, NON fermarti: continua il foglio fino in fondo e dimmelo con le risposte. Se il mouse si e' mosso troppo presto, il lettore lo vede e l'avvio NON VALE (si ripete una volta)." DS-10.5: "may make a user-kind `mouse dx/dy` line and end Q early; INVALID ORACLE-COVERAGE only if the quiet length then falls below 2,500 fields".

## NOTES

**N-1 (C2-1's "nothing of the mouse's kinds can precede its mount", DS-5.12 :324-326).** This is true of the producers. Two paths can put a `mouse btn 0` before the first `pad status 1`:
- the bridge's gap rule (`am_input_bridge.c:85-99`, clear_pointing);
- the port's recovery (`am_input_port.c` TAKE_BTN, after a refused push).

Both already FAIL by another row (kbd_seq_gaps in IP4; a refused port), so no healthy board is affected. A half-sentence saying so would stop a corrective release from reading MOUNT-RECORD as the primary cause in that case.

**N-2 (S2 is not evidence for the mount order).** In `logs/spooky_h.log` the first `[BI]` lines are `mouse btn 0` (field 0), and the first `pad status 1` comes at field 4. The RP2040 published its mount before the Pi listened. DS-5.12 does not cite S2 for the order, and must not.

**N-3 (DS-11.5 :635-638, MOUSE-NOT-MOVED "reads h6").** In R0574's verdict order (`read_s3b.py:780-797`), `inval` (MOUSE-NOT-MOVED from `a11 == no`) is returned BEFORE the answer FAILs, and it denies the premise "mouse", which suppresses PTR-NO-REPORT. A Gate 3 that feeds h6 into a11, the literal reading of "reads h6", would turn a broken mouse's h6 "no" into INVALID, not the FAIL the clause intends. It would not pass, but it delays. Add: "a11 is 'no' ONLY on his declared skip of step c; h6 is never fed to a11; h6 'no' without that declaration is DS-10.6's FAIL."

**N-4 (PAD-NOT-MOVED via the compound h7).** h7 "no" for the two-minute wait alone denies "pad_moved", which suppresses PAD-NO-CHANGE. A pad that he did move but that changed no switch word would read INVALID, not FAIL. This does not pass a broken board; a second INVALID goes to him. It does weaken DS-10.7's "a FAIL of the log first". Optional fix: deny "pad_moved" only on a declared skip of step d.

**N-5 (the relabel's words in source).** "The base's drive-less UART image ... (T-ID: == B's ...)" in the :353 comment and the :361 option description uses R0577's T-ID vocabulary. "The base" and "B" mean nothing in the tree after the freeze. In the source, name the base commit (main 68bfb0a5), or keep the source to "the UART image without the drives" and leave the identity claim to the ADR.

**N-6 (ADR-0091 A2 draft 2a).**
- The header at :6 says 2a changed "A2.2's comment and the option's description". A2.2 is unchanged in the diff; both live in A2.3.
- CONSEQUENCES :30 ends "R0569's file itself is not rebuilt by any current tree ...: the rollback is the file". R0577's rollback is kernel8-r0575-shipped, then kernel8-r0572-shipped (plan, DS-4.2). Say "a reader who needs R0569's image uses the delivered file".

**N-7 (h2).** Step a now says "ALMENO un minuto", and h2 still asks "hai aspettato un minuto". It is still positive and answerable. "almeno un minuto" would match the step.

**N-8 (the plan's other 2a text).** I checked every changed step and row of the plan:
- Each step is imperative and mandatory (OGNI passo OBBLIGATORIO; step a's "ALMENO UN MINUTO (guarda l'orologio)").
- No question text changed in 2a, and all of h1-h7 and q1-q16 remain in positive form.
- The only ambiguity is C-6's.
