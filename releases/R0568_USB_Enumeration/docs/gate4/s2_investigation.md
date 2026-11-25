# R0568 S2: why the FS keyboard and joystick sent no reports (investigation)

- **Who ran it:** subagent `gate-deep-investigation`, Fable 5.2 (claude-fable-5-2), no fallback, 2026-11-25.
- **How:** read-only; nothing built, nothing fetched.
- **Recorded by:** the coordinating session, from the subagent's final message.

**Sources:**
- xHCI 1.2c: text layer `/home/francesco/aminds-build/ref-notes-usb/spectxt/868295.txt`, sha256 `600f7954…23d9`; PDF `0b063180…5190`; printed pages.
- USB 2.0: `/home/francesco/aminds-build/ref-notes-usb/r0566-sources/usb_20.txt`, sha256 `be003e98…9d51`.
- rpi-6.12.y, by blob: `xhci-pci.c` `0757c969…`, `xhci-ring.c` `dee30221…`.
- The worker at `c1f4d6c0`.

## Verdict

- **Not established as an FS/TT programming fault.** Every Slot and Endpoint Context field matches xHCI 1.2c, and FS and LS are treated identically on the periodic path.
- **Joystick (T3, T5): the cause is found.** The device left the bus and re-attached, and the worker neither recognised the drop nor acted on the re-attach.
- **Keyboard: no source settles it.** Silence is what a conformant device that NAKs produces.

## 1. Fields against xHCI 1.2c: no defect

| Field | Primary source | Worker | Verdict |
|---|---|---|---|
| Interval, FS/LS interrupt | Table 6-12 p.420 and fn 113 | `usb_xhci.c:258-286`: 1→3, 8→6, 10→6 | conforms |
| Max ESIT Payload | §4.14.2 p.236 | `usb_xhci.c:221` | conforms |
| CErr, Max Burst, Mult | §4.8.2.4 p.80 | `usb_xhci.c:218` | conforms |
| Average TRB Length | §4.14.1.1 p.235 (advisory) | `usb_enum.c:733` | conforms |
| Device slot TT fields | §4.5.2 p.85 | `usb_enum.c:626-630`, `:363-365` | conforms (MTT 0 on a single TT) |
| Hub slot | §4.5.2 p.85; §6.2.2.2 p.412 | `usb_hub.c:378`, `:390` | conforms |
| Order of configuration | p.85 | hub ce_cc=1 at t=126; children from t=491 | conforms |
| Context Entries | §6.2.2.2 p.412 | `usb_enum.c:739` | conforms |

Further points:
- [OBS] Control transfers to both FS devices succeed through the TT (#21-#23, #29). So the split path, the [CONV] Speed and the parent fields are right for FS.
- [INF] The only FS-specific code paths are `tt_quirk` (`usb_enum.c:72-96`, off: w50=0x000138c0) and Evaluate Context for mps0 (`:945-953`). Neither is on the interrupt path.
- [HYP, admitted "VL805 quirks"] rpi `xhci-pci.c:464-473` has no VL805 quirk for FS/LS periodic contexts. `XHCI_VLI_HUB_TT_QUIRK` covers FS non-periodic endpoints only, below firmware 0x0138C0 (`xhci-ring.c:3704-3714`).

**Needs his ruling, if wanted:** comparing these fields with Linux's generic endpoint-context code is outside ADR-0088 (A2: "Nothing else of the generic xHCI programming model enters S2"). It was not used here; the primary text was enough.

## 2. Joystick: it left the bus, and the worker missed it

**What the log shows [OBS]:**
- #26: port 4 after reset reads st=0x0103 (connected, enabled).
- #28: rd=stall at t=1021.
- #31-#34: cc=36 four times, at t=1047-1111.
- #35: at t=1258, st=0x0101 and ch=0x0001: connected, not enabled, C_PORT_CONNECTION only. No reset or addr follows.
- #40-#48: the replug repeats exactly this.

**What the specifications say [PRIMARY]:**
- USB 2.0 §11.24.2.7.2.1 p.431: C_PORT_CONNECTION is set on an attach or a detach.
- USB 2.0 §11.24.2.7.1.1 p.428: on attach, Disconnected → Disabled.
- USB 2.0 §11.24.2.7.2.2: C_PORT_ENABLE was not set, so there was no Port Error.
- USB 2.0 §11.17.1 p.364: three transaction errors are reflected "as a stall status result".
- USB 2.0 §11.20.4 p.393.
- xHCI §4.14.3.1 p.244: CErr retries, then halt.
- xHCI Table 6-90 p.469: cc 36 is a Split Transaction Error.

**What that implies [INF]:**
- Detach and re-attach fell inside one hub status period (ival 11, 256 ms).
- The first cc=36 comes 26 ms, three 8 ms ESITs, after configuration.
- This is the Competition Pro's known U7 drop at the report-descriptor request (spec E15, `usb_host.md:569-571`). Behind a TT the unanswered control transfer can come back as a Stall.
- Weaker alternative: the drop was provoked by ClearFeature(ENDPOINT_HALT).

**Implicated lines:**
- `src/hal/rpi4/usb_enum.c:1072-1079`: a STALL on the report descriptor is kept as rd=stall. The wait-for-disconnect and dropped-list path (`:1081-1091`, `:1105-1109`) runs only on a non-STALL failure, so T5 repeats T3.
- `usb_enum.c:310-314` and `usb_hub.c:133`: a connection change with CONNECTION=1 on a port that still has a child only starts the debounce. `h->child == USBH_NONE8` then blocks enumeration for good.
- `usb_enum.c:1211-1214`: ClearFeature's result is never read.
- Spec E15 (`usb_host.md:569-571`) and H9/H10 (`:604-607`) carry the same two gaps.

**The implied fix:**
1. A connection change that reads connected on a port with a live child is treated as detach then attach.
2. Behind a TT, a STALL on GET_DESCRIPTOR(report) takes the wait-for-disconnect path, so rd=dropped is recorded and the device goes on the dropped list.
3. Optional: on cc=36 or cc=4, read the parent port before resetting.

## 3. Keyboard: not settled

- [OBS] Slot 2 has no err record and late=0; both endpoints have ce=1; no event on port 3.
- [PRIMARY] xHCI §4.14.3.1 p.244: a NAKed IN is retried in the next ESIT, which gives exactly this silence.
- [INF] The mouse kept delivering through the same TT, so the TT was not left broken.

The candidates, none established:
- **(a)** The keys travel on the third HID interface, which is never armed ([OBS] #20 if3 n=3; `usb_enum.c:680` takes the first two).
- **(b)** A wireless receiver, or a HID class request is needed. HID 1.11 was not consulted.
- **(c)** A VL805 FS periodic defect. No admitted source describes one.

## 4. What the host fake did not model

| What happened on the board | What the fake does |
|---|---|
| An unanswered FS/LS control transfer behind a TT completes as Stall | Pending, then a Transaction Error at detach (`fake_xhc_u.c:621-626`, `:693-696`; `fake_dev_u.c:142-145`) |
| Detach and attach folded into one status change | Always conn=0 first (`fake_hub_u.c:150-158`) |
| cc=36 for an interrupt IN to an absent device | A Transaction Error (`fake_xhc_u.c:702-712`) |
| An FS keyboard with three HID interfaces | Only an LS keyboard with two |

## 5. Confirming it: one boot, the same three devices, the corrected image

- **Joystick:** expect rd=dropped (or a stall, then gone reason=detach), a re-enumeration with rd=skip, no cc=36, and x=3:N > 0. That would confirm section 2, prove FS interrupt IN through this TT, and rule out (c).
- **Keyboard:** one record with the third interface's triple and endpoint, and one with slot 2's DCI 3/5 Output Endpoint Context state and TR Dequeue after keypresses. An unmoved dequeue means the device NAKs.

## 6. Recommendation

- This is not architectural.
- It is a Gate 3 rework of two enumeration rules, plus the fake's models.
- Amending spec E15 and H9/H10 (and any ADR-0090 note) is his decision.
- The keyboard stays an open hypothesis row until the next boot.
