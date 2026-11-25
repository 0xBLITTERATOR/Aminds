# R0568 sitting S2b (ADR-0090 A2): read, verdict FAIL (T4, T5) on the joystick's naming

**Date:** 2026-11-25. This was Francesco's sitting: one boot, with one banner in the log. It is recorded by the coordinating session.

| | |
|---|---|
| Image | `/home/francesco/aminds-target-images/kernel8-r0568-s2b-usbhost/kernel8-r0568-s2b-usbhost.img`, sha256 `980692262de115446b43b8c519691e05a483642b7bcf0ffa19518dccc97dde3b` (re-checked against its SHA256SUMS before the sitting: OK) |
| Log | `logs/r0568_s2b_usbhost.log` (gitignored, root-owned): 141,343 bytes, sha256 `ae62532b6530073a6855b0d2ed1eaa65c0b79c2f1961c78e8266f9d01f71d7a1`. The last status line is at t=495 s. |
| His words | "sì, sì, blu in basso, stesso joystick" (`risposte_s2b.md`) |
| Reader | `python3 -I -B tests/target/read_s2.py <log> --demo si --kbd si` gives "S2 VERDICT FAIL (T4, T5)", exit 1. The full output is `s2b_reader_output.txt`. |
| Records | Every `[USBH]` record (123 lines, no ROM or ADF bytes) is in `s2b_usbh_records.txt`. |

## What passed [OBS, one boot]

- **The boot path and the worker (G1, B1, B2, P1, C1-C3).** The core-0 boot path runs B1-B8 as in S2, with link up and start=1. The worker on core 3 stays at st=run to the last line, with 13,184 polls per Amiga second and stk=560. There is no FATAL, no fault and no flip WARNING.
- **The hub and the three devices (T1, T2, T6).** The internal hub 2109:3431 enumerates at HS. Three HID devices sit behind it at once, none of them abandoned:
  - the mouse 046d:c05a, LS, port 1;
  - the receiver 3151:4011, FS, port 3, with three interfaces armed;
  - the joystick, FS, port 4.
- **Reports from all three (T3).** The counts are:
  - mouse: 802;
  - receiver: 138 on if0, the boot keyboard;
  - joystick: 14,354 while it was 0738:2217.
  
  **H34 CONFIRMED.** FS periodic traffic through the VL805's TT works: the receiver counts 138 with no cc 36. **H35 CONFIRMED.** The receiver delivers.
  
  All 138 reports came on DCI 3, the boot-keyboard interface. That interface was armed in S2 too, and counted 0 there. The third interface, which A2 armed (DCI 7), stays at 0, and so does DCI 5. In S2b the keyboard was also switched on and paired (his answer 2), which S2 never observed. **The log does not separate A2 from the keyboard's state as the cause** (question check, `question_check_s2b.txt`).
- **H33: INFO, not the reader's CONFIRMED.** The folded port change (#29 on hub port 4) is followed: gone detach, a reset, a new addr and a dev record. But H33's sign needs the same VID:PID on the same port, and the identity changed. The reader assumes "same" when the earlier enumeration has no dev record (`read_s2.py` :246). This is a reader defect, recorded here, not corrected after the sitting. The reader's H22 line also prints "the replug on None", although the replug is on hub port 2 (#54). Its H32 line reads the replug as the first enumeration (:196-225). H32 is neither confirmed nor refuted: the drop matches its first three signs (#30-#32), but the return was not rd=skip. The descriptor was asked again and answered under a new identity.
- **H22 (the socket map).** With his answer 3, the map is:
  - upper blue = port 1;
  - upper black = port 3;
  - lower black = port 4;
  - lower blue = port 2.
- **Rule L.** It holds in all 99 windows (information, R-USB-RULEL-S2).
- **D.** His words are "sì".

## What failed: T4 and T5 [OBS]

The reader names the joystick by spec 10 T2's rule: "0079:181C if present, else the device he unplugged". In this boot the same physical joystick (his answer 4) appeared with two identities on the bus:

| t (ms) | record | what it shows |
|---|---|---|
| 1,015 | `addr slot=3 ... port=hub=0.4` | The first enumeration on the lower black socket. |
| 1,259 | `port hub=0.4 ev=connect`; `hid slot=3 if=0 rd=dropped cc=6`; `gone slot=3 reason=detach` | At its report-descriptor request the device leaves the bus. Its VID:PID was 0079:181C. It has no dev record, because that record follows the hid records. The VID:PID is inferred from the next row: rule 2 (`usb_enum.c` E15, `usbh_drop_add`) listed it, so it was dropped. |
| 1,534 | `hid rdlen=49`; `dev ... vid=0x0738 pid=0x2217`, if 3/0/0 ep 0x81 mps 8 | It returns on the same port as **0738:2217**, answers its report descriptor and sends 14,354 reports. |
| 119,105-119,177 | `err slot=3 cc=36` x4 (reset, reset, reset, disarm) | These are split errors while he unplugs it. |
| 119,293 | `port hub=0.4 ev=disconnect`; `gone slot=3 reason=detach xfer=14354` | **The unplug**, at t > 20 s. |
| 140,032-140,306 | `port hub=0.2 connect/reset`; `addr`; `hid rd=skip`; `dev ... vid=0x0079 pid=0x181c` | **The replug** on the lower blue socket, as **0079:181C**. Its report descriptor is skipped because 0079:181C is on rule 2's list, and it keeps that identity. |
| 180,000-480,000 | `epst slot=3 dci=3 ... n=4845 ... 41492` | The replugged joystick delivers. Its slot count is 43,447 at t=495 s (status line `x=3:43447`). |

0079:181C is present (the replug), so the reader names it "the joystick". T4 then looks for a gone detach of that instance at t > 20 s and finds none, because the instance that left was 0738:2217. T5 looks for a new enumeration after T4's record, so it fails with T4.

**The unplug and the replug did happen and were handled:**
- the detach at 119,293 ms;
- the re-enumeration at 140,306 ms;
- reports after it.

What failed is the spec's naming rule. It assumed a device keeps one identity.

## The pattern [INF, not established]

- The Competition Pro is 0079:181C when it is plugged in.
- **Report descriptor requested:** it leaves the bus at once and comes back as 0738:2217. This happened at the S2b boot. S2 shows the same self-detach at 1,258 ms (#35), but S2's code did not act on it.
- **Report descriptor not requested:** it stays 0079:181C. This happened at the S2b replug, with rd=skip.

Whether the request triggers the switch, or a timer inside the device does, is not established. Both identities deliver reports. In the three enumerations where a report-descriptor request was made, the port change came about 256 ms after the port reset: S2's boot and replug (#35, #48), where the request had already been answered with a STALL, and S2b's boot (#29), where it was still pending. At S2b's replug, with no request, there was no change. Which identity, and which report format, the Amiga's joystick will read is a P5 matter (mouse and joystick, which may merge into P4 by his decision at P4's Gate 0: the state file, Roadmap v2.4).

## The decided outcome table

The table in `sitting_plan_s2b.txt` has no row for a FAIL on T4/T5 with all three devices delivering. Under the plan, a valid boot is not repeated and the correction is proposed to him. Next: the question to him, after its question check (`question_check_s2b.md`).

## The re-reading under spec revision 7 (2026-11-25)

His answer was "a: correggo regola e rileggo (Recommended)" (`risposte_s2b.md`). Revision 7, which names the joystick by lineage, was RATIFIED: "a: ratifico (Recommended)" (`ratifica_rev7.md`), after three blind reviews and a mechanical check. Its Gate 3 is at `25d45f57` (`../gate3_rev7_record.md`). The same log was then read with the same command and the same answers. The output is in `s2b_reader_output_rev7.txt`.

| Row | Result |
|---|---|
| T2 | PASS. Three HID lineages: mouse {046d:c05a}; keyboard {3151:4011}; joystick {0738:2217, 0079:181c}, joined by links b and c. |
| T3 | PASS. Mouse 802, keyboard 138, joystick 57,801. |
| T4 | PASS. The joystick was unplugged at t=119,293 ms (disconnect #47). |
| T5 | PASS. It was replugged on slot 3 and sent 43,447 reports after the replug. |
| T6 | PASS. |
| H22 | INFO. The replug was on hub port 2. |
| H32 | INFO. Neither CONFIRMED nor REFUTED. |
| H33 | INFO. The identity before the change is not recorded. |
| Verdict | **S2 VERDICT PASS** |

S2's log re-read under revision 7 gives the same statuses and verdict as under revision 6: FAIL (T3, T5).

The FAIL under revision 6, recorded above, stays as it is.

**S2b therefore PASSES under the ratified revision 7.** The sitting plan's row is "PASS, demo si: PASSA, la release va avanti".
