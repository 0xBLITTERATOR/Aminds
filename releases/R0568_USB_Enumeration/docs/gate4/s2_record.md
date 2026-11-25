# R0568 sitting S2 (USB enumeration on core 3): read, verdict FAIL (T3, T5)

**Date:** 2026-11-25. Francesco's sitting, one boot (one banner in the log). Recorded by the coordinating session.

| | |
|---|---|
| Image | `/home/francesco/aminds-target-images/kernel8-r0568-s2-usbhost/kernel8-r0568-s2-usbhost.img`, sha256 `a60f5041f6b2127b5b48489531fc634f5718dde57cbdc262d3478141af866ab8` |
| Log | `logs/r0568_s2_usbhost.log` (gitignored, root-owned, read-only), 149,677 bytes, sha256 `c264a478588dba15e325508d189af084fad965ca083f76e9c3868fbd83753885` |
| His words, as received | "demo come sempre" |
| Reader | `tests/target/read_s2.py <log> --demo si` gives "S2 VERDICT FAIL (T3, T5)". The full output is `s2_reader_output.txt`. |
| Records | The `[USBH]` device, port, interface and error records, which contain no ROM or ADF bytes, are in `s2_usbh_records.txt`. |

## What passed [OBS, one boot]

- **The core-0 boot path, B1-B8.** It follows R0567 revision 5's order: SW_INIT_1 is read alone, the reset is released and checked, and the seven root-complex reads after the release take 1 us. After that come the link, the VL805 id, notify form A (cmd=0x00100146), the pre-sizing Command 0 (readback 0x00100000) and start=1.
- **The worker on core 3.** It reaches st=run to the last status line at t=545 s: 13,184 polls per Amiga second, stack at 512 bytes, no DEAD state, no fault.
- **The PSI dword.** It reads at 10h as d=0x01e00023 (symmetric, 480 Mb/s, PSIV 3), and at=10, so the tolerance at 14h was not needed. **H30 CONFIRMED.**
- **The hub.** The internal hub 2109:3431 is addressed at HS, with 4 ports, wHubCharacteristics 0x00e0 and TTT 3, and its status endpoint completes.
- **The three devices behind the hub are addressed with the LS/FS convention:**
  - the mouse 046d:c05a at LS, sctx=2, on hub port 1;
  - the keyboard 3151:4011 at FS, sctx=1, on hub port 3;
  - the joystick 0079:181c at FS, sctx=1, on hub port 4.

  **H31 CONFIRMED: Address Device succeeds for every LS/FS device under the [CONV] FS 1 / LS 2.** H20, H21, H24, H25, H26, H28 and H29 are CONFIRMED.
- **The mouse.** It sends 2,444 interrupt reports (LS, bInterval 10, Interval 6).
- **The joystick's unplug.** It is seen at t=86,776 ms (detach), and the replug at t=89,848 ms is re-enumerated.
- **Rule L on Spooky Town.** It holds in all 109 windows (information, R-USB-RULEL-S2). In his words, the demo ran "come sempre".

## What failed [OBS]

- **T3. The keyboard and the joystick send no reports.**
  - The keyboard (FS) has two interfaces: if0 3/1/1 (ep 0x81, mps 8, bInterval 1, Interval 3) and if1 3/0/0 (ep 0x82, mps 16, bInterval 1, Interval 3), both configured with ce=1. It logs no error and no report. He was asked to press keys.
  - The joystick (FS, ep 0x81, mps 64, bInterval 8, Interval 6) gets cc=36 (Split Transaction Error) four times: three resets, then a disarm (t=1047-1111 ms).
- **T5. The replugged joystick sends no report.** It gets the same cc=36 four times after its re-enumeration (t=90148-90219 ms).
- **H22 REFUTED.** The ports used were mouse 1, keyboard 3 and joystick 4, against the plan's 1/2/3 and 4. This is information only: the socket-to-hub-port mapping differs from the plan's reading.
- **H23 REFUTED.** Reports per device were mouse 2,444, keyboard 0 and joystick 0.

## The pattern [INF, not established]

- The one LS device works through the hub's TT. Both FS devices fail: one with Split Transaction Errors, the other silently.
- The joystick's report-descriptor read stalls (rd=stall, H24's "answers it"), but its interrupt endpoint is still configured.
- The cause is not established. It goes to a primary-source investigation of the FS interrupt path behind a HS hub's TT: the endpoint context, the TT and slot-context fields, and the split scheduling.

## Next

Under the sitting plan, a FAIL means "torno da te": this record, the investigation, then a proposed corrective, which is his to decide.
