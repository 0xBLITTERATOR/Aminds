# R0568: blind Gate 2 review of ADR-0090 Amendment A1 (draft 1) and spec revision 5 (delta), attempt 1

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); user-level effortLevel "high".
- **Input:** `r0568-gate0` at `b451879d`, from a `git archive` into `/home/francesco/aminds-build/r0568-a1-review1/tree/`.
- **What was read:** ADR-0088 in full; ADR-0089 A1.11; the drafts; the impact record and the answers; the X-3 investigation; the anchored lines of ADR-0090 and of spec revision 4; R0567's `fake_xhc.c`, `usb_probe.c`, `s1b_reader_output.txt`, `gate3_a1_record.txt` and `gate5_freeze.md`; the S1b capture prefix (sha256 `8f1f3473…` matches); the xHCI 1.2c text layer at the cited pages; USB 2.0 Table 11-21; and the lineage at its cited lines.
- **What was not done:** nothing was written and nothing was built. The reviewer made two read-only actions: `git hash-object` on two held rpi files, and a pdfminer read of p.597.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: BLOCKED.** There are two blocking items, both textual or source-ruling; the architecture is sound. This is a recommendation for Francesco's approval, not a gate pass.

**Boundaries and form.** Layer, HAL and No Leakage hold: core 0 keeps PCIe and configuration space, core 3 keeps the xHCI, and no per-line work is added. An amendment of ADR-0090 is the right form, after the precedent of ADR-0089 A1. Fixing B-2 may need an ADR-0088 addendum.

## BLOCKING

**B-1. X-3's answer is not on disk where it is cited (§6.4).**
- **Where it is cited:**
  - `adr_0090_a1_draft.txt:14-22`;
  - `usb_host_rev5_delta.txt:13-14`;
  - `R0568_USB_Enumeration.md:6-9`;
  - the state file's P3 row.

  All of them cite `risposte_a1_impact.md`, which says "Not yet put to him" (`:31`).
- **Fix:** record the question, the options and his answer verbatim.
- *(Done by the coordinating session at `1e110ee9`: the omission was the session's own.)*

**B-2. The lineage is cited outside the subjects ADR-0088 admits.**
- **The rule:** ADR-0088 S2 (`docs/adr/0088-native-usb-input-sources.md:59`) admits Linux, rpi, U-Boot and Circle for three subjects only:
  - the PCIe root complex;
  - tag `0x00030058`;
  - the VL805's quirks.

  The generic xHCI programming model is excluded (it is S1's); anything else "needs asking" (`:67`, `:104`).
- **The breach:** the FS 1 / LS 2 convention "rests on the lineage alone" (`adr_0090_a1_draft.txt:90-99`, `:165-172`). That lineage is generic Slot Context code, not a VL805 quirk.
- **Also affected:**
  - H30's Circle-comment witness (`:207`) is borderline;
  - "Not amended: ADR-0088 … no new source admitted" (`:327`) is false.
- **Precedent:** ADR-0090 needed his ADR-0088 Addendum A1 for USB 3.2 §8.9.
- **Fix:** put it to him neutrally:
  - **(a)** an ADR-0088 addendum adding one S2 subject: the Slot Context Speed a driver writes for an LS/FS device behind a HS hub. Hypothesis grade, at the existing pins.
  - **(b)** re-ground the [CONV] without the lineage, inside admitted S1. The basis would be xHCI 1.2c Appendix I.4.8 (p.597), which carries the pre-1.2 text "Speed = '1' or '2'", together with Table 7-13's values. That the text existed is PRIMARY; that the xHCI 1.0 the VL805 reports carried it is INF. Under (b), the lineage sentence is removed from his sheet (`ratifica_a1.txt:136-137`) and from the sitting plan (`sitting_plan_a1.txt:59`).

## CONDITIONS

- **C-1. H31's refutation cannot be told apart from three other causes.**
  - **Why:**
    - H20's S2 check is the same observation (`adr_0090_draft.md:913`).
    - All three S2 devices are LS/FS, and SET_ADDRESS crosses the TT (H23); the Parent Hub Slot ID, Parent Port Number and MTT fail the same way.
    - Neither cc 17 nor cc 4 separates the causes. A1.6 itself says H31 "Rests on H18, H20" (`:222`).
  - **Fix:**
    - The reader prints "H20/H31 NOT SEPARABLE" on the signature, after the precedent of R0567's "H8/H9b NOT SEPARABLE".
    - Reword `sitting_plan_a1.txt:66-70` and `:85-88`, `ratifica_a1.txt:137-138` and A23.
    - Adjust R-USB-LSFS-SPEED's trigger.
    - Optionally offer him a separator (for example a BSR = 1 retry at E6), neutrally; whether it separates the causes is unproven.
- **C-2. H31 CONFIRMED is keyed on the dev record, logged at E16, not E7** (`:215-216`; A23).
  - **Why:** the Competition Pro's expected `rd=dropped` attempt (H24/U7, T-ENUM N2) produces a reset record with no dev record, so a fully successful sitting would read "mixed".
  - **Fix:**
    - Key on "no err step=E6/E7 act=abandon attributed to that reset".
    - Add a T-READ2 case on N2's transcript that expects CONFIRMED.
- **C-3. The sheet's PASS definition contradicts the amendment.**
  - **Why:** `sitting_plan_a1.txt:78` includes "e in piu' H30 e H31 confermate", but A1.5 says "No PASS rule changes" (`:201`). H30 can be REFUTED while C1 passes, and H31 can read "mixed" beside a PASS.
  - **Fix:** state H30/H31 as expectations, not conditions.
- **C-4. A PSIV collision with the convention is not guarded** (A1.3.3, `:152-158`).
  - **Why:** an HS PSIV, or any PSI's PSIV, equal to 1 or 2 makes the convention ambiguous, and p.481 makes the controller's IDs binding.
  - **Fix:**
    - Add DEAD "psic" when any PSI defines PSIV 1 or 2, as an extension of (A1-iv) put to him.
    - Add an N33 case and a mutant.
- **C-5. F-1's reading is extended to the flip scan beyond his answer.**
  - **Why:** his question named `check_den_worker.sh` only. A1.4 (`:186-187`), A26 and A32 reword AT-4 for both scans, yet at R0567 the flip scan passed outright (`gate3_a1_record.txt:228`).
  - **Fix:** keep the flip scan's ratified "passes", or list the extension as (A1-viii).
- **C-6. (A1-i)'s stated reason is untested.**
  - **Why:** the reason is "a refused or failed transport also leads to the disable" (`:113-114`). But the fake's `usbp_prop` always succeeds, and only form A can be unrecognised (`fake_xhc.c:606-631`).
  - **Fix:**
    - A T-BOOT scenario where both forms are unrecognised, expecting FAIL "no firmware evidence", then "> D disable" with why=start2.
    - The mutant "flag set only on a recognised reply".
    - The "not a mutant" note (`delta:300-301`) is correct, but only for the unconditional variant.
- **C-7. The bar0 line's grammar on B7 FAILs is not defined.**
  - **Why:** A16 (`delta:126-127`) says cmd0 is not printed when B7 FAILs before it. But "bar size" and "bar type" now come after the pre-sizing write.
  - **Fix:**
    - Say what is printed, and fix G1 and T-BOOT's expected lines.
    - Reword A1.1 (`:119-120`) and A6 to "before B7's memory-and-bus-master write".

## NOTES

- **N-1.** Figure 7-1 (p.480) places the first PSI at "13-10H" [PRIMARY], and its last row matches p.481. Cite it in Context 4 (`:84-86`). The witness-dword design is right.
- **N-2.** PSIE as a base-10 exponent times 3 is in Table 7-10 itself (p.482), so the grade is [PRIMARY], not INF (`:72`).
- **N-3.** "rpi-6.12.y dcc3a57b" (`:93`) is unverified. Cite by blob, as `adr_0090_draft.md:473` does: `xhci-pci.c` is `0757c969` and `xhci-mem.c` is `3613d9b6`.
- **N-4.** "A HS device behind a hub takes the HS PSIV" (`:172`) is the same unspecified case. Mark it [CONV]; S2 does not exercise it.
- **N-5.** "No handler touched the device before the notify" should be [OBS] for this board, from the pre-notify Command 0x00100000 at S1 and S1b, not INF (`:117-118`).
- **N-6.** Spec 8's V table still lists "H12.PSIC=0" under C1 (`usb_host.md:700`). It is unused in the unstacked case; annotate it.
- **N-7.** With Next = 0, "inside the extent" is undefined for the witness (delta A7). State that no witness is read.
- **N-8.** The fake's "read past the capability" violation (delta B1) cannot be decided by address: with Next 8, the next capability's dwords are read legitimately. Word it by order, or drop it. K63 is still killed by N33 (e).
- **N-9.** If the PSI sits at 14h, the controller is DEAD before Run and S2 reads nothing of P3, although the witness dword would carry the HS PSIV. A tolerant variant could be offered to him neutrally, given his rule on minimising board runs.
- **N-10.** "la revisione 1.2 ha tolto proprio quei valori" (`ratifica_a1.txt:136`) is [INF]: the strikethrough is read from the PDF's geometry. Carry the grade into the sheet.
- **N-11.** His sheet omits the register changes and the AT-4 rewording.
- **N-12.** A9 is redundant: E2 is already inside "any E1a-E8 failure" (`usb_host.md:502-503`).

## Checks that passed

- **Citations:**
  - every xHCI quote at its page: p.481 twice, the p.482-483 note, fn 120, Table 7-13, p.408, p.376, p.411, p.84-85, p.184, p.305 and p.597;
  - USB 2.0 Table 11-21, bits 9 and 10;
  - every lineage line range;
  - Circle's macros sit outside every RASPPI branch.
- **The PSI offset:** d3 is read at off+12 (`usb_probe.c:1171`) and reads 0 on the board, so 0Ch is excluded.
- **S1b's values:** L14, L15, L22 and CMD0 are as stated, and the decodes are correct.
- **The convention:** FS 1 / LS 2 is graded [CONV], with the silence stated in words.
- **His answers and the session's choices:**
  - X-1 and X-2 carry 89A1.11 (a.1) and (a.2) faithfully.
  - Each of (A1-i) to (A1-vii) is marked, with what changes if he refuses it.
  - All class (i) items are mechanical.
- **Host design:**
  - the record packing fits;
  - the rate loop fits in 64 bits;
  - the fake has the 0x146 model, the BAR-sizing violation, SW_INIT_1 = 3 and the end check (`fake_xhc.c:494`, `:625`, `:641`);
  - K55, K56, K66 and K67 are killed as claimed, and K57-K62, K64 and K65 plausibly;
  - the T-BOOT end-check restriction is needed and correct.
- **Sitting sheet and records:**
  - one boot, with the sockets as H22 gives them;
  - the Pico untouched;
  - the rollback is `kernel8-r0569-shipped`;
  - F-1's anchors are right.

## Not verified

- X-3's answer as given; now recorded, see B-1.
- S1's C2 L8 and L9 values.
- p.597 on a rendered page.
- Whether the held rpi `xhci-mem.c` is at `dcc3a57b`.
- Linux `probe.c:188-194`.
- Any code: none exists yet.
- Anything on the board.
