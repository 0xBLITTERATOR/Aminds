# R0546 *Flip Core*, Gate 4 finding B1-HANG, option A, the fifth round: the diagnostic kernels D10 (the wait hook's breadcrumbs, core 3's dump and probes) and D10r (the register reads' breadcrumbs only), both with D2's data layout; the Italian run sheet

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding and the earlier rounds. It is not a stalled step.

**Scope:**
- **D10** and **D10r** built, checked and committed (`5a68df51`), with their Italian run sheet `docs/run_sheet_diag5.md`. Their `AMINDS_FLIP_DIAG` values are **`DA`** (D10) and **`DR`** (D10r); section 5.4 says why.
- **Both keep D2's `.data`/`.bss` layout byte for byte**, proved by `nm` (section 5). The LTO partition problem that held D8 was attacked first and measured (sections 5.1-5.3).
- The board was not touched, and no sitting was simulated.
- No ROM, ADF or firmware bytes were copied. The Kickstart ROM was read in place by CMake; the diskette is only a name in the image.
- The scratch work ran in `/home/francesco/projects/r0546-diag5-scratch/`, outside every work tree, and is deleted afterwards. Nothing was left running.
- The `reference/` tree was not touched.

## 1. The decision, recorded

Addendum 4 of `docs/gate4_finding_b1_hang.md` (D3) proposed D10, "his decision first". Francesco answered, verbatim: **"R0546: D10."** (2026-10-17). The brief that carried it asked for D10 per Addendum 4 starting from D7, D2's layout proved with `nm`, the partition problem attacked first, a stop before delivery if no technique kept the layout, and a reduced variant D10r, "solo se D10 arriva in fondo".

## 2. Why D10, and why D10r

- D7 placed core 0's stop inside `am_fb_rpi4_fc_publish_closing`'s buffer clean; D9 ran to the end with the wait hook removed from that clean only. So the stop needs `hal_wait_cb` called from inside the publication's clean (Addendum 4 D1).
- Every loop on the hook's path is bounded by its software, and no register-preservation, stack or re-entrancy defect was found (Addendum 4 D2). What remains is **an access that never completes**: a DMA, PWM or UART register, or a cache operation of the producer issued during the clean.
- **D10 names it.** Its last breadcrumb before the stop is the access; core 3 adds the producer's state at that moment and probes each register itself, label first.
- **D10r** exists for one case only: D10 runs to the end. That would mean D10's own breadcrumbs changed the timing enough to avoid the stop (the D4 effect), and D10r keeps fewer of them, only those around the register reads.

## 3. The kernels as built

Built from commit **`5a68df51`** on branch `r0546-gate3` by `tests/target/build_diag_images.sh`, from a clean clone (`gate4_diag5_evidence/build_diag_images_5a68df51.out`: **ALL CHECKS PASS, 132 PASS lines, no FAIL**). The table is also in `tests/target/diag_images_r0546.txt`.

| kernel | value | directory | kernel8.img bytes | kernel8.img sha256 | ELF bytes | ELF sha256 |
|---|---|---|---|---|---|---|
| **D10** | `DA` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-da` | 933,052 | **`e0f8adfd8e7b50dc5f87950e43209785b3e2a4d01f3e5e8fa3f160d20212e38f`** | 1,077,912 | `84dc90b52bebefed94c4af7d0664b342565bba1a2fff9281fbbc2b02a6158d95` |
| **D10r** | `DR` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-dr` | 933,052 | **`4a8411d3d5171f40d00b1a38311e6a22c71a88fbb7390323509611d011b38464`** | 1,077,912 | `aad5dc921dc2c71c429359801b2519be6b4969a704d1b8da5be4713cec644349` |

- **The banners:** `r0546-diag-da [... smp=on smp-cores=on flip-core=on flip-cut=on flip-diag=DA disk=State of the Art (Spaceballs).adf]`, and the same with `r0546-diag-dr` and `flip-diag=DR`.
- Both hand core 2 D2's numbers (the build's differential read-back: `0x2ee0` once, `0x132b`/`0xecd5` absent), and `fb_on_frame` keeps D2's call through the hook.
- **D1-D7 and D9 were rebuilt by the same run, and each is byte for byte its committed row** (kernel8.img and ELF, sizes and sha256). The script now checks D9's row as well.

## 4. The design

### 4.1 The breadcrumbs (core 0)

**The crumb.** D7's recorder is kept as it is (its 14 ids, its entries, its table). Two entries are added, both in `.text.boot`, both ring-only:
- **`bl am_fdw_pc`** records `{return address << 32 | field, CNTPCT}`. The return address is the crumb's id: the build lists every call site (section 4.7), so no id table is needed and each inlined copy is told apart.
- **`bl am_fdw_pcv`**, with the value in x15, records `{(return address | 1 << 31) << 32 | the value's low 32 bits, CNTPCT}`. Bit 31 marks a value crumb (the image lies below 16 MiB).
- Both save x0-x3 on core 0's stack as `am_fdw_crumb` does and join it (the magic test, the record). The asm declares x16, x17, x30, the flags and memory clobbered; every other register is kept. Before `fc_start` arms the recorder they return at once.

**The ring** grows to 128 entries (0x100-0x8FF of the area's page 0) and the last-of-kind table moves to 0x900 (16 entries, D7's ids). A crumb before any register read is followed by the read; the crumb after it carries the value read (`FDW_RD32`).

**The sites.** D10 = `AM_CORES_FLIP_DIAG_HOOK` and `AM_CORES_FLIP_DIAG_HOOKALL`; D10r = `AM_CORES_FLIP_DIAG_HOOK` only:

| where | D10 | D10r |
|---|---|---|
| `uart0_getc_nb`: before and after the `FR` read, before and after the one `DR` read (`DR` still read once) | yes | yes |
| `dma_produce`: before and after the `PWM_STA` read | yes | yes |
| the port's `mmio_cs`, `mmio_conblk_ad`, `mmio_txfr_len`: before and after the `CS`, `CONBLK_AD`, `TXFR_LEN` read | yes | yes |
| the polled drain: before and after each `PWM_STA` read | yes | yes |
| `mmio_quiesce`: before and after each `CS` and `DEBUG` read; `dma_reset_channel`: before and after each `CS` read | yes | yes |
| `hal_wait_cb`: entry, after the audio half, after `kbd_input_poll` | yes | no |
| `fb_clean_lines`, at each hook call: the line address before the hook (value crumb), and after it | yes | no |
| `append_segment`: its slot before the source's fill (`dma_fill`), after the fill, at its end | yes | no |
| `mmio_clean` (the control-block, segment and hold cleans): its first line (value), after the loop | yes | no |
| `mmio_barrier` (the publication's and the link's `dsb sy`): before and after | yes | no |
| `mmio_quiesce`: entry (before the `PWM_DMAC` write) and end; `dma_reset_channel`: before the `CS` write | yes | no |
| `pwm_fifo_restart`: before each of its three writes, and at its end | yes | no |
| the polled drain: entry, before each `PWM_FIF1` write, exit | yes | no |
| `kbd_input_poll`: entry and exit | yes | no |

In the linked images: **D10 has 64 call sites** (45 `am_fdw_pc`, 19 `am_fdw_pcv`) in 15 functions, among them `hal_wait_cb`, `am_fb_rpi4_fc_publish_closing.constprop.0` (the publication's clean), `mmio_clean` and `mmio_barrier`. **D10r has 28** (14 and 14) in `mmio_cs`, `mmio_conblk_ad`, `mmio_txfr_len`, `mmio_quiesce`, `mmio_arm` (its inlined channel reset), `dma_produce`, `kbd_input_poll` and the polled drain, and none of D10's others (the build checks both lists).

**Differences from Addendum 4 D3's list, recorded:**
- **No crumb in `chain_fail`.** It is inlined at seven call sites, and its crumb did not fit the space (section 4.5). Every `chain_fail` calls the port's quiesce, whose entry has a crumb, and the reason is in `g_chain` (`reason`, `reason_word`), which core 3 dumps.
- **"After the CB cleans" and "after the link's `dsb`"** are the crumbs of `mmio_clean` and `mmio_barrier`, which `append_segment` calls through the port. A dump shows them in order, so the sequence inside an append is read by counting.

### 4.2 The trigger (core 3)

The field, not the crumb count (D8's choice, kept): a loop that keeps calling the hook keeps recording, so core 3 dumps when `g_machine.timing.frame` has not moved for 500 ms, then every 10 s while it stays still. The crumb count is printed at the dump's start and at its end; a count that moved during the dump says core 0 is still running.

### 4.3 The dump (core 3)

D7's dump, without its `w` line (the same six words are in the `A` and `S` dumps of D2's layout, and `.text.boot` could not hold both), and with every crumb printed as `e=<hex> f=<hex>`. Then, through the pointers core 0 put in the area (`am_fb_rpi4_fc_start`: `&g_clean_stride`, `&g_fc_virt_req`, `&g_wait_hook`, `&g_wait_hook_ctx`; `kernel_main`: `&g_audio`; `fc_start`: `g_audio.dma`, the chain), none followed outside the image:
- **`X`**: `.data`'s neighbourhood, 64 bytes from 32 below `g_clean_stride`;
- **`H`**: the 16-byte lines holding `g_wait_hook` and `g_wait_hook_ctx`;
- **`G`**: the chain `g_chain` (0x1a0 bytes: `state`, `reason`, `reason_word`, `seq[]`, `linked[]`, `seen[]`, `tail`, `next_seq`, the counters, the channel);
- **`U`**: `g_audio` from its ring's `head` to its end (`head`, `tail`, `last`, the counters, `ready`, `rs_frac`, `rs_step`, the `dma` pointer and the rest);
- **`C`**: the 17 control blocks of `g_store`, 64 bytes each;
- then **the probes** (4.4), last, because a probe that never returns stops core 3 too.

About 400 lines, roughly 26 KB, a little over 2 s on the wire; the run sheet asks for 20 s after a stop.

### 4.4 The probes, and the addresses checked

Core 3 prints `[R0546 WD] P<kind> <address>=`, completes those writes with a `dsb sy`, then reads the register and prints its value. A label left without a value names a register whose bus no longer answers. The order is: UART `FR` (`PF`), `PWM_STA` (`PS`), `PWM_CTL` (`PL`), `PWM_DMAC` (`PM`), then the chain's channel's `CS` (`PC`), `CONBLK_AD` (`PA`), `TXFR_LEN` (`PT`), `DEBUG` (`PD`).

| register | address | in the code | in the sources | a read has no side effect |
|---|---|---|---|---|
| UART `FR` | 0xFE201018 | `uart0.c`: `UART0_BASE` 0xFE201000, `UART0_FR` +0x18 | BCM2711 ARM Peripherals ch. 11, the register map ("0x18 FR Flag register") and Table 175 (`releases/R0474_Input_Drain_Cadence/docs/sources/bcm2711_ch11_pl011_uart.txt`) | every bit RO (Table 175) |
| `PWM_CTL`, `PWM_STA`, `PWM_DMAC` | 0xFE20C800, 0xFE20C804, 0xFE20C808 | `am_audio_rpi4.c`: `PWM_BASE` = 0xFE000000 + 0x20C800, CTL +0x00, STA +0x04; `am_pwm_dma_rpi4.c`: `PWM_DMAC` = `PWM1_BASE` + 0x08 | BCM2711 ARM Peripherals 8.6, "the PWM1 register base address is 0x7e20c800", Table 152 (CTL 0x00, STA 0x04, DMAC 0x08) (`releases/R0454_Audio_DMA_Delivery/docs/sources/bcm2711_ch8_pwm_pp127-132.txt`) | STA's bits RO or W1C, CTL and DMAC RW |
| the channel's `CS`, `CONBLK_AD`, `TXFR_LEN`, `DEBUG` | 0xFE007000 + 0x100·n + 0x00, 0x04, 0x14, 0x20 | `am_pwm_dma_rpi4.c`: `ch_reg()` = `DMA_BASE` (0xFE000000 + 0x7000) + `channel` · 0x100 + offset; `DMA_CS` 0x00, `DMA_CONBLK_AD` 0x04, `DMA_TXFR_LEN` 0x14, `DMA_DEBUG` 0x20 | 4.2: "Channel 0 ... 0x7e007000 ... adjacent DMA Channels are offset by 0x100"; Table 37: channel 7's CS 0x700, CONBLK_AD 0x704, TXFR_LEN 0x714, DEBUG 0x720 (`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_ch4_dma_controller.txt`) | channels 0-10: DEBUG's errors are W1C (Table 49), CS's status bits RO |

- **The channel is not assumed.** Core 3 reads it from `g_chain.channel` (an `int`, its low word) and runs the DMA probes only if it is 0-10, `pick_channel`'s range. That keeps the DMA4 channels (11-14) out, whose error flags "are cleared by reading that register" (the DMA4 CS register's ERROR bit, same extract).
- Every capture of this card says channel 7, DMA-Lite ("audio delivery: DMA (mask=0x000037F5 ch=7 DMA-Lite DEBUG.LITE=1)"), so the probes are expected at 0xFE007700, 0xFE007704, 0xFE007714 and 0xFE007720. That matches the addresses the coordinator gave (0xFE20C804; 0xFE007700, 0xFE007704, 0xFE007714).
- If the chain pointer is 0 (the polled drain already in force at `fc_start`), core 3 prints `P bad pointer` and runs no DMA probe.

### 4.5 Where the bytes go

Nothing D2 places moves (section 5): `.text` must keep its 2,048-aligned start at 0x80800 and its vectors at 0x116000.
- **`.text.boot`** holds D7's recorder and entries, the two pc entries, core 3's entry, the strings, `fdw_entry`, `fdw_mem` and the watchdog. It is 0x7a4 of its 0x800 bytes.
- **The gap before the vectors** holds the small helpers (`fdw_putc` ... `fdw_tag`) and D10's `fdw_word`, `fdw_probe` and `fdw_at`, plus the crumbs' code in the LTO functions. The code before the vectors ends at 0x115f00 in D10 and 0x115e60 in D10r (D2 0x115c3c, D7 0x115e10).
- The first form did not fit: `.text.boot` 0x8ac and D10's code past 0x116000. **What was cut to fit:** D7's `w` line (4.3), the crumb in `chain_fail` (4.1), the hex/decimal branch in the crumb lines, and a loop over the 17 blocks (one dump of 1,088 bytes instead).

### 4.6 The cost to core 0 (an estimate, not a measurement)

- About 25 instructions a crumb, as D7's.
- One `hal_wait_cb` call takes about 15 crumbs in D10 when nothing is appended, and about 30 with an append; D10r takes 8 to 10. The step crumbs of D7 still dominate (two per 68000 step).
- **This is a timing perturbation of the kind D4 and D6 measured.** If D10 runs past t = 80 s and D2 does not, D10's own cost is the first suspect, and D10r is the boot that answers it.

### 4.7 Reading a dump

- A ring or table line is `r <n> e=<hex> f=<hex> c=<CNTPCT>`. **`e` below 0x80000** is one of D7's ids, with `f` the field.
- **`e` from 0x80000 up** is a pc crumb's return address. With bit 31 clear it came from `am_fdw_pc` and `f` is the field; with bit 31 set it came from `am_fdw_pcv`, `f` is the value read, and the address is `e` & 0x7FFFFFFF.
- `gate4_diag5_evidence/sites_da_decoded.out` and `sites_dr_decoded.out` list every site: its return address, its function, the instruction before the `bl` and the two after it (for a "before" crumb, the register read that follows).

## 5. The layout identity

### 5.1 The problem, measured again

GCC's WPA log (scratch links with `-save-temps -fdump-ipa-cgraph`; each kernel8.img equal to the build without the dump flags; `gate4_diag5_evidence/lto_partitions.out`):

| build | partitions | partition 0 (estimated insns) | the original `am_sd_rpi4_set_wait_hook` defined in | every LTO data object in D2's partition and order |
|---|---|---|---|---|
| D2 | 15 | 11,216 | ltrans0 | (the reference) |
| D7 | 15 | 11,246 | ltrans0 | yes |
| D10, default target | 15 | 11,331 | **ltrans1** | **no**: `g_sd_wait_hook` and its neighbours move (D8's fifteen objects) |
| D10r, default target | 15 | 11,292 | **ltrans1** | **no**, the same |
| **D10, as built** | 14 | 11,336 | ltrans0 | **yes** |
| **D10r, as built** | 14 | 11,297 | ltrans0 | **yes** |

"Defined in" and "order" are read from the labels each `ltransN.ltrans.s` defines. 75 of D2's 83 data objects come from the LTO partitions; the other eight from the units built without LTO (`smp_*`, `fw_mbox`, `fw_hist`).

### 5.2 The techniques the brief named, and why none applies to D10

- **The crumb sites must sit inside the LTO functions of the hook's path** (`uart0.c`, `kbd_input.c`, `am_audio_rpi4.c`, `am_pwm_dma_rpi4.c`, `am_fb_rpi4.c`, `main.c`), all ordered before the cut (symbol order below `am_sd_rpi4_set_wait_hook`'s).
- Every site counts in partition 0's estimate: an inline `asm` counts at least 1 even as `asm inline`.
- D7 leaves **4** estimated insns under the 11,250 cut. D10r needs 46 over D7, D10 85.
- **Crumbs that add no inlinable code, inline-`asm` stores to a constant address, and `noinline` stubs in a non-LTO file** were all tried for D8 (`gate4_diag4_evidence/d8_variant_search.out`, 42 variants): every unit alone moves the fifteen objects, and only a single crumb keeps the layout.
- **Per-file `-fno-lto` for the new diagnostic files** is what D7 already does (the recorder and core 3's code are in `flip_diag_watch.c` without LTO). It cannot apply to the sites themselves, which sit in existing LTO units.
- Compiling those units without LTO would take their functions out of partition 0 and emit their data from their own objects, which moves the layout as well.
- **Considered and measured, not used: ordering the data in the link.** D7 rebuilt with `-fdata-sections` and a linker script listing every `.data`/`.bss` input section in D2's order. It is not neutral:
  - with each object in its own section, GCC leaves its section-anchor block, so the code changes everywhere;
  - objects take a different alignment (`g_swap` and `g_audio` at 16 bytes instead of 8, which moves them and the fifteen objects after `g_swap`);
  - `.rodata` grows by 0xf, which moves `.data`: 19 data symbols differ from D2's in all.
- So no site-level technique keeps the layout, and the attack is on the partition target itself.

### 5.3 The technique used: the WPA partition target, measured

- GCC's balanced partitioner closes a partition once it passes **9/8 of its target** and goes back to its best cut. The target is `lto-min-partition` (10,000 here; `lto-partitions` 128 makes the quotient far smaller).
- D10 and D10r link with **`--param=lto-min-partition=10775`** (`target_link_options`, under `AMINDS_FLIP_DIAG` = DA or DR only). Their cut is then 12,121, partition 0 takes D2's functions and data and passes 11,250 without being cut back, and the data come out where D2 has them.
- **The scan** (`gate4_diag5_evidence/lto_min_partition_scan.out`; N from 10,000 to 11,250 by 25, both kernels, the committed code):
  - **N = 10,700 to 10,875 gives D2's `nm` data listing byte for byte for both D10 and D10r, with the code inside the gap**: eight consecutive values, 175 insns wide.
  - Below 10,700 and above 10,875, one of three things happens: the code passes 0x116000 (everything moves by 0x800); or `.bss` is D2's but `.rodata` comes out 0x10 or 0x20 shorter, so `.data` moves; or (N 10,000-10,025 for D10r, 11,175 and up) `.bss` itself differs.
  - 10,775 is the middle of the plateau. (D10r alone also matches at 10,050, with 15 partitions; D10 does not fit there, and one value for both keeps D10r "D10 less crumbs".)
- **What the target changes besides partition 0:**
  - the later partitions are re-cut (14 in place of 15), so the code is placed differently and some register allocation differs (IPA-RA sees different neighbours);
  - **26 `.rodata` symbols** have a different address or name: two compiler switch tables renamed (`CSWTCH.56`/`.61` → `.62`/`.70`, as D7 renamed one), and 22 constant tables of the 68000's timing (`k_timing_mul*`) in another order, each the same size, inside a `.rodata` of exactly D2's size at D2's address.
  - The data layout is the controlled variable, as in every earlier round. Code placement is not, and cannot be with `-flto`.

### 5.4 The value names: DA and DR

- Spelled `D10` and `D10R`, the banner's token (`flip-diag=…`) is one or two characters longer than D2's `D2`.
- The disk name, which in D2 the linker stores as the tail of the banner string, is then stored a second time (+40 bytes with alignment), and `.data` moves by 8 bytes (`gate4_diag5_evidence/banner_token.out`). The scan with the value spelled `D10R` never reaches `.data` 0x163cb4.
- A two-character token keeps the merge, so **D10 is `DA`** (A, ten in hexadecimal) and **D10r is `DR`** (reduced). The image names `r0546-diag-da` and `r0546-diag-dr` keep R0539's 13 characters.
- That the merge depends on the suffix's offset being a multiple of the string section's 8-byte alignment (D2's banner is 145 characters; the name starts at offset 112) is the reading these builds support. It is not a claim made from the linker's source.

### 5.5 The proof

- **The build's comparison with D2 of the same run** (`gate4_diag5_evidence/layout_da_vs_d2.out`, `layout_dr_vs_d2.out`), for both kernels:
  - **86 data symbols (nm types b, B, d, D), 0 differ in name, address or size**;
  - `.text.boot` (0x80000), `.text` (0x80800, 0x968e0), `.rodata` (0x1170e0, 0x4cbd1), `.data` (0x163cb4, 8 bytes) and `.bss` (0x164000, 0x8a9000) at D2's addresses, `.rodata`, `.data` and `.bss` with D2's sizes.
- **The literal proof:** the `nm -n -S` listing filtered to types b, B, d, D is **byte-identical** in D2, D10 and D10r. Each is 86 lines with sha256 **`069a6f0abe630e10d4fcfd8e045e4d85bdd5db8bc20163cb4763ab8ce3d7fac6`** (`nm_data_d2.txt`, `nm_data_da.txt`, `nm_data_dr.txt`), the hash of D2, D6, D7 and D9 in the earlier rounds.
- **`.data`'s 8 bytes** are `40 00 00 00 00 0c 00 00` in the three (`data_bytes.out`): `g_clean_stride` 64 and `g_fc_virt_req` 3,072.
- **D2, D6, D7, D9, D10 and D10r share one data layout.**

## 6. The checks

**Per kernel**, everything the earlier rounds checked (`build_diag_images_5a68df51.out`):
- the machine diff, empty; the `src/hal` files changed, all in the declared list;
- the configure witnesses; the banner tokens present and absent, the name and `disk=`; `-Wall -Wextra -Werror`;
- `tools/check_rpi4_boot_image.sh` (41 PASS);
- the F scan `check_flip_worker.sh` F1-F10 and `--selftest` (25 mutants); the W scan W9, `check_den_worker.sh` kind C (9 rules) and `--selftest` (18 mutants); `check_cores_board_structure.sh` (10 rules) and `--selftest` (16 mutants);
- the numbers core 2 is handed; the trace and the call;
- the layout against D2 (5.5); the diagnostic object (`flip_diag_watch.c.obj`: `.text` 588, `.text.boot` 1,740, no `.data`, `.bss` or `.rodata` byte, no undefined symbol); `_stack_top` 0xa11000 below the area, `.text` at 0x80800, D7's 14 entries called (21 sites).

**New for this round:**
- **`check_core3_watch.py --d10`**: C1-C7 as D7, and
  - **C8**: the pc recorder writes only its two saves, `am_fdw_pcv` builds x17 = 0x1000000, both branch only into `am_fdw_crumb`, and nothing reaches them but `bl` sites (listed);
  - **C9**: `fdw_probe` holds one peripheral load, a 32-bit `ldr`, after a `dsb sy`, and only `am_fdw_watch_main` calls it.

  All pass for D10 and D10r (`core3_scan_da.out`, `core3_scan_dr.out`). Core 3's chain is `am_fdw_core3`, `am_fdw_watch_main`, `fdw_at`, `fdw_dec`, `fdw_entry`, `fdw_hex`, `fdw_lbl`, `fdw_mem`, `fdw_nl`, `fdw_probe`, `fdw_putc`, `fdw_puts`, `fdw_sleep`, `fdw_tag`, `fdw_word.constprop.0`. **`--selftest --d10`: 11 mutants**, each failing its rule alone (`core3_scan_selftest_da.out`, `_dr.out`). D7's scan is unchanged (7 rules, 7 mutants).
- **The link carries `--param=lto-min-partition=10775`** (read from `link.txt`), and **the sites** are where 4.1 says: the register reads' functions in both, and `hal_wait_cb`, the publication's clean, `mmio_clean` and `mmio_barrier` in D10 only. The site tables are `sites_da.out` and `sites_dr.out`, decoded in `sites_*_decoded.out`.

**The options** (`tests/host/check_diag_options.sh`): **DIAG OPTIONS OK, 30 rows** (`check_diag_options.out`).
- The recipes D1-D7, D9, DA and DR are accepted.
- OFF typed on the shipped recipe gives the shipped configuration, and the F recipe is unchanged.
- The computed default refuses D1, D7, D9, DA and DR.
- Refusals (21): the values D3, D8, D10 and D10R; no flip core; the calibration image; D4-D7, D9, DA and DR each without the cut.

**Frozen checks amended where they live (annotated):**
- R0546's declared CMake patch (exactly `git diff 62c53946 -- src/hal/rpi4/CMakeLists.txt`) is re-cut. Its pin in `tests/r0542_frozen_view.py` moves from `78b25984…` to **`4df620a12528ca616e3a004bf185b5d83b40ff38d19f4bbde6e51638c4b7dd75`**, with the old value recorded.
- **The declared HAL list gains four files** (`am_audio_rpi4.c`, `am_pwm_dma_rpi4.c`, `kbd_input.c`, `uart0.c`), annotated. Every line they gain is under `AM_CORES_FLIP_DIAG_HOOK` (or `_HOOKALL`), which `tests/r0542_frozen_view.py`'s AM_CORES pattern resolves OFF.
- `uart0_getc_nb` keeps its one textual `MMIO32(UART0_DR)` read, so `check_uart_overrun.sh` still counts one.

## 7. The identity proofs

- **The OFF identity** (`tests/host/off_identity.sh 5a68df51`, `off_identity_5a68df51.out`): **OFF IDENTITY OK, 17 rows.** Every image built from `5a68df51` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF (the `pin` row: kernel8.img alone, its pre-existing C4 defect, as before).
- **F, G and the calibration image unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `5a68df51`, `build_flip_images_calFG_5a68df51.out`: ALL CHECKS PASS). The rows are byte for byte those of `tests/target/bench_images_r0546.txt` (built from `14cceab0`), kernel8.img and ELF (`flip_images_vs_committed_5a68df51.out`).
- **The calibration rebuild of the restart sitting**, `build-r0546-restart/build-r0546-cal/kernel8.img`, is still `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` (`restart_cal_sha256.out`).
- **D1-D7 and D9 unchanged:** section 3.
- **`-Werror`:** every kernel built under `-Wall -Wextra -Werror`.
- **Run by name before the commit** (the checks that read the edited files): `check_uart_overrun.sh` (12), `check_component_observation.sh` (20), `check_smp_flip.sh` (10), `check_flip_mbox.sh`, `check_interlace_gating.sh`, `check_smp_release.sh` (30), `check_smp_barrier.sh` (19), `check_cores_default.sh` (7), `check_input_boundary.sh`, `check_input_integration.sh`, `check_pointing_integration.sh`, `check_board_hash.sh`, `check_substrate_probe.sh`, `tools/check_rpi4_driver_syntax.sh`: all pass.
- **T-CUT** was not rerun: `ks_cut`, `fb_on_frame`, the governor's branch and `fc0_*` are unchanged this round.
- **The host `verify` on a clean clone of `5a68df51`:** section 10.

## 8. The deviations, and what is judged

- **Outside ADR-0084's numbers by design**, as D1-D9 were: D10 and D10r carry D2's `H_guard` (12,000 µs) and phi (0), and A-1 stays suspended since the firmware changed.
- **Core 3 used** (ADR-0084 D1.1, "core 3 idle") and **core 3 printing** (D7.4), as D7: diagnostic kernels only. D10's probes add **reads of peripheral registers by core 3** after core 0 has stopped: the four PWM/UART registers and, for a channel 0-10 only, four DMA registers. Each read has no side effect (4.4), and nothing is written.
- **The partition target** is a link option of these two kernels only. It re-cuts the LTO partitions after the first, which moves code and reorders 22 `.rodata` constant tables (same sizes, `.rodata` at D2's address and size) and renames two switch tables. The data layout is D2's (5.5). Earlier rounds held `.rodata` equal but for one rename; this round does not, and says so.
- **The value names DA and DR**, not D10 and D10R (5.4). The kernels are called D10 and D10r everywhere in prose.
- **From Addendum 4's site list:** `chain_fail` has no crumb of its own, and the "after the CB cleans / after the link's `dsb`" crumbs are those of `mmio_clean` and `mmio_barrier` (4.1). **From D7's dump:** the `w` line is not printed (its words are in `A` and `S`).
- **Residual risks of the instrument:**
  - If the stop wedges the peripheral bus as a whole, core 3's own writes to the PL011 may hang, and no dump appears. That itself would be a reading: a bus that no core can reach.
  - If D10 does not stop, its crumbs are the first suspect (4.6), and that is what D10r is for.
- **Nothing is judged on D10 or D10r:** whether each reaches t = 120 s, the last crumb, and what core 3 prints only locate the defect. The fix (Addendum 4 D4) follows his decision.
- **`AMINDS_FLIP_DIAG` stays in the tree until that decision**, OFF everywhere; its removal or retention is settled at the freeze together with the declared patch's re-cut (D8.5).

## 9. The run sheet

`docs/run_sheet_diag5.md`, in Italian, for Francesco:
- **The card as it is:** the 6 October firmware, `config.txt` from `main`, no `armstub*.bin`, the copy of *State of the Art*.
- **Boot 1, D10** (`e0f8adfd…`), *State of the Art* to t = 120 or the stop, capture **`r0546_h1_d10_sota.log`**. **After a stop, 20 s more** for core 3's dump and probes, then power off.
- **Boot 2, D10r** (`4a8411d3…`), **"solo se D10 arriva in fondo"**, capture **`r0546_h2_d10r_sota.log`**, the same rule at a stop.
- **The questions:** the stops and their t, the picture and the music, whether `[R0546 WD]` lines came and ended with `end dump`, the firmware.
- **Nothing is judged.**

## 10. The host verify

On a clean clone of `5a68df51` (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory; `gate4_diag5_evidence/verify_5a68df51_summary.out`): **exit 0, `=== RESULT: ALL CHECKS PASSED ===`, in one run.**
- 47,109 lines and 32,264 `[PASS]` lines, the same `[PASS]` count as the earlier rounds' runs.
- The 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures (each on a `[KILLED]` or `[info]` line), as before.
