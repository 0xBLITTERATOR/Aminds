# R0464 — Gate 2 attempt 1 on ADR-0031 Amendment A1: disposition of every finding

**Verdict and response.** Attempt 1 (`gate2_review_attempt1.md`, blind, Opus)
returned **FAIL**. Amendment A1 revision 2 carries the repairs.

**Verified by the session before acceptance:**

- **B-3.** The ratified wrap is in the code (`am_chipset.c:5568-5571`,
  `am_chipset.h:1975-1979`). Both emulators finish LENGTH 0 at once
  (WinUAE `disk.cpp:4730-4733`, `:4735-4737`; vAmiga `DiskControllerRegs.cpp:66-67`).
- **B-4.1.** The vAmiga comment at `DiskController.cpp:463-466` reads as the
  review says.
- **B-4.2.** WinUAE's re-arm-while-active returns at `disk.cpp:4699-4704`
  and `:4742-4745`.
- **B-4.3.** WinUAE's CPU read switch has no `case 0x008`
  (`custom.cpp:14567-14571`).
- **B-1 and B-2.** Reproduced by the session's own exhaustive C sweep. It
  gave the review's 8,439 suspend-overflow count exactly, and showed that a
  serializer started at the first `$0B` still underruns 1,784 times at
  112 CCK.

**How revision 2 was checked.** The **repaired rules were swept before this
attempt**, as the review required
(`docs/analysis/fifo_rule_sweep.c`, `fifo_rule_sweep_result.txt`).

## Blocking

| id | disposition |
|---|---|
| **B-1** | **Repaired.** The serializer starts when the FIFO holds three words or all remaining words. The sweep gives 0 underruns at every arming CCK over a line pair, every word phase, both orders, both parities, 100–120 CCK per word, and lengths 1–3. The rule is graded as this model's convention, justified by the sweep, with WinUAE's `fifo_filled` plus once-per-line requests as its nearest analogue. |
| **B-2** | **Repaired.** The take is gated on `dsk_active`, write direction and DMACON (WinUAE `disk.cpp:3962`). C-F1 and C-F2 are reclassified as disclosures that are reachable **only after a DMACON suspend spanning a slot window** (8,439 of 283,360 suspend cases each; 0 without a suspend). A1.5 asserts > 0 exactly in those windows and 0 elsewhere. |
| **B-3** | **Repaired: the ratified meaning is kept.** `dsk_lencnt` becomes `uint32_t`, latched as 65,536 when LENGTH is 0. Both emulators' immediate finish is recorded as a dissent. The case is in the Register and in A1.8 item 5. |
| **B-4.1** | **Repaired.** The comment is quoted and characterised correctly: vAmiga rejected the *deferred* flush. A1.3 and the Gate 0 record are both corrected. |
| **B-4.2** | **Repaired.** The WinUAE conditionals are quoted in the evidence file (section 5). H-F3 is graded as vAmiga, with a WinUAE dissent on a re-arm while active, and has a Register row and A1.8 item 6. |
| **B-4.3** | **Repaired.** H-F7's alternative is retracted in the Gate 0 record, and the CPU read switch lines are quoted. |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** A1.2 item 6: `am_chipset_disk_output` re-derives IPL as a new caller of ADR-0023 D3's second point, like `disk_input` (`:3181-3190`). The §16.3 mutation is declared, decision 2 is listed as amended, and Gate 3 rewrites the header contract. |
| C-2 | **Applied.** M-11 is recorded as **changed** (A1.2 item 4; A1.4; Register; A1.8 item 4), with the ratified test assertion cited. |
| C-3 | **Applied by keeping the ratified behaviour.** `dsk_dat` is still set at the write fetch (`:5524-5525`), by arrivals and by CPU DSKDAT (`:2058`). The take does not touch it, so CC-27 and M-8 are unchanged in both directions. |
| C-4 | **Applied.** A1.2 item 3 defines arming as the start write, including a re-arm while active: queued words are discarded, the counter is re-latched, and `dsk_synced` is untouched. |
| C-5 | **Applied.** There is one `dma_slot_taken` set site in `dsk_tick`, so check (3) still counts four and ADR-0036 D11.7 is not amended. |
| C-6 | **Applied.** A1.5 dispositions groups 3, 6 and 9 by behaviour (`test_disk_dma.c:820`, `:1070`, `:1274`; `:381-393`; `:1341-1344`), with the period sweep, both orders and both parities. |
| C-7 | **Applied.** A single counter, decremented at the fetch. The DSKBLK instant at the last take is identical. WinUAE's possible over-fetch is invisible because DSKPT is write-only, and the write fetch is capped by the remaining length. |
| C-8 | **Applied.** The counters are `uint16_t`, saturating, reset only at chipset reset, with no padding. The bench posture is stated (A1.2 item 9). |
| C-9 | **Applied.** The Register and A1.8 cover LENGTH 0, the M-11 change, suspend-reachable C-F1/C-F2, take gating, same-CCK ordering, the margin, `dsk_dat` and the hybrid's grade. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** "The surface keeps its content" is removed. The drive's behaviour is ADR-0061's. |
| m-2 | **Applied.** "That Paula drives it is an inference." |
| m-3 | **Applied.** "Applying that to the internal drive is an inference." |
| m-4 | **Applied.** Depth 2 is rejected on margin: at 111 CCK the read peak is 3. |
| m-5 | **Applied.** ≈ 113.5 CCK is stated, and the sweep covers it. |
| m-6 | **Applied.** The load is cited at `:5524-5526`. |

## Gate 3 model

**Opus**, per rule 13.

**Note after Gate 2 attempt 2 (B-1):** this disposition's B-4.2 row accepted
that a WinUAE *write* re-arm while active "returns" at `disk.cpp:4742-4745`.
That was wrong: the line is unreachable on that path, and WinUAE clears on a
write re-arm. Corrected in A1 revision 3.
