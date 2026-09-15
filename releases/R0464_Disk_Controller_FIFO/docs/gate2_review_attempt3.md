> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0031 Amendment A1 revision 3 at `240180fd`. Every finding and citation is kept.

# R0464 Gate 2 Architecture Review, attempt 3 (blind): ADR-0031 Amendment A1, revision 3

- **Reviewed at:** commit `240180fd`, read-only. My scratch files are in `…/scratchpad/g2a3/`.
- **Model and effort:** this review ran on Opus 5, the `gate-architecture-review` subagent's own model. The repository's `.claude/settings.json` sets no model and no effort. `~/.claude/settings.json` sets `"model": "claude-fable-5-1[1m]"` and no `effortLevel`, so effort was not configured and is unknown. The Machine Timing override is closed and does not apply.
- **Sources:** every pinned emulator file was re-hashed and matches its pin:
  - WinUAE `disk.cpp` `9fa67318…`, `custom.cpp` `9385a46b…`;
  - vAmiga `Memory.cpp` `46ca9ca8…`, `DiskControllerRegs.cpp` `e2d869e8…`, `DiskController.cpp` `a7007ec2…`.
- **Rules:** unchanged since revision 2. The diff against `83195ea8` changes one rule sentence: write completion also clears `dsk_synced`, restating ratified `:5598-5600`. That does not touch the counters, word order or DSKBLK, so no full re-sweep was needed.
  - I reused attempt 2's model (`scratchpad/m/`), which matches A1.2 for those three things.
  - I ran one new check where the text claims more than was checked: suspend reachability at 76–99 CCK per word (see C-2 below).

## Verdict: PASS WITH CONDITIONS (a recommendation for Francesco)

- **No blocking finding.** Every new or changed citation carries its claim.
- **B-1 is repaired.** The repository sweep for `4742` finds no stale "write returns" claim left.
- **The rules stand.**
- **Four conditions** below are wording and plan fixes, not rule changes.

## Attempt-2 findings: claimed repair vs actual text

| id | claimed | actual at `240180fd` |
|---|---|---|
| **B-1** | repaired | **Verified.** At `disk.cpp:4700` the early return needs `DSKDMA_READ && !(v & 0x4000)`, so a write re-arm falls through to `:4705-4706` (`DISK_start`, which clears at `:4454-4457`). At `:4742` the state is then READ, so control reaches `:4746-4747`. Corrected in item 3, H-F3, the Register, A1.8 item 6, evidence §5, Gate 0 §2 and H-F3, the release document, and the attempt-1 note. See m-2 for an omitted exit that does not change the conclusion. |
| C-1 | applied | **Verified.** `am_chipset.c:5598-5600` is DSKBLK, `dsk_active = 0` and `dsk_synced = 0`. |
| C-2 | applied | **Verified and extended.** My PAL run at 76, 77, 80, 88, 94 and 99 CCK gave 0 positives with no slot covered and 0 with the suspend begun before arming. That extends attempt 2's 100–120 classification to the stated floor. The oracle itself has a gap (C-2 below). |
| C-3 | applied | **Accurate.** The sweep uses NTSC alternating lines only (`build(0)`), suspends with arming at 0 and phase step 4, lengths 1–3 at 112 CCK only, and length 12. |
| C-4 | applied | **Accurate.** Item 2 is restated, and A1.5 asserts the rule rather than identity. |
| C-5 | applied | **Verified.** (a) `:3164-3166` is `if (accepted) dsk_datpend = 1`, with no arming test. (b) `:3214-3218` has no `dsk_active` test. (c) The discard bounds match attempt 2's data (m-3 is a wording gap). |
| C-6 | applied | **Mostly.** Item 8's "Alternative: none" is not true (C-4 below). |
| C-7 | applied | **Cases added, but running them is not shown feasible** (C-2 below). |
| C-8 | applied | **H-F5, §4, §2, H-F3 and the release document are fixed.** Some stale text remains without supersession notes (m-6). |
| C-9 | applied | **Verified by `offsetof`.** `dsk_datpend` is at 380 and `ser_per` at 382, so one padding byte sits between them. `main.c:150` is the `sizeof` assertion. |
| m-1 | applied | **Verified.** `Memory.cpp:2417-2418` routes the read to `peekDSKDATR()`. `DiskControllerRegs.cpp:20-24` returns 0, and the comment quote is exact. The pin is not recorded in the evidence file (m-1). |
| m-2 | applied | **The claim holds.** The "within 4 CCK" figure is carried by `custom.cpp:73` and `:12540-12542`, not by `:12526-12531` (m-1). |
| m-3 | applied | **Verified.** The `:5506-5513` order is slot test, then the NULL-storage return. |
| m-4 | applied | **Row present.** |
| m-5 | applied | **Verified.** `DiskControllerRegs.cpp:67` tests `& 0x3FFF`. |
| S-1 | registered on R0462 | **Present in the R0462 ledger row,** with owner, trigger and the §28.3 clause. |
| S-2 | applied | **Accurate.** ADR-0023 D6 (`0023:274-292`) routes the RESET instruction through `am_chipset_reset`, whose reset lines clear `dsk_active` (`:716-725`). |

**Other anchors checked, all correct:** `:2015-2016`, `:2038-2046`, `:2058`, `:3147-3152`, `:3181-3190`, `:5524-5526`, `:5568-5571`, `am_chipset.h:1975-1979`, `0036:570-572`, `check_blitter_structure.sh:139-155`, `test_disk_dma.c:381-393`, `:820`, `:1070`, `:1274`, `:1341-1344`, `am_chipset.c:396-406`, `custom.cpp:14567-14571`, `DiskController.cpp:463-466`, Manifest §28.3 (`:2676`).

## BLOCKING

None.

## CONDITIONS (apply before Francesco's ratification; no re-review needed)

**C-1: Make the underrun count explicitly subordinate to the take gate (A1.2 item 6).**
- **The problem:** "If a word is queued…" and "If the FIFO is empty and `dsk_lencnt > 0`… increments `dsk_underruns`" are written as siblings of the gate bullet, not under it.
- **Why it matters:** read literally, every word boundary counts an underrun:
  - between arming and the serializer's start;
  - after a disarm, because `dsk_lencnt` is not cleared at a disarm.
  
  That contradicts C-F2 ("after the start") and A1.5's `dsk_underruns = 0`.
- **ADR-0061 already assumes the gated reading:** `0061:255` says *"before the serializer starts, or C-F2, record nothing"*.
- **Fix:** put both outcomes under the four take conditions.

**C-2: Show that A1.5 can actually be run, and give it a correct oracle.**
- **The size of the matrix as written:**
  - every arming CCK over a line pair (about 454), times every phase (a sum of 2,310 over 100–120 CCK);
  - times 2 orders, 8 lengths, 2 directions and 2 line models;
  - that is about 6.7×10⁷ cases and about 6×10¹⁰ CCK.
- **The cost:** `am_bus_elapse` measured about 36 ns per CCK on this host (idle machine, `build/libaminds_machine.a` from 2026-09-10, order of magnitude only). That is about 35–40 minutes of ticking, before composing a 1.32 MB `am_machine_t` for each case.
- **Fix:**
  - A1.5 states where it runs (inside `verify` or a dedicated target) and its budget, or cuts the matrix. For example: every phase only for lengths 1–3 and 12, with arming phases sampled for 4–7, and machines reused by disarm and re-arm.
  - The oracle must be extended to PAL: `fifo_rule_sweep.c` models NTSC lines only.
  - The oracle moves into the release's `tests/host/`. Its own result file says it is "not a test".

**C-3: Register the two inferences A1.1 now discloses.**
- **The inferences:**
  - no handshake on the internal drive;
  - Paula drives DMAL.
- **Why they matter:** they carry the rejection of pacing the drive and of drive-side flow control (A1.6, A1.8 item 1), yet they have no owner or trigger.
- **Fix:** add a Register row. Owner: Platform Input. Trigger: evidence of an internal-drive handshake, or of DMAL being driven by another chip.

**C-4: A1.8 item 8 needs its real alternatives.**
- **The problem:** "none that keeps flow control" is untrue. Two alternatives keep flow control:
  - (a) set `dsk_dat` at the serializer's take instead of the fetch;
  - (b) mark a disk write slot taken whenever a write is armed with the gate open. This amends ADR-0036 D6.
- **Fix:** give each its reason for rejection and its cost.

## MINOR

- **m-1. Evidence file.**
  - Add vAmiga `Memory.cpp`'s pin hash and the `DiskControllerRegs.cpp:20-24` quote to `fifo_rules_emulators.txt`.
  - Cite `custom.cpp:73` and `:12540-12542` for the 4-CCK span.
- **m-2. Item 3 and evidence §5: the WinUAE trace.**
  - It skips the length-0 and length-1 exits (`:4730-4733`, `:4736-4741`) after the `:4706` clear. The conclusion does not change.
  - vAmiga's zero-length arm returns at `:67` before `clearFifo()`, so "clears at every arm" has that exception.
- **m-3. Discard bound.** The read bound of 3 applies at 100–111 CCK (peak occupancy 3), not only at 100.
- **m-4. A1.5 lengths are inconsistent.**
  - "Lengths 1–7 and 12" conflicts with the write list's "1, 2 and 3, and a full track".
  - LENGTH 0 is listed under read only; state it for both directions.
- **m-5. A1.8 item 3's cost "can lose words, counted" is only partly true.** Arrivals during the suspend are lost uncounted (item 4), and write boundaries during a suspend leave uncounted gaps.
- **m-6. Gate 0 record: stale text without supersession notes.**
  - H-F1: *"idle and suspended overflow impossible by construction"*.
  - H-F7: `dsk_dat` is *"the last word the serializer completed"*, which is wrong for write fetches and CPU writes.
  - §5: re-derivation *"against H-F1 to H-F7"*.
- **m-7. §16.3 disclosure.** A drive call also clears `dsk_synced`. The Gate 3 header-contract rewrite deserves a Register row.
- **m-8. Release document.**
  - "No loss and no stale word" should be scoped to the unsuspended, not re-armed transfer.
  - "At 112 CCK per word" should read 100–120.
- **m-9. Gate 5 reminder.** The attempt bullets and the "(Revision 2 said…)" parenthetical move to `docs/adr_history.md`, per the clean-ADR-text ruling.
- **m-10. The "memoryless" wording is too strong.** The state after a window is 3 for a write, but 0 or 1 for a read, combined with the arrival phase. The real evidence is attempt 2's runs of 13,000 and 65,536 words; say so.

## What is right

- **The rule set.** Lossless and in order, with exactly one DSKBLK. Attempt 2's model showed this, and the counters' reachability statement now also holds down to 76 CCK.
- **The evidence.** Every revision-3 quotation and line reference carries its claim at the pins, and B-1's correction is complete across the repository.
- **The boundaries.**
  - State stays owned by `am_chipset_t` (§15.6).
  - `disk_output` is a new caller of ADR-0023 D3's second derivation point, not a third point.
  - There is one `dma_slot_taken` site, so ADR-0036 D11.7 stands.
  - The behaviour changes are declared under §28.3 with owners.
- **The form.** No new ADR is needed. Amending ratified ADR-0031 D1–D4, D8, CC-26 and M-11 is the right form, as ADR-0036 A1 set the precedent.

## Gate 3 model

**Opus**, per rule 13: new controller state inside a ratified mechanism.
