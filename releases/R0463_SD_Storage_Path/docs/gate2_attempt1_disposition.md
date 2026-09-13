# R0463 — Gate 2 attempt 1: disposition of every finding

Attempt 1 (`gate2_review_attempt1.md`, blind, Opus) returned **FAIL**.
This file maps each finding to what was done. Revision 3 of ADR-0059 and
the corrected Gate 0 record (`research_gate0.md`, "Attempt-1
corrections") carry the repairs.

**A sequencing defect, disclosed first.** The session edited ADR-0059
(revision 1 → 2) while attempt 1 was reading it. Findings C-15 and C-15b
address revision 1's D5 and were overtaken by that edit; everything else
is independent of it. Attempt 2 is launched only after revision 3 is
committed, and nothing is edited while it runs.

**Before accepting, the session re-verified the two most decisive
findings itself:** the §1.2.3 extract contains no `0x7e` (B-1), and
`0x00030046 GET_THROTTLED` is absent from the committed mailbox document
while `src/hal/rpi4/am_fb_rpi4.c:778` sends it (B-2). Both confirmed.

## Blocking

| id | finding | disposition |
|---|---|---|
| B-1 | 0x7e→0xfe misattributed to §1.2.3; the §1.2.4 sentence carries "if Low Peripheral mode is enabled" | **Repaired.** D2 cites §1.2.4 with the condition, shows the condition holds (validated observation: every shipped driver at `0xFE000000`; vendor doc: high mode only "if a suitable DTB is loaded", none loaded), and adds the MMU note. Record annotated in place. |
| B-2 | "complete tag list" disproved by the repository's own code | **Repaired.** Claim withdrawn in place. A second enumeration consulted (vendor kernel, 118 property tags, contains `GET_THROTTLED`), no storage tag. Alternative (B) re-grounded on §6.4 (a service described in no evaluable source cannot be relied on), not on completeness. |
| B-3 | datasheet sweep missed `SD_CARD_*`, `SD0_*`, `SD1_*` | **Repaired.** `sources/bcm2711_sd_alias_resweep.txt`: every occurrence, every family dispositioned; board description shows card power on the GPIO expander and no card-detect, so `SD_CARD_PWR0`/`WRPROT` are not used. |
| B-4 | vendor device-tree class self-admitted under a ruling that does not cover it | **Repaired.** D1.4 puts the class to Francesco with its own reliability evaluation and terms. |
| B-5 | the firmware's boot-time `ramfsfile` load never examined | **Examined and rejected on the record** (`sources/rpi_config_txt_boot_loading.txt`): the documentation describes loading only, no write-back, and a `config.txt`-fixed file cannot be swapped; rejected on Francesco's persistence requirement. Alternative (B′). |

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** §4.3.1's two adverse sentences quoted in Context; HYP-SD1 and HYP-SD2 named and gated; revision 2's "everything else is ordinary release engineering" removed. |
| C-2 | **Applied.** The FAT document named exactly (title, version, date, publisher, sha256); it does not cover the MBR, so D1.5 offers (i) admit the UEFI legacy-MBR section or (ii) hypothesis confirmed by observation. The UEFI page returned HTTP 403 and was not circumvented. The Microsoft agreement, and the session's download of it, disclosed in D1.3. |
| C-3 | **Applied.** "Simplified" = abridged; the release returns if a needed section is absent (D1.1, D1.2). |
| C-4 | **Applied.** The "SD Card" power device is not shown to govern EMMC2's card; the board supplies are on the expander with boot-on regulators; D2 does not switch power and reads the device state back only as a diagnostic (D7.2). |
| C-5 | **Applied.** D9: a board-agnostic HAL storage declaration under `src/hal/`, a Pi 4 and a host implementation; put to Francesco under §6.3. |
| C-6 | **Applied.** D2: the mailbox buffer stays owned by `am_fb_rpi4.c`; storage queries are exported from it; `main.c:570-578`'s no-overlap rule applies. |
| C-7 | **Applied.** D3: the load precedes device initialisation (`main.c:1721`); during stop points the drain hook runs at a Gate-1 bound. |
| C-8 | **Applied.** D3: every card access after the load happens at a stop point; the governor is re-primed on resume; C-SW1 registered as a Platform Input convention. |
| C-9 | **Applied.** D4: FAT32 only, others refused with a message; register row. |
| C-10 | **Applied.** D3: one static 901,120-byte `.bss` buffer, DD only; D2: PIO, no DMA, so no cache coherence; `_stack_top` bound checked against `check_rpi4_boot_image.sh:98-99`. |
| C-11 | **Applied.** D8 boot 1 prints the controller as found and the mailbox read-backs before touching anything; the image-name rule is cited. |
| C-12 | **Applied.** GIC SPI 126 = INTID 158 = 96 + VC IRQ 62, the sources agree; the driver polls. |
| C-13 | **Applied.** D6 gives `/aminds/disks/` a trigger; the write path's owner is R0463. |
| C-14 | **Closed** by the Platform Input milestone (Roadmap v1.5, opened 2026-09-13), which owns R0463. |
| C-15 | **Superseded** by revision 2: ADR-0055 is no longer amended, and the register no longer carries a trigger that would amend it. |
| C-15b | **Superseded** by revision 2, which adopted the RAM-overlay answer the reviewer named — with persistence added by Francesco. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** §1.5 no longer used as the fidelity anchor. |
| m-2 | **Applied.** D1's authority cited to §4.3.1 itself and §6.3 for the HAL boundary; the ratification question rests on the Preface's final authority. |
| m-3 | **Applied.** "Two artifacts", annotated in place. |
| m-4 | **Applied.** 164 pages, text-layer survey, in the resweep file header. |
| m-5 | **Applied.** The vendor driver's bcm2711 quirks and access constraints dispositioned; they refine HYP-SD1. |
| m-6 | **Applied.** 4,241,926 written / 4,241,892 read back. |
| m-7 | **Applied.** One table row. |
| m-8 | **Applied.** EMMC count 3, annotated in place. |
| m-9 | **Applied.** D2: `dsb sy` bracketing per §1.3, as the existing drivers do. |
| m-10 | **Applied.** The word-bounded qualifier restored in the resweep evidence. |

## Gate 3's model

Provisionally **Opus under ordinary escalation**, as attempt 1
recommended, to be confirmed by attempt 2; `gate-deep-investigation`
reserved for D7.1 if the first boot does not answer it.
