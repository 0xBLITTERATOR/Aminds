# R0567: blind Gate 2 review of ADR-0089 Amendment A1 (draft 1) and spec revision 5 (delta), attempt 1

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); user-level effortLevel "high".
- **Input:** `r0567-gate0` at `25eb63ab`, read through `git archive` into `/home/francesco/aminds-build/r0567-a1-review/tree/`. Every source line cited was re-read at its pin. Nothing was written to any repository; nothing was built or run.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-23.

**Recommendation: BLOCKED.** Two blocking findings: B-2 is a mechanical citation fix; B-1 needs a design decision from Francesco. Nine conditions and thirteen notes. The core of the corrective is sound: SW_INIT_1 read alone, the other reads moved after the release, the release checked by its readback. This is a recommendation for Francesco's approval, not a gate pass.

## What is new, and whether it needs a new ADR

One new HAL rule on the probe's PCIe path: from the probe's start until a read of SW_INIT_1, made after S1's release write, shows bit 1 = 0, no root-complex offset other than 0x9210 is accessed (A1.2). With it: the release guarded by its readback with a new FAIL "bridge reset" (A1.3); a reading step S1r with one marker per read (A1.4); H7's comparison masked to the Command half (A1.5); five more ISR_EL1 checkpoints (A1.7). No new CPU state, no new mechanism, no machine-model change.

New ADR not required: the subject is ADR-0089 D5, already ratified HAL architecture (§6.3); an amendment is the project's form after a failed sitting (ADR-0023 A3, R0563).

Priority order (§7.3): Historical Fidelity untouched; Architectural Correctness improved (the order matches all three lineage implementations); Performance under 0.05 s of probe-image boot; Maintainability (the rule written and modelled in the fake); Reproducibility and scanline determinism untouched (default images byte-identical, T-ID re-run).

Boundaries: only §14.4's HAL internals inside files built under AMINDS_USB_PROBE (`usb_probe.c`, `pcie_rpi4.c/.h`); the seam `usb_probe_hw.h` unchanged; §14.2, §14.3, §15.6, §16.2, §16.3 not touched; the reuse of `PCIE_RPI4_CMD_HALF` serves the same register with the same meaning.

## BLOCKING

**B-1. A ratified safety premise was refuted by S1, and A1 confirms it unchanged.**
- ADR-0089 D8.4 (`docs/adr/0089-native-usb-board-probe.md:454`): "Before S8 the device cannot master the bus (its bus-master bit is still the reset value read in S6)".
- The spec makes L9's `cmd` the check of that: `usb_probe.md:367-368` and `:543` ("bits 1-2 clear expected").
- C2's L9 in the capture: `cmd=0x00100146`; before the notify L8 read `cmd=0x00100000`. The firmware's notify handler set Memory Space (bit 1) and Bus Master (bit 2), plus bits 6 and 8 [OBS].
- Nobody acted on it: `s1_record.txt:224` records it without comment and no D-n lists it; the reader does not judge it; A1's "WHAT DOES NOT CHANGE" keeps DISABLE as is; the fake keeps `g_cfg_cmd` at 0 until S8 (`fake_xhc.c:105`).
- Consequence: on a FAIL at S7 after a notify ("link lost", "no firmware evidence") the probe returns without DISABLE, leaving the VL805 bus-master-enabled behind the 4 GiB inbound window S2 programmed. That the controller is halted then (L13 `usbcmd=0`) is [INF] only.
- Before re-review: (1) record the observation (D-6, and A1's Context); (2) correct D8.4's sentence and spec `:367-368`, `:543`; (3) propose a decision: (a) DISABLE's configuration half runs on every FAIL after a notify (link checked first), or (b) the residual risk kept with a register row for P3; (4) model 0x146 in the fake after a recognised notify, and a reader flag on L9/L10 `cmd` bits 1-2; (5) put the choice to Francesco (DISABLE's scope is ratified D8.4).

**B-2. A citation that does not carry its claim (§6.4).**
- Claim (A1.2, A3, Context 3): in Linux, U-Boot and Circle "every access made before the release is to SW_INIT_1". The cited lines show the calls `perst_set(pcie, 1)` (Linux :1045, U-Boot :610, Circle :426), not the bodies or the BCM2711 bindings; :764-766 is only the bridge function.
- The claim is true at the pins; add: Linux :813-820 (`perst_set_generic`, SW_INIT_1 only) and :1699-1705 (`bcm2711_cfg`); U-Boot :152-160 and :857-861; Circle :911-918 and :926-931 (the RASPPI==4 branches).
- Context 4 calls rpi :413-419 "BCM2712's RESCAL block", but the comment does not name the chip; the binding is rpi :2233-2239 (`CFG_QUIRK_AVOID_BRIDGE_SHUTDOWN` in `bcm2712_cfg`). Add it.

## CONDITIONS

- **C-1.** A1.2's parenthetical "S2-S13 and DISABLE never touch SW_INIT_1 today" is false: S3 does (`pcie_rpi4.c:220`, `rmw(SW_INIT_1, 0x1, 0)`, spec :326). The rule holds (mask 0x1 writes bit 1 back as read). Reword; the fake should model the rule's second half (a violation on any SW_INIT_1 write with bit 1 = 1 after the guard read), with a mutant (e.g. S3's mask widened to 0x3).
- **C-2.** The fake's check must come first in the RC branches of `usbp_hw_rd32` and `usbp_hw_wr32`, before the STATUS, MDIO and EXT_CFG special cases (`fake_xhc.c:503-511`, `:533-555`). K29 dies at REVISION, a plain `g_rc` offset; add a mutant that moves only STATUS before the release.
- **C-3.** Localisation over-stated (A1.7, delta A9): an SError is asynchronous, no source bounds its delivery, every segment contains UART MMIO writes. Say "pending by checkpoint k". The first-SError-only limit stays.
- **C-4.** Delta A18's "REPLACE :597-599" also deletes L22's form line (`usb_probe.md:597`). Use :598-599.
- **C-5.** Manifest §7.5: A1 needs an Alternatives section: reading the seven registers when bit 1 reads 0 (INV 6(b)); a deliberate read behind the reset (INV 6(d)); dropping S1r; dropping the three header reads; renaming L9b; no readback guard.
- **C-6.** Record the primary source's silence (protocol A-i, A-v): the BCM2711 ARM Peripherals (S-BCM, d6e16ea0…) holds no root-complex register or reset description (only PCIe interrupt routing and the address map).
- **C-7.** `domande.txt` neutral and complete: D1 states what is given up (the firmware-state values of the seven registers, for good under A1.2) and replaces "la scheda lo conferma" with A1.10's limit; D2 (b) needs its reason (e.g. :905's "except for USB-MSD mode" bears on U10's USB-boot case); D3 (b) needs its reason (Roadmap v2.3 §9B :429 "adds a corrective release", ratified AT-9 :868-869; a freeze changes no default image); add B-1's question.
- **C-8.** A1.1's "U10 is answered by this value" holds for an SD-card handover; the link being down at bits 1:0 = 11 is inferred through H3 [HYP]; the USB-boot case is not covered. Qualify as H18 does.
- **C-9.** H15's chain (A1.6): the Port Status Change Event expectation needs xHCI §4.19.2 (p.292) or the HYP grade; name the reset of PORTSC by HCRST (p.371, "only reset by … HCRST"), which moves port 1 from L15 (enabled, speed 3) to L22.

## NOTES

- **N-1.** The three header reads have better witnesses: Linux :1136, :1145, :1182 and Circle :586, :598, :608 access RC_CFG offsets in setup before PERST# is released; C2's L4 read back idval3 (0x043C), linkcap (0x04DC), vreg1 (0x0188) with PERST# asserted [OBS]. Keep the reads, cite these.
- **N-2.** Keep "rc released"; do not rename L9b (ratified, already read on the board). "L2r" breaks the L17r convention; "L3r" follows it.
- **N-3.** B4's "classified before L9b's 'rc post'" is irrelevant; the shared prefix is "rc re" with L3's "rc reset", which `read_s1.py:97`'s prefix match handles.
- **N-4.** B1's "cfg1_wr of 0x04 likewise" is already true (`fake_xhc.c:462`); D-2's defect was RC+0x04 only (`:96`, `:559`), which B1 fixes.
- **N-5.** Spec :625 still names `r0567_s1_usbprobe.log`. AT-1 does not cover A1's ratification before code.
- **N-6.** Grade A1.3's guard [CONV]: Circle reads SW_INIT_1 back after the release but discards the value (`wr_fld_rb`, :1080-1084, via :917).
- **N-7.** `usbp_hw_now` is `isb; mrs` with no DSB (`usb_probe_hw.h:60`); microsecond precision of t_us on a stalled Device load is [INF]. Consider a DSB SY before the second timestamp.
- **N-8.** The ADR status-line anchor ":3-14" should be :4-15.
- **N-9.** Optional: a dated note at D5.2 (:267) that for RC+0x04 the "register written" is the Command half.
- **N-10.** Part C and A26 step 6 do not say whether the S1b image is R0567 alone or stacked with R0569.
- **N-11.** A21 leaves H3's state undefined on FAIL S1 "bridge reset".
- **N-12.** A1.5 holds inside ADR-0088 S3 even strictly read: "4h, 2 bytes, PCI Command" alone carries that bits 31:16 are not Command.
- **N-13.** D1's "la causa più probabile" is properly hedged; Part C's closing paragraph matches A1.10.

## The seven questions

1. Citations: B-2; every other citation carries its claim at its pin.
2. Step order: sound and complete; no RC offset other than 0x9210 is reached before the guarded readback on any path (the L0 "dma window" FAIL, the mailbox calls, S0, S1's assert and wait, the "bridge reset" FAIL, the RESULT line); DISABLE runs only after S8. Exceptions: C-1's wording and the fake's missing half.
3. Anchors: all match revision 4 at 3d080566 except C-4; touches complete except B-1's texts and N-5.
4. The five departures: sound; N-2, N-3, N-6, N-7, N-12 and C-3 apply.
5. Host proof: sufficient for the order once C-1 and C-2 are applied; D-2 fixed for RC+0x04.
6. Inferred stated as established: B-1 (refuted), C-1, C-3, C-8.
7. Question set: incomplete (B-1) and not neutral (C-7). No architecture beyond an amendment is needed.

## Checks that passed

- Source hashes match ADR-0089's tables: Linux 9321280f (adc21867), rpi 59743e0a, U-Boot 1b03b0a7 (55084065), Circle 49013d91 (7a81e1b4), Intel PDF 0b4936ca, vendor documents b5ee38f0 and ed2e1557; captures 66470278 and b22de838.
- Lines read and found to carry their claims: Linux :129-135, :152, :155, :710-716, :764-766, :1039-1066, :1086, :1141-1143, :1584-1588, :1661, :1846, :1884; U-Boot :216-221, :606-622; Circle :421-439; rpi :413-419, :2108; xHCI p.340 (Figure 5-1), p.371 (footnote 81), p.372, p.373, p.376, p.379, p.380 (Table 5-28, footnote 99; PLS 7 = Polling); Intel p.336 (Table 14-1), p.341-342; `usb-bus-on-raspberry-pi.adoc:34`; `rn2711.md:902-905`, `:1198-1199`.
- Repository anchors match: ADR-0089's, every spec anchor except C-4, the code anchors (`usb_probe.c:797-808`, `:810-817`, `:825-832`, `:875`, `:883`; `pcie_rpi4.c:176-188`, `:310`; `pcie_rpi4.h:100`), the fake's, the sitting plan's :106-107, :112, :138 and the Release Document's :111-114.
- The spec is unchanged between 3d080566 and 25eb63ab; `src/` is unchanged between 8b2642d9 and 25eb63ab.
- C2's lines quoted in the record are the capture's.

## Not verified

- The BCM2711's real behaviour with the bridge in reset (board only; A1.10 says S1b does not test it).
- How long an SError takes to become pending (no source read).
- The Linux probe function before :1846 (scanned for MMIO only).
- That the placed ADR text equals the draft below its status line.
- Nothing built or run: no tests, no mutants, no T-ID.
