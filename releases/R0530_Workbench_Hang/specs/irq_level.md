# R0530 — Specification: PORTS and EXTER follow the level of the CIA /IRQ lines (ADR-0023 Amendment A1)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). Gate 1, 2026-10-05. Specifies what Gate 3 implements and Gate 4 proves; it is subordinate to `docs/adr_0023_a1.md` (Proposed; ratification Francesco's) and changes with it. Tree: HEAD `f9d3472a`.

**Authority.** Manifest v2.1 → the Release Document → the ratified A1 → this specification → the tests. Nothing here is implemented, and no file outside `releases/R0530_Workbench_Hang/` was edited at Gate 1. The Gate 1 scratch work (`docs/gate1_scratch/`) used copies in the session scratch area only.

## 1. What changes — the rule, both trees

Two conditions, one per CIA, in each tree's `am_chipset_tick` PORTS/EXTER block (A1.D3):

| tree | file | lines now | lines |
|---|---|---|---|
| new machine | `src/machine/am_chipset.c` | `:7954`, `:7960` | the PORTS and EXTER conditions |
| Frozen Reference | `reference/src/machine/am_chipset.c` | `:10444`, `:10450` | the same two |

```
before:  if (chipset->cia_a.irq_line != 0u && chipset->irq_prev_a == 0u) { … PORTS … changed = 1; }
after:   if (chipset->cia_a.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u) { … PORTS … changed = 1; }
before:  if (chipset->cia_b.irq_line != 0u && chipset->irq_prev_b == 0u) { … EXTER … changed = 1; }
after:   if (chipset->cia_b.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u) { … EXTER … changed = 1; }
```

Unchanged in the block: the bodies, `changed = 1`, the two `irq_prev_*` assignments (`:7958`, `:7964`; `:10448`, `:10454`) and the block's position (after the CIA streams, before the fetch engine). `am_machine.c:1186` (`LH(cs->irq_prev_a); LH(cs->irq_prev_b)`), the reset (`am_chipset.c:409-410`; reference `:384-385`) and `include/aminds/am_chipset.h`'s field declarations are **not** edited (A1.D4): the layout, the hash's field list and `sizeof(am_machine_t)` do not move — `test_disk_drive.c`'s size assertions are a standing proof.

**Comments rewritten to state I-5** (text identical in the two trees; A1.D3): the block comment (`src/…/am_chipset.c:7924-7952`, reference `:10414-10442`) — it must say that the bit follows the line's level, that a clear while the line is low is undone at the next colour clock's block, that a releasing line clears nothing, and cite A1 and R-0023-I5 as the interpretation's discharge; the field comment (`include/aminds/am_chipset.h:2344-2368`, reference `:2350-2374`) — `irq_prev_*` are now "the previously observed level, kept for the determinism memcmp and the barrier hash, read by no decision" (R-0023-PREV); the reset comment (`am_chipset.c:397-399`, reference `:372-374`); the disk-index comment (`am_chipset.c:3450`, reference `:3530`); the two "/IRQ edge block" sentences (`am_drive.c:586`, `am_chipset.h:3668`, reference `am_drive.c:560`, `am_chipset.h:3719`). **A comment-only edit is still an edit**: for the Reference it is part of the patch of §3.

**The sweep** (completeness of the list, per the blast-radius discipline). Command, run at Gate 1 on HEAD and to be re-run at Gate 3:
`for d in src include tools tests reference; do grep -rnE "I-4\b|falling edge|falling-edge|edge detection|edge sampl|irq_prev|edge-trigger|edge rule|/IRQ edge|EDGE detection" $d; done`.
Dispositions of every hit class:

| hits | disposition |
|---|---|
| `am_chipset.c` block (`:7925-7952`, `:7954-7964`), header `:2344-2370`, reset `:399`, `:3450`; same in `reference/` | **edited** (above) |
| `am_chipset.c:7093`, `:274`; `reference/…:7191`, `:10650`, `:246`; `am_chipset.h:750` (both trees) | name ADR-0023 D3's "edge sampling" or list the fields: **left**, drift disclosed |
| `am_drive.c:586`, `am_chipset.h:3668` and the reference's two | **edited** (word "edge block" → "PORTS/EXTER block"), meaning kept |
| `am_machine.c:1186` | **unchanged** — the hash |
| `am_machine.c:221`, `am_bus.c:152`, `reference/…am_machine.c:188`, `reference/…am_bus.c:128` | a different "I-4" (the drive's, the equality compare): **unrelated** |
| `am_kbd_model.c:183`, `:613`, `am_cia.c:735`, `am_drive.c:813`, `am_drive.h:166` (+ reference twins), `am_bus.h:464`, `:505` | other edges (keyboard clock, handshake, `SEL0*`, level 7): **unrelated** |
| `test_machine_interrupts.c:20`, `:684-686`, `:726`, `:729`, `:752`, `:787`, order A (`:733-757`) | **amended where they live** (§4.1) |
| `test_machine_interrupts.c:193`, `:690`, `:719`, `:754`, `:776`, `:819`, `:838`, `:1093`; `test_machine_boundary_poll.c:1211`; `test_disk_dma.c:417`; level-7 and `SEL0*` mentions in `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_disk_drive.c:254`, `:279`, `:656` | read `irq_prev_*` (still true) or are other edges: **unchanged** |
| `test_disk_drive.c:866-875` | comment reworded (§4.1); the assertion stands |
| `docs/adr/0031-disk-dma.md:308` ("the PORTS/EXTER edge block below") | names the block's position, which does not move: **left** |
| frozen release documents and R0407's record | history: **not edited** |

## 2. The Reference

**Procedure (A1.D5), all under Francesco's decision 2 and his ratification of A1:**

1. Author **`reference/corrections/R0530_level_latch.patch`**: a unified diff against the named commit `8aa205e5`, with `a/src/machine/…` and `a/include/aminds/…` paths, covering `src/machine/am_chipset.c`, `src/machine/am_drive.c` and `include/aminds/am_chipset.h` (the three Reference files edited). Generated by `git diff` between `8aa205e5`'s files and the edited ones; checked by applying it to a clean extract.
2. Edit the three files under `reference/` to the result of that application (so `reference/` equals `8aa205e5` + patch).
3. Regenerate **`reference/MANIFEST.sha256`**: every existing line recomputed (three change), plus `corrections/R0530_level_latch.patch`. The listing's paths stay relative to `reference/`.
4. `reference/README.md`: the first `**Named commit: …**` line **stays** (`8aa205e5`, the base the script parses); a second paragraph states the correction, the patch, the tag and A1; the README's rule paragraph is kept.
5. **Retarget `tests/check_reference_frozen.sh`**: (a) the manifest check as now (it now covers the patch); (b) extract `$NAMED:src/machine` and `$NAMED:include/aminds` with `git archive` into a temporary directory, apply every `reference/corrections/*.patch` in file-name order with `patch -p1`, and require `diff -r` against `reference/src/machine` and `reference/include/aminds` to be empty and the file counts equal; (c) fail if a patch touches a path outside those two trees; (d) keep the existing fallback for a clone without `$NAMED` (manifest only); (e) the final line names the base **and** the patches. A later Reference correction adds a second patch; the loop covers it (R-0023-REFID).
6. **The tag** `frozen-reference-r0530` (annotated) is created at Gate 5 on the freeze commit, **with Francesco's authorisation**; `frozen-reference` is left alone at `8aa205e5`.
7. **`golden/` is not edited** (A1.D5, put to Francesco). Gate 4's check: regenerate the three titles' manifests with the corrected Reference into a scratch directory and require `cmp` of the `F` lines against `golden/<title>/manifest.txt`'s, and `git diff --exit-code -- golden/` clean. The `machine <hash>` header line and `profile_host.txt` are not compared (header identity; host times).

## 3. Tests — new ones live in `releases/R0530_Workbench_Hang/tests/host/`

Per Francesco's standing instruction (2026-09-22), no new test goes into an older release's file. Reuse is by inclusion: the R0462 harness (`releases/R0462_Drive_And_Medium/tests/host/drive_host_harness.h`: `compose`, `wr8`, `wr16`, `rd8`, `elapse`, `CHECK`, the `CIAB_*` and `INTREQ` names) is included; the CIA-A register macros (`$BFE001 + reg << 8`, as the harness spells CIA-B), `INTENA` (`$DFF09A`) and `INTREQR` (`$DFF01E`) are defined in the new file. **Expectations are derived from A1, never from a run** (the precedent of R0529's absolute expectations); each test also asserts that the situation it describes was actually produced (no vacuous pass).

### 3.1 T-LEVEL — `test_irq_level.c`, built twice

One source, two targets that differ only in the library they link: `test_irq_level` (`aminds_machine`) and `test_irq_level_ref` (`aminds_reference`, whose `reference/include` is a PUBLIC include, `CMakeLists.txt:2118`) — the pattern the repository's other dual-tree suites use. Fixture: `compose` the PAL A500, INTENA := INTEN + PORTS (`$C008`) (INTEN + EXTER, `$E000`, for the CIA-B cases); CIA-A ICR mask := timer B; timer B one-shot (the chain Gate 0 traced: CRB `START|ONESHOT`, a short count). Cases, each on both machines:

| id | situation | expected (from A1) |
|---|---|---|
| L1 | timer B underflows | `/IRQ` asserted, PORTS set, level 2 presented (unchanged behaviour; the chain of ADR-0023's Consequences) |
| L2 | **clear while the line is low** — write `INTREQ := $0008` without reading the ICR | an `INTREQR` read through the bus after the write returns `$0008` (A1.D2's CPU-visible claim: the previous grant's clocks are settled before the read); after `elapse(1)` PORTS is set and level 2 presented; repeated N times (N ≥ 3) it is set every time |
| L3 | **ICR first, then clear** (the documented discipline) | the ICR read releases `/IRQ` while PORTS stays set (a releasing line clears nothing); the clear sticks: after `elapse(200)` PORTS is clear, level 0 |
| L4 | **the race, in miniature** (Gate 0's S2): event 1 sets PORTS; the server reads the ICR (`/IRQ` released, PORTS still set); timer B restarted as a one-shot; it underflows while PORTS is still set (assert `irq_line == 1` **and** PORTS set — the "edge fell while the bit was set" state); the system's clear is written | after the clear and `elapse(1)`: PORTS set again, level 2; then ICR read, clear: stays clear |
| L5 | L1–L4's EXTER mirror on CIA-B (ICR `$BFDD00`, the harness's `CIAB_ICR`; level 6) | as L1–L4 with bit 13 and level 6 |
| L6 | **I-4's path (ii)**: `/IRQ` asserted, the CIA mask cleared (ICR mask write) | the line stays low (node0142: only an ICR read releases it); a following INTREQ clear is undone; nothing is lost |
| L7 | SET/CLR protocol untouched | `INTREQ := $8008` sets PORTS whatever the line; clearing another bit (`$0004`) leaves PORTS; INTENA gating untouched |
| L8 | **RESET with the line low and PORTS set** (`RESET` instruction, and `am_machine_reset`) | `intreq == 0`, both CIAs reset (line released); after `elapse(200)` PORTS still clear (no spurious re-assert); `irq_prev_a == irq_prev_b == 0` |
| L9 | **visibility independent of INTENA** | with INTENA's PORTS disabled the bit still shows in `INTREQR` (the rule sets the bit; INTENA only gates the level) |
| L10 | `irq_prev_*` retained | `irq_prev_a == 1` while asserted and 0 after the ICR read and an elapse — the six assertions of `test_machine_interrupts.c` that read them stay true |
| L11 | determinism | two identical runs of L4 end byte-equal (the memcmp of the chipset and bus, the repository's `machine_state_equal` pattern) |
| L12 | the control, **not a pass criterion**: the same scenarios against the *unchanged* sources must fail L2, L4, L6 — run once at Gate 3 against HEAD's `am_chipset.c` (scratch copy) and recorded, so the tests are shown able to fail |

### 3.2 T-CHAIN — `test_irq_chain.c`, guest code, built twice

The race as a program, not as register pokes: a hand-assembled 68000 level-2 handler (vector `$68`) that (1) reads CIA-A's ICR (`MOVE.B $BFED01,D0`), (2) restarts timer B as a one-shot with a count N, (3) spins a loop long enough for timer B to underflow (K derived from N × 5 CCK against the loop's instruction cycles — the E period is 5 colour clocks, `AM_TIMING_E_PERIOD_CCK`, `include/aminds/am_timing.h:84`), (4) clears PORTS (`MOVE.W #$0008,$DFF09C`), (5) increments a counter in RAM and `RTE`s. Single-stepped with `am_machine_step`; the test asserts, **before step (4) executes**, that `irq_line == 1 && PORTS set` (the race happened); **after the run**: the counter is **2** (the handler was entered again), and with the restart removed from the second pass the counter stays 2 over 100,000 colour clocks (no livelock once the ICR discipline is observed). The control (unchanged sources) ends at counter 1. K and N are derived in the test from the model's constants and asserted, not tuned until it passes.

### 3.3 T-HANG — `run_hang_boot.sh`

Gated on `/home/francesco/Amiga_Floppy/card_wbtest_hang.adf` existing; **never writes it**: the script `cp`s it to a `mktemp -d` scratch directory, refuses to run unless the copy's sha256 begins `cd013e91f4472812` (so a different file is not silently used), records the original's sha256 before and after and fails if they differ, and passes only the copy to the exporters. The ROM is read in place (`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, the path `R0517 acceptance.sh` uses), never written. No ROM or ADF content byte is printed (hashes, field numbers, counts).

For each of the corrected **Reference** (`refexport`) and the corrected **new machine** (`refexport_new`), 4,000 fields with `golden/workbench_13/stages.txt`:
- the last `F` line's frame hash equals the last `F` line's frame hash of `golden/workbench_13/manifest.txt` (read from the file, not a literal), and it is constant over the last 50 fields (the Oracle's quiescence rule) — expected from field 3,299 (Gate 1 measured it on both variants; the test asserts only "reached by field 4,000");
- the new machine's `F` lines and rows equal the Reference's (`cmp`; `oracle frames` VERDICT PASS), and two new-machine runs give identical barrier streams (`oracle barriers`);
- **negative control**, run once at Gate 3 against the pre-change build (`build-r0529`'s tools or a build of HEAD before the edit): the same script reports the hang frame (`47db421e…`, constant from field 1,808) on both machines — recorded, so the test is shown able to fail.

### 3.4 T-GOLD and T-BAR — `run_goldens.sh` (Gate 4's instrument)

For each of *State of the Art* (12,800 fields), *Capricorn One* (12,000) and *Workbench 1.3* (6,000): the corrected `refexport` into a scratch directory; `F` lines `cmp`-equal to `golden/<title>/manifest.txt` (T-GOLD). **T-BAR**: the corrected `refexport_new`'s `--barriers` stream is byte-identical to the **unchanged** machine's (the pre-change tools, hash recorded in the log) for all three — Gate 1 measured this equal on the scratch build; Gate 4 repeats it on the committed tree. A difference on a title is **not** a failure by itself (the rule may legitimately move a state that no frame shows) but it is a finding that stops Gate 4 for Francesco, because A1's "What does not change" says it does not.

### 3.5 Structure — `check_level_latch_text.sh` and `check_reference_correction.sh`

- `check_level_latch_text.sh` (runs in `verify`): both trees contain the same two conditions (the text of `am_chipset_tick`'s block is byte-identical between `src/` and `reference/`); neither contains `irq_prev_a == 0u` or `irq_prev_b == 0u` as a condition; both still assign `irq_prev_*` once per colour clock; the comment names I-5.
- `check_reference_correction.sh`: runs `tests/check_reference_frozen.sh` (retargeted, §2.5) on the tree as is (pass) and on four tampered copies in a scratch directory — one byte changed in a `reference/` file; the patch deleted; the patch edited; an extra file under `reference/src` — each must fail.

### 3.6 Mutants — `mutate_irq_level.sh` (scratch copies of the tree; never the repository)

Each mutant is applied to a copy, built, and must be killed by the named test; the unedited copy is the control and must pass.

| id | mutation | killed by |
|---|---|---|
| ML1 | new machine: PORTS condition back to `irq_prev_a == 0u` (edge) | L2, L4, L6, T-CHAIN |
| ML2 | the Reference: the same | L2, L4, L6, T-CHAIN (`_ref`), `check_level_latch_text.sh` |
| ML3 | EXTER only reverted (machine) | L5 |
| ML4 | PORTS only reverted (machine) | L2, L4 |
| ML5 | the line test dropped: the bit set every colour clock | L3, L8 |
| ML6 | the bit cleared when the line releases (not a latch) | L3, L4, and `test_machine_interrupts.c`'s order-B checks |
| ML7 | `changed = 1` dropped | L1, L2 (the level is not presented) |
| ML8 | the set gated on INTENA | L9 |
| ML9 | the `irq_prev_*` assignment dropped | L10, `check_level_latch_text.sh` |
| ML10 | the two trees differ (one of them mutated) | `check_level_latch_text.sh` |

Equivalent mutants, if any, are named with the reason, as in the repository's other runners.

### 3.7 The amended assertions, where they live (A1.D6)

Edited by Gate 3, in place: `tests/machine/test_machine_interrupts.c` — order A of `test_edge_detection_in_both_orders` (rename to `test_level_latch_in_both_orders`; section title `:726`; header `:20`; messages `:684-686`, `:752`, `:787`): the three failing checks (`INTREQR` reads 0 after the write; "THE BIT STAYS CLEAR AND THE INTERRUPT IS LOST"; "the CPU runs straight past") become: the program's clear is undone at the next block — `INTREQR` reads `$0008` after the write through the bus, the level is 2, and `am_machine_step` takes the handler — **without** deleting the order-B half, which stands unchanged. `tests/machine/test_disk_drive.c:866-875`: comment reworded to the new reason the ordering matters (a FLAG still set when the mask is written leaves `/IRQ` low, so EXTER is already set and re-set after the clear; the INDEX under test then cannot show the one-colour-clock latency); no assertion changes. The file has other uncommitted edits in the working tree at Gate 1 time; Gate 3 edits on top of whatever HEAD is.

**Measured at Gate 1** (scratch tree `b6941168` + the next-CCK patch, Release, `ctest` 205): 204 pass; `machine_interrupts` fails exactly the three checks above, nothing else; the 23 argument-free `tests/check_*.sh` scripts pass. `verify` (Debug) was not run at Gate 1: it is Gate 3's, and any further failure is listed in `docs/gate3_implementation_notes.md` with its disposition.

## 4. Gate 4 — acceptance

1. **`verify`**: 0 `[FAIL]`; the `[PASS]` count recorded against R0529's 30,250 (plus the new rows); `check_reference_frozen.sh` (retargeted) among them.
2. **R0517 `acceptance.sh`** (`releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>`) on the committed tree, ε = 0 on the three titles: the `F`-lines PASS against `golden/`; `oracle frames` and `oracle progress` PASS; **two new-machine runs identical at every barrier** (`oracle barriers`), at 3,993,600 / 3,744,735 / 1,872,000 barriers — the counts are properties of the titles, unchanged by the rule.
3. **The Reference's goldens reproduced by the corrected exporter** (T-GOLD) and `git diff --exit-code -- golden/` clean; the Reference run **twice** gives identical rows (v1.3's cycle-level determinism requirement for a Reference-correcting release, Manifest §28.5/§31.4).
4. **T-BAR, T-HANG, T-LEVEL (both builds), T-CHAIN (both), the structure checks, the mutants** all as §3 requires; the controls fail where stated.
5. **Cost.** The rule replaces a comparison of two scalars by a test of one bit — no work added. Per Francesco's standing ruling that a chipset change owes a measurement, one host before/after `refexport_new --profile` on *Capricorn One* is recorded against R0512's run-to-run noise; if inside it, no extra board run is requested (the sitting reads the `ratio` line at no extra cost).
6. **Images** rebuilt clean from the committed tree (no `-dirty`): the bench image (`r0530-bench`) and the hash image (`r0530-hash`), each `tools/check_rpi4_boot_image.sh` **40 PASS / 0 FAIL**; each prints its own name on the UART (standing rule).
7. The documents of A1's Consequences 7.

**Is a board sitting owed? Yes — a short one, joining the next batched sitting** (Manifest §32.3: "Bare-Metal Target Validation where applicable"; the board image's `am_chipset.c` changes, and the finding was the board's). Proposed content, on the bench image with `wbtest.adf` = a copy of the card's `card_wbtest_hang.adf`: (1) boot it — the Workbench screen is reached and stays (the host reaches the golden's quiescent frame from field 3,299); (2) one **write-then-reboot repeat** of R0529's sequence on the card's diskette — the reboot reaches Workbench instead of stopping at the AmigaDOS window. Reading the `ratio` line is free. This confirms R-WB1 closed on the board; the run sheet (Italian, with power, grounds, preconditions and the gesture for each, per his standing rule) is written at Gate 4, not here. **Freeze:** the host evidence closes the release's own criteria; R-WB1 closes at the freeze with the sitting's result, as R0529's freeze carried its board half. If Francesco prefers to freeze on host evidence and carry the board half as a row, that is his word (A1 Consequences 6).

## 5. Open points put to Francesco (also in A1; explanation and recommendation there)

1. The re-assert timing: next colour clock (recommended) or inside the INTREQ write (A1.D2).
2. `irq_prev_*` kept (recommended) or removed with a hash-layout change (A1.D4).
3. `golden/` left byte-unchanged (recommended) or regenerated with a new identity line (A1.D5).
4. The reading of §2.3.1's condition ("shown wrong against the Authorized Technical Ground Truth") as inference plus a reproduced failure (A1.D5).
5. The tag `frozen-reference-r0530` and its authorisation at Gate 5.
6. Whether the freeze waits for the board half (§4).
