# Blind review: read_s4.py and the S4 run sheet (R0576, worktree r0576-gate0-wt)

This review was read-only. No repository file was edited. `--selftest` was run once and passed (59/59, plus 106 of R0574's cases, 0 wrong). Afterwards `git status --short --ignored` was clean, and no `__pycache__` was left behind.

**Method.** I read `read_s4.py`, `read_s3b.py`, `rdesc_check.py`, the run sheet, spec OP-11.4, OP-11.5 and OP-18, and the firmware printers: `usb_boot.c` (records, status token, drain), `usb_enum.c` (E15 and padcls), `usb_ptr.c` (the counters) and `usb_worker.c` (publication).

I then turned the **real** board log `r0574_s3b_f.log` into an S4-shaped log. The script was `scratchpad/s4/mk_real4.py`. It made these changes:
- the banner became `r0576-f` with ` usb-pad=on`;
- PADCLS records were added after the receiver's **real** dumps;
- a px token was added to every status line;
- a receiver re-enumeration was inserted for step f.

I ran the real reader on that log and on variants of it. One variant re-flows every record through core 0's real drain (`scratchpad/s4/drain.py`).

The unmodified real-based log gives **S4 VERDICT PASS**. On real data, the following all hold:
- the receiver's two lines are predicted equal to `RECV_LINE`;
- the per-dump check passes;
- IP7b, IP8 and IP10b judge 3,777 pairs on the true interval, with 0 violations;
- rule L holds in 9 windows;
- the swaps with "Bubble Bobble.adf" are read correctly;
- the cold check gives 111 ms.

---

## BLOCKER-1: the log runs behind core 3's counters, and the sheet's final 30 s is not enough to print step f's records

**Where**
- `run_sheet.txt:51` says "Lascia girare ancora una trentina di secondi".
- `read_s4.py:283-284` (PADCLS-COUNT), `:290-292` (PX-WALK, the `late` window), `:296-301` (PX-VERDICTS), `:314-315` (RECV-NOT-REPLUGGED).
- The inherited DUMP row (`read_s3b.py:539-541`, through the `_check_dump_per_dump` wrapper).

**Mechanism (firmware)**
- Core 0 prints core 3's `[USBH]` records in one place only: `usb0_drain()`, called once after each status line (`guest.c:1409`, then `usb0_after_status`, then `usb_boot.c:1515-1538`).
- Each drain is capped at whole lines, 512 bytes and 16 records (`USB0_DRAIN_BYTES` and `USB0_DRAIN_RECS`, `usb_boot.c:673-674`).
- The px/pd snapshot is published once a second (`usb_worker.c:270-273`) and captured at the start of each status line.
- So at the end of the boot the snapshot is **ahead** of the printed records. The reader's `late` allowance (`walk` in `[total - late, total]`) only covers the opposite case, where the snapshot is behind.
- The cadence is paced by **guest** status windows of 5 s, and the step-f reset restarts the window (REWOUND), losing up to one drain. This is the same class of defect as N-5: real time assumed where the guest clock governs.

**Evidence from real logs (same hardware)**
- `r0574_s3b_f.log`: every drain prints 5-7 records, about 400-512 bytes.
  - The cold enumeration (about 40 records, USB t of 1-1022 ms) took the status lines t=5 to t=40 to print.
  - The Competition Pro's cold `dev` record appears after the t=40 line.
- `r0573_s3a_f2.log` (a real receiver replug, without R0574's dumps and without PADCLS) shows the receiver's unplug burst:
  - 8 `err ... cc=36` records, then disconnect and gone;
  - then the replug: connect, reset, addr, 3 hid, dev, 3 if.
  - That took 4 status lines (t=25 to t=40).
- In R0576, step f adds 14 rdesc records and 2 padcls to that burst, about 2.9 KB in total. That needs about 6-7 drains, or 30-35 guest seconds.
- On top of that come step e's backlog (about 1 KB, 2 drains) and the 60-second epst batch (6 records, about 450 bytes).
- The sheet allows about 3 s + 3 s + reset + about 30 s, which is about 6-7 drains. It is roughly a coin flip.

**Reproduced** (real-based log, step f placed right after a real Competition Pro replug; the log cut N status lines after the receiver unplug):

| N | verdict |
|---|---|
| 4 | FAIL DUMP (`slot 2 if 1: 10 rdesc records, 12 expected`), plus PADCLS-COUNT, PX-WALK and PX-VERDICTS |
| 5 | FAIL PADCLS-COUNT (`3 PADCLS records, 4 expected`) and PX-VERDICTS (`px_notjoy 4 ... 3 such verdicts`) |
| 6 or more | PASS |

If only the trailing `dev` record is missing, the result is INVALID RECV-NOT-REPLUGGED.

**Why the host tests missed it**
- `inject_s4.py:163` emits every record at its event time, with no drain.
- The synthetic replug is at 205-208 s (`RECV_REPLUG`, line 87) and the log ends at 230 s, which is 22 s later. Under the real drain, the synthetic "good" log would itself FAIL.

**Narrowest fix**
1. **Run sheet:** after step f's Ctrl-Amiga-Amiga, leave it running for at least 90 s (2 minutes recommended) before switching off. The reason should be written there: core 0 prints about 5 records every 5 s.
2. **Reader guard:** if no status line after the receiver's last LEN record is followed by zero `[USBH]` records (that is, the drain never went idle), return INVALID "LOG-NOT-DRAINED" instead of the count FAILs (PADCLS-COUNT, PX-WALK, PX-VERDICTS, DUMP on the final burst). Alternatively, judge those rows only up to the last idle drain and its snapshot. A broken board still FAILs on the drained part.
3. **Generator:** add one drain-faithful good log to `inject_s4` (at most 512 bytes and 16 records per status line).

---

## BLOCKER-2 (low probability, but it has happened): a capture that ends mid-line gives FAIL TORN-DENSE

**Where:** `read_s4.py:139-155` (`torn_rule`, rule (c) "the last status line is torn") and `:269-270`.

**Mechanism.** A line cut off by power-off or capture-stop lacks the kb/pt/pd/px tokens, so it counts as torn. If it is the last line, the boot is FAIL. A cut record line also FAILs: a padcls line becomes PADCLS-FORMAT (`:204-205`), and a cut rdesc line becomes DUMP.

**Evidence**
- `logs/r0564_c4_f_spooky_menu.log` (an F image on this board) ends inside a status line, after 496 of about 1,600 characters (`... fph=12300/15900/19600 f`).
- Across the logs folder: 1 of 159 board logs that contain status lines ends mid-status-line, and 18 of the 159 end on a partial line of some kind.
- Reproduced with the real-based log cut to 496 characters: `FAIL-ROW TORN-DENSE: the last status line is torn`, `S4 VERDICT FAIL`. Cutting it inside the px token gives the same result.
- R0574's own reader was immune to this, because it used `snap[-1]`.

**Narrowest fix:** in `read_s4.py`, before parsing, drop a final line that the raw file does not end with `\n` after, and print it as INFORMATION ("the capture ended mid-line"). Doing this also prevents the inherited STATUS-RATIO INVALID (see MINOR-2).

---

## MAJOR-1: the expected px_walk attributes each LEN record to the device that held the slot BEFORE it

**Where:** `read_s4.py:182-192` (`expected_walk`), which uses `RC.parse_log` (`rdesc_check.py:42`, `dv = devs.get(slot)` at the LEN line) and `before[-1]` for the `if` record. The source is the spec text `usb_other_pads.md:381` (N2-3): "attributed to the dev and `if` records IN FORCE AT ITS OWN LOG LINE".

**Mechanism.** The firmware prints `hid ... rdlen=`, then rdesc, then padcls, and only after those the `dev` and `if` records of the same enumeration. This is the E15 order, visible in the real log at lines 193-216. So the records "in force" at a LEN line are those of the **previous** occupant of the slot.

Internal slots are given lowest-free first (`usb_enum.c:603-613`). If the receiver ever re-enumerates into a slot the Competition Pro held before, its LEN records are attributed to the named device (`dv == NAMED`) and are not counted.

Two ways this can happen on healthy hardware:
- the VL805 hub re-enumerates after step e (the Competition Pro is then on port 2 and gets slot 2, so the receiver on port 3 gets slot 3, the Competition Pro's old slot);
- the receiver is replugged while the Competition Pro is unplugged.

**Reproduced:** with the step-f receiver records in slot 3, the reader gives `PADCLS 4 record(s) ... expected px_walk 2` and `FAIL PADCLS-COUNT` / `PX-WALK`.

**Why the tests missed it:** the `rdesc_check.py` self-test fixture for N2-3 (`:726-727`) puts the `dev` record **before** the LEN records. That is the opposite of the board's order, and is the same class of error as N-5.

**Narrowest fix:** attribute each LEN record to the first `dev` and `if` record of its slot **after** its own line. That is the forward rule that `padcls_rows` already uses (`read_s4.py:218`) and that `parse_log` uses for `g["if"]`. Fall back to the backward record only if no forward record exists.

---

## MINOR findings

1. **MINOR-1: a physical failure is graded FAIL rather than INVALID** (`read_s4.py:316-319`). If the receiver's step-f enumeration hits rd=dropped (the device left during GET_DESCRIPTOR), the learned list makes every later enumeration rd=skip for the rest of the boot (`usb_enum.c:1077-1081, 1460-1465`). No PADCLS is printed, so the result is FAIL RECV-RECORDS (or INVALID if no dev record) for what may be a plug event. It is unlikely: the receiver never dropped in S2b, S3a or S3b. A deliberate decision would be better than an accident here.
2. **MINOR-2: inherited INVALID on a cut final line** (`read_s3b.py:145-159`). A final status line cut before ` ratio=` (its first about 100 bytes) gives INVALID STATUS-RATIO. BLOCKER-2's fix covers it.
3. **MINOR-3: rule L has a hidden criterion** (`read_s3b.py:309-310`). Rule L also FAILs on `ratio != 100`, which the sheet's row (`run_sheet.txt:97`) and OP-18.3 do not list. On real F logs every pre-menu window was ratio=100 (9 of 9), so it is harmless in practice, but the table and the reader disagree.
4. **MINOR-4: possible crash on an unusual descriptor** (`read_s4.py:177`). `pred_line` formats `app[1]` with `%x`. `rdesc_check.pad_line` allows `None` there (an application collection with no usage), so `pred_line` would raise a TypeError on such a descriptor. No device on the sheet has one.
5. **MINOR-5: two line-numbering schemes are mixed** (`read_s4.py:197, 217, 282, 290`). The code compares `RC.parse_log`'s `text.splitlines()` numbering with `L` indices from `split("\n")`. `splitlines` also splits on `\x0b \x0c \x1c-\x1e \x85` (latin-1 NEL), so UART noise containing those bytes would shift every comparison. Both real logs are clean (checked). Fix: replace those characters in `L` before joining.
6. **MINOR-6: three gaps between the sheet and the reader:**
   - step a says "la demo deve andare come sempre", but no question asks about it (R0574's a9 has no counterpart here);
   - OP-18.3's "SW_STATE count unchanged by the typing" is not read from the log (only q7);
   - "a step not done is INVALID" cannot be expressed through the reader (no "na"). An undone mouse or joystick step would come out as FAIL PTR-NO-REPORT or PAD-NO-CHANGE, which the coordinator must override by hand.
7. **Trivial: wrong count in the docstring.** `read_s4.py:36` says the P log has "about 50" status lines. It has 75.

---

## Checked and found sound

- **The 2-second cold rule.** It uses core 3's millisecond clock (real time), anchored on the hub record. The real value is 111 ms (hub t=126, connect t=237). It does not depend on where lines fall in the log.
- **dt <= 2000 us.** Measured with CNTPCT_EL0 on core 3 around the selection only (`usb_enum.c:1049-1052`). It is converted with CNTFRQ on core 0 (`usb_boot.c:560`, `usbh_hw_now` is ticks). The cntfrq cross-check is skipped harmlessly, because no `cntfrq=` appears in this image's log.
- **The receiver lines and identity.** `RECV_LINE` and `RECV_HEX` match the real S3b bytes. The prediction on those bytes, with the if-record mps of 16 and 8, equals the fixed lines. The f=, mps= and len= formats match the printer (`usb_boot.c:526-563`, `fb_hexnz`).
- **The PADCLS regex and px regex.** Both match the printer, including the trailing ` #seq`. An unparsable padcls line gives FAIL PADCLS-FORMAT, and a missing px gives NO-PX. Neither silently matches nothing.
- **IPX1-IPX5.** They match the counter owners (`usb_ptr.c:121-150, 187-236, 669-690`; `usb_enum.c:1049-1072`). R0574's IP1 still holds, because every new frame is counted in pd_chg, pd_mount or pd_unmount. The IP7 drop matches only the `pd_chg ` message.
- **px_mount - px_unmount = 1.** Correct for one pad, and robust to any number of Competition Pro replugs. The real log, with 7 enumerations, gives 7/6.
- **The two-minute minimum.** It uses the guest sum T. The sheet's steps give well over 120 guest seconds (the real S3b gave 630).
- **The swap and reset order.** The extra step-f reset is accepted, and the disk name with a space parses. Both were checked on the real log.
- **Step e on a different port** is not required (lenient, which is fine). Repeated or abandoned enumerations keep the counts consistent, because PADCLS and LEN are both counted from the log.
- **The q1-q9 mapping onto R0574's a-numbers is correct:** a1=q1, a2-a4=q2-q4, a6=q6, a7=q8, a10=q5 (INVALID). q7 and q9 are the reader's own. The verdict order matches the docstring.
- **A broken log passing.** I found no vacuous row:
  - an absent px gives NO-PX;
  - zero walks give PADCLS-COUNT;
  - a driven or different receiver gives RECV-LINE or RECV-IDENTITY;
  - torn lines are capped by TORN-DENSE.
- **The pins.** `PIN_IMG` and `PIN_CFG` equal the delivered files in both folders. The image's banner string carries `r0576-f` and `... usb-ptr=on usb-pad=on disk=spooky_town_fixed.adf`.
