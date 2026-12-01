Gate 2 attempt 1, Opus 5.5, blind

# R0576 - blind architecture review 1 (Gate 2)

**VERDICT: PASS WITH CONDITIONS.** No blockers. The design is sound: the classifier is in two layers, the shared walk stays unedited behind a Pi-only projection, the walk joins the K range as a change to lists only, the pad becomes state with a deferral, and per-pad slots are OR-summed onto the one SW_STATE word. Each of the twelve conditions below is a local textual or algorithmic fix. None needs a redesign or a third range. Three of them (C-2, C-3, C-4) fix silent misreads, which is the class of defect this release exists to remove. C-5 removes a mechanism that cannot be reached. I recommend a narrow re-check of the changed clauses before he ratifies (the clauses of C-1 to C-6 and C-10), in the project's own form: a fresh reviewer, the changed clauses only.

Reviewer's statement. Reviewed blind: I did not see any session's conclusions about these drafts. I read the following:
- CLAUDE.md;
- ADR-0034 A2.3, ADR-0090 A3/K1-K9 and U12 on main;
- R0574's A4 draft, spec MJ-7/8/12 and code at r0574-gate0 12d771b4 (usb_ptr.c, usb_enum.c, usb_boot.c, usb_cells.h, usb_kbd.c publisher, am_input_bridge.c, am_pointing_model.c);
- the shared units am_hid_descriptor.c/.h, am_pad_report.c and am_hid_mount.c;
- all of the R0576 release folder;
- the pinned HID 1.11 / HUT 1.7 text layers;
- check_usbhid_move.sh;
- usb_worker_scan.py (R0574).

What I ran, all in scratch under /home/francesco/aminds-build/r0576-gate2-scratch/ (nice -n 19, TMPDIR set):
- probe2.c: the shipped walk and decoder on two hand-written descriptors;
- probe3.c: timing of the shipped walk on worst-case descriptors, on this aarch64 host (Apple silicon), -O2.

Nothing was built in any repository or worktree and nothing ran on the board. The S3b log (r0574_s3b_f.log) does not exist yet.

Line citations: "spec" is specs/usb_other_pads.md; "A5" is docs/adr_0090_a5_draft.txt; "A2" is docs/adr_0093_a2_draft.txt; "R0574" is that worktree at 12d771b4.

---

## BLOCKERS

None.

---

## CONDITIONS (to be applied before ratification)

### C-1. The new unit in `src/hal/usbhid/` breaks a ratified clause and two rows of a standing check, and the drafts do not name either change

**Defect: process and Architectural Authority.**

Evidence:
- spec:80-81 places `am_hid_select.{c,h}` in `src/hal/usbhid/`.
- ADR-0034 A2.3 (1) (0034:1112) defines that folder as holding "**The ten units and their ten headers**". A2.2 (4) (0034:1106) defines the units as "one copy, built by both producers".
- R0566's standing check asserts both facts. check_usbhid_move.sh:9-11 and :227-235 have M2 "src/hal/usbhid/ holds exactly the ten units and their ten headers". :312-325 has M7 "compiles each of the ten units". M2 fails as soon as the file exists, whatever the build option.
- The spec amends only M6 (spec:114, OP-3.7). A5:100 calls the A2.3 change an "annotation".
- His D6 a reads "un pezzo nuovo **solo per il Pi**" (gate1/risposte.md).

Adding an eleventh, Pi-only unit to the folder of shared units changes repository structure, which is Manifest §6.3. It also changes a ratified definition. The drafts do not present it as either.

Fix: choose one of the following and state it.
- (a) Put the unit in `src/hal/rpi4/` (Pi glue: Pi-only by placement, as his words say). K1, K4 and K5 then list it under the glue's objects.
- (b) Keep it in `usbhid/` and put a named amendment of ADR-0034 A2.3 (1) to him (A5-N7). It must say that the folder now holds the ten shared units plus Pi-only ones, and must change M2, M7 and tools/check_rpi4_driver_syntax.sh's list by name, as M6 is changed.

Either way, spec section 2 and the A5 table must list these rows.

### C-2. Walk limits that cause silent misreads are missing from "the walk read in full" (W6, W7)

**Defect: correctness.**

Evidence:
- **(a) Report Size and Report Count are truncated to uint8.** See am_hid_descriptor.c:52-53 (fields), :217 and :220 (`(uint8_t)item_data(...)`).
  - Probe (probe2.c): a gamepad whose 256 vendor bytes are declared with `96 00 01`, before its hat and buttons. The walk returns `ok=1 hat=1@0/4 b0=1@4 b1=1@5`, but the true hat offset is bit 2048. The pad would be DRIVEN with a wrong map.
  - OP-5.4's FIELDFAR check (spec:179-180) runs on the walk's own offsets, so it cannot catch this.
- **(b) The bit cursor is uint16 and wraps** (:66, :108, :151). The same blind spot applies.
- **(c) Delimiter sets.** HID 1.11 l.2124-2133 (PDF p.52) says: "HID parsers must handle Delimiters ... the first usage declared is the most preferred". The walk sends the Delimiter tag (0xA) to `default` (:254-255) and queues every alternative usage as if it bound a separate field (:241-245). Fields after the first are then misbound.

None of these appears in W1-W5 (spec:146-159), in A5 CONTEXT 3, or in the corpus (spec:384-387).

Fix:
- Pass 1 computes each candidate's true bit cursor in 32-bit arithmetic from the untruncated values.
- Pass 1 refuses, with a named verdict, any Input item of the candidate report whose Report Size or Report Count exceeds 255. FIELDFAR is then computed on the true offsets.
- For Delimiters: the projection keeps the first usage of each delimited set and drops the alternatives and the Delimiter items, as HID allows. The alternative is a visible refusal.
- Add W6 and W7 to section 5, with a T-PROJ case and a mutant for each.

### C-3. The FIELDFAR bound is wrong, and multi-transaction reports are not handled

**Defect: correctness.**

**(a) Off by the ID byte.** For a map with a Report ID, the decoder reads from `report + 1` with `len - 1` (am_pad_report.c:140-145). The 64-byte copy (R0574 usb_ptr.c:275) therefore holds 63 data bytes, which is 504 bits.
- A field ending at bits 505-512 passes OP-5.4's "ends at or before bit 512" (spec:179) but is never fully present.
- A hat there is read as absent (:161) and a button there is never pressed.

**(b) The report is copied per completion, and the completion length is the endpoint's MPS.** R0574 arms every interrupt TD with length `p->mps` (R0574 usb_enum.c:454).
- HID 8.4 (PDF p.67, l.2876-2881) says: "A report might span one or more USB transactions. For example, an application that has 10-byte reports will span at least two USB transactions in a low-speed device."
- Such a report arrives as two completions, and each one is decoded as a whole report:
  - For a pad without Report IDs, the continuation packet's bytes are read at the first packet's offsets. This can produce a spurious fire or direction (button 0 at bit 0).
  - For a pad with Report IDs, the continuation is counted as px_rid, which pollutes the reader's FAIL row (spec:293-294).
- MJ-7.7 (b)'s argument for 64 bytes ("the stored map's fields end at bit 71") was about the named pad only.

Fix:
- The field bound becomes `8 x (min(mps, 64) - (report_id != 0))` bits. usbh_ptr_pad_walk can read the bound from the pipe record it is given.
- Pass 1 computes the selected report's byte length (ID byte plus the true bits rounded up to bytes). If that length exceeds the pipe's MPS, the interface is refused with a named verdict, for example `MULTIPKT`, with register row R-USB-PAD-MULTIPKT.
- Add T-SEL boundaries for the bound with and without an ID, and for a report of MPS + 1 bytes.

### C-4. The projection's Global-item encoding is ambiguous, and one reading silences every analogue pad

**Defect: specification ambiguity with a misread outcome.**

OP-5.3 (spec:172-173) says to emit each Global "in the smallest size code that holds its value, a negative logical value in the smallest signed form".
- HID Logical Minimum and Maximum are signed. The walk sign-extends 1- and 2-byte data (am_hid_descriptor.c:34-45).
- A positive 255 emitted as the 1-byte `25 FF` "holds its value" as unsigned, but the walk reads it as -1.
- Probe (probe2.c): an X/Y pad with `25 FF` gives `x=[0..-1]`, and a stick pushed to (0,0) decodes to 0x00 instead of 0x05. The range is degenerate (am_pad_report.c:109-110).

Fix (simplest): emit every snapshot and Pop Global item with 4-byte data (size code 3).
- `item_data_signed` returns the int32 exactly.
- Usage Page, Report Size and Report Count are cast exactly as the original items were cast, so the walk's truncations behave identically, which is the identity property.
- Otherwise, state "smallest signed form for Logical Min/Max, smallest unsigned form for the others".

Add T-PROJ cases with Logical Maximum 255 and 65,535.

### C-5. The re-send after a dropped group cannot be reached, and it does not cover the gaps it is meant for

**Defect: correctness of the claim, and Smallest Correct Change.**

The text: A2:43 (A2.3 item 4), A2-N3 (A2:69), spec OP-7.5 (spec:231) and OP-9.1 (spec:258: "now also covered for dropped groups"). It sets dirty and `last_sent = 0xFF` when a pad publication returns `dropped != 0`.

Why it cannot fire:
- A SW_STATE group is published only after its room test. MJ-8.5 itself says "a group tested to fit always fits (the producer is single-threaded)" (R0574 spec:427-428).
- The publisher drops only when `n > room` (R0574 usb_kbd.c:101-110).
- So a pad state group never returns dropped. The parenthesis "an edge group losing its room between the test and the publish" describes a path MJ-8.5 rules out.

Why it misses the gaps it is meant for:
- The gaps that clear the guest's switch state come from the keyboard's groups and from the untested edge groups (DEV_STATUS at mount, unmount and DEAD).
- The bridge clears BOTH families on any gap (am_input_bridge.c:90-99, `clear_pointing` :53-57 sends SW 0).
- The pad's flag never sees those drops.

It also breaks IPX5 (spec:292): dirty is set without `px_defer++`, so `px_flush > px_defer` becomes possible.

Fix (recommended): delete A2.3 item 4, A2-N3, the 0xFF sentinel and its mutant. Keep R-USB-PTR-DROP for pads as R0574 wrote it, since every drop is already a FAIL (IP4).

If he wants the recovery, the trigger must be "any tenant's publication returned dropped != 0", which touches the keyboard's and mouse's result handling. That is a change of R0573/R0574 code and must be named as one.

### C-6. Who writes the PADCLS record, and when dt is known, contradict each other

**Defect: consistency.**

- OP-6.2 step (6) (spec:202) has `usbh_ptr_pad_walk` write "one PADCLS record, one counter".
- PADCLS field e is `dt` (spec:285), which the caller measures with `usbh_hw_now()` after the call returns (spec:198-199; A5:62). The glue may call no clock (A5:52-53).
- Spec section 2 (spec:85-86) lists "the log record PADCLS" under usb_enum.c.

Fix: make one owner explicit. usbh_ptr_pad_walk returns the verdict and an info struct (slot, page:usage, rid, cand, extra, lengths, field mask). usb_enum.c, inside the worker's range, writes PADCLS with dt and updates px_dt_max and px_walk. State this in A5.3 K1 and A5.5.

### C-7. K1 now depends on the build option, and R0574's mutant MK1e will survive

**Defect: the "list changes only" claim is incomplete.**

- R0574's self-test plants "MK1e a bl am_hid_descriptor_walk (core 0's unit) in usb_ptr.o" and expects {K1} (R0574 tests/usb_worker_scan.py:910).
- Under A5's K1 (A5:52) that call is allowed, so MK1e survives on the PAD candidate.
- Yet A5:56 and spec:357 say "R0573's and R0574's mutants run unchanged".
- PTR-only images (R0574's candidate, the FX4 fixture, R0574 check_usb_worker.sh:60) must still refuse the call. A4.2 still governs them.
- MK1h, as written (A5:56), duplicates MK1f (:911).

Fix:
- State that the checker selects A4's or A5's lists by the ELF's option (the banner token or a symbol), and that K1's meaning is unchanged per image.
- Keep MK1e for the PTR fixture and retire or invert it for PAD.
- Retarget MK1h, for example to "am_pad_quirk_cpro called from am_hid_select.o".

### C-8. The time-bound text is false in one sentence and its estimate leaves out the dominant term

**Defect: No Fabricated Knowledge.**

The text:
- OP-10.2 (spec:272): "Nothing in the call allocates, loops on a device-supplied count, or waits".
- A5:64: "about 0.12 ms".

What the code does: `take_input` loops `report_count` times per Input item (am_hid_descriptor.c:106), and report_count is a device-supplied value. The "9,200 item-byte visits" figure (spec:270) counts descriptor bytes, not fields.

Probe (probe3.c) on this host:
- a 1,023-byte descriptor of Input items with Report Count 255: 73-85 us per walk;
- a small gamepad: about 0.05 us.

A Cortex-A72 at 1.5 GHz with the K flags is plausibly several times slower [INF], so roughly 0.3-0.8 ms. That is still under the 2,000 us criterion but well over the estimate.

Fix:
- Correct the sentence and the estimate.
- Add the adversarial descriptor to the corpus as the worst case for OP-20.3's instruction count.
- C-3's report-length bound, together with a refusal of Report Size 0 Inputs, caps the fields per candidate at 512 and makes the bound real.

### C-9. Layer 1 binds the collection's Usage Page at the wrong moment

**Defect: HID conformance.**

The rule:
- OP-5.2 (spec:166-167) takes the page "of a 4-byte usage if it is one, else the shadow's usage_page" without saying when.
- rdesc_check.py:107 binds the page at the Usage item.

HID l.2114-2116 (PDF p.51-52): "When the parser encounters a main item it concatenates the last declared Usage Page with a Usage". The walk does the same at the main item (am_hid_descriptor.c:114, 127, 141).

This rule is the one that decides his receiver.

Fix: bind at the Collection item (the page in force there), in OP-4.1, OP-5.2 and the script. Add a T-SEL case `09 05 05 09 A1 01`.

### C-10. Narrowings of D2 a, D3 a and D6 a that he is not asked about

**Defect: fidelity to his answers.**

**(a) One collection per interface (OP-4.5, spec:134-135).**
- A two-pad adapter that presents two Joystick collections on one interface drives only the first.
- His D3 a, as asked (gate0/domande.md, D3 "a"), reads "qualunque pad tu colleghi funziona, anche piu' di uno" (OR-summed). It is not a two-player request.
- The narrowing is recorded only as register row R-USB-PAD-MULTICOLL.

**(b) USAGEQ refuses descriptors that the walk reads correctly.**
- Extra Usage items are dropped (:242-245), and their fields become padding (:86-99). That loses fields but misreads nothing.
- This contradicts D6 a's "Dove il codice condiviso e' gia' giusto il Pi legge esattamente come il Pico".
- EXTUSAGE has the same problem when the extended usage's page equals the page in force.

**(c) OP-1.5 (spec:71-73) and A5-N6 (A5:85) say the Pi and the Pico differ in three named cases.**
- The Pi also refuses LONG and MALFORMED (a truncated item, which the walk stops at silently (:200-202); an unbalanced collection; Report ID 0; a long item anywhere in the descriptor), as well as PUSHDEEP, EXTUSAGE, USAGEQ, TOORID and FIELDFAR.

Fix:
- Drop USAGEQ and let the walk truncate as the Pico does.
- Narrow EXTUSAGE to "the extended page differs from the page in force".
- List every remaining Pi-only refusal in OP-1.5 and A5-N6.
- Put OP-4.5 to him as a named decision (A5-N7) with the cost of the alternative: one slot per joystick collection, with reports dispatched by their ID byte to the slot whose map carries that ID. Under the pool design this costs little. Or implement it.

### C-11. The receiver rule and its check are incomplete for some outcomes

**Defect: testability and the sitting's pre-decided outcomes.**

**(a) There is no row for "no descriptor".**
- A 3/0/0 interface whose E15 request is answered with a STALL is kept with rd=stall (R0574 usb_enum.c:1155, :1449). One skipped by the learned list gets rd=skip (:1052-1055). Neither is ever walked.
- Yet px_walk's expected value is "the number of non-named 3/0/0 interfaces" (spec:293, 436; AT-8 spec:401; HP7 spec:417). A healthy run would then FAIL.
- Fix: the expected value is the number of `hid ... rdlen=` (LEN) records of non-named 3/0/0 interfaces. Add the stall and skip rows to the table at spec:312-317.

**(b) rdesc_check.py does not do what OP-12.2 says it does.**
- Step (2) is not implemented: the 177/0x271d and 20/0x6ba identity check.
- Step (4) is not implemented: there is no predicted PADCLS line (no projection length, no field mask f, and the candidate count is not printed in the record's form). "Equal" (spec:430) needs one.
- It never predicts FIELDFAR.
- It differs from the walk when Usage Maximum precedes Usage Minimum (script:162-163 against am_hid_descriptor.c:246-253).
- It has C-9's binding.
- Fix all of these and add self-test cases for each.

**(c) A DRIVEN receiver interface should return to him.**
- If the log predicts DRIVEN for if1 or if2, his keyboard receiver becomes a permanent second joystick in his setup. Sitting step d and the px_mount rows (spec:437) would then change meaning.
- Ratifying before the log is safe for the NOTJOY, STRUCT and refusal rows. A DRIVEN prediction should return the release to him, as one question, before an image is built. Say so in OP-12.

**(d) Descriptors over 256 bytes cannot be checked from the log.**
- The dump carries the first 256 bytes only (R0574 usb_enum.c:1010-1016).
- OP-11.5's FAIL row "verdict differs from the host prediction for the same bytes" therefore cannot be evaluated for descriptors of 257-1,024 bytes.
- R-USB-PAD-REAL's trigger "a pad's descriptor in any log" (spec:456) cannot close for such a pad. Many current gamepads have descriptors of that size.
- Fix: either raise the dump bound under PAD to cover OP_DESC_MAX (and say what it costs the log ring), or make the row INFORMATION "not checkable from the log" and say so in R-USB-PAD-REAL.

### C-12. D1 b's consequence overstates what the board shows

**Defect: honesty of the stated consequence.**

The text:
- AT-9 (spec:403) says "driven by the rule on the PC and on the Competition Pro on the board".
- Section 19 (spec:455) says "on the board the Competition Pro".

What the design does:
- The Competition Pro is never classified (named path, never asked: spec:62).
- The DRIVEN branch of `usbh_ptr_pad_walk` never runs on the board unless the receiver turns out to be a joystick. That branch covers allocating a slot at E15, giving pk = 2 through pm, the ID check, and freeing a pipe that was classified but never mounted.

OP-18.5 (spec:449) is right about the pads but does not name this.

Fix: state that the board shows only (i) the named path through the pool slot (HP3) and (ii) the rule's refusal branch on the receiver. The rule's DRIVEN branch is shown on the PC only (T-PADGLUE on the fake xHCI).

---

## NOTES (optional)

- **N-1 (preference).** The 1,024-byte source copy (spec:200, 209) may be avoidable. The control buffer has already been invalidated with civac at E15 (R0574 usb_enum.c:1468), and K7 admits addresses inside usbh_dma, so the selection could read it through a pointer held in usbh_state. That would save 1 KB, a loop and a K5 concern. Keep the copy if a reason exists, and write the reason down.
- **N-2.** At DEAD with several pads, say that only the final DEV_STATUS 0x02 is staged, with no recompute SW_STATE for each non-last pad. MJ-8.8 is not in OP-13.2's list.
- **N-3.** MJ-7.11's 0x06 for a refused named pad now clears the switch state of generic pads that are already mounted (am_pointing_model.c:323-326). Its "harmless at mount" argument assumed a single pad. Name this, or skip the 0x06 when the pad tracker is non-empty.
- **N-4.** `am_hid_mount_add` returns false both for "added, not first" and for "full" (am_hid_mount.c:49-71). OP-7.2 must test `am_hid_mount_has` after the add. Say what pk becomes after a refusal: 0, counted and dropped.
- **N-5.** Say whether the generic path runs when `pad_off` is 1 (ptt invalid, R0574 usb_ptr.c:101-110) and when the glue is disabled.
- **N-6.** HP6 (spec:416) gives the frame order as "0x03 then 0x02". At an unplug and replug the order is 0x02 then 0x03.
- **N-7.** dt is given in counter ticks. Name the counter frequency the reader uses to convert it (cntfrq_el0, from a logged value).
- **N-8.** The HID D.1 example contains Push and Pop, so it lies outside OP-5.5's own precondition (spec:181). Its equality in T-PROJ is a separate case, not an instance of the identity property.
- **N-9.** Sitting step d (sitting_plan.txt) types on if0. if1 and if2 sent 0 reports at S2b, so the step cannot show a take-over by them. It is a regression check only; say so.
- **N-10.** 2,000 us is a detector with no derivation (spec:271). That is acceptable as long as it is labelled. If wanted, derive it from the tightest worker duty, for example the mouse floor's 8 ms period.
- **N-11.** IPX1 (spec:291) can fail with eight or more pads: px_full also counts tracker-full refusals at mount and the named device's pool-full at E16, and neither is a walk verdict. Use the reserved px[15] for refusals at mount. Also say explicitly that flush frames and non-last-unmount recompute frames count in pd_chg, which IP1 needs.
- **N-12.** OP-10.3's reasons for OP_PUSH_MAX 4 ("the examples use one") and OP_RID_MAX 4 (none given) do not explain why 4 was chosen. Give each the stack or time budget it buys (No Magic), or derive it from OP-10.2's arithmetic.
- **N-13.** Pass 1's "an Input item with report_id 0 in a descriptor that has any Report ID item" (spec:169-170) is a property of the whole descriptor, so the single pass needs a pre-scan or a check at the end, as the script does (`any_rid`).
- **N-14 (positive, for the record).** The OR is historically sound. Two sticks wired in parallel on one DB9 port close their switches wired-OR. The model presents the four pins independently (am_pointing_model.c:143-170), and the decoder already ORs hat and axes (am_pad_report.c:173-192). No cancellation is needed.

---

## Answers to the review questions, in brief

**1. HID correctness.**
- Layer 1 by the top-level Application collection usage (HUT l.1050; HID p.67 l.2884) is right.
- The projection is a sound way to repair W1-W5 without editing the walk. The Feature rewrite (`0x80|n` to `0xB0|n`, same length; the walk only clears locals at a non-Input main item, :259-271) is correct.
- Report IDs: candidates, one ID item and the ID-byte check are right; Report ID 0 is MALFORMED (l.1821); "declared before the first Input" holds (l.1992).
- Defects: C-2 (truncation and Delimiter), C-3 (bound and multi-transaction), C-4 (encoding), C-9 (page binding).
- Long items as MALFORMED: fine, since HID defines no long-item tags.

**2. His answers.**
- D1 b is honoured, but its consequence is overstated (C-12).
- D2 a is honoured at its core, but narrowed quietly (C-10 b, c).
- D3 a is honoured, except multi-collection interfaces (C-10 a).
- D4 a is honoured exactly.
- D5 a is honoured: am_pad_report.c is unchanged.
- D6 a is honoured in code, but placed in the shared folder (C-1), and the promise "exactly as the Pico where right" is broken by USAGEQ (C-10 b).

**3. New architecture.**
- The walk in the K range is a change to lists only. K2, K3 and K4 hold by reading the walk: no statics, no tables, no pointers. The rest is C-7.
- Stack: well under 4 KiB (the walk state is about 70 bytes; the shadow stack is 4 x 16).
- Time: C-8.
- The Pi-only wrapper: C-1.
- The pad as state with a deferral is correct: only the newest word matters, no SEQ value is spent without room, and frames cannot be reordered. The broken part is C-5.
- Slots and the OR: sound (N-14).
- The separate option keeps R0574's images reproducible: OP-3.3 and U8 hold, and T-ID is well specified.
- Rule L: no per-line core-0 code is added. Core-0 work is only status-time printing and a drain of a few frames a second.
- Scanline determinism is unaffected: one producer, one SEQ stream.

**4. Amendments to R0574.** Mostly complete. Missing: MJ-8.8 with several pads (N-2), MJ-7.11's argument (N-3), and MK1e (C-7). Nothing ratified in R0574 is broken apart from the checker's self-test (C-7).

**5. The [PENDING S3b] items.**
- The rule is fixed and the verdict table is pre-decided. Ratifying before the log is acceptable with C-11 (a, c) added.
- rdesc_check.py's logic needs C-9 and C-11 (b).
- HP1's block on a vid 0x0738 record is correctly stated.

**6. Testability.**
- The plan is tests-first, with broad mutants and one boot. Each outcome is decided before the sitting, subject to C-11 (a).
- The sitting proves the named path through the slot, the receiver's verdicts on real bytes, the dt measured on the board, and rule L.
- It cannot prove the generic DRIVEN path, the OR or the deferral. The drafts must say this (C-12).

**7. Smallest Correct Change and No Magic.**
- 8 pads: traced to the tracker.
- Bit 512: wrong (C-3).
- 2,000 us: labelled CONV (N-10).
- 4 Push levels and 4 Report IDs: weakly traced (N-12).
- 1,024 bytes: not reconciled with the 256-byte dump (C-11 d).
- The re-send mechanism and USAGEQ are incidental and should go (C-5, C-10 b).
