# Blind review s4b: the fix range 5e96e45a..983d64fa (read_s4.py, inject_s4.py, run sheet, OP-11.5/OP-18.3 notes)

Worktree `/home/francesco/aminds-build/r0576-gate0-wt`, branch `r0576-gate0`. The review was read-only. Nothing in the repository was edited, and `git status --porcelain --ignored` stayed clean. The tracked `R0574 .../__pycache__/read_s3b.cpython-313.pyc` was not modified: its timestamp is 07:22, before this review. Every run used `python3 -I -B`.

Scratch work is in `/tmp/claude-1000/-home-francesco/8d703c65-af07-4c63-9210-3497afbd4964/scratchpad/s4b/`:
- `t1.py` to `t6.py` (the variants);
- `rr.py` (a direct `read_boot4` runner);
- `table.txt` (the `--table` output).

## Summary

**No BLOCKER found.** The diff closes BLOCKER-1, BLOCKER-2, MAJOR-1 and the MINORs it claims. A healthy log that follows the sheet gets PASS. I found no broken log that PASSes because of the change.

What I found:
- **One MAJOR:** the held FAILs are held per row *name*, not per instance. Some FAILs are held that undrained records cannot cause.
- **Four MINOR:** RECV-DROPPED's trigger is wider than its stated condition (this is the answer to question 4); the sheet's row on the cut last line is wrong for a cut record line; the sheet's "skipped step" rule conflicts with N-5; the backward fallback in `expected_walk`.
- **Two trivial:** about the cut-line handling.

## Findings

### F1. MAJOR: LOG-NOT-DRAINED holds every instance of DUMP / PADCLS-COUNT / PX-WALK / PX-VERDICTS, including instances undrained records cannot cause

**Where:** `read_s4.py:301` (`DRAIN_DEP`), `:455-462` (`held` and `mine`), `:463-473`. The claim it breaks is in the docstring `:51-53`, in OP-18.3's dated note ("EXACTLY the FAILs undrained records cause") and in the sheet at `run_sheet.txt:129-131`.

**Why the hold is too wide.** The firmware ring is FIFO:
- E15 prints hid LEN, then rdesc, then padcls; dev and if come after them.
- A drain prints a prefix of the queue.

So undrained records can only produce these four shapes:
- the printed PADCLS records are FEWER than the LEN records (a LEN record at the tail with its padcls unprinted);
- the snapshot is AHEAD of what was printed (`px_walk > len(cnt)`, or `px_<v> > n_all`);
- the LAST dump in the record stream is short.

These shapes can never come from the drain, but they are still held:
- more PADCLS records than LEN records;
- `px_walk` BELOW the printed count (the `late` window already covers a snapshot that is behind);
- a bad rdsum, or a short dump that is followed by later records (for example the COLD dump).

**Scenario and evidence** (`s4b/t3.py`; `inject_s4.good4(drain=1, epst=...)`):

| injected defect | drained log (end 330) | undrained log (end 230) |
|---|---|---|
| a duplicate cold PADCLS (5 PADCLS, 4 LEN) | FAIL PADCLS-COUNT | INVALID LOG-NOT-DRAINED, `NOT-JUDGED PADCLS-COUNT` and `NOT-JUDGED PX-VERDICTS` |
| the cold dump's rdsum off by one | FAIL DUMP | INVALID LOG-NOT-DRAINED, `NOT-JUDGED DUMP ... sum 0x271d, rdsum 0x271e` |
| px_walk one below the printed LEN records | FAIL PX-WALK | INVALID LOG-NOT-DRAINED |

**Effect.** No broken log PASSes. The repeat, drained, shows the FAIL. But when the log is also undrained, a real code defect reads INVALID first. That breaks N-5 for those instances and costs a second board visit against "UNA VISITA, UN SOLO AVVIO".

**Narrowest fix.** Hold an instance only if it has a drain-consistent shape:
- PADCLS-COUNT only if `len(recs) < len(cnt)` and every uncounted LEN record comes after the last PADCLS record;
- PX-WALK only if `x.walk > len(cnt)`;
- PX-VERDICTS only if `x[k] > n_all`;
- DUMP only for a dump that is short and that no non-epst ring record follows.

Alternatively, as blind_review_s4 suggested, judge the four rows up to the last idle drain and its snapshot.

### F2. MINOR: RECV-DROPPED's trigger includes E18's rd=skip, which is not a drop (the answer to question 4)

**Where:** `read_s4.py:433`: `rdrop = [h for e in recv for h in e["hids"] if h["rd"] in ("dropped", "skip")]`.

**The exact condition** (as coded, through R0574's `usb_records`, which attaches to a `dev` record every hid record of its slot pending since that slot's previous `dev` record): RECV-DROPPED fires iff some `dev` record with vid:pid 3151:4011 carries such a pending hid record with `rd=dropped` or `rd=skip`. Firmware sources of those records:
1. **`rd=dropped`:**
   - `usb_enum.c:1488-1493`: `C.abort` is set by `usbh_port_detach` (a disconnect on the port during the E15 GET_DESCRIPTOR(Report) request);
   - `:1602-1606`: the E15W wait (a non-success completion followed by a disconnect within 1 s).
2. **`rd=skip` at E15** (`:1098-1101`): the vid:pid is on the learned list, which only a prior `rd=dropped` in the same boot can put it on.
3. **`rd=skip` at E18** (`:1578-1583`): a STALL of the keyboard's SET_PROTOCOL(boot). It is logged with `note what=kbdproto`, BEFORE the dev record (`usbh_dev_records`, `:1199`). The receiver never left the bus.

**Evidence** (`s4b/t2.py`): a step-f E18 skip plus a kbdproto note, with the receiver connected throughout and q9 no, gives INVALID RECV-DROPPED. Without the skip the same answer is FAIL ANSWER-RICEVITORE. With realistic counters (the keyboard not mounted), R0574's NOT-PRESENT FAIL is also printed NOT-JUDGED.

**Question 4 answered:**
- **Through path 1, practically no.** R0576 did not change the descriptor request: E15's GET_DESCRIPTOR is R0574's MJ-9.1 request, unchanged by the diff since main, and S3b asked the same receiver with no drop. The only R0576 code inside the E15 window is `usbh_padcls`. It runs between if1's completion and if2's request, issues no transfer and touches no port register. For the receiver (notjoy) it returns before any slot or `pm` write (`usb_ptr.c:248-284`).
- **Path 3 is the hole.** A host-side defect that corrupts a pipe's `ifn` or `cls` would make SET_PROTOCOL STALL and read as "the receiver left the bus" (INVALID twice, then the coordinator stops) instead of FAIL. This is unlikely, but it is not a plug event.

**Fix:** count `rd=skip` only when an `rd=dropped` for the receiver appears earlier in the log, or exclude a skip followed by `note what=kbdproto` on the same slot. Separately, the trigger also fires on a drop at the COLD enumeration. There R0574's NO-REPORT / MENU-NOT-OPENED are not held, so the result is FAIL. That is inconsistent with "a plug event", but conservative.

Also verified as sound: a drop at if2 AFTER if1's LEN, dump and padcls, where the receiver comes back into slot 2 or into slot 4, gives INVALID RECV-DROPPED with no PADCLS-COUNT or PX-WALK (`t2.py`).

### F3. MINOR: the sheet's row on the cut last line says "SOLO INFORMAZIONE", but a cut record line gives NON VALE

**Where:** `run_sheet.txt:113` against `read_s4.py:285-286` (`drain_idle`) and the docstring `:49-50`.

**Evidence:** a cut `[USBH] padcls ...` or `[USBH] rdesc ...` fragment gives INVALID LOG-NOT-DRAINED (`t1.py`; that is the right verdict). The sheet should add: "salvo una riga di record USB tagliata: LOG-NOT-DRAINED".

### F4. MINOR: the sheet's skipped-step rule conflicts with N-5

**Where:** `run_sheet.txt:68-69` ("il NON VALE lo scrivo io dalla tua parola, anche se il lettore dice altro") against `:129-131` (a FAIL of the log comes first; the ONE exception is the NOT-JUDGED rows).

**Effect:** a skipped step plus an unrelated log FAIL (for example IPX4) is INVALID by line 69 and FAIL by line 129. The rule should say which one wins. Following N-5, it is a FAIL that does not depend on the skipped step.

### F5. MINOR: the backward fallback of `expected_walk` can attribute an abandoned enumeration's LEN record to the next occupant of the slot

**Where:** `read_s4.py:259-262` (`near`).

**Scenario:** a non-named enumeration is abandoned after a LEN record (rd=dropped at a later interface). The slot is then taken by ANOTHER device before this device's dev record, and that device is the Competition Pro (NAMED). The LEN record is then attributed forward to NAMED and not counted, while its PADCLS was printed. The result is FAIL PADCLS-COUNT / PX-WALK, and RECV-DROPPED does not hold those rows.

**Likelihood:** it needs a drop plus the untouched Competition Pro re-enumerating into that exact slot. The realistic flow (the receiver comes back into the same slot, or into another one) is correct (`t2.py`).

**Fix:** bound the forward search by the slot's next `gone` record (`usbh_job_to_remove` prints one after a drop).

### F6. Trivial

1. **The 8-byte window.** A capture cut inside the first 8 bytes of an epst line (`[U` up to `[USBH] e`) counts as a record and gives INVALID LOG-NOT-DRAINED on a healthy log (`t1.py`, "cut epst '[USBH] e'"). The odds are about 1e-4 per sitting.
2. **A lone `[`.** A cut `[` (1 character) is treated as not a record, although the docstring (`:280`) says "too short to tell" counts as a record.
3. **`\n\r` line ends.** A file with `\n\r` line ends gives a misleading "CUT MID-LINE (0 characters)" INFORMATION. The verdict is still PASS.

## Questions 1-6: what I checked and found sound

### 1. LOG-NOT-DRAINED

**The idle definition matches the firmware:**
- `usb0_drain` (`usb_boot.c:1513-1533`) prints whole records, FIFO, `<= 16` records and `<= 512` bytes a call, and stops early only when UART room falls below 1,024 + n.
- It is called only from `usb0_after_status`, after the status line's newline (`guest.c:1407-1409`).
- The `RING` names equal `usb0_format_rec`'s cases (`usb_boot.c:292-353`), and every record prints ` t=`.

**Why idle implies a consistent snapshot:**
- An empty drain after status line a means the ring was empty.
- A counter that the next snapshot can include is published within a second of its record being logged. That record was printed before that snapshot's drain, or it is itself the "last record".
- epst records are on core 3's own clock (`usb_worker.c:254-256`, 60 s and up to 10 batches) and carry no counter, so excluding them from "last record" is right.
- The UART-room residual is negligible in the untouched tail. Status lines are at most 1,608 bytes in the real log, plus about 150 for px. That leaves about 2,300 bytes free of 4,096, more than 1,024 + 512.

**A healthy log that follows the sheet is idle:**
- The real-size step-f backlog (36 records, 2,889 bytes, including the 8-record err burst) took 7 drains through the real drain (`s4b` script on `mk_real4b err 30`). Idle then needs 2 more lines: about 45 s against about 24 lines in two minutes.
- With the synthetic generator, idle is reached at end=240 for step f at 205-208.
- Both real-based variants (step f in slot 2 with the err burst, and in slot 3) PASS through the real drain when the step-f backlog drains first.
- **Residual (correct behaviour, not a defect):** any USB event in the last ~15 s gives NOT-DRAINED (repeat), for example the Competition Pro's spontaneous leave-and-return seen at S2b.

**The first reviewer's derived logs** (`d_5`..`d_10`, `de_4`..`de_9`) now read INVALID LOG-NOT-DRAINED instead of FAIL. The real-based `r0576_s4_f.log`, `v3`, `v_stepf_slot4` and both cut variants PASS.

**The precedence set by name is exactly right**, but see F1 for instances. Undrained records can cause DUMP, PADCLS-COUNT, PX-WALK, PX-VERDICTS and RECV-NOT-REPLUGGED, and nothing else:
- RECV-RECORDS cannot be caused: FIFO puts both PADCLS before the receiver's dev record.
- PADCLS-NO-DUMP, RECV-LINE, RECV-IDENTITY and PADCLS-PRED/DT are record-local.
- IPX1-5, PX-MOUNT, PX-RID, PD-LOST and R0574's snapshot rows do not count records.
- NAMED-NOT-TAKEN, NAMED-RDESC and NO-PAD-ENUM are cold rows, drained within about 40 s.
- CPRO-NOT-REPLUGGED is shadowed by RECV-NOT-REPLUGGED, and both yield anyway.
- LOG-NOT-DRAINED also outranks R0574's later INVALIDs and q1/q5/WRONG-SHA. That is documented as step (2b) and harmless, because both are INVALID.

**R0574's rewriting is correct.** When R0574's verdict names a held row, the first unheld R0574 FAIL is substituted. When there is none, the result falls through to the INVALID.

### 2. The cut last line

| input | result |
|---|---|
| `\n` / `\r\n` | nothing dropped |
| lone `\r` at the end | dropped, INFORMATION, PASS |
| empty file, only `\r\n`, one unterminated line | exit 2 (Unreadable) |
| cut status line (496 or 60 characters, inside px) | PASS |
| cut padcls or rdesc line | INVALID LOG-NOT-DRAINED, not PADCLS-FORMAT or DUMP |
| cut non-ring `[USBH] lost` line | PASS |

R0574's `lines_of` is wrapped in the private instance, and R0574's `read_boot` resolves it through the module global, so the drop applies to R0574's rows too. No FATAL can be lost to the drop: every FATAL path ends in `\n` and `uart0_tx_flush()` before the halt (`smp_rpi4.c:583-597`; `guest.c:997-1012`, `:1080-1089`, `:1243-1247`).

### 3. The px_walk attribution

The board's order is confirmed in firmware (`usbh_dev_records`, `usb_enum.c:567-590`, called at `:1199` after E15-E18) and in the real log (hid, rdesc, padcls, then dev, if). Each of these gives PASS with the expected count:
- the receiver in the Competition Pro's old slot 3 (synthetic, drained, and the real-based `stepf_slot3`);
- the receiver replugged twice in a row, into the same slot or a new one (6 PADCLS, expected 6);
- an if2 drop after if1's LEN, with the receiver back in slot 2 or slot 4.

The FPK case was re-declared correctly: a LEN record of the named device is no longer an expected walk. `text_of` covers every character `str.splitlines` splits on that latin-1 can produce. Only F5 remains.

### 4. RECV-DROPPED

See F2 for the exact condition and the one hole.

### 5. The selftests

| command | exit | result |
|---|---|---|
| `read_s4.py --selftest` | 0 | 85/85 injections; 106 R0574 cases ok, 62 skipped, 0 wrong |
| `inject_s4.py --table` | 0 | 85 of 85, no `*** WRONG` rows; FPA-FPR accounted |
| R0574's `read_s3b.py --selftest` | 0 | inject_s3b 171/171 |

The run sheet's figures (85; 106) match.

### 6. The run sheet against the reader

These are consistent apart from F3 and F4:
- the step order a-f and the two untouched minutes;
- the "circa cinque ogni 5 secondi / una quarantina" figures (measured: 5-7 a drain; 36 records);
- the DURATA line (about 7.5 minutes of steps; the real S3b took 630 s);
- the NON VALE list (`:125-128`), which includes LOG-NOT-DRAINED and RECV-DROPPED;
- the NOT-JUDGED exception (`:129-131`);
- the table rows `:107` (rule L with ratio=100, as in `read_s3b.py:309-310`), `:111`, `:112` and `:114`;
- the reader's `TABLE`.

The PASS demonstration in `s4_injections.txt` §5 is a drained, CRLF, two-minute-tail log with "20 status line(s) after it".
