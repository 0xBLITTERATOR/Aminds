# R0568: blind Gate 2 of ADR-0090 Amendment A2 (draft 1), attempt 1

| | |
|---|---|
| Reviewer | subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5), blind |
| Input | `r0568-gate0` at `079af466` (git archive in `/home/francesco/aminds-build/r0568-a2-review1/tree/`) |
| What was read | CLAUDE.md; ADR-0088 (S1, S2, A2); ADR-0090 (D11, D12, :117-118); spec revision 5; the four drafts; the S2 record, records and reader output; the investigation; the answers; the S2 run sheet and plan; the cited worker, fake and boot code; xHCI 1.2c (`600f7954…`), USB 2.0 (`be003e98…`), HID 1.11 (held: `web/specs/hid1_11.pdf` `206272da…`, matching ADR-0088:42); rpi `xhci-pci.c` and `xhci-ring.c` for the investigation's citations only |
| Nothing written, built or run | |
| Record | committed by the coordinating session from the reviewer's final message, 2026-11-25 |

**Recommendation: BLOCKED.** The design is sound in outline: the two rules, the TT condition, the bound of four and the DMA budget hold. Four citation defects block it; B-2 takes away H35's "NAK" signature as written. Seven conditions follow. This is a recommendation for his approval, not a gate pass.

## BLOCKING

**B-1. The USB 2.0 pages use the wrong convention, and one citation is misattached.**
- **The problem.** The draft says "PDF pages" (`:40`; ADR-0090:117-118, where folio = PDF − 28), but it cites folios:
  - §11.17.1 is PDF 392;
  - §11.24.2.7.2.1 is PDF 459;
  - §11.24.2.7.1.1 is PDF 456;
  - §11.20.4 is PDF 421;
  - §9.2.7 "p.280" is wrong under both conventions (folio 247, PDF 275);
  - §5.7.3 at PDF 76 is right.
- **Where:** draft `:73-76`, `:108`, `:120`, `:207`, `:213`; delta `:40-41`, `:49`.
- **The misattached citation.** Draft `:76` cites §11.20.4 for "as a stall status result". §11.20.4 is Interrupt IN sequencing: the TT keeps trans_err and returns ERR.
- **Fix:**
  - restate the pages in PDF numbering;
  - move §11.20.4 to the cc 36 clause (`:80`), with ERR → cc 36 graded [INF].

**B-2. The epst record's TR Dequeue is undefined while the endpoint is Running.**
- **The source.** xHCI Table 6-10, p.416: as Output, the field "shall be undefined when the endpoint is not in the Halted or Stopped states". EP State 1 also covers "waiting for a doorbell ring" (Table 6-8, p.413).
- **Where the draft relies on it:**
  - "TR Dequeue does not move … NAKs" (`:168-171`);
  - H35 REFUTED "NAK" (`:226-228`);
  - delta A12 (`:62`), A15 (o), B6 N38/N38u (`:112-114`);
  - B9 F4 (`:151`);
  - the sitting plan `:62-63` and ratifica `:26-27`.
- **Fix:**
  - print deq as INFO only, marked undefined while Running;
  - define the NAK signature as EP State 1, n at 0 across two snapshots, no err record, and the enqueue showing a TD posted;
  - add "a TD never scheduled" to NOT SEPARABLE;
  - stop the fake giving a meaningful deq while Running;
  - add a reader mutant.

**B-3. HID 1.11 on idle keyboards is misread.**
- **The quote.** Draft `:187-191` quotes Set_Idle at "(PDF p.62)"; the quote is on PDF p.63. The draft concludes "an untouched keyboard NAKing is normal HID behaviour".
- **What HID 1.11 says.** NAKing is what Set_Idle causes, and P3 sends no Set_Idle.
  - §7.2.4 (PDF p.63): "The recommended default idle rate … is 500 milliseconds for keyboards".
  - Appendix F.3 (PDF p.84): "The Boot Keyboard shall send data reports when the interrupt in pipe is polled, even when there are no new key events. The Set_Idle request shall override this behavior."
- **The contradiction.** The draft's reading also contradicts the ratified D11.4 (ADR-0090:694-697: "a keyboard may report while untouched").
- **What follows.** if0 is 3/1/1 (#24), a boot keyboard, and the receiver is the bus-powered USB device. So 545 s of silence on if0 goes against F.3 in any keyboard state. Two places overstate as a result:
  - A2.5's "exactly S2's silence" (`:178`);
  - CONTEXT's "[INF from his answer]" (`:89-90`).

  "A receiver NAKs while unpaired" is a HYP against the class text.
- **SET_PROTOCOL.** §7.2.6's "should" (PDF p.64) is quoted correctly. F.4 (PDF p.85) has "The system shall issue a Set_Protocol request", but only for non-USB-aware (BIOS) boot-protocol systems: cite it with that scope.
- **The admission claim.** `:303-304`'s "only for what D11.4 already cites" is false. The conclusion stands on ADR-0088 S1 (`:42`), which admits HID 1.11's class requests.
- **Fix:**
  - correct CONTEXT, A2.5, A2.6 and H35;
  - H35 reads the receiver's pipe counts whatever --kbd says (n > 0 on any pipe confirms FS periodic delivery through the TT);
  - carry F.3 and F.4 into his question 2.

**B-4. The spec delta's line anchors are stale** (delta `:6` says "at aed77d0c"; they fall about 18 lines early).

| Item | Delta says | Actually at |
|---|---|---|
| E12-E13 | :544-549 | :562-567 |
| E15 | :550-553 | :569-571 |
| E16 | :554 | :572 |
| H9 | :586-588 | :604-606 |
| H10 | :589 | :607 |
| 6.8 | :600-603 | :618 |
| 6.10 | :611-620 | :629-639 |
| 6.11 | :622 | :640 |
| 7.2 | :683 | :701 |
| 8 | :716 | :738 |
| 9 | :825 | :844 |
| 4.1 | :173 | :190 |

**Fix:** re-anchor every item.

## CONDITIONS

**C-1. Rule 1's races need a stated mechanism and tests.**
- **Debounce against removal.**
  - The debounce end is one-shot (`usb_enum.c:284-291`, `usb_hub.c:129-137`).
  - `usbh_ws_free` (`usb_enum.c:466-494`) clears the child without queuing the port again.
  - So if J_REMOVE runs after the 100 ms debounce (for example behind a J_ENUM waiting 1 s under U7), the re-attached device is never enumerated.
  - Specify the mechanism: at slot free, a port with conn=1, the debounce over, not queued and no child gets a J_ENUM. Add a scenario and a mutant.
- **Idempotence.** Extend the guard at `usb_enum.c:323` to the running job.
- **A connection change left over from the reset.** HR_GPS (`usb_hub.c:305-326`) clears only C_PORT_RESET.
  - State the rule, using PORT_ENABLE, and test it.
  - Regrade `:109` "[INF, necessary]" as [INF].
- **The U7 wait.** HB_W_CLR (`usb_hub.c:464-475`) calls `usbh_port_change` only for connected=0. Name this site.
- **Root ports.** Root-port H9a (delta A9) needs a scenario and a mutant.

**C-2. Re-enumeration has no bound, and H32 REFUTED needs two branches.**
- **The cycle.** A drop detected later than 1 s after the request leads to:
  1. rd=stall;
  2. the pipe armed;
  3. the cc 36 resets;
  4. a rule-1 removal and re-enumeration;
  5. the same request again, and the cycle repeats.

  The gap at S2 was 237 ms (#28 → #35), against a status interval of 256 ms.
- **Fix:**
  - Put the VID:PID on the dropped list after a rule-1 detach of a device whose last enumeration was rd=stall with zero reports, or set a per-port limit.
  - Add a scenario.
  - Split H32 REFUTED into "genuine STALL" (no port change follows) and "late drop" (a rule-1 detach follows).
  - State the cost of a genuine STALL that never disconnects: 1 s per interface, up to 4 s per device, with the engine serialised meanwhile.

**C-3. H32 and H33 do not separate what they claim.**
- **H32 CONFIRMED** does not check that the request ended in STALL. Under rule 2 a non-STALL failure also logs rd=dropped, and the hid record carries no completion code (`usb_enum.c:1067`, `:1107`).
  - Fix: log the completion code and require cc 6.
- **H33** is the worker's own reaction, so it cannot be refuted.
  - Fix: CONFIRMED requires a new addr record, then a dev record with the same VID:PID on the same port.
  - REFUTED is a failed reset or address, or PORT_ENABLE=1 in the folded record.
  - Or make H33 a T-row.

**C-4. A2-v's consequence must be put to him.**
- **The consequence.** With --kbd no, T3 and AT-10 pass on two devices, and R0568 could freeze with the keyboard never having delivered on the Pi (`s2b:75-76`). That changes ADR-0090 D15's T3 and moves part of the acceptance to P4.
- **What his sheet says.** Only "Con 'no' la tastiera non si giudica" (`ratifica:28-29`, `:35`).
- **Fix:**
  - State the consequence and the alternatives neutrally, for example: "no" makes the sitting INVALID, repeated once; or T3 stays at three devices.
  - Use one wording throughout: "accesa, associata e usata" against "accesa e associata".
  - After B-3, --kbd gates only how zero counts are read.

**C-5. His sheet is not neutral.**
- **The joystick's drop.** `ratifica:13-15` states the drop, the return and "arriva come uno STALL" as facts; they are [INF]. Word it as "la spiegazione più probabile, dedotta, non osservata".
- **Question 2.**
  - Option a has a reason and a cost; option b has only a cost. Add b's benefit: if the receiver waits for the request, the keyboard could pass at S2b.
  - Label "il protocollo cambia solo il loro formato" as an inference.
  - Add F.3 and F.4 (B-3).

**C-6. A valid S2b capture can leave H35 unread.**
- **The gap.** The INVALID bound is two minutes (`s2b:79-81`), but H35 needs the 120 s and 180 s snapshots.
- **Fix:** name H35 NOT-REACHED for that case, or move the bound to the third snapshot.

**C-7. The drain arithmetic is wrong.**
- **The figures.** The draft says "two status lines" for 32 records (`:166-167`). D14.3 allows 512 bytes and 16 records per line (`usb_boot.c:483-484`, `:1185`). epst is about 75-80 bytes, so about 6 fit per line, and 32 records take 5-6 lines; S2b's six pipes take one.
- **Fix:** correct the figures, and state the worst case against the 256-record ring (`usb_cells.h:32`) during an enumeration burst.

## NOTES

1. "2.4 GHz" (`:66`) is not in his answer: mark it [INF] or drop it.
2. len=84 (#23) = 9 + 3 × (9 + 9 + 7), so the receiver has exactly three interfaces, one endpoint each [INF]. With all three armed, ifx logs nothing for it at S2b; say so. The if record for if2 carries what the investigation's section 5 asked for.
3. ifx should derive "-" from neps = 0 or ep = 0, not from mps = 0 or bint = 0; both of those are legal values.
4. The S2b outcome table needs rows for: the joystick failing with H32 REFUTED; H35 "halted"; the mouse failing.
5. S2 asked him to replug into BLU basso, yet the replug logged on port 4. So "come in S2" (`s2b:42`) is not established; ask him which socket he used.
6. "Never an S2 source" (B9 `:140`) mixes up the sitting and ADR-0088 S2. F3's cc 36 for an absent device rests on one boot's observation.
7. The mpsmax note has no scenario and no mutant.
8. --kbd must be required, as --demo is.
9. His sheet should say in one line that comparing the fields against Linux's generic code "needs his ruling, if wanted" (investigation section 1).
10. N36's 237 ms runs from the STALL record (#28) to the port record (#35).
11. [HYP, admitted "VL805 quirks"] XHCI_EP_CTX_BROKEN_DCS is set for this controller (`xhci-pci.c:468`; `xhci-ring.c:682-684`). epst masks DCS. This supports B-2.

## Checks that passed

**Primary claims, each present at its section:**
- USB 2.0 §11.17.1 (folio 364), §11.24.2.7.2.1, §11.24.2.7.1.1, §11.24.2.7.2.2, §9.2.7's content, and §5.7.3 at PDF 76;
- xHCI §4.14.3.1 p.244, Table 5-27 p.376 CSC (which supports rule 1 at root ports), Table 6-8 p.413 and Table 6-90 p.469;
- the Parent Hub Slot ID rule (text layer `:3826-3838`), which supports rule 2's TT condition;
- HID §7.2.6, PDF p.64, verbatim.

**Code anchors:** `usb_enum.c:310-314`, `:1072-1091`, `:1105-1109`, `:681` (cited as :680); `usb_hub.c:133`; `am_pad_quirk.h:5-7`; and the fake's anchors.

**Sources:** no lineage and no Circle is cited in the drafts (only `:259` mentions one, as an alternative), so ADR-0088 A2 is respected.

**His answers:**
- A2-i to A2-iv lie within his "a";
- A2-vi is put to him;
- A2-ii is reasoned;
- G3-F5 is correctly closed.

**DMA:**
- 197 pages, 806,912 bytes (+65,536);
- .bss is 11,165,176, under the bound of 11,963,248;
- the scratchpad pages are 69-196;
- the report areas fit §5.7.3.

**Packing:** ifx and epst fit `usb_rec_t`.

**Default images:** byte-identical by construction (`CMakeLists.txt:1017-1021`; `guest.c:32-34`, `main.c:37-40`).

**Form:** an amendment, not a new ADR, is justified.

**Boundaries:** core 3's HAL only; the guest is untouched; the cells are unchanged.

**§4.4:** holds.

**Tests:** N36 and T-READ2 (q), with K77, K79 and K81, would have caught S2's joystick failure.

**The S2b sheet:** one boot and one row, a pairing check on a PC, keys pressed twice, and the rollback `kernel8-r0569-shipped`.

## Not verified

- No build, test, mutant or identity run.
- The PDF pages were not rendered.
- `read_s2.py`'s current grammar.
- The size of `usbh_state` after A2.
- Whether the fake re-reports a port while a C_ bit is set.
- The board's socket-to-port map.
