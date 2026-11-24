# R0567: blind Gate 2 Architecture Review, attempt 1

| | |
|---|---|
| Reviewer | Subagent `gate-architecture-review`, Opus 5.5, effort high |
| Input | `r0567-gate0` at `3c796767`, read-only |
| Sources checked | Linux `pcie-brcmstb.c` (blob `9321280f`), U-Boot (`1b03b0a7`), Circle (`7a81e1b4`), xHCI 1.2c, the mailbox wiki copy |
| Builds and runs | None |
| Recorded by | The coordinating session, from the reviewer's final message |

**Recommendation: BLOCKED.** There are two BLOCKING findings. Both are text fixes, so a delta review can re-attempt Gate 2. Six conditions should go into the same revision.

## What the reviewer confirmed

**What is new.** This is the project's first PCIe root complex and its first bus-mastering device, and every register fact comes from a single witness. It also brings:

- the first device that writes cacheable RAM, which the CPU then reads by polling;
- the first edit to `mmu.c` since R0374, in the probe image only, and the first mapping above 4 GiB;
- a new mailbox caller, which amends ADR-0084 D3.5;
- the first read of `ISR_EL1`.

**A new ADR is needed**, and ADR-0089 is the right form for it. ADR-0008 and ADR-0057 correctly stay unamended.

**The MMU entries are correct.**

| Entry | Index | Descriptor |
|---|---|---|
| `g_level2_top` | 490 | `0x0060_0000_FD40_0421` |
| `g_level1` | 24 | `0x0060_0006_0000_0421` |

The attributes are AttrIndx 0, AP 0, SH 0, AF, NS, PXN and UXN.

**R-SMP-MAPCOUPLE is untouched.** Entry 0 is still Normal WB-IS, entry 64 is still invalid, and `VA_BITS` and `TCR` are unchanged.

**Default images are byte-identical by construction.** The build has no `-g` and no `__LINE__`.

**The mailbox ordering is guaranteed.** `usb_probe_run` runs before marker 5, and core 2 makes no mailbox call before `ctl.start` (`smp_flip_worker.S:41-49`). The response-bit test matches the wiki.

**DMA cache maintenance is correct for a non-coherent agent.**

**The spot-checked register facts match the pins.** These are: MISC_CTRL, the EXT_CFG paths, the MDIO packets, BASE_LIMIT, the Type 1 header, the TRB types, ERDP, IMAN, ERSTSZ, ERSTBA, EHB as RW1C, the HCSPARAMS2 scratchpad split, the USB2 PSI bits, CNR, HCRST and the 16 ms figure.

**Nothing belongs to P3.** Every departure from Gate 0 is justified.

## BLOCKING

### B-1: the inbound window's citation does not carry its claim

H13 cites U-Boot `:653-664` and `:691-697` for "RC_BAR2 0→0, 1 GiB". Those lines size SCB0 (the "1GB" there is only an example) and disable BAR1 and BAR3. RC_BAR2 itself is programmed at `:494-556`.

On this board's device tree, every witness programs **4 GiB, SCB0 = 17**:

- the DT `dma-ranges` is `PCIe 0 → CPU 0, 3 GB` (`bcm2711.dtsi:584-585`);
- Linux rounds that to 4 GiB (`:896-916`, with `cpu_addr` 0 at `:913-916`);
- U-Boot rounds it the same way (`:546`);
- Circle sets `MEM_PCIE_DMA_RANGE_SIZE` to 4 GiB.

The wording of D5.3 wrongly implies that U-Boot differs from Linux here.

**Fix:**

- Cite Linux `:913-916` and the DT.
- Then either adopt 4 GiB (RC_BAR2_LO `0x11`, SCB0 17, MISC_CTRL `0x88003480`, with Linux `:918-940` on the overlap), or keep 1 GiB as a declared convention and split H13 into H13a and H13b.
- Update T-ENC to match.

### B-2: the amended `check_flip_mbox.sh` would fail

M3 rejects any caller outside `BOOT` and two named run-phase functions. Views F, M and CAL resolve only `AM_CORES*` and `AMINDS_VSYNC_ALIGN` (`check_flip_mbox.sh:46-51`, `:165-178`), so `usbp_prop` reads as a run-phase caller and M3 fails.

S0's L1 also calls `am_fb_rpi4_query_firmware_revision` directly. That adds a second M2 caller, bypasses the seam, and is missing from the T-SEQ fake.

As written, AT-7 and AT-8 cannot pass, and Gate 3 would have to amend a frozen check outside the ratified text.

**Fix:**

- Read the firmware revision through `am_fb_rpi4_probe_property` (tag `0x00000001`).
- Amend Amends row 1 and SPEC 10.3:
  - M1 becomes ten;
  - M2 gains `usbp_prop`;
  - M3's `BOOT` gains `usbp_prop`;
  - M9 stays as drafted.
- Add a self-test mutant in which a run-phase function calls `usbp_prop`.

## CONDITIONS

### C-1: a FAIL after bus-master enable leaves a running controller

`FAIL()` returns without stopping the controller, and the inbound window covers all of RAM. If H14 is refuted, a zeroed DCBAA[0] makes the controller fetch from physical address 0 and write scratchpad data through it.

**Fix:**

- On every FAIL after S8's command write, and after S13: set R/S = 0 (bounded), then clear BME and MSE through config space, and print it.
- After S11, read back DCBAA[0], SPARR[0], ERST[0] and TRB 15 before writing DCBAAP. A mismatch is a FAIL "mem readback".
- In the sitting plan, advise a copy of the Workbench ADF.

### C-2: post-notify attribution and link drop

- **(a)** After each notify, re-read and diff RC_BAR2, WIN0, BASE_LIMIT, MISC_CTRL and bridge offsets 0x18, 0x20 and 0x04 before the first outbound access.
- **(b)** Replace the single STATUS snapshot taken 1 ms after the notify with a bounded poll that prints `t_us`.

### C-3: form B is reachable only if MMIO reads on a silent controller complete

No source says these reads complete. An abort would halt the boot at "S8 xhci alive" before form B is tried.

**Fix:** either decide form B from config-space evidence before the first outbound read, or declare this outcome in advance as an accepted risk, with its cost.

### C-4: one definition per address (§16.3, §7.2)

`USBP_WIN_BLOCK_PA` and XB both define `0x6_0000_0000`.

**Fix:**

- Define the window's base and size once, in `pcie_rpi4.h`.
- Derive both values from that definition, with a `_Static_assert`.
- Derive `USBP_RC_BLOCK_PA` by rounding down.
- Extend T-STRUCT (f) to cover these.

### C-5: L13 contradicts S10's tolerance

**Fix:** make L13 INFO, and put the verdicts on HCH, HSE and HCE on L16 and L18.

### C-6: the sitting's outcomes are incomplete

**Fix:**

- Add an INVALID class, repeated once, with its own exit code, for:
  - no L0;
  - more than one banner;
  - no " usb-probe=on";
  - a log that ends on a marker while he reports the desktop.
- Treat L0 `isr_a=1` as an SError that was already pending, so the SError criterion is unreadable for that boot.
- Tabulate the partial combinations, so that "non si ripete niente" holds for every valid boot.

## NOTES

| Note | Point | Change |
|---|---|---|
| N-1 | HARD_DEBUG CLKREQ | Clear `0x00200002`, or reword to "not written, printed" |
| N-2 | SSC_CNTL MDIO write | Mask to 16 bits |
| N-3 | `usleep_range` citation | It is at `:390`, not `:384` |
| N-4 | BAR placement | Record the BAR-at-notify variant: the probe follows Circle (BAR0 after the notify) |
| N-5 | Mutants and fake | Add a mutant that cleans after the doorbell (the fake samples at the doorbell); add fake rules for HCRST and ERSTBA while HCH = 0 |
| N-6 | T-MMU harness | Include `pcie_rpi4.h` |
| N-7 | `usbp_prop` / `usbp_hw_prop` | Give the binding one name |
| N-8 | `check_board_hash.sh` | It also scans `am_fb_rpi4.c`; list it in SPEC 10.5 |
| N-9 | Reader | H17 becomes INFO or NOT-REACHED; G1 becomes an explicit state machine |
| N-10 | Gate 2 judgments | The twelfth frozen-view layer, the placement of `usbp_prop` (after B-2), the 128-page scratchpad, the two-read event rule and R-MMU-LOWPERI are all sound |

## Not verified

- Anything the board decides (H1-H17).
- Whether a UR becomes a synchronous or an asynchronous abort.
- Whether the notify handler touches the root complex.
- DDI 0487 D24.2.117 and BCM2711 §1.2.2 (the PDFs were not opened).
- rpi-6.12.y `xhci-pci.c`.
- Circle's `xhciconfig.h`.
- No check was run.
