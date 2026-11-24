# R0567: blind Gate 2 review of ADR-0089 Amendment A1 (draft 2) and spec revision 5 (delta draft 2), attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); user-level effortLevel "high".
- **Input:** `r0567-gate0` at `1a7a6d37` (`git archive` into `/home/francesco/aminds-build/r0567-a1-review2/tree/`); the change read is `edd644d8..1a7a6d37`. Every source line relied on was re-read at its pin. Nothing written to any repository; nothing built or run.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-23.

**Recommendation: BLOCKED.** One blocking finding (a mechanical citation fix), four conditions, twelve notes. A1.11 option (a) is sound in design, but its "before S8" grammar statement is wrong on one path (C-1). A recommendation for Francesco's approval, not a gate pass.

## BLOCKING

**B-1. The Circle witnesses for the three header reads do not carry the claim for the BCM2711 (§6.4).**
- Where: `docs/adr_0089_a1_draft.txt:145` (A1.4), "offsets of the same RC_CFG region are read in setup before PERST# is released by Linux (:1136, :1145, :1182) and Circle (:586, :598, :608) [HYP]"; the same at `specs/usb_probe_rev5_delta.txt:86` (A6) and `docs/gate4/a1_response_1.txt:70-71` (N-1).
- At the pin (Circle 7a81e1b4, blob 49013d91): :586 is inside `#if RASPPI >= 5` (:582-589); :598 and :608 inside `#if RASPPI >= 5` (:593-612). All three run on the BCM2712 only; Circle's RASPPI == 4 build never executes them. The draft itself limits Circle to the "RASPPI == 4 branches" (Context 4, `:71`) and treats another chip's code as "an analogy, not a premise" (Context 6).
- Origin: attempt 1's own N-1 proposed these lines; the response took them over without checking the branch, despite `a1_response_1.txt:8`.
- Fix, at all three places: drop Circle from this witness list (the claim rests on Linux :1136, :1145, :1182, unconditional in `brcm_pcie_setup` :1027 before `start_link`, and on C2's L4 [OBS]); or replace with Circle's BCM2711 witness: :591 `set_gen(m_base, PCIE_GEN)`, unconditional, whose body :1022-1032 reads `base + 0x00AC + PCI_EXP_LNKCAP` (12, `include/circle/pci_regs.h:520`) and `+ PCI_EXP_LNKCTL2` (48, `:660`), RC_CFG offsets 0xB8 and 0xDC, before PERST# is released at :638.

## CONDITIONS

- **C-1. "Before S8: why=caplen" is wrong on the link-lost path.** Stated unconditionally at ADR draft `:266-268`, delta A29 (`:245-246`), A33 (`:259-260`). DISABLE's guard is evaluated in order: clause (i), the link, before (ii), caplen (spec `:244-247`; `usb_probe.c:515-517`). On FAIL S7 "link lost" with the link still down, LD prints `rs=skipped why=link hch=skipped cmd=link-lost`. Reword: "before S8, with the link up, clause (ii) fails: why=caplen; with the link down, clause (i): why=link"; give A23's "link lost after the notify" expected line its `why=link`; add a selftest capture (A22). Keeping why=caplen is right (it is literally clause (ii)); no new token.
- **C-2. Option (b)'s reason and D-B1 leave out the spec's own premise.** Spec `:567` (L13; revision 2, Gate 2 C-5): "before S10 the controller may still be running from the firmware, which S10 tolerates by halting it"; the fake models it (`hch0_before_reset`, `test_usbp_seq.c:130`). (b) says instead (ADR draft `:275-276`) "C2 read usbcmd=0 … so a device with bus mastering on but halted fetches nothing", one boot; `domande.txt:21-22` "con ogni probabilita' non avrebbe letto ne' scritto niente", which L13 does not support. State the L13 premise in (b)'s reason in both files: under (a) a running controller is still cut off the bus, because the configuration half runs even when the MMIO half is skipped. On (a)'s side: `domande.txt:19` "nessun rischio nuovo" is a judgement; neutral: "nessun tipo di accesso nuovo: la stessa scrittura di configurazione, col collegamento controllato prima, che la sonda fa già alla fine di ogni avvio" (on the S7 paths the link has just been shown unstable: the same check-then-write race as every bus-1 access). `domande.txt:12` and delta `:361` render Memory Space Enable as "l'accesso alla memoria": use "risponde agli accessi alla sua zona di memoria (BAR)"; and say Bus Master is the bit that lets the controller read and write RAM.
- **C-3. D-6's second consequence is not recorded: S8 sizes BAR0 with Memory Space set by the handler.** S8 writes 0xFFFFFFFF to BAR0/BAR1 while Command is 0x00100146 (C2 L9, then L11). ADR-0089 D6.4 (`:366-368`) speaks of "before the VL805's memory space is enabled". No effect expected [INF]: no access to the device's memory during sizing; the bridge forwards only 0xF800_0000-0xFBFF_FFFF downstream; C2's S8 passed. Not read at a pin: that PCI practice disables decode while sizing (Linux `drivers/pci/probe.c` not in the sparse tree). Record in A1 Context 3 / D-6 and in `s1_record.txt` D-6, with an outcome: accepted with the reason above; or S8 writes Command 0 before sizing; put it to Francesco if it is not a stated non-change.
- **C-4. Say when the "notify sent" flag is set** (A28; the Gate 3 site at `usbp_fail`): before the first `usbp_prop` call of tag 0x00030058, matching G1's "past M(S7 notify A)" (A20; reader B4), so a refused transport still runs DISABLE (harmless with the link checked).

## NOTES

- **N-1.** Context 5 (`:78`) and `s1_record.txt`: 18 of the 19 "pcie" matches are in the ranges named; the 19th is the TOC line `bcm2711.txt:279`. The silence finding stands.
- **N-2.** `usb_probe_hw.h:58-62` should be `:57-62`.
- **N-3.** B8: the fake's `usbp_hw_now_sync` advances `g_t` as `usbp_hw_now` does (`fake_xhc.c:136`); the goldens' t_us depend on it.
- **N-4.** E2 (A21): what the row reads when L9/L10 print `cmd=none` (link down): not applicable.
- **N-5.** A1.6 (`:182-183`): that HCRST's PORTSC reset moved port 1 from L15 to L22 is [INF] on p.371's rule.
- **N-6.** The change across the notify is [OBS]; that the VideoCore's handler made it is [INF]. Consult-only corroboration: Circle's `enable_device` writes MEMORY|MASTER|PARITY|SERR = 0x146 (`bcmpciehostbridge.cpp:795-800`), the same set on the root port at `:728-731`.
- **N-7.** The S1b probe image's banner name is not stated (`build_identity_r0567.sh:21`, `:93` build `r0567-s1-usbprobe`; the reader checks only " usb-probe=on").
- **N-8.** B9: the script's header comments `:13`, `:18` also name R0565; same dated amendment as `:141`.
- **N-9.** U-Boot `:216-221` ends mid-statement; the body is `:217-222` (inherited, trivial).
- **N-10.** A9: "L9 or L10" should be "L9 and, if sent, L10".
- **N-11.** T-STRUCT (a)'s base 70ea5d12 holds after Gate 3 merges main (R0569 changed only `am_disk_menu.c`, `am_disk_select.h`); one sentence in B7.
- **N-12.** B-1 started in attempt 1's N-1; the next brief must check preprocessor branches on every Circle line.

## The seven checks

1. Attempt 1's findings resolved as disposed, except N-1's Circle lines (now B-1). B-2's added lines carry their claims at their pins: Linux :813-820, :1699-1705; U-Boot :152-160, :858-862; Circle :911-918, :926-931, :1080-1084; rpi :2233-2239. The U-Boot :858-862 departure is right.
2. A1.11 (a) sound and complete on S7 "link lost" (A or B), S7 "no firmware evidence", S8 "bar size"/"bar type", every post-S8 FAIL, S13. On FAIL S1 "bridge reset" (before any notify): no DISABLE, no RC access after the readback (`usb_probe.c:323-336`), G1 gives no LD. The reader's keying on "M7 notify A" replaces `past_alive`/`at_bar0` correctly (`read_s1.py:123-135`). Exceptions C-1, C-4; (b) fair except C-2.
3. `usbp_hw_now_sync` (`dsb sy; isb; mrs`, no msr): T-STRUCT (b), (c) hold; the header's pattern is followed; spec 5.1 amended (B8). N-3.
4. K35 dies on "no evidence after B" (form B always recognised in the fake, `fake_xhc.c:592`; `g_cfg_cmd` becomes 0x146); K36 as 0x3/0x2 dies on (ii); K37 dies only because the check precedes the STATUS special case (`fake_xhc.c:505`).
5. AT-2's base stated correctly: `kernel8-r0569-shipped.img` daf1645b… matches its SHA256SUMS; recipe at d8918716 `:26` `NAME="r0569-f"`; F's flags match R0569's `build()` (`:36-41`); the refusal regex covers r0570-r0599; R0569's freeze says "THE BASE IS NOT MOVED" (8d83b210 is the base image).
6. `domande.txt` complete (D-B1, D1, D2, D3); neutral except C-2.
7. Inferred stated as established: C-1, C-2, C-3, N-5, N-6.

## Checks that passed

Pins and hashes: Linux adc21867 / 9321280f, rpi 59743e0a, U-Boot 55084065 / 1b03b0a7, Circle 7a81e1b4 / 49013d91, xHCI 0b063180…, Intel 0b4936ca…, BCM2711 d6e16ea0…, C2 66470278…. Linux :708-717, :760-767, :810-821, :1036-1066, :1086, :1130-1148, :1178-1186, :1580-1590, :1695-1706, :1840-1848 (no RC access between :1813 and :1846 but SW_INIT_1), :1880-1887. U-Boot :201-224, :597-626, :853-862. Circle :390-440 and the RASPPI branch map of :442-645. rpi :413-420, :2108-2109, :2225-2241 (CFG_QUIRK_AVOID_BRIDGE_SHUTDOWN set only at :2239). xHCI p.371, footnote 81, p.372, p.373, p.376, p.380 footnote 99, §4.19.2 p.292. Intel p.339-340 (PCICMD SERRE bit 8, PERRE bit 6). C2's L2, L8, L9, L11, L13, L22, LD match the record and D-6. Every delta anchor in spec revision 4; ADR-0089's anchors; code anchors (`pcie_rpi4.c:120-127`, `:176-188`, `:220`; `fake_xhc.c:94-105`, `:462`, `:499-560`; `usb_probe.c:323-336`, `:506-560`). `src/`, `tests/` unchanged since 8b2642d9; the spec unchanged since 3d080566.

## Not verified

Nothing built or run. C2 lines other than those listed. xHCI p.379; `rn2711.md`; Intel p.336, p.341-342 (read in attempt 1). Whether the placed ADR text equals its draft. The fake's "no evidence after B" script fields beyond form-B recognition. The BCM2711's behaviour with the bridge in reset; SError pending latency.
