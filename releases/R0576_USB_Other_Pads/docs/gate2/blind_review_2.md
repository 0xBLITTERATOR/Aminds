Gate 2 attempt 2 (narrow), Opus 5.5, blind

# R0576: blind architecture review 2 (Gate 2, narrow re-check of revision 2)

**VERDICT: PASS WITH CONDITIONS.** There are no blockers and nothing needs a redesign. The K range still changes by lists only, with no third range and no change in any rule's meaning. His answers D1 b, D3 a, D4 a, D5 a and D6 a are honoured. D2 a has one interpretive point (C2-9).

Of attempt 1's twelve conditions, nine are resolved cleanly: C-1, C-2 (a, b), C-4, C-5 (apart from one stale table row), C-6, C-7, C-9 (for layer 1), C-11 and C-12. The other three are resolved only for the case their text addresses:
- **C-3** is resolved for the selected report only. Its hazard survives for the other reports on the same pipe (C2-2).
- **C-8** is resolved for one collection only. OP-6.7 multiplies the work by up to 8 in one worker step (C2-6).
- **C-9's lesson was not carried to the new EXTUSAGE rule.** EXTUSAGE binds the page at the Usage item, so a descriptor can be DRIVEN with a misread map (C2-1).

The new text has four defects that each produce a silent misread or a stuck switch, the class of defect this release exists to remove:
- C2-1: EXTUSAGE binds the page at the wrong moment;
- C2-2: foreign reports longer than one packet;
- C2-3: the W8 repair masks by the field's size;
- C2-4: an ID-less Input outside the selected collection.

Each was shown on the host against the unedited walk and decoder. Each has a local fix of a few lines of text.

**Domanda 8 must not be asked as written.** Option a promises "Nessun tasto fantasma", which is false until C2-2 is fixed. Option b's cost ("cambiare ... il codice di R0574", "R0576 dipende da una modifica di R0574") is not established. The release's own question check grades that sentence UNVERIFIABLE (C2-7).

Recommended form: apply C2-1 to C2-10, then have the coordinator (or a fresh narrow reader) check only the clauses they touch, before the fresh-session question check of domande.md and before he ratifies.

Reviewer's statement. Reviewed blind. I did not write the drafts, the first review or the response, and I saw no session's conclusions beyond those three texts.

What I read:
- in the worktree: CLAUDE.md; gate0/risposte.md and gate1/risposte.md (D1-D6), with gate0/domande.md and gate1/domande.md for the words of the options;
- the attempt-1 texts: blind_review_1.md, response_1.md, question_check_gate2.txt;
- spec revision 2, in full;
- the drafts: A5 draft 2, A2 draft 2 and sitting_plan.txt;
- the script and its records: rdesc_check.py, rdesc_check_selftest.txt and port_check/;
- the shared walk and decoder: src/hal/usbhid/am_hid_descriptor.{c,h}, am_pad_report.c and am_pad_quirk.c;
- R0574 at 12d771b4: usb_enum.c (:225-245, :440-458, :916-928, :1048-1058, :1150-1170, :1440-1482), usb_ptr.c (:78-125, :232-295), usb_host.h (:23-31), and tests/usb_worker_scan.py (:700-715, :900-915);
- R0566's check_usbhid_move.sh (M2, M6, M7);
- the HID 1.11 text layer, l.2105-2135.

What I ran: all in /home/francesco/aminds-build/r0576-gate2b-scratch/ (nice -n 19, TMPDIR=/home/francesco/aminds-build/tmp). Nothing was built in any repository or worktree, and nothing ran on the board.
- `harness`: gcc -O2 of the UNEDITED am_hid_descriptor.c (sha256 7cf62b45…) and am_pad_report.c (666d92b1…), read from the worktree, plus a stdin driver. Its `F` mode applies OP-5.4 step 5's fixmap exactly as written.
- `probes.py`, `probe_time.py`, `fuzz.py`, `probe_r1.py` and `probe_slot.py`: they load rdesc_check.py by path, read-only, and drive the harness.
- The output of every probe is in `probes_output.txt`.
- `python3 -I rdesc_check.py --selftest`: `selftest OK`, exit 0.

Citations: "spec" is specs/usb_other_pads.md rev 2; "A5" and "A2" are the drafts; "RC" is docs/gate1/rdesc_check.py; "R0574" is that worktree at 12d771b4.

---

## 1. Attempt 1's conditions: status under revision 2

| # | status | evidence |
|---|---|---|
| C-1 | RESOLVED | The piece is placed in src/hal/rpi4/ (spec OP-1.3, OP-2, OP-5.6; A5.2 item 1). check_usbhid_move.sh M2 (:227-235) and M7 (:312-325) concern only src/hal/usbhid/ and its ten compile lines, so neither can see the new file. M6's include sweep (:296-310) covers src/hal/rpi4/*.h, and OP-3.7 amends it by name for am_hid_select.h. No new defect. |
| C-2 (a, b) | RESOLVED | FIELDBIG plus the uint32 cursor (OP-5.2). Probe: reviewer 1's rc256 gives `fieldbig` at MPS 8 and 64 (probes_output.txt, probe_r1). The MULTIPKT bound caps the cursor at 512 bits. |
| C-2 (c) | RESOLVED, with one overreach | The Delimiter projection is correct: probe E's set and RC's DELIM fixture drive X from the first usage. However, the spec makes "a Delimiter item before a Collection item" MALFORMED (OP-4.1 :153, OP-1.5 (A)(2)), while HID l.2135 forbids Delimiters only for "Application Collections or Array items". RC implements HID's rule, not the spec's (C2-8 b). |
| C-3 | PARTLY | The bound for the selected report is right: with an ID, 63 data bytes = 504 bits, and RC's self-test pins 504/505 and the MPS-8 cases. The multi-transaction hazard of C-3 (b) remains for **every other Input report of the same interface** (C2-2). |
| C-4 | RESOLVED | All five snapshot Globals are emitted in 4-byte data, and the walk's casts are unchanged. Probe `fuzz.py`: the identity property (OP-5.5) held on 726 of 726 single-collection descriptors with no ID, Push or Delimiter. |
| C-5 | RESOLVED, with one residue | Deleted from spec OP-7.5, OP-9.1, A2.3 item 4 and A2-N3. A2's Amends table row :82 still reads "annotated: the re-send of state after a drop" (C2-10). |
| C-6 | RESOLVED | usb_enum.c is the sole owner of PADCLS and the walk counters (OP-6.2 step 6, OP-11.2). A5.4 item 1 (A5:61) reads as one clock bracket around all the calls (N2-6). |
| C-7 | RESOLVED | The lists are selected by am_hid_select.c.obj or by the symbol, the same trigger enable_ptr() uses (R0574 usb_worker_scan.py:711). MK1e is kept for FX4 and inverted for PAD, and MK1h is retargeted. See N2-1 on how a "no finding" mutant is asserted. |
| C-8 | PARTLY | The false sentence is gone and the per-call bound is real (512 iterations per candidate). The estimate is per collection, but OP-6.7 runs up to 8 collections in one worker step, and the 2,000 µs detector is per record (C2-6). |
| C-9 | RESOLVED for layer 1, NOT carried to EXTUSAGE | RC's self-test pins PAGE_A and PAGE_B. The new EXTUSAGE rule compares an extended usage's page at the Usage item, while the walk binds at the Main item (C2-1). |
| C-10 (a) | PUT TO HIM | Domanda 7. The spec is written under its option a (OP-4.5, OP-6.7). The per-collection refusal semantics are unspecified (C2-5). |
| C-10 (b) | RESOLVED, with residue | USAGEQ is dropped, and RC's selftest item 8 pins the 17th usage. spec:354 (OP-12.1) still lists "usageq" (C2-10). The EXTUSAGE narrowing is right in intent but has the wrong binding (C2-1). |
| C-10 (c) | NEARLY | OP-1.5 is close to complete. It omits the projection-LONG refusal (a Pop expands to 25 bytes: probe F) and states the Delimiter rule more broadly than HID (C2-8). |
| C-11 (a) | RESOLVED | px_walk = the LEN records. R0574 usb_enum.c:1475 writes LEN only after a completed request, and the stall (:1157) and skip (:1054) paths write none. RC's attribution of records to devices is fragile when a slot is reused (N2-3). |
| C-11 (b) | RESOLVED in substance | The walk port matches the C walk. Probe `fuzz.py` found 0 mismatches on 3,000 random descriptors and on 1,587 projections. Steps 2 and 4 exist. The remaining divergences between RC and the C text are in C2-4, C2-5 and C2-8. |
| C-11 (c), (d) | RESOLVED | OP-12.5 and exit 4; INFORMATION above 256 bytes. |
| C-12 | RESOLVED | OP-18.1, OP-18.5, AT-9, section 19 and the plan all say that the board shows only the named path through the slot and the refusal branch. |

---

## 2. CONDITIONS

### C2-1. EXTUSAGE binds the extended usage's page at the Usage item, but the walk binds it at the Main item (a C-9 relapse): the result is a DRIVEN pad with a stuck fire

**Evidence:**
- spec OP-5.2 (:200-210) says: "Any 4-byte Usage whose page differs from the shadow's usage_page ... inside the selected collection: EXTUSAGE". Pass 1 is linear, so "the shadow's usage_page" is the page in force at the Usage item. RC:255 implements exactly that.
- The walk truncates the usage to 16 bits (am_hid_descriptor.c:243). take_input then binds it to `w->usage_page` at the Input item (:114, :127, :141). HID l.2113-2116 says an extended usage overrides the page.

**Probe A** (probes_output.txt) uses the descriptor `... 05 01 0B 30 00 01 00 05 09 15 00 26 FF 00 75 08 95 01 81 02 19 01 29 01 ...`. An extended GD X is followed by Usage Page 9 before its Input.
- RC predicts `verdict=driven f=0x19`.
- The C walk on the projection gives `b0=1@8/8`: the 8-bit X axis is taken as the fire button.
- Decoding the at-rest report `08 80 00` gives **sw=0x10, fire held**.
- In HID's reading, this descriptor has X but one button and no Y, so it should be STRUCT.

**Fix:**
- Compare each pending 4-byte Usage's high 16 bits with the usage_page in force **at the Main item that consumes it**, as OP-4.1 already does for layer 1. Pass 1 keeps the pending extended pages of the current locals, or one flag "an extended usage is pending, with page P", and decides at the next Main item.
- State this in OP-5.2, OP-4.6 (6), OP-1.5 (A)(4), section 5 "Also" and R-USB-PAD-EXTUSAGE.
- Fix RC to match.
- Add T-SEL probe A (EXTUSAGE) and its mirror (a 4-byte usage of page 9 under page 1, then `05 09` before the Input: accepted, the pages agree at the Main item). Add a mutant "page compared at the Usage item".

### C2-2. MULTIPKT bounds only the selected report: a foreign Input report longer than the MPS still arrives as packets that are dispatched by their first byte (C-3 (b) survives)

**Evidence:**
- OP-5.2 computes lengths only for the candidates of the selected collection. Outside it, pass 1 records only the IDs (:207-209).
- OP-7.3 (d) dispatches every completion by `report[0]`.
- R0574 arms every TD with `p->mps` (usb_enum.c:454), so one completion is one packet. The continuation packets of any report longer than the MPS begin with data bytes.
- This applies to another collection's report, and also to another candidate of the same collection that was not selected, for example one refused MULTIPKT while an earlier candidate was DRIVEN.

**Probe C:** a gamepad with ID 1 (3 bytes), plus a vendor Input with ID 2 (101 bytes), at MPS 64.
- RC predicts `driven rid=1`.
- The second packet of report 2 is `01 30 ...`, which dispatches to slot 1 and decodes as **sw=0x01, UP**.
- A continuation whose first byte is not 1 is counted in px_rid instead.

**Fix:** pick one and state it.
- (a) Pass 1 computes the true length of EVERY Input report of the descriptor: every Report ID, in every top-level collection. If any exceeds the MPS (the 64-byte copy limit does not apply to reports that are dropped by ID), the interface is refused MULTIPKT, with the record naming the foreign ID. This is the smallest fix. It widens MULTIPKT, so Domanda 8 must say so (C2-7).
- (b) The glue skips continuations: the slot chain carries the lengths per ID, and after a completion whose first byte names a report longer than the MPS, the next ceil(L/MPS) - 1 completions are dropped. This is new mechanism and needs its own T-PADGLUE cases.

Either way, add probe C as a T-SEL or T-PADGLUE case, add the mutant "foreign lengths ignored", and add FP-P "a continuation dispatched as a pad report" to OP-18.4.

### C2-3. The W8 repair masks by the field's bit size, but the bits it restores came from the walk's sign extension, not from the device: the result can be a stuck diagonal where the bare walk gave a dead axis

**Evidence:**
- OP-5.4 step 5 (:216-218) and RC:170-174 compute `(uint32_t)logical_max & mask(bit_size)`.
- The walk sign-extends by the ITEM's width (:34-45). The post-walk map has lost that width.

**Probe D** uses 16-bit X/Y with `15 00 25 FF`:
- The bare walk gives x=[0..-1], and every report decodes to 0x00, a dead axis (the Pico).
- The repaired map is x=[0..65535]. The device's declared range is 0xFF in one byte, so 255 by HID's unsigned rule applied to the bytes written.
- Reports X=Y=0x0080 (centre) and X=Y=0x00FF (full right and back) both decode to **sw=0x05, FORWARD and LEFT, permanently**.
- The repair turns a refused-in-effect axis into a held direction, which is worse than the defect it repairs.

**Fix:**
- Do the repair in the projection, where the width is known. Before each Input item of the candidate, if the shadow's logical_min >= 0 and its logical_max < 0 and the Logical Maximum item in force had 1 or 2 data bytes, emit an explicit 4-byte Logical Maximum holding the item-width unsigned value (255 for `25 FF`, 65,535 for `26 FF FF`). This is consistent with C-4. The shadow keeps the width of the item that set logical_max. Delete am_hid_select_fixmap, or keep it as an assertion only.
- The alternative is to keep fixmap but apply it only when 8 x item width == bit_size, and refuse visibly otherwise.
- Update OP-5.4, OP-5.5 ("before fixmap" becomes "outside the W8 shape"), the W8 entry, OP-1.5 (B) and RC.
- Add probe D (16-bit field, 1-byte maximum) and an 8-bit field with `25 80` (expected 128) to T-PROJ.

### C2-4. "An Input item with no Report ID in a descriptor that has any" is whole-descriptor in OP-1.5 and N-13 but selected-collection-only in OP-5.2's placement and in RC: the narrow reading drives a pad that decodes a mouse's reports

**Evidence:**
- OP-1.5 (A)(2) and OP-4.6 (4) state the rule unqualified, and OP-5.2 calls it "a property of the whole descriptor".
- The sentence sits inside "Inside the selected collection, for each Input item ...".
- RC:288 sets rid0_input only `if in_sel`. An ID-less Input elsewhere sets only outside_noid (:301), which is consulted only for candidate 0.

**Probe B:** the HID B.2 mouse (no ID) followed by a gamepad with ID 1.
- RC predicts `driven rid=1`.
- The mouse report `01 05 00` (left button, dx 5) has first byte 1, so it is dispatched to the gamepad and decodes as **sw=0x06**.

**Fix:**
- Make the rule explicitly descriptor-wide in OP-5.2: any Input item anywhere with r = 0 when any Report ID item exists is MALFORMED.
- Fix RC (move `rid0_input = True` out of `if in_sel`).
- Add probe B to T-SEL.

### C2-5. OP-6.7's per-collection calls have no defined semantics for a refusal raised by pass 1, so RC and the C text can disagree on the receiver's own PADCLS line

**Evidence:**
- OP-6.2 loops "for coll = 0, 1, ... below the descriptor's number of joystick collections (known after the first call)". OP-6.7 says "each ... is selected, projected and walked ON ITS OWN".
- OP-4.6 orders the refusals, but it does not say which refusals are descriptor-wide (stop every collection) and which are per-collection. Examples of descriptor-wide ones: LONG, a truncated or long item, unbalanced, PUSHDEEP, Report ID 0. Examples of per-collection ones: EXTUSAGE inside collection k, TORID, Report Size 0.
- It also does not say whether pass 1 still counts `ncoll` (and the candidates and app) after an early refusal.
- RC returns at the first refusal with ncoll = 0, and predict() then emits ONE record. Probe G (collection 0 EXTUSAGE, collection 1 a good pad) gives `coll=0/0 verdict=extusage`. Collection 1 is never tried. Under Domanda 7 a ("li guido tutti") that is a narrowing.
- The PADCLS fields (app, cand, ncoll, len/proj, f) after an early refusal are undefined. HP2 says CONFIRMED when the board's records "equal the two predicted lines", so a receiver refusal could FAIL on a field neither text defines.

**Fix:**
- State, per verdict, whether it ends the interface or only that collection. Recommended: refusals of the descriptor's syntax end the interface; refusals of a collection's content end only that collection.
- State that pass 1 always scans to the end to count ncoll (or say what is printed when it cannot).
- Define every PADCLS field's value for each verdict.
- Make RC follow.
- Either restrict the HP2 and OP-11.5 equality to {verdict, app, rid, cand, ncoll, plen, f} as defined, or to verdict and app for refusals.
- Add probe G to T-SEL.

### C2-6. The time bound is derived per collection, but OP-6.7 runs up to 8 collections in one worker step: the estimate undercounts by up to 8 times, and the 2,000 µs detector cannot see it

**Evidence:**
- OP-10.2 (:310-316) counts "8 x 1,024 (pass 1) + 4 x 1,024 (projections) + 4 x 1,024 (walks)" and "2,048 iterations", which is four candidates of ONE collection.
- OP-10.3 lets each collection have 4 candidates (TOORID is per collection), and the loop of OP-5.4 walks every candidate that fails L2.
- **Probe H** builds 8 Joystick collections, each with 4 IDs of 504 constant bits (328 bytes, all STRUCT). RC predicts 8 STRUCT records. That is 32 walks and 16,128 field iterations (8 times OP-10.2's 2,048), plus 32 projection passes of O(len) each (OP-5.3).
- With OP-10.2's own per-unit figures, the interface costs about 1.9 million instructions (about 1.3 ms at one instruction a cycle, 1.3-3.3 ms in its own 1-2.7 times range), all in one step.
- Each PADCLS dt is about one eighth of that, so every record passes the per-record criterion. The sentence "the worst call delays the next poll by about ten intervals" holds per call, not per enumeration.
- On this host, the 32 walks summed to 12.8 µs (1.6 µs per collection). The ratio, not the absolute value, is the point.

**Fix:**
- Rederive OP-10.2 and A5.4 item 2 per interface (8 collections x 4 candidates).
- Either make the criterion of AT-8, HP4 and the reader the SUM of dt over the PADCLS records of one interface, or keep the per-record criterion and state the per-interface figure and why it is acceptable against the 8 ms floor.
- Add TIME-D (probe H's shape, padded to 1,024 bytes) to OP-15.3 and to OP-20.3's instruction count.
- Name the time cost in Domanda 7's option a.

### C2-7. Domanda 8 misstates both options' consequences

**Evidence (docs/gate2/domande.md :18-24):**
- **Option a: "Nessun tasto fantasma".** This is false while C2-2 stands (probe C). It becomes true only with C2-2's fix. If C2-2 (a) is chosen, option a also refuses pads whose OTHER reports span packets, a wider refusal that the question must state.
- **Option b: "bisogna cambiare il modo in cui il codice di R0574 ... riceve i messaggi ... e R0576 dipende da una modifica di R0574".**
  - R0574 arms one packet per TD (usb_enum.c:454). Every completion therefore already reaches `usbh_ptr_report(ws, pi, len)` with its own length, one call per packet (usb_ptr.c:232-293).
  - R0576 already edits that function's pad branch under AM_CORES_USB_PAD (spec OP-2, OP-7.3). Reassembly can be R0576's own code in that branch: a per-pipe buffer and the per-ID lengths from pass 1.
  - The release's own question check grades this sentence "UNVERIFIABLE (inference)" (question_check_gate2.txt line 21). The question states it as a fact.
  - The true cost of b is new mechanism in R0576's pad glue (a reassembly state, the per-ID report lengths, resynchronisation after a held or disarmed pipe), its tests and a narrow review. It is not a change to R0574's ratified mechanism.
- **The lead-in "Oggi il codice legge ogni pezzo come un messaggio intero ... (la revisione cieca l'ha mostrato sul codice)".** No generic pad is driven today, and the named pad's 9-byte report fits its MPS of 64. Reviewer 1 inferred this from the code and did not run it. Write "dedotto dal codice".
- **The "fino a 64" figure.** A high-speed pad may have an MPS up to 1,024 and is refused above 64 bytes by the copy, not by packets. Say so in one clause.

**Fix:** rewrite Domanda 8 after C2-2 is settled, then send it to the fresh-session question check.

### C2-8. rdesc_check.py and the spec still disagree in three places

- **(a) There is no projection cap.**
  - OP-5.3 says a projection over proj_cap (1,024) is LONG, and OP-4.6 (3) agrees. RC's `project()` (:330) has no cap.
  - Probe F (45 Push/Pop pairs inside the collection; each Pop is expanded to a 25-byte snapshot) makes a projection of 1,195 bytes. RC predicts `driven len=139/1195`, while the C text says LONG.
  - Fix: add the cap to RC, and add this case to RC's self-test and T-SEL. Also add "a projection over 1,024 bytes" to OP-1.5 (A)(8).
- **(b) The Delimiter-before-Collection rule.**
  - The spec makes any Collection item preceded by a Delimiter set MALFORMED (OP-4.1 :153, OP-1.5 (A)(2), OP-4.6 (4)). HID l.2135 forbids Delimiters only on "Application Collections or Array items".
  - RC checks only depth 0 with value 1 (:262). Probe E (a Delimiter set before a Physical collection) gives RC `driven`, while the spec says MALFORMED.
  - Fix: align the spec to HID ("an Application Collection"). Say what happens to a Delimiter set on an Array Input: the walk treats arrays as variables, the same as on the Pico, so put it in OP-1.5 (D) or refuse it.
- **(c) The C2-1, C2-4 and C2-5 rules** belong in RC as well. After that, re-run port_check/ and the self-test, and record the result in rdesc_check_selftest.txt.

### C2-9. D2 a's "croce": the D-pad usages are refused without his word

- His D2 a option read: "si dichiara joystick o gamepad ... e ha **una croce** o due assi X/Y e almeno due pulsanti" (gate0/domande.md:20-21).
- OP-4.3 refuses a pad whose cross is the HUT D-pad usages 0x90-0x93 (STRUCT; "HUT ... allows it"; "Not a question now"). To him, that is a pad with una croce.
- The reading "croce = hat switch" is defensible, but it is a narrowing of his words that he was not told about. This is the same class of issue as C-10 (a) at attempt 1.

**Fix:** one sentence in the Gate 2 domande's Contesto, or a one-line Domanda: "per 'croce' ho inteso l'interruttore a cappello (hat); un pad la cui croce e' dichiarata come quattro tasti D-pad (0x90-0x93) viene rifiutato e annotato (R-USB-PAD-DPAD)". It can stand as information if he does not object.

### C2-10. Residue from C-5 and C-10 in text that will be placed as dated notes

- A2:82 (the Amends row for A1.4/A1-N4) still reads "annotated: the re-send of state after a drop". Placed in A1 at Gate 3, it would record a deleted mechanism as an amendment. Replace it with "the flush of A2.3 item 2".
- spec:354 (OP-12.1) lists "usageq" among the named refusals. Replace it with the list of OP-4.6.

---

## 3. NOTES

- **N2-1.** On C-7, MK1e inverted means "the checker must say NO finding". R0574's MU entries each expect a non-empty rule set (usb_worker_scan.py:900-915). State how the selftest asserts a positive control: an expected empty set, and a harness that fails if any rule fires.
- **N2-2.** The `if` record's mps is read by RC from the log. C uses `p->mps = wMaxPacketSize & 0x7FF` (usb_enum.c:921-928). State which value the printer logs. For a high-speed high-bandwidth endpoint the two differ in bits 12:11, so B would differ.
- **N2-3.** RC's expected px_walk attributes every LEN record of a (slot, if) to the LAST dev record and the last `if` record of that slot (RC:68, :471-472). Probe `probe_slot.py`: a receiver's two LEN records on slot 1, then slot 1 reused by the Competition Pro, gives `expected px_walk = 0` (truth: 2). The sitting's order (the CPro replugged before the receiver) makes cross-reuse unlikely. However, read_s3b.py at Gate 3 should attribute each LEN record to the dev and if records that precede it in log order.
- **N2-4 (positive).** The walk port equals the C walk on 3,000 random descriptors and 1,587 projections (fuzz.py: 0 mismatches). The identity property holds with the 4-byte snapshot (726 of 726). Reviewer 1's probe descriptors give FIELDBIG (rc256), MULTIPKT (probe3 A and B at MPS 8 and 64), DRIVEN (probe3 C) and DRIVEN with xmax 255 (lmax1). The self-test passes.
- **N2-5.** Domanda 7 a: an adapter with 8 joysticks takes the whole pool (8 slots), so with it plugged no other pad and not the Competition Pro can mount. One clause.
- **N2-6 (editorial):**
  - A5:61 brackets all the calls with one pair of clock reads, while spec OP-6.2 brackets each call. Use the spec's wording.
  - A2:110 "400 bytes" disagrees with spec OP-6.5's 416.
  - A5:54 "about 400 bytes" disagrees with spec OP-10.1's "about 450".
  - A5.1 item 4 and A5-N3 say "W1-W5"; they should say W1-W8.
  - A2-N4 "unless his Domanda 5 says otherwise": Domanda 5 is answered.
  - sitting_plan.txt:3 says "le risposte alle Domande 5 e 6" (should add 7 and 8) and :11 "le quattro correzioni" (now W1-W8).
- **N2-7.** OP-7.5's flush ("send combined (if still != last_sent), clear dirty, px_flush++") does not say whether px_flush counts a flush that sent nothing. IPX3 and IPX5 hold either way; say which.

---

## 4. The two questions (Domande 7, 8)

- Both Recommended options are the ones the spec is written under: Q7 a is OP-4.5 and OP-6.7, and Q8 a is OP-5.2's MULTIPKT.
- Q7 states the facts and the cost correctly, apart from the time per interface (C2-6) and the pool (N2-5).
- Q8 does not (C2-7).
- One narrowing remains unasked: D2 a's "croce" (C2-9).
- Under Q7 a, C2-5 is a further narrowing until it is fixed: one refused collection hides the others.

## 5. His answers D1-D6

- **D1 b:** honoured, and the consequence is now stated exactly (C-12).
- **D2 a:** honoured, except C2-9.
- **D3 a:** honoured under Q7 a once C2-5 is fixed.
- **D4 a:** honoured (the walk's first two Button fields; the decoder is unedited).
- **D5 a:** honoured (am_pad_report.c is unedited; sha in the statement above).
- **D6 a:** honoured. The piece is in src/hal/rpi4/, and src/hal/usbhid/ and the firmware are untouched. The walk is compiled with the K flags only for the Pi, which changes a flag, not the source. His option's promise "dove il codice condiviso e' gia' giusto il Pi legge esattamente come il Pico" holds, because the identity property is fuzzed. C2-3 is where the Pi's repair would read WORSE than the Pico.
