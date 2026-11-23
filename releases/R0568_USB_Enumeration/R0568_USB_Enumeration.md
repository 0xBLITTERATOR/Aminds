R0568 - NATIVE USB INPUT, P3: ENUMERATION ON CORE 3 (the worker, the xHCI host, the hub and its TT, plug and unplug)
====================================================================================================================

Status (2026-11-23): DRAFT. Gate 0 DONE (docs/gate0_research.md and docs/gate0/). Two questions for Francesco, D1 (the
Route String's source) and D2 (S2 with a corrective S1), in docs/gate0/domande.md. Next: Gate 1 (ADR-0090 in full,
ADR-0088 Addendum A1 if D1 a, the spec specs/usb_host.md, his Italian sheet), then the blind Gate 2 on Opus, then his
ratification, BEFORE ANY CODE. Branch r0568-gate0 from origin/main 09a66ad7. No src/ change; nothing built; nothing on
the board.

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P3 of six (Roadmap v2.3 §9B). Release numbers are
one sequence across the open milestones; R0566 is P1, R0567 is P2.

Model. Decided once at Gate 0 (rule 10; his Q10 a): Opus at Gates 2, 3 and 4, Gate 2 blind through
gate-architecture-review, Gate 3 through gate-new-mechanism-implementation; Sonnet at Gates 0, 1 and 5. Gate 0 ran on
Opus 5.5, the session in force: a recorded deviation (rule 14; CLAUDE.md, "Model changes are never a reason to stop").

WHAT OPENS IT
- Roadmap v2.3 §9B, P3's row, approved by him 2026-11-22 ("a: approvo (Recommended)"; N1-N7 "a: tutte raccomandate
  (Recommended)").
- ADR-0089 (P2's path, map, DMA policy and notify) RATIFIED 2026-11-23, "a: ratifico (D1 a) (Recommended)"; D1.2 lets
  P3 keep pcie_rpi4 by its own ratified text.
- His instructions, verbatim: "ok avvia automaticamente e non chiedermi conferma"; "Ok parallelizza tutto il
  possibile". Ratifications of new ADR text and the board sitting remain his.

SCOPE (the proposal of docs/gate0_research.md; ratified as ADR-0090)
1. The core-3 USB worker (sections 2.2-2.7): core 0 brings up PCIe and sends the notify at initialisation (ADR-0089's
   path) and hands the controller's address to core 3 by one release-store; core 3 owns the xHCI from CNR to power-off;
   paced by WFE on core 3's own event stream (EVNTI 11, about one poll every 76 us), no interrupt, no GIC; the third
   worker rule set U1-U12 with its ELF checker; the memory under D1 a (one DMA block in the USB image's .bss, one
   structure per page, the hand-over rules of ADR-0089 D4 extended to contexts and buffers).
2. The xHCI host in steady state: rings of 128 TRBs, one command at a time with its timeout, the event ring polled by
   its cycle bit and drained in batches, the VL805 quirks designed around (TRB_OVERFETCH, EP_CTX_BROKEN_DCS,
   AVOID_DQ_ON_LINK; VLI_HUB_TT_QUIRK when w50 < 0x0138C0).
3. Enumeration (USB 2.0 ch. 9; xHCI §4.3): root port reset, Enable Slot, Address Device, EP0's packet size, the
   descriptors (walked by bLength; IAD and unknown types skipped), Configure Endpoint and SET_CONFIGURATION, one device
   at the default address at a time.
4. The hub class driver (USB 2.0 ch. 11): the internal hub first, alone; the order SET_CONFIGURATION, GetHubDescriptor,
   then the first Configure Endpoint with Hub, Number of Ports, TTT (E2.9); port power, debounce, reset, status and
   change; single TT; the Slot Context's Route String, Root Hub Port Number, Parent Hub Slot ID, Parent Port Number,
   MTT and TTT for LS/FS devices behind the HS hub (the controller does the splits).
5. Interrupt IN: the hubs' status change endpoints (hot-plug) and one outstanding transfer on each HID interface's
   first interrupt IN endpoint, counted and not decoded; the HID report descriptor requested once for U7.
6. Hot-plug and removal; error recovery (reset-a-pipe, ClearTTBuffer, retries, DEAD and core 0's configuration-space
   disable); no re-initialisation (R-USB-REINIT).
7. Reporting: the shared cells, a log ring core 0 drains at its status line within a bounded budget, the "[USBH]"
   lines and the device tree; the S2 reader on the host.
8. The option AMINDS_USB_HOST (OFF by default; needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; refused with
   AMINDS_USB_PROBE, AMINDS_BOARD_HASH, AMINDS_CORES_K, AMINDS_CORE0_PROBE); banner " usb-host=on"; every default image
   byte-identical.

OUT OF SCOPE
- The HID decode, SET_PROTOCOL, SET_IDLE, the Caps Lock LED, the portable units on core 3, the virtual wire (P4, P5; N2
  a); the guest's input stays UART0 in every P3 image.
- USB 3 SuperSpeed ports and devices (logged and ignored), isochronous and bulk, LPM, test modes, MSI, more than one
  interrupter, multi-TT operation; interrupts and the GIC; re-initialising the VL805 at runtime (R-USB-REINIT).
- Any change to src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference; any default image.

DESIGN DECISIONS PROPOSED (the session's, under his instruction; each for him to ratify or change with ADR-0090)
- the work split and the one-store handover (G0 2.2, 2.3); the pace (P-b) over (P-a) (G0 2.4); the memory map of the
  DMA block and MaxSlotsEn 8 (G0 2.5); the bounded status-line drain (G0 2.6); U1-U12 (G0 2.7); the hub order (E2.9);
  single TT (E2.11); BSR = 0 (1.1); the 0Ch mapping of an HS hub's FFh bInterval (E2.2); the outstanding HID transfer
  and the report-descriptor request (E4.4, E4.5); the removal order (E5.3); the timeouts and DEAD (E6.4, E6.5).

ACCEPTANCE (draft; Gate 1 makes it final in the spec)
- AT-1 ADR-0090 (and ADR-0088 A1 if D1 a) ratified before code; placed at Gate 3 unchanged below their status lines.
- AT-2 With the option OFF, the F (shipped), H (board-hash) and bootstrap images cmp-identical to the base's (R0566's
  differential method).
- AT-3 T-ENUM: the enumeration and hub state machines against a scripted, non-coherent controller model, with golden
  transcripts: the internal hub (4 ports), a LS keyboard, a LS mouse, a FS joystick with bMaxPacketSize0 64 (Evaluate
  Context), the Competition Pro dropping on GET_DESCRIPTOR(report), an external FS hub (Route String (q << 4) | p), a
  STALL on a class request, a transaction error on interrupt IN, a disconnect during enumeration, a debounce restart,
  an over-current, Event Ring Full, a command timeout and an all-ones read (DEAD); event-ring and Link-TRB wraps; no
  dequeue pointer on a Link TRB; no TEST_MODE request ever built; a maintenance omission caught by the fake.
- AT-4 T-INTV: the Interval rule (Table 6-12, footnote 113) over bInterval 1..255 and the HS values.
- AT-5 check_usb_worker.sh (U1-U12) on the linked ELF, its --selftest mutants each failing its own rule alone;
  check_den_worker.sh and check_flip_worker.sh unchanged and passing on the USB image.
- AT-6 The frozen checks amended where they live: check_smp_release.sh R4, R13-R15; check_cores_default.sh CD1;
  tests/r0542_frozen_view.py's thirteenth layer; check_flip_mbox.sh M1-M3, M9; the driver syntax check.
- AT-7 R-SMP-MAPCOUPLE's mechanical re-check (T-MMU on the USB image).
- AT-8 The behavioural mutants killed.
- AT-9 verify VERIFY_EXIT=0 on a clean clone, alone under the timing lock.
- AT-10 Sitting S2 (docs/gate0/sitting_plan.md): read_s2.py's VERDICT PASS and his "demo come sempre si"; the
  hypotheses H18-H29 each CONFIRMED, REFUTED or NOT REACHED as information.
- AT-11 ADR-0088's owed row (the four USB 2.0 package files) discharged, the Gate 2 reviewer accepting
  docs/gate0/sources_r0568.md §2.

SITTING. S2, one boot (docs/gate0/sitting_plan.md): the USB-host image, Spooky Town, keyboard in a black socket and
mouse in a blue socket, joystick replugged from a black to a blue socket. Batching: joins any visit already scheduled;
with D2 (a), a corrective S1's visit.

DEPENDENCIES (G0 3)
- R0567 (P2): P3's Gate 3 follows its merge to main (rule 4, Freeze Before Progress); every P2 hypothesis H1-H17 is
  unconfirmed until S1, and G0 3.1 names which P3 choice rests on which. Shared regions with R0567: src/hal/rpi4/
  CMakeLists.txt, mmu.c, main.c, am_fb_rpi4.{c,h} (called, not changed), check_flip_mbox.sh, r0542_frozen_view.py,
  check_cores_default.sh, the driver syntax check.
- R0561 (held): machine-side, disjoint in src/; shares the root CMakeLists.txt (host test registration) and, through
  the frozen view, check_smp_barrier.sh B12: the second integrator re-checks.
- R0569 (Disk Menu long names, Gate 0): disjoint in src/; src/hal/rpi4/CMakeLists.txt in different regions.

REGISTER (rows this release opens or carries; ADR-0090 places them)
- H18-H29 (G0 1.7): hypothesis -> observation at S2.
- R-USB-ROUTE (new): the Route String's format rests on USB 3.2 §8.9 (D1); with D1 (b) it is a hypothesis built on
  (H20). Owner R0568; trigger his answer to D1.
- R-USB-RULEL-S2 (new): rule L on Spooky Town with core 3 live, read at S2 as information; a failure is owed before
  P4's Gate 2. Owner P4; trigger S2's reading.
- R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET (the milestone's): unchanged. R-USBP-FWEVID (ADR-0089): its outcome
  sets P3's start rule. R-MMU-LOWPERI, R-SMP-MAPCOUPLE: carried (the latter fires again). R-PRES-CORE3 (SIMD Paths):
  annotated, stays HELD. G-GIC, R-SMP-ASYNC: do not fire (nothing unmasked; an event stream is not an interrupt).

GATE NOTES
- Gate 0 (2026-11-23, Opus): DONE. The four owed USB 2.0 files read and dispositioned; USB 3.2 r1.1 fetched and pinned
  for D1; DDI 0487 D12.2.3 extracted; the subagents' citations spot-checked.
- Gate 1: next (texts only; Sonnet by the policy, or the session in force, recorded).
