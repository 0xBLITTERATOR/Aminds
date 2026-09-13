# R0463 — Gate 2 attempt 2: disposition of every finding

Attempt 2 (`gate2_review_attempt2.md`, blind, Opus) returned **FAIL**:
the five attempt-1 blockers genuinely repaired, four new ones. ADR-0059
revision 4, the amended Release Document and the corrected Gate 0 record
carry the repairs.

**Verified by the session before acceptance, all four blocking findings:**
`main.c:1721` is the R0447 LISTEN stage, the Kickstart stage is at `:1852`
with device init at `:1864`, and the drain hooks are installed at `:1529`
and `:1533` (B-1); `mbox_call` calls the hook on every poll and the 1,024
cadence is `fb_clean_lines`'s (B-2); Section 1(e) of the Microsoft
agreement limits both grants to boot-process firmware purposes (B-3);
ADR-0008's Decision reserves `include/aminds/hal/` and the three sinks live
in `include/aminds/` (B-4). The FAT32 `RootDirSectors` quote and ADR-0046's
hold-last-sample policy were verified too.

**Sequencing.** No file of R0463 was edited while attempt 2 ran; this
revision was written after its result and is committed before attempt 3.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired.** D3 now states the Kickstart image's real stage order with the lines that carry it (`:1322`, `:1529`, `:1533`, `:1721`, `:1800`, `:1852`, `:1864`), withdraws revision 3's claim, and makes **the load itself a stop point** under the live-hook discipline — one mechanism for load, write-back and swap. Alternative (L), loading before any device exists, is recorded and rejected. |
| **B-2** | **Repaired.** Status waits call the hook every poll, as `mbox_call` does (`am_fb_rpi4.c:168-199`); bulk transfers call it every N blocks, as `fb_clean_lines` does every 1,024 cache lines (`:141`, `:148-166`); N is Gate 1's. The misattribution is named in the text. |
| **B-3** | **Repaired.** D1.3 quotes 1(a), 1(b) and 1(e) as written, states that on the face of 1(e) Aminds' purpose falls outside both grants while acceptance would bind the project to 2(b) and 5, separates using the document from holding a grant, repeats the download disclosure with the field-of-use point, asserts nothing about patents or law, and gives Francesco three options with (b) — vendor-class hypothesis confirmed by D8 — recommended as the path that does not depend on a legal determination. |
| **B-4** | **Repaired.** D9: one owner for the image bytes (the medium, R0462) — D3's driver-owned `.bss` buffer is gone, the driver keeps only a sector-sized working buffer; the header goes where ADR-0008 reserved it, `include/aminds/hal/am_storage.h`, with a Gate-3 repository check keeping it out of `src/machine/`; the precedent claim is corrected (the sinks are machine-to-platform boundaries, storage is not); the host implementation serves HAL-side tests, not R0462. "Follows, and does not amend: ADR-0008" is stated in the header. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** HYP-SD1 is the layout only; the access workaround is **CONV-SD1**, a convention with a trigger; the hypothesis table says what each boot can confirm. |
| C-2 | **Applied.** HYP-SD3 (card-slot controller at `0x7E340000`), HYP-SD4 (supplies boot-on, not switched through the SoC), HYP-SD5 (no card-detect) named, tabled and registered. |
| C-3 | **Applied.** The `config.txt` leg of Low Peripheral mode is withdrawn in D2, with both reasons (the page is on the vendor's "no longer officially supported" list; naming no `device_tree` does not show no DTB is loaded). The validated-observation leg carries it. |
| C-4 | **Applied.** D1.5 now presents (i) with its provenance and generality, (ii) with what it does not establish, and (iii) — the vendor `msdos_partition.h`/`msdos.c` layout plus the per-card `BPB_HiddSec` = `start_sect` check — recommended. Evidence: `sources/vendor_corpus_single_commit.txt`. |
| C-5 | **Applied.** D1.0 puts the route to Francesco: (R1) additional information sources, recommended, no amendment; (R2) the normative list, a Manifest amendment. D1.1/D1.2 identity: edition, version and sha256 recorded at receipt, not obtained because gated. |
| C-6 | **Applied.** D5's guards restated for FAT32 (chain membership, cluster range, LBA inside the data region and the partition), with the two FAT32 quotes; the `kernel8.img` claim is conditioned on the mapping being correct. |
| C-7 | **Applied.** D8 pre-declares the write-path host acceptance: fragmented chain, every out-of-chain sector byte-identical, every guard's abort path, no write-back mid-write. |
| C-8 | **Applied.** D3: the device holds the last pair (ADR-0046 R1, `am_audio_rpi4.c:22-27`) — no silence, no new convention; resume runs `ks_on_start`'s re-prime; the ring's resume and the D8 window across a stop are named as Gate 1's. |
| C-9 | **Applied.** C-SW1's reason corrected (the guest cannot observe a stop: emulated CCK, RTC reads $0000 at `am_memory.h:18-21`), the real departure named (the 2026-09-04 real-time-fidelity ruling), triggers (a)(b)(c) that can fire, one owner. |
| C-10 | **Applied.** Owners that survive freeze (Platform Input); the missing rows added; the MFM row turned into a pointer; rows move to the live register at Gate 5. |
| C-11 | **Applied.** D7.2 signalling voltage as found, with the expander line read only if its numbering is sourced and a declared refusal message; D7.3 firmware revision at boot 1. |
| C-12 | **Applied.** The Release Document's status, Gate-0 answers, scope, exclusions and objective amended before Gate 1; R0462's stale "read-only" bullet corrected. |
| C-13 | **Applied.** D10 names the cross-release dependencies: from R0462 the medium's storage, a writes-quiet query, eject/insert, and the MFM decoder; from a Platform Input input release the swap command. R0463 does not implement swap. |
| C-14 | **Applied.** Every vendor file re-pinned to one commit (`rpi-6.6.y` `bba53a11`) — the five earlier pins are byte-identical there, so no drift; `emmc2`/`mmc` searched in the board file and all ten includes with a disposition each; the only pin-mux reference (`emmc_gpio34`) is under `&sdhci`, described as the Wi-Fi SDIO controller; `bcm270x-rpi.dtsi`, one include deeper, recorded as not searched. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** `.bss` stated as about 1.45 MiB. |
| m-2 | **Applied.** D2 cites `am_fb_rpi4.c:807` beside `main.c:570-578`. |
| m-3 | **Applied.** D7.1 no longer says the firmware "edited its DMA ranges"; that is a device-tree property, and PIO makes it moot. |
| m-4 | **Applied.** "Each sixteen-byte entry." |
| m-5 | **Applied.** The FAT document's fifteen-section table of contents is recovered into its evidence file; none concerns partitions. |
| m-6 | **Applied.** The board-supplies evidence file now quotes the real `&expgpio` node. |
| m-7 | **Applied.** D2 says the SPI range was read from Figure 7's text layer and is non-load-bearing. |
| m-8 | **Applied.** D2: the EMMC2 base clock is read back, not set; re-clocking is Gate 1's, from the dump. |

## Gate 3's model

**Opus under ordinary escalation**, as attempt 2 decided on the merits;
`gate-deep-investigation` reserved for D7.1 or a refuted hypothesis.
