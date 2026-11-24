# R0567: blind Gate 2 Architecture Review, attempt 2 (targeted)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Input:** `r0567-gate0` at `de121534`, diffed against `a411b2c2`. The review was read-only and ran nothing; `check_flip_mbox.sh` was simulated by reading it.
- **Record:** committed by the coordinating session from the reviewer's final message.

## Recommendation: BLOCKED

The block rests on B-3 and B-4. Both were introduced by the rework, and both are text fixes. A narrow delta check on B-3 and B-4 should be enough.

## Attempt-1 findings

| Finding | Status |
|---|---|
| B-1 | Resolved. The values were checked at the pins, listed below. |
| B-2 | Resolved. A simulated run of `check_flip_mbox.sh` confirms it, as described below. |
| C-1 | Resolved, but the new DISABLE introduces B-3. |
| C-2 | Resolved (RC POST, and the 10 µs link watch). |
| C-3 | Resolved in form: no XB read happens before the evidence decision. Its citation is B-4 and its rule has a gap, C-8. |
| C-4 | Resolved, except that T-STRUCT (f) cannot pass (C-7). |
| C-5 | Resolved. |
| C-6 | Partly resolved: the outcome table is incomplete (C-11). |
| N-1 to N-9 | Resolved. N-2's 16-bit mask matches Linux `:347-348`, N-3's `:390` is correct, and N-8 holds (`check_board_hash.sh` :274, :336). |

**B-1, values checked at the pins.**

- Linux `9321280f` at `adc21867`:
  - DT `dma-ranges` 0xC0000000 → `memc_size` 4 GiB (`:895-903`), and `cpu_addr` 0 (`:912-916`).
  - Encoding 32 − 15 = 17 (`:305-317`) → RC_BAR2_LO 0x11.
  - SCB0 17 (`:1106-1110`) → 0x88000000, which with 0x3480 and burst 0 gives MISC_CTRL 0x88003480.
  - The overlap quote at `:933-938` is verbatim.
- U-Boot `:546` and `:653-664`.
- Circle `memorymap64.h:101-103`.
- The values are consistent with the outbound window, and the DMA block lies below 0xC0000000.

**B-2, simulated `check_flip_mbox.sh`.**

- M1 passes with ten API functions.
- M2 passes, with `usbp_prop` as the only new caller.
- M3 passes once `BOOT` includes `usbp_prop`.
- K9d is killed by M9 (b) only.

## New findings

### B-3 (BLOCKING): DISABLE writes where xHCI forbids writes

DISABLE's MMIO half is gated only on "operational base known" (spec :240-243, ADR :401-403). In two cases that is not enough:

- FAIL S8 with CNR stuck writes an operational register while CNR = 1, which xHCI 1.2c p.365 forbids.
- FAIL S10 with HCRST stuck writes while HCRST = 1 (p.360).

This contradicts spec :371. The fake's rules at :730 count both writes as violations, so T-SEQ fails by design. Separately, an all-ones read satisfies "HCH = 1", so LD would read a false PASS (:561).

**Fix:**

- Run the MMIO half only if all of these hold: the link is up, caplen is valid, CNR = 0 was observed, and USBCMD bit 1 reads 0.
- Otherwise print `rs=skipped`.
- Treat 0xFFFFFFFF as unreadable.
- Add `skipped` to LD.

### B-4 (BLOCKING, §6.4): H9's witness does not carry the decision rule's claim

`xhci-pci.c` (blob `0757c969`) gives two facts only:

- 0x50 is read as the firmware version;
- 0x0138C0 is the quirk threshold.

No source says the word changes with the notify. Gate 0 itself recorded "before it, UNKNOWN" (`gate0_research.md:492-493`). D6.2 (:311-312) and spec :335 and :349 carry the same overreach.

**Fix:**

- Split H9 into H9a [HYP], "0x50 is the version word", citing `:257-265`, `:30`, `:471-472` and the rpi-eeprom notes.
- Add H9b [INF/CONV, no source], "it differs before and after the load, or reaches the threshold only once loaded", checked on the board as L8 against L9.
- Reword D6.2 to match.

## CONDITIONS

- **C-7: T-STRUCT (f) cannot pass today.** `am_fb_rpi4.c:102` already has `| 0xC0000000u`, the VC bus alias.
  - **Fix:** scope (f) to the `#ifdef AM_USB_PROBE` block, or drop the literal from that file's list.
- **C-8: a pre-notify word that already meets the threshold authorises the XB read without proving a load.**
  - **Fix:**
    - Record this as consequence (4) of D6.2, and in the sitting plan's accepted cost.
    - Print `pre=1` on L8 and L9.
    - Have the reader flag it.
    - Add a T-SEQ scenario.
    - Soften "non può bloccarsi" (`ratifica.md:39`) and the matching state-file wording (`:73`).
- **C-9: S8 polls `XB+caplen+4` before validating caplen.** All-ones gives 0xFF, an unaligned Device access (DDI 0487 M.d B2.8.2, `releases/R0535_Secondary_Release/docs/sources/ddi0487_md_b2_8_alignment_device.txt:5-11`), so FATAL instead of FAIL.
  - **Fix:** decide that caplen ≥ 0x20, caplen % 4 = 0 and hciver ∉ {0, 0xFFFF} before the CNR poll, and add a T-SEQ case for an all-ones read.
- **C-10: M9 is scoped too widely.** M9 (b) says "anywhere" and (c) says "in the tree", so T-MBOX and T-SEQ would fail it.
  - **Fix:**
    - Scope both to `src/hal/rpi4/*.c`.
    - Close the chain: every `usb_probe.c` function except `usb_probe_run` must be either named nowhere else or `static`.
- **C-11: the outcome table has gaps.**
  - **Fix:** add a row for "RESULT PASS but a reader rule fails" (B1-B4, LD, L16, L18, L20, L21 → VERDICT FAIL), and a row for a malformed capture (exit 2 → INVALID).
- **C-12: the line orders contradict G1.** S7 prints L9b before L9 (:346-350), but G1 (:584) and L10 (:512) say L9 then L9b. S11 prints L17r before L17 (:406-420), but G1 (:586) says the reverse. As written, the boot would be INVALID.
  - **Fix:** use one order everywhere.
- **C-13: the ADR and the spec disagree.**
  - Amends row 1 (:515) must name all three tags: 0x00030058, 0x00010002 and 0x00000001.
  - D8.3 (:396-398) must carry the L0 baseline rule from spec :449-452. The ADR wins under §11.1.
- **C-14: the Release Document's AT-2** (:79-80) lacks the SAME STRUCTURE clause.
  - **Fix:** sync it with the spec.
- **C-15: `ratifica.md` misnumbers the choices.** Lines :7-8 count item 3 (Gate 0's D1) among the new choices, and choice (iv) is missing.
  - **Fix:** add item 11 for (iv) and renumber.

## NOTES

| Note | Point | Detail |
|---|---|---|
| N-1 | K9b and K9e | Their M2 kill depends on placement. Name the call site, or claim only M9 and T-STRUCT (g). |
| N-2 | T-MBOX | Add the (0x00000001, 0, 0) case. |
| N-3 | S7 post-notify reads | Add CFG1 0x04, since D8.4's "cannot master" rests on the S6 value. |
| N-4 | L9 with `link=down` | Define a `none` form for `id`, `w50` and `evidence`. |
| N-5 | D6.5 citation | `reset-raspberrypi.c` lines are :57-58, not :56-57. |
| N-6 | 10.3 | The verify command is at `CMakeLists.txt:5076` after the merge. |
| N-7 | Conventions | L0 is at the start of S0. |
| N-8 | S2 MISC_CTRL | Cite U-Boot's order (`:642-665`) as the variant; Linux writes SCB0 after the windows (`:1105-1116`). |

## §10.5b and AT-2

The SAME STRUCTURE expectation against base `8d83b210` (commit `836a7801`, at `check_cck_structure.sh:88-89`) is correct and testable.

- `--verify` is report-only, so Gate 3 must read the line `check_cck_structure: PASS` itself.
- `--verify` builds its own F configuration, so word 10.5b as "implied by AT-2's construction".

## Not verified

- The board (H1-H17).
- The behaviour of XB reads with the link down or the controller silent.
- A72 unaligned Device accesses (the A72 TRM was not read).
- rpi-6.12.y at `dcc3a57b` (blob only).
- D24.2.117.
- Circle's `xhciconfig.h`.
- The twelfth-layer and CD1 mechanics (judged sound at attempt 1).
