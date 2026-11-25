# R0568: blind Gate 2 Architecture Review, attempt 1

## Review setup

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5, effort high.
- **Input:** `r0568-gate0` at `bfd2d535`, read-only.
- **Sources the reviewer checked itself:**
  - DDI 0487 p.11284-11286, re-extracted from the PDF (sha256 `80d589a4…`).
  - rpi-6.12.y `xhci-ring.c` and `xhci-pci.c` at `dcc3a57b`. The blob hashes equal the cited ones (`dee30221`, `0757c969`).
  - The package, USB 3.2 zip and USB 3.2 PDF hashes, recomputed.
- **Record:** committed by the coordinating session from the reviewer's final message.

## Recommendation

**BLOCKED**, on B-1 (a)-(d) under §6.4. Each is a text correction with no design change.

**The architecture's shape is sound.** This covers the split, the event stream and its fallback, D1 a extended, the hub order, the TT fields and the rule-L method.

**Path:**
1. Apply B-1 and C-1 to C-15.
2. Run a narrow blind re-review.
3. Send to his ratification.

## What is new, and is an ADR needed?

**What is new:**
- C and an xHCI and hub stack on core 3, the first DMA-mastering secondary.
- Core 3's own CNTKCTL_EL1 event stream, which reverses ADR-0074 D3 step 9 for core 3 in USB images only.
- A two-core split of one PCIe function.
- A new HAL device class.
- Four more multi-line cells under ADR-0075 D5.

**ADRs:**
- A new ADR is needed. ADR-0090 is right.
- ADR-0088 A1 is accurate. The pins are confirmed, and so is §8.9 p.279-280's `(q << 4) | p`.

**Boundaries:** §14.2-§14.4 are OK. §15.6 is OK, except C-6 and C-10. §16.2 is sound in intent, with C-7, C-8 and C-9 to fix. §16.3 does not address shared L2, DRAM or maintenance (N-4).

## BLOCKING

### B-1: four citations that do not carry their claims (§6.4)

**(a) EVNTIS** (`adr_0090_draft.md:279-280`).
- **Problem:** the draft's own extract says that with FEAT_ECV and EVNTIS = 1 the field selects bits 8-23. EVNTI 11 would then mean bit 19, about 19 ms.
- **Fix:** clear bit 17 as well, or cite the A72 TRM (S1, admitted in ADR-0075) for ECV = 0.

**(b) The 50 ms hub-request timeout** (`:589-592`, spec `:388`).
- **Problem:** p.447 allows 50 ms per stage, which can add up to 150 ms.
- **Fix:** use 50 ms per stage, or 150 ms overall.

**(c) Footnote 106 cited for "ports above 15 not enumerated"** (`:441-443`, spec `:435`).
- **Problem:** the footnote gives a routing rule, not a prohibition.
- **Fix:** mark the choice [CONV], citing the 4-bit field (USB3 §8.9.2), and quote the footnote for what it actually says.

**(d) Amends row 11** (`:781`, D6.4 `:338-341`).
- **Problem:** ADR-0084 3a amended ADR-0075 D5 "for one cell" (ADR-0075:110). Extending it to ctl, stat (384 B) and logw (8,320 B) is an amendment, not an annotation.
- **Fix:** reclassify the row as an amendment and name the four cells. Name it in ratifica line 13 too.

## CONDITIONS

**C-1: pipe reset** (`:579-581`, `:587-588`; spec 6.11 `:482-486`).
- **Problem:** xHCI p.116 says that for a non-control endpoint the sequence is Reset Endpoint (TSP 0), then ClearFeature(ENDPOINT_HALT) to the device, then Set TR Dequeue. The draft sends ClearFeature only after a STALL. Soft Retry is barred behind a TT (p.118).
- **Fix:** send ClearFeature after every TSP-0 reset of a non-control endpoint. Make the fake model the device's toggle, and add a mutant.

**C-2: default-address window** (spec E3 `:401`, `:397`, `:725`, K10 `:806`).
- **Problem:** the device answers address 0 from the end of its port reset, but the token is taken after the reset. With BSR 0 the fake's "two slots in Default" can never fire, so K10 survives.
- **Fix:** take the token before E2/H8 and release it at E8. The fake flags two devices in USB Default behind one hub or root port.

**C-3: failed Configure Endpoint on a hub** (D9.3 (4) `:463-464`; H3 `:439`; fake `:726`; K18 `:818`).
- **Problem:** the draft sends SET_CONFIGURATION(0), but X7 calls that undefined and the fake flags it.
- **Fix:** send no request (Disable Slot and abandon), or argue the exemption in both the ADR and the fake.

**C-4: ClearTTBuffer is unproven on the host.**
- **Problem:** no scenario exercises it, no TT busy buffer is modelled, and no mutant removes it. USB 2.0 §11.17.5 p.400 makes it mandatory.
- **Fix:** add a scenario and a busy TT model (wValue per Table 11-18, wIndex 1) and a mutant, and state the Direction bit for EP0.

**C-5: the event double-read is vacuous** (spec 6.3 `:362-366`, ADR D6.2 `:324-325`).
- **Problem:** both reads hit the same cached copy, because no clean-invalidate separates them.
- **Fix:** do a civac and a dsb before each of the two reads, for every TRB.

**C-6: `usbh_state` may share lines with core-0 data** (spec 4.2 `:188`).
- **Fix:** `_Alignas(128)` with padding to a multiple of 128, a `_Static_assert`, and an nm row in T-ID2.

**C-7: U6 and U10 cannot be met at -O2.**
- **Problem:** GCC compiles switch statements to jump tables in `.rodata` (adrp plus br), and const tables live there too.
- **Fix:** use `-fno-jump-tables` and forbid const tables, or allow-list the units' own `.rodata` by a rule.

**C-8: U2's `ldar w0, [x19, #CTL_START]` is not encodable.** LDAR takes `[Xn]` only.
- **Fix:** `add x1, x19, #USB_CTL_START; ldar w0, [x1]`, or put `start` at offset 0. Update U1, U2 and MU2 to match.

**C-9: self-test mutants that fail more than their own rule.**
- **Problem:** MU11 (`bl uart0_putc`) also fails U3. MU9 fails U10 unless the peripheral window is exempt. U11's ELF clause is subsumed by U3, U5 and U10.
- **Fix:** exempt the window in U10. Either make U11 a summary rule, with the mutant expected to fail {U3, U11}, or give U11 a mutant that only it catches.

**C-10: a core-3 fault or hang leaves the VL805 bus-master enabled** (`:594-601`, spec 6.12 `:492-498`).
- **Problem:** core 0 disables only on DEAD or start = 2. A fault halts core 3 before it can publish DEAD. ADR-0089 D8.4 disables "ALWAYS once S8 has written it".
- **Fix:** core 0, at its status line, also disables on core 3's latched smp fault, and when `polls` is unchanged over two windows and the state is not DEAD. Disclose link loss on core 3 as covered by core 0.
- **Already correct:** the DEAD handover order (R/S = 0 and the HCH poll come before the stat stores; core 0 acts after the seqlock acquire).

**C-11: his D2 (a) cannot execute as written** (`:635-644`, spec 14.0 `:866-869`, AT-12 `:860`).
- **Problem:** in the stacked case S1 failed, so the [P2:Hn] rows past its failure point are NOT-REACHED, and D15.4 forbids building on them.
- **Fix:** give the stacked case its own build-time tolerance rule. Make `read_s2.py --s1` classify boot-2 failures caused by a [P2:Hn] refuted at boot 1 as VOID.

**C-12: reader rules rest on unconfirmed facts** (T2 `:563-565`, T5 `:569-570`, K32).
- **Problem:** T5 requires a different hub port, which is H22 itself. T2 needs a boot-protocol mouse.
- **Fix:** move the port difference to H22's row. T5 passes on re-enumeration with reports > 0. T2 accepts three distinct HID devices, with class names as INFO.

**C-13: stale-prone rule-L pins** (`:654-663`, spec 10.8 `:668-679`).
- **Fix:** (a) uses the script's pinned base at Gate 3's base commit. (b) compares U's ELF against B's own F ELF. A missing function counts as DIFFERS.

**C-14: a P4 item brought forward** (D11.2 `:531-535`; T3, T5).
- **Problem:** "interrupt IN" is in Roadmap §9B's P4 row.
- **Fix:** disclose the scope move in ADR-0090 and in ratifica item 9, or demote T3 to INFO.

**C-15: ratifica overstates core 0's isolation** (`ratifica.md:21`).
- **Fix:** "non tocca mai i registri del controller; solo la configurazione PCIe, per spegnerlo".

## NOTES

| Note | Point | What to do |
|---|---|---|
| N-1 | D9.6 | Cite USB 2.0 §11.23.1 p.435 for the single TT. |
| N-2 | Spec 10.4 | The variants are at `check_smp_release.sh:322`. |
| N-3 | R0567's K9c anchor | It breaks (`check_flip_mbox.sh:387` on `r0567-gate0`). Re-cut it. |
| N-4 | D16.3 | Disclose that shared L2, DRAM and broadcast maintenance are not covered. |
| N-5 | Status-line drain | Bound it in D14.3. |
| N-6 | Command timeout | Consider 1 s or S1's latencies, and say how the ring continues after an abort. |
| N-7 | W12 | Clear CSC on the initial scan, and never enumerate a device twice. |
| N-8 | Labels | Mark `usbh_hw_pa` [P2:H13/H17], and W3's HCRST after notify as S1 S10. |
| N-9 | T3 | Say how counts behave under slot reuse. |
| N-10 | State file | Line 74 still says Gate 0. |
| N-11 | SError on core 3 | It is invisible. Disclose it (R-SMP-ASYNC unchanged). |
| N-12 | B7 → B8 order | Rest it on the Command readback. |
| N-13 | AT-11 | Accepted: the four hashes are equal and the quoted lines are present. |

## Verified sound

- **Slot Context and TRB fields:** the Slot Context fields (p.408-410), footnote 108, the Route String (§8.9), and the hub order (p.85, p.77-78, USB 2.0 p.452).
- **Commands and events:** Evaluate Context (p.412), Table 4-7 and the TRB bits, the interval formula (footnote 113), the completion codes, the ERDP (p.166), PORTSC types (p.371), Disable Slot (p.97), and the late-event note (p.293).
- **Timing and quirks:** TATTDB, TRSTRCY and the 2 ms recovery; ClearTTBuffer's wValue and wIndex; VLI_HUB_TT_QUIRK at its pin; EVNTI, EVNTDIR, EVNTEN and the 75.85 µs period.
- **Handover and layout:** the handover acquire and release, the event-stream scope, the frozen-view layer order, the 181-page arithmetic, and "core 0 never touches xHCI MMIO".

## Not verified

- On silicon: H18-H29, link-loss behaviour, and the A72's FEAT_ECV.
- R0567's merged texts.
- xHCI p.96, p.367-369, p.181-183 and p.348-356, which Gate 3 defers.
- R0535's EVNTEN extract.
- No build, test or verify was run.
