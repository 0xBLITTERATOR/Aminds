# R0567: blind Gate 2 review of ADR-0089 Amendment A1 (draft 3) and spec revision 5 (delta draft 3), attempt 3 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); user-level effortLevel "high".
- **Input:** `r0567-gate0` at `7f185988` (`git archive` into `/home/francesco/aminds-build/r0567-a1-review3/tree/`); the change read is `04a47c4f..7f185988`. Sources re-read at their pins: Circle 7a81e1b4 (blob 49013d91, and `pci_regs.h`), Linux adc21867 (`pcie-brcmstb.c` blob 9321280f, `probe.c` blob f1615805), U-Boot 55084065 (blob 1b03b0a7). Nothing written to any repository; nothing built or run.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-23.

**Recommendation: PASS WITH CONDITIONS.** No blocking finding. Five conditions to apply before D-B1 and D1 go to Francesco; ten notes. A recommendation for his approval, not a gate pass.

## BLOCKING

None. Every Circle line cited as a BCM2711 witness carries its claim at the pin.

## CONDITIONS

**C-1. The Linux source on PCI BAR sizing was available at the pin and is marked "not read" (protocol A-ii).**
- Marked unread at ADR draft `:72-73`, `s1_record.txt:399`, delta A35 (`:282-283`), the R-USBP-NOTIFYBME row (ADR draft `:409`).
- Available: the checkout is sparse but `git show adc21867:drivers/pci/probe.c` gives blob f1615805.
- It says: `__pci_read_base` (`:176`) reads Command and, if decode is on, writes `orig_cmd & ~PCI_COMMAND_DECODE_ENABLE` before sizing (`:188-194`); `PCI_COMMAND_DECODE_ENABLE` is `PCI_COMMAND_MEMORY | PCI_COMMAND_IO` (`:165`); sizes with all-ones (`:198-201`, `:240-243` for a 64-bit BAR's upper dword); restores `orig_cmd` afterwards (`:250-251`); skips this only for `mmio_always_on`. Unconditional, no preprocessor branch. Grade [HYP], one witness.
- Required: record the source in Context 3, A1.11 (a.2) and (b), A35, `s1_record.txt` D-6, R-USBP-NOTIFYBME; state that (a.2) goes beyond Linux (Linux clears decode only, keeps Bus Master, restores the old value; (a.2) writes the whole dword 0, clearing bus master and bits 6 and 8, and S8 later writes 0x6): that part [CONV], reason A1.11 (a.1) (off the bus); option (b)'s reason in A1.11 and `domande.txt:24` says the one implementation read disables decode while sizing.

**C-2. D6.4 is changed, but two lists say it is not.** ADR draft `:360` ("WHAT DOES NOT CHANGE") lists "D1-D4, D6, D7, …", yet `:391`, Context 3 and A1.11 (`:328`) change D6.4 (`:366-368`) by a dated note under both options; delta Part D (`:414-417`) omits D6.4. Write "D6 except D6.4's dated note" at `:360`; add D6.4 to Part D.

**C-3. Under (a) the reader design omits L11's new token, and how cmd0 is judged is unstated.** A37 adds `cmd0=<w/r>` to L11; the reader's L11 form (`read_s1.py:58`) is anchored `^…$` (`:81`), so every capture under (a) would be malformed. B4 (`:313-320`) lists L1, L2, L3, L3r, L4 but not L11. State in B4 the L11 form and what the reader does with cmd0 (A37: "bits 1-2 of the readback expected clear [CONV]"; A1.11 (a.2): "printed, not a FAIL"): INFO, a row, or a verdict term? If judged, bits 1-2 only, as LD's rule does (`read_s1.py:305`). Add a selftest capture. A26 (`:236-239`) also omits S8's pre-sizing write site (`usb_probe.c:950-951`), L11's print (`:1012-1018`), the flag site (`:667-669`).

**C-4. The expected lines for S8's early FAILs are wrong or missing under (a).** A23 (`:203`) "every scenario that reaches S8 shows L11's cmd0" is false for the BAR scenarios ("bar size" `usb_probe.c:961`, `:974`; "bar type" `:969`) and FAIL S8 "link lost" during or before sizing: all return before L11 is printed (`:1012`). Give the BAR scenarios their LD line: `LD rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000`. State that cmd0 is not printed on a FAIL before L11, or print it. A1.11 (a.1) (`:304-306`), A29 (`:256-258`), A33 (`:271-273`) say "Before S8": write "before S8's validity test (S7's FAILs, and S8's 'link lost', 'bar size', 'bar type')".

**C-5. In `domande.txt`, option (a) has reasons but no cost.** Add (a)'s costs neutrally: one more configuration write on the S7 paths where the link has just been seen unstable (the race at `:313-314`); one more write and readback in S8 and a new L11 token; the new fake rule, scenarios and two mutants (K35, K38). Add C-1's fact to both options: for (a), Linux clears only memory decode while sizing and (a) also clears bus master; for (b), Linux does disable decode while sizing.

## NOTES

- **N-1.** ADR Context 3 (`:74-75`) and `s1_record.txt:383` "nothing else ran on the bus between L8 and L9 but the mailbox call": the link-watch STATUS reads (`usb_probe.c:675`, `:695`) and the device ID read (`:709`) also ran. Reword to "no other write"; the [INF] holds.
- **N-2.** A1.11 (`:313-314`) cites Linux `:714-716` for the check-then-write race; those lines carry only the check and "An access to our HW w/o link-up will cause a CPU Abort". The race is [INF].
- **N-3.** A28's site "usbp_notify (:655-667)": the flag goes between the marker (`:667`) and `usbp_prop` (`:669`); extend to `:669`.
- **N-4.** `fake_end_check` returns early on `!g_ever_cmd` (`fake_xhc.c:609`); `g_ever_cmd` is set only by the probe's writes with bits 1-2 (`:482`), while the notify model sets `g_cfg_cmd` directly. K35's kill depends on A23's new gate replacing `:609`; name it in B1.
- **N-5.** On cmd=link-lost the reader's LD row reads FAIL (`read_s1.py:305`; spec `:608`); A22's capture should give the LD row's outcome, not only "grammar PASS".
- **N-6.** A late asynchronous firmware rewrite of Command after cmd0's readback would go undetected; C2's L11 0x00100006 [OBS] is consistent with none (one boot).
- **N-7.** Circle (consult only): `enable_device` (`:757-759`) writes BAR0/BAR1 directly, no sizing: no BAR-sizing witness.
- **N-8.** `s1_record.txt` D-6: the "[OBS]" after the Intel bit-positions clause can be read as grading the positions.
- **N-9.** D-B1 bundles (a.1) with (a.2) as the coordinator directed (`a1_response_2.txt` C-3); `domande.txt` does not say they can be separated through D1 b.
- **N-10.** A0's status summary (delta `:32`) does not mention (a.2).

## The five checks

1. Attempt 2's findings resolved as disposed. B-1: Circle `:586`, `:598`, `:608` withdrawn at all three places. At the pin: `:591` `set_gen(m_base, PCIE_GEN)` unconditional, no return between `:442` and `:591`; body `:1022-1032` unconditional, reads `+0xAC+12` (0xB8, 32-bit) and `+0xAC+48` (0xDC, 16-bit); `BRCM_PCIE_CAP_REGS` 0x00ac (`:41`), `PCIE_GEN` 2 (`:38`) unconditional; `pci_regs.h` `PCI_EXP_LNKCAP` 12 at `:520`, `PCI_EXP_LNKCTL2` 48 at `:660` (only directive the include guard `:23`); PERST# released at `:638`, unconditional. The response's branch table (`a1_response_2.txt:29-33`) matches the reviewer's directive-stack scan on every listed line (unconditional `:421-422`, `:429`, `:431-432`, `:434`, `:438-439`, `:591`, `:638`, `:728-731`, `:795-800`, `:911`, `:926`, `:1022-1032`, `:1080-1084`, `:38`, `:41`; `#if RASPPI == 4` `:425-426`, `:913-917`, `:928-930`; `#if RASPPI >= 5` `:586`, `:598`, `:608`). C-1..C-4 and N-1..N-12 applied; spot checks `usb_probe_hw.h:57-62`, `build_identity_r0567.sh` `:13`, `:18`, `:21`, `:42`, `:93`, U-Boot `:217-222`, R0569's `src/` change limited to `am_disk_menu.c` and `am_disk_select.h`, `usb_probe.md:567-568`, `test_usbp_seq.c:130`.
2. The (a.2) design is sound: the write goes through `cfg_wr` (link checked first; a lost link gives FAIL S8 "link lost" then DISABLE in both halves with why=link, cmd=link-lost); it cannot be skipped on any path that reaches sizing; its only race is every bus-1 access's check-then-write race; consistent with D6.4's assumption and D8.4's configuration half; the fake's violation fits the all-ones branches of `cfg1_wr` (`fake_xhc.c:486-491`); K38 dies on the nominal script (the recognised notify sets 0x146, `:585-598`); the token is consistent with the fake's Status bit 20 (`:462`): cmd0=0x00000000/0x00100000. Exceptions C-1, C-3, C-4.
3. why=caplen / why=link right on every path after the flag (`usbp_disable` evaluates link then caplen, `:514-517`), walked on: S7 link watch down; `cfg_rd` link lost (`:709`); no firmware evidence; S8 pre-sizing write, sizing, bar size, bar type; the readbacks after the Command write; controller silent. Wording incomplete for S8's early FAILs (C-4).
4. `domande.txt` complete (D-B1, D1, D2, D3), attempt 2's C-2 wording applied; neutrality exceptions C-5, C-1.
5. Inferred stated as established: N-1, N-2, N-8, and C-1's "not read" status.

## Checks that passed

The pins and blobs above. Circle `:390-445`, `:575-645`, `:720-803`, `:905-935`, `:1015-1035`, `:1075-1090`. Linux `:703-720`, `probe.c:160-255`. U-Boot `:198-223`. Code anchors `usb_probe.c:318-376`, `:505-561`, `:655-755`, `:887-1030`; `fake_xhc.c:65-76`, `:105-107`, `:452-497`, `:585-614`; `read_s1.py:50-81`, `:118-135`, `:303-307`. Spec revision 4 `:230-262`, `:355-400`, `:553-568`, `:600-640`. ADR-0089 `:255-270`, `:355-372`, `:420-460`.

## Not verified

Nothing built or run. Linux lines re-verified in attempt 2 (`:1136`, `:1145`, `:1182`, `:1027`, `:1584-1588`) not re-read except `:710-716`. rpi, xHCI, Intel pages not re-read. Whether the ratified texts at 3d080566 equal the drafts' quotes beyond the ADR lines above. The BCM2711's behaviour with Bus Master toggled while a controller runs from firmware (no source read).
