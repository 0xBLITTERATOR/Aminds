# R0463 — Gate 2 attempt 4: disposition of every finding

Attempt 4 (`gate2_review_attempt4.md`, blind, Opus) returned **FAIL** on two
local blockers, and found every attempt-3 blocker repaired. ADR-0059
revision 6 carries the repairs.

**Verified by the session before acceptance:**

- **B-1.** `0046:176-182` keeps 144 µs as the conservative rule, and 577 µs
  as the pending true figure. `0056:436` reads "conservative 144 µs rule",
  and the live register at `:77` agrees.
- **B-2.** In the pinned, patched `ff.c`, `CREATE_LINKMAP`'s outer loop
  `while (cl < fs->n_fatent)` has no iteration bound (`:4592-4604`).
- **The replacement mechanism**, read in the same file:
  - `f_read`'s direct cluster read goes into the caller's buffer
    (`:4049-4053`);
  - read-only `f_lseek` is clipped to the file size (`:4642`) and
    range-checks every link it follows (`:4685-4686`);
  - `FIL.clust` and `FIL.dir_sect` are public fields (`ff.h:223`, `:226`).
- **Newly cited lines:** ADR-0008's Consequences on storage (`0008:73-75`),
  the status ordering (`guest.c:875`, `:906`, `:914`), and the `"\n"`
  precedent (`main.c:1012`).

**Sequencing.** No file of R0463 was edited while attempt 4 ran. Revision 6
is committed before attempt 5.

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired.** D3 bounds N at **144 µs** whenever the polled fallback is live, citing `0046:176-182` and `0056:435-436`, and states 577 µs as R-AD3's pending true figure. It also states (m-4) that on the DMA path N does not bind: the ring drains during a stop and the chain holds per R1. D7.6 checks against 144 µs. |
| **B-2** | **Repaired by removing the unbounded call.** `FF_USE_FASTSEEK` stays 0 and no link map is built (alternative P). **At load**, the file is read one cluster at a time. A cluster or data sector seen twice refuses the load; the check is bounded by the size, because `f_read` stops there. Bad-cluster marks and short chains are refused by `f_read` itself. **At write-back**, guard 1 re-opens the file read-only and compares its cluster sequence, walked with read-only `f_lseek` (clipped at `:4642`, range-checked at `:4685-4686`), with the load-time sequence. Guard 3's old wording, "chain sanity is FatFs's", is gone, and each corrupt chain's refusing layer is stated. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** The data-sector list is filled only by `disk_read` calls whose buffer lies inside the medium's bytes. FAT, FSInfo, boot and directory reads go to FatFs's window and never enter it. The directory sector comes from `fp->dir_sect`. Every sector of a multi-sector call is checked. The order is stated: load, then list, then guards, then write. |
| C-2 | **Subject removed.** No link map (`FF_USE_FASTSEEK` 0). `f_lseek` is used only on a file opened `FA_READ`. |
| C-3 | **Applied.** Guard 1 compares `fp->dir_sect` and the cluster sequence before any write, and the whitelist is complete before `f_write`. |
| C-4 | **Applied.** Guard 5 requires `bw` = 901,120, and `f_sync` and `f_close` to return `FR_OK`, before the completion line. Allocation is refused at the seam, and guard 1 has already proven the chain covers the file. |
| C-5 | **Applied.** Guard 3: write back only on change. The change indicator is added to D10's list from R0462, and R0462's ADR draft (in the session scratchpad, not yet in the repository) carries a `generation` counter; the dependency is decided in R0462's ADR. |
| C-6 | **Subject removed.** `FF_USE_FASTSEEK` stays at upstream's 0, so ADR-0060's evaluated configuration is unchanged. |
| C-7 | **Applied.** The storage file has no MMIO, takes an injected block device, and is compiled hosted unchanged. The host tests run it, not a replica. |
| C-8 | **Applied.** The 118-tag enumeration (Context item 2) and `&sdhost`'s status (alternative C) are marked as corroboration that decides nothing. Alternative (C) stands on the EMMC2 mailbox clock and the board description. |
| C-9 | **Applied, decided here.** The ring is left to the controller's ratified clamped slew (`am_audio_rpi4.c:780`); re-priming is alternative (Q). The two ordering facts are stated: a stop is charged to the next 5 s window (`guest.c:875`, `:914`), and the write-back line starts with `"\n"`, as `ks_on_status` does before the D8 block (`main.c:1012`), so the status line is not split. The audible slew is registered. |
| C-10 | **Applied.** In boot 2 the guest writes the pattern: a file saved from the Shell in Workbench, booted from a working copy, going through R0462's decoder. The image carries no test code. The printed lines are declared, including the SHA-256 of the medium as written and the change counter. A further boot shows the file. The host test's corrupted images are made by raw edit, never through FatFs. |
| C-11 | **Applied.** New Register rows: the cycle refusal, guard 1, the R0462 dependencies, the swap command path, and the Part A2 hand-off. D10 says "to be decided in R0462's ADR". The ratification list now includes CONV-SD1, FAT32-only and DD-only, each with a reason and a cost. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** D5 says the directory sector also holds other entries. |
| m-2 | **Applied.** D9's static state lists the load-time cluster sequence and data-sector list, guard 1's walk buffer, and the change mark. |
| m-3 | **Applied.** D9 names ADR-0060 S3.2's `ffconf.h` check and the vendored file list, which excludes `ffsystem.c`. |
| m-4 | **Applied.** See B-1. |
| m-5 | **Applied.** D9 quotes ADR-0008's Consequences (`0008:73-75`). |
| m-6 | **Applied.** D4 lists the `f_*` calls once. |
| m-7 | **Applied.** The state file row was updated on 2026-09-13 (commit `83009db0`). |

## Gate 3's model

**Opus**, unchanged.
