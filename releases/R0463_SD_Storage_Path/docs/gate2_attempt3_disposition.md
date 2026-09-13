# R0463 — Gate 2 attempt 3: disposition of every finding

**Verdict.** Attempt 3 (`gate2_review_attempt3.md`, blind, Opus) returned
**FAIL** with four blocking findings.

**What came first.** Francesco then ordered the source decisions separated
out, and asked for FatFs to be evaluated. ADR-0060 carries both and was
ratified on 2026-09-13.

**This document.** ADR-0059 revision 5 answers attempt 3 against ADR-0060's
decisions. It was written after attempt 3's result, and it is committed
before attempt 4 starts.

**Verified by the session before acceptance.** Every blocking finding, plus
C-1, C-2 and C-8, was checked against the code, the vendor files at the
pinned commit, and ADR-0008.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired.** Alternative (C) now cites `bcm2711-rpi-4-b.dts:416-418` (`&sdhost { status = "disabled"; }`), committed in `sources/vendor_sdhost_and_bcm270x_rpi.txt`. The wireless comment is attributed to `&sdhci`. |
| **B-2** | **Subject removed.** Under ADR-0060 S2 and S5, Aminds has no partition-table code and no `BPB_HiddSec` check. HYP-SD2 is restated as FatFs's discovery on that card. The full `BPB_HiddSec` entry is quoted in ADR-0060 S5's alternative branch. |
| **B-3** | **Repaired.** D9 states ADR-0008's reservation and its discharge accurately, and places the code in `src/hal/rpi4/`, following the host-test precedent at `CMakeLists.txt:1140-1150`. No include directory is created, and ADR-0008 is neither followed nor amended. |
| **B-4** | **Subject removed.** D1.3 is withdrawn. ADR-0060 decides the filesystem (FatFs) and asserts nothing legal under any option. Aminds' D4 and D5 no longer carry FAT layout rules of their own. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** The load now runs in `ks_on_start`, before `gov_prime()`. That is after `am_machine_init` (`guest.c:768`), the ROM load (`:776`) and `am_machine_reset` (`:778`), and before the first step (`:818`). The bytes are not passed through init or reset. Alternative (L) records the old placement. |
| C-2 | **Applied, by avoiding the amendment.** The load precedes the prime, so no resume is needed. Write-back runs only after the t = 60 s declared run end (ADR-0056 A2.2(1)). Resume is `gov_prime()` only, and its `back_parity` reset is named (ADR-0052 A1.1). The D8 counters, window, flags and `g_gapo_armed` are untouched. Alternatives (N) and (O) are recorded. |
| C-3 | **Applied.** The driver gets its own wait-hook setter, installed beside `main.c:1529`/`:1533`. The mid-run stop callback is `on_status`, after t = 60 s. The status window containing a stop is read through the write-back's own printed line. N is bounded by the stricter of ADR-0046 D5 (as amended: the conservative 144 µs on the polled fallback; ≈ 577 µs is R-AD3's pending true figure — corrected after Gate 2 attempt 4, B-1) and ADR-0056 D3 (27.7 ms). The boot-image check is extended. |
| C-4 | **Applied.** Board acceptance is serialised after R0462's Gate 3 (D8, D10, Register, Release Document). There is no stand-in buffer, following Francesco's standing rule against intermediate configurations. |
| C-5 | **Applied, re-based on FatFs.** Guard 1 is a seam whitelist. Guard 2 re-mounts, re-opens, checks the size and compares a fresh link map with the load-time map, which detects a changed FAT or a swapped layout. Guard 3 relies on FatFs's 28-bit masking and range check, each tested on host. The 512-byte sector size is enforced by FatFs. |
| C-6 | **Applied.** The host images come from an independent, pinned tool, which is neither `f_mkfs` nor `mkfatimg`. Boot 2's confirmation is Francesco reading the card through his own computer's operating system. |
| C-7 | **Applied.** No card-detect and no power switching become conventions CONV-SD2 and CONV-SD3, with triggers. HYP-SD4 keeps only "supplies on at boot". |
| C-8 | **Applied.** Context item 4 quotes the switchable `sd_io_1v8_reg` (`:24-36`) and `&emmc2`'s supplies (`:189-192`). The "consistent with `mmc-ddr-3_3v`" phrase is dropped: the property is cited, and nothing rests on it. |
| C-9 | **Applied.** `bcm270x-rpi.dtsi` is committed at the pinned commit with a disposition for every hit. The "only pin-mux" sentence is corrected, the `sdhost` pattern is added, and a commented-out board include is corrected. |
| C-10 | **Applied.** D1 and D10 state that Gate 1 cannot begin before the SD Association specifications are received. The fallback, if they are declined, is ADR-0060 S1's. |
| C-11 | **Applied.** D9 names the storage file's static state (`FATFS`, `FIL`, link map, whitelist, directory sector) and how it is rebound on a swap. The "only private storage" sentence is gone. |
| C-12 | **Applied.** The Register gains rows for the constant directory date, CONV-SD2 (unobserved card change), the confinement and `f_*` checks, write-back after t = 60 s, and the serialisation. "Masters live elsewhere" gets a trigger that can fire, and CONV-SD1's cost trigger gets a threshold. The `BPB_HiddSec` row is removed with its subject. The ledger's R0462 wording already reads "depends on … (ADR-0059 D10, proposed)". |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** The quotation now reads *"the last delivered pair when it outruns the producer (ADR-0046 R1, by construction)"*, matching `am_audio_rpi4.c:25-26`. |
| m-2 | **Subject removed** (D1.3 withdrawn). |
| m-3 | **Applied.** The size assertions are cited at `main.c:150-155`. |
| m-4 | **Applied.** The RTC citation is `am_memory.c:134`, with the device-region behaviour at `:113`. |
| m-5 | **Applied.** The duplicated heading in the Release Document is fixed. |
| m-6 | **Subject removed** (no HYP-SD6). |
| m-7 | **Subject removed** (D1.0 withdrawn; ADR-0060 S0 uses "considered"). |
| m-8 | **Applied.** Revision 5 carries no inline revision history; it is owed to `docs/adr_history.md` at Gate 5. |

## Gate 3's model

**Opus**, as attempts 1 to 3 and ADR-0060's verification pass concluded.
