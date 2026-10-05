# R0530 — Specification: PORTS and EXTER follow the level of the CIA /IRQ lines (ADR-0023 Amendment A1)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). Gate 1, 2026-10-05; **revision 2, 2026-10-06**, applying the blind Gate 2 attempt 1's C1–C5 and N1–N3 (`docs/gate2_blind_review_1.md`). Specifies what Gate 3 implements and Gate 4 proves; it is subordinate to `docs/adr_0023_a1.md` (Proposed, revision 2; ratification Francesco's) and changes with it. Tree: HEAD `760a842a`.

**Authority.** Manifest v2.1 → the Release Document → the ratified A1 → this specification → the tests. Nothing here is implemented, and no file outside `releases/R0530_Workbench_Hang/` was edited at Gate 1 or in revision 2. The Gate 1 scratch work (`docs/gate1_scratch/`) used copies in the session scratch area only.

## 1. What changes — the rule, both trees

Two conditions, one per CIA, in each tree's `am_chipset_tick` PORTS/EXTER block, **and two write-path statements** in `am_chipset_custom_write` (A1.D2, A1.D3):

| tree | file | lines now | lines |
|---|---|---|---|
| new machine | `src/machine/am_chipset.c` | `:7954`, `:7960` | the PORTS and EXTER conditions (tick block) |
| Frozen Reference | `reference/src/machine/am_chipset.c` | `:10444`, `:10450` | the same two |
| new machine | `src/machine/am_chipset.c` | immediately before `:2484` (`derive_ipl(chipset);`, the tail of `am_chipset_custom_write`) | the INTREQ-write re-set (same colour clock) |
| Frozen Reference | `reference/src/machine/am_chipset.c` | immediately before `:2563` | the same |

```
before:  if (chipset->cia_a.irq_line != 0u && chipset->irq_prev_a == 0u) { … PORTS … changed = 1; }
after:   if (chipset->cia_a.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u) { … PORTS … changed = 1; }
before:  if (chipset->cia_b.irq_line != 0u && chipset->irq_prev_b == 0u) { … EXTER … changed = 1; }
after:   if (chipset->cia_b.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u) { … EXTER … changed = 1; }

added, before the tail's derive_ipl(chipset) in am_chipset_custom_write (text of docs/gate1_scratch/x_level_same_cck.patch):
    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {
        if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); }
        if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); }
    }
```

The added statements carry a comment that states I-5, names A1.D2 and R-0023-TIMING, and **names the second read of `cia_a.irq_line` / `cia_b.irq_line` in the write path** (Manifest §16.3: a coupling is named, not discovered); the experiment's comment ("R0530 EXPERIMENT B") is not carried over. The Copper's INTREQ MOVE reaches this tail through `am_chipset_custom_write_offset` (`:4398`), so the same statements serve the Copper.

Unchanged in the block: the bodies, `changed = 1`, the two `irq_prev_*` assignments (`:7958`, `:7964`; `:10448`, `:10454`) and the block's position (after the CIA streams, before the fetch engine). `am_machine.c:1186` (`LH(cs->irq_prev_a); LH(cs->irq_prev_b)`), the reset (`am_chipset.c:409-410`; reference `:384-385`) and `include/aminds/am_chipset.h`'s field declarations are **not** edited (A1.D4): the layout, the hash's field list and `sizeof(am_machine_t)` do not move — `test_disk_drive.c`'s size assertions are a standing proof.

**Comments rewritten to state I-5** (A1.D3). **New machine (the live documentation): every site.** The block comment (`src/…/am_chipset.c:7924-7952`) — it must say that the bit follows the line's level, that a clear while the line is low is undone **in the same colour clock** (by the write-path statements) and, failing that, at the next block, that a releasing line clears nothing, and cite A1 and R-0023-I5/R-0023-TIMING; the field comment (`include/aminds/am_chipset.h:2344-2368`) — `irq_prev_*` are now "the previously observed level, kept for the determinism memcmp and the barrier hash, read by no decision" (R-0023-PREV); the reset comment (`am_chipset.c:397-399`); the disk-index comment (`am_chipset.c:3450`); and the sites the first sweep missed (C4): `am_machine.c:584` ("the edge detector's memory"), `am_chipset.c:7584` ("/IRQ-edge block"), the three "edge block" sentences `am_drive.c:586`, `am_chipset.h:3668`, `am_drive.h:360` ("PORTS/EXTER block" for "edge block", meaning kept). **Frozen Reference: only the comments that state the rule as the model's behaviour** — the block comment (`reference/…am_chipset.c:10414-10442`), the field comment (`reference/include/aminds/am_chipset.h:2350-2374`), the reset comment (`reference/…am_chipset.c:372-374`), the disk-index comment (`reference/…am_chipset.c:3530`). **Dropped from the Reference** (renames that change no meaning, Smallest Correct Change §6.5; disclosed drift like the "edge sampling" names): `reference/src/machine/am_drive.c:560`, `reference/include/aminds/am_chipset.h:3719`, `reference/include/aminds/am_drive.h:337`, `reference/src/machine/am_chipset.c:10079`, `reference/src/machine/am_machine.c:457`. **A comment-only edit is still an edit**: for the Reference it is part of the patch of §2, which therefore touches **two** files (`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`).

**The sweep** (completeness of the list, per the blast-radius discipline). Command, run at Gate 1 on HEAD and to be re-run at Gate 3:
`for d in src include tools tests reference; do grep -rnE "I-4\b|falling edge|falling-edge|edge detect|edge sampl|irq_prev|edge-trigger|edge rule|/IRQ edge|/IRQ-edge|EDGE detection|edge block|edge's memory|FLAG edge|genuine edge|EDGE-set|edge re-raise|new edge|no edge" $d; done`. *(Revision 1's regex missed `am_machine.c:584`, `am_chipset.c:7584`, `am_drive.h:360` and the frozen-test messages; revision 2's was run on HEAD on 2026-10-06 and its hits are dispositioned below.)*
Dispositions of every hit class:

| hits | disposition |
|---|---|
| `am_chipset.c` block (`:7925-7952`, `:7954-7964`), header `:2344-2370`, reset `:399`, `:3450`; same in `reference/` | **edited** (above), both trees |
| `am_machine.c:584`, `am_chipset.c:7584`, `am_drive.c:586`, `am_chipset.h:3668`, `am_drive.h:360` | **edited in the new machine** ("edge detector's memory" → "previous-level memory"; "edge block" → "PORTS/EXTER block"), meaning kept |
| their Reference twins `reference/…am_machine.c:457`, `am_chipset.c:10079`, `am_drive.c:560`, `am_chipset.h:3719`, `am_drive.h:337` | **left**: a rename that changes no meaning (§6.5), drift disclosed |
| `am_chipset.c:7093`, `:274`; `reference/…:7191`, `:10650`, `:246`; `am_chipset.h:750` (both trees) | name ADR-0023 D3's "edge sampling" or list the fields: **left**, drift disclosed |
| `am_machine.c:1186` | **unchanged** — the hash |
| `am_machine.c:221`, `am_bus.c:152`, `reference/…am_machine.c:188`, `reference/…am_bus.c:128` | a different "I-4" (the drive's, the equality compare): **unrelated** |
| `am_kbd_model.c:183`, `:613`, `am_cia.c:735`, `am_drive.c:813`, `am_drive.h:166` (+ reference twins), `am_bus.h:464`, `:505` | other edges (keyboard clock, handshake, `SEL0*`, level 7): **unrelated** |
| `test_machine_interrupts.c:20`, `:684-686`, `:726`, `:729`, `:752-756`, `:786`, order A (`:733-757`) | **amended where they live** (§3.8) |
| `test_machine_interrupts.c:691`, `:697` (the chain text), `:721`, `:777`, `:820`, `:839-840` | **messages reworded** ("edge detector's memory" → "previous-level memory"; "/IRQ falling edge" → "/IRQ asserted"; "genuine edge" → "the power-on state"); **no assertion changes** (§3.8) |
| `test_machine_interrupts.c:193`, `:690`, `:719`, `:754`, `:776`, `:819`, `:838` (the `irq_prev_*` reads), `:1093` ("edge sampling and derivation", ADR-0023 D3's wording); `test_machine_boundary_poll.c:1211`; `test_disk_dma.c:417`; level-7 and `SEL0*` mentions in `test_machine_interrupts.c:37`, `:919`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_disk_drive.c:254`, `:279`, `:656` | read `irq_prev_*` (still true) or name D3's wording or are other edges: **unchanged** |
| `test_disk_drive.c:866-875`, and its "edge block" words `:870`, `:878`, `:903` | comment and messages reworded (§3.8); the assertions stand |
| `docs/adr/0031-disk-dma.md:308` ("the PORTS/EXTER edge block below") | names the block's position, which does not move: **left** |
| frozen release documents and R0407's record | history: **not edited** |

## 2. The Reference

**Procedure (A1.D5), all under Francesco's decision 2 and his ratification of A1. Every item here is Gate 3's; nothing is edited at Gate 2.**

1. Author **`reference/corrections/R0530_level_latch.patch`**: a unified diff against the named commit `8aa205e5`, with `a/src/machine/…` and `a/include/aminds/…` paths, covering `src/machine/am_chipset.c` and `include/aminds/am_chipset.h` — **the two Reference files edited** (revision 1's third file, `am_drive.c`, is dropped, §1). Generated by `git diff` between `8aa205e5`'s files and the edited ones.
2. **Apply strictly.** The patch is checked and applied to a clean extract of `8aa205e5` with `git apply --check` and then `git apply` (exact context, no fuzz, all or nothing; `patch --fuzz=0 -p1` where `git apply` is unavailable). A hunk that fails fails the step.
3. Edit the two files under `reference/` to the result of that application (so `reference/` equals `8aa205e5` + patch).
4. Regenerate **`reference/MANIFEST.sha256`**: every existing line recomputed (two change), plus `corrections/R0530_level_latch.patch`. The listing's paths stay relative to `reference/`.
5. **Rewrite `reference/README.md`** (C3): the first `**Named commit: …**` line **stays** first (`8aa205e5`, the base the script parses); the sentence "This directory is a byte-for-byte copy of both at that commit … fails `verify` if a byte here ever differs from the manifest or from the named commit" becomes *the named commit plus the corrections listed below*; the rule paragraph ("such a release changes the tree here, re-names the commit in this file and in the manifest, and regenerates the golden output") is **replaced by the base-plus-patch procedure**: a Reference-correcting release adds one new patch file (never edits an existing one), applies it strictly, regenerates the manifest, adds the patch to the list below, and **"regenerates the golden output" is defined as regenerate-and-compare** — re-export the acceptance titles with the corrected Reference into a scratch directory, compare the `F` lines with `golden/`, change the committed files only where the comparison shows a difference, and name each difference in the release. The README gains a **correction list**: one entry per patch, each with the patch's file name, its **sha256**, the release and the tag (R0530: `corrections/R0530_level_latch.patch`, its hash, `frozen-reference-r0530`).
6. **Retarget `tests/check_reference_frozen.sh`**: (a) the manifest check as now (it covers the patch); (b) **the README's correction list must equal `reference/corrections/` exactly** — same file names, same sha256 values, none missing, none extra (so a patch, the manifest and `reference/` cannot be changed together without detection); (c) extract `$NAMED:src/machine` and `$NAMED:include/aminds` with `git archive` into a temporary directory, apply every `reference/corrections/*.patch` in file-name order with `git apply --check` then `git apply` (strict, as item 2), and require `diff -r` against `reference/src/machine` and `reference/include/aminds` to be empty and the file counts equal; (d) fail if a patch touches a path outside those two trees; (e) keep the existing fallback for a clone without `$NAMED` (manifest and list only); (f) the final line names the base **and** the patches. A later Reference correction adds a second patch; the loop and the list cover it (R-0023-REFID).
7. **Disposition the other statements of "a byte-for-byte copy at the named commit"** (C3), found by `git grep -n -i -E "byte.for.byte (copy|image)|copy under reference|at the named commit|equals commit|reference/ equals"` outside `releases/` and `logs/`: **`CMakeLists.txt:2100-2105`** (the `aminds_reference` target's comment) — reworded to *the named commit's copy plus the patches under `reference/corrections/` (`reference/README.md`)*, no build line changes; **`tests/check_denise_structure.sh:949-951`** ("…is a byte-for-byte image of the model at its named commit, guarded by check_reference_frozen.sh") — comment reworded likewise, the exclusion's logic unchanged; **`tests/check_reference_frozen.sh:2-3`** — header rewritten with the retarget; **left, history or normative**: `docs/adr/0064-per-line-dma-budget.md:31`, `docs/manifest_v2_0_covering_note.md:145` (what was copied, true of what they describe), and Manifest v2.1 §2.3.2 (Francesco's; its "complete copy … at the named commit" is read as *the named commit plus its corrections*, a reading A1's ratification confirms, A1.D5).
8. **The tag** `frozen-reference-r0530` (annotated) is created at Gate 5 on the freeze commit, **with Francesco's authorisation**; `frozen-reference` is left alone at `8aa205e5`.
9. **`golden/` is not edited** (A1.D5, put to Francesco). Gate 4's check: regenerate the three titles' manifests with the corrected Reference into a scratch directory and require `cmp` of the `F` lines against `golden/<title>/manifest.txt`'s, and `git diff --exit-code -- golden/` clean. The `machine <hash>` header line and `profile_host.txt` are not compared (header identity; host times).

## 3. Tests — new ones live in `releases/R0530_Workbench_Hang/tests/host/`

Per Francesco's standing instruction (2026-09-22), no new test goes into an older release's file. Reuse is by inclusion: the R0462 harness (`releases/R0462_Drive_And_Medium/tests/host/drive_host_harness.h`: `compose`, `wr8`, `wr16`, `rd8`, `elapse`, `CHECK`, the `CIAB_*` and `INTREQ` names) is included; the CIA-A register macros (`$BFE001 + reg << 8`, as the harness spells CIA-B), `INTENA` (`$DFF09A`) and `INTREQR` (`$DFF01E`) are defined in the new file. **Expectations are derived from A1, never from a run** (the precedent of R0529's absolute expectations); each test also asserts that the situation it describes was actually produced (no vacuous pass).

### 3.1 T-LEVEL — `test_irq_level.c`, built twice

One source, two targets that differ only in the library they link: `test_irq_level` (`aminds_machine`) and `test_irq_level_ref` (`aminds_reference`, whose `reference/include` is a PUBLIC include, `CMakeLists.txt:2118`) — the pattern the repository's other dual-tree suites use. Fixture: `compose` the PAL A500, INTENA := INTEN + PORTS (`$C008`) (INTEN + EXTER, `$E000`, for the CIA-B cases); CIA-A ICR mask := timer B; timer B one-shot (the chain Gate 0 traced: CRB `START|ONESHOT`, a short count). Cases, each on both machines:

| id | situation | expected (from A1) |
|---|---|---|
| L1 | timer B underflows | `/IRQ` asserted, PORTS set, level 2 presented (unchanged behaviour; the chain of ADR-0023's Consequences) |
| L2 | **clear while the line is low** — write `INTREQ := $0008` without reading the ICR | **in the same colour clock** (A1.D2): immediately after the write, with **no `elapse`**, `am_chipset_ipl` still reports level 2 and `INTREQ`'s PORTS is set (read from the chipset state), and an `INTREQR` read through the bus returns `$0008`; repeated N times (N ≥ 3) it is the same every time |
| L3 | **ICR first, then clear** (the documented discipline) | the ICR read releases `/IRQ` while PORTS stays set (a releasing line clears nothing); the clear sticks: after `elapse(200)` PORTS is clear, level 0 |
| L4 | **the race, in miniature** (Gate 0's S2): event 1 sets PORTS; the server reads the ICR (`/IRQ` released, PORTS still set); timer B restarted as a one-shot; it underflows while PORTS is still set (assert `irq_line == 1` **and** PORTS set — the "line fell while the bit was set" state); the system's clear is written | **immediately after the clear write (no `elapse`)**: PORTS set again, level 2; then ICR read, clear: stays clear |
| L5 | L1–L4's EXTER mirror on CIA-B (ICR `$BFDD00`, the harness's `CIAB_ICR`; level 6) | as L1–L4 with bit 13 and level 6 |
| L6 | **I-4's path (ii)**: `/IRQ` asserted, the CIA mask cleared (ICR mask write) | the line stays low (node0142: only an ICR read releases it); a following INTREQ clear is undone **in the same colour clock**; nothing is lost |
| L7 | SET/CLR protocol untouched | `INTREQ := $8008` sets PORTS whatever the line; clearing another bit (`$0004`) leaves PORTS; INTENA gating untouched |
| L8 | **RESET with the line low and PORTS set** (`RESET` instruction, and `am_machine_reset`) | `intreq == 0`, both CIAs reset (line released); after `elapse(200)` PORTS still clear (no spurious re-assert); `irq_prev_a == irq_prev_b == 0` |
| L9 | **visibility independent of INTENA** | with INTENA's PORTS disabled the bit still shows in `INTREQR` (the rule sets the bit; INTENA only gates the level) |
| L10 | `irq_prev_*` retained | `irq_prev_a == 1` while asserted and 0 after the ICR read and an elapse — the six assertions of `test_machine_interrupts.c` that read them stay true |
| L11 | determinism | two identical runs of L4 end byte-equal (the memcmp of the chipset and bus, the repository's `machine_state_equal` pattern) |
| **L13** (C5) | **clear-then-read, the reverse of node030C's order** — timer B underflows, PORTS set, level 2 taken (handler entered); the handler writes `INTREQ := $0008` **first** (undone in the same colour clock: PORTS set, level 2), **then** reads the ICR (the line releases, PORTS stays set — a releasing line clears nothing), and returns | the CPU is re-entered **exactly once more** with an empty ICR (the ICR read returns 0 for the event bits; assert it); that second pass reads the ICR and clears `INTREQ := $0008`, and **the clear sticks** (PORTS clear, level 0 after `elapse(200)`); the count of level-2 entries over 100,000 colour clocks is **2**, never 3 (A1.D1 cost (iii)); the same on CIA-B/EXTER/level 6 |
| **L14** (C5) | **a single `$2008` clear with both lines low** — INTENA := `$E008`; both CIA timers underflow with their masks set, both lines low, PORTS and EXTER set (assert both); write `INTREQ := $2008` (clears both bits in one write) | immediately after the write (no `elapse`): `INTREQR` reads `$2008`, level 6; then (b) release CIA-B only (read `CIAB_ICR`), write `INTREQ := $2008` again: PORTS is set again (CIA-A still low), EXTER **stays clear** (its line is released): `INTREQR` reads `$0008`, level 2; then release CIA-A, write `$0008`: `INTREQR` reads 0, level 0, and it stays so after `elapse(200)`. Each bit follows its own line |
| L12 | the controls, **not pass criteria**: the same scenarios against (i) the *unchanged* sources must fail L2, L4, L6, L13, L14; (ii) **the next-CCK build** (`docs/gate1_scratch/x_level_next_cck.patch` on a scratch copy) must fail L2, L4, L13 and L14 (the immediate-read expectations) and T-COP — run once at Gate 3 against scratch copies and recorded, so the tests are shown able to fail |

### 3.2 T-CHAIN — `test_irq_chain.c`, guest code, built twice

The race as a program, not as register pokes: a hand-assembled 68000 level-2 handler (vector `$68`) that (1) reads CIA-A's ICR (`MOVE.B $BFED01,D0`), (2) restarts timer B as a one-shot with a count N, (3) spins a loop long enough for timer B to underflow (K derived from N × 5 CCK against the loop's instruction cycles — the E period is 5 colour clocks, `AM_TIMING_E_PERIOD_CCK`, `include/aminds/am_timing.h:84`), (4) clears PORTS (`MOVE.W #$0008,$DFF09C`), (5) increments a counter in RAM and `RTE`s. Single-stepped with `am_machine_step`; the test asserts, **before step (4) executes**, that `irq_line == 1 && PORTS set` (the race happened); **after the run**: the counter is **2** (the handler was entered again), and with the restart removed from the second pass the counter stays 2 over 100,000 colour clocks (no livelock once the ICR discipline is observed). The control (unchanged sources) ends at counter 1; the next-CCK build also ends at 2 (the guest's `RTE` follows the clear by more than one colour clock), so T-CHAIN does not tell the two timings apart — T-COP (§3.3) does. K and N are derived in the test from the model's constants and asserted, not tuned until it passes.

### 3.3 T-COP — `test_irq_copper.c`, built twice (C2)

Pins the **same-colour-clock** form against the one window the model's engine order could open: a **Copper** INTREQ clear while a CIA line is low, observed by the interrupt poll. One source, two targets (`test_irq_copper` on `aminds_machine`, `test_irq_copper_ref` on `aminds_reference`), the T-LEVEL fixture and harness. The shape is the Gate 2 reviewer's probe (A1 Context 6), whose result — **2,264 of 40,000** polls off level 2 in the next-CCK form, **0** in the same-CCK form, 36,958 on the unchanged HEAD — it makes permanent:
- **Setup:** compose the PAL A500; INTENA := INTEN + PORTS (`$C008`); the CPU's interrupt mask raised to **7** (so no handler runs: the test reads the level, it does not take the interrupt); CIA-A ICR mask := timer B and timer B started so that **`/IRQ` is asserted and held low for the whole run** (the ICR is never read); a program of `NOP`s ending in `BRA` back to the start; a Copper list (DMACON with COPEN and DMAEN set) of `WAIT` and `MOVE #$0008,INTREQ` pairs, the `WAIT` positions spread across the line so the MOVEs fall at different colour clocks, looping with `COPJMP`/the list's own jump.
- **Poll:** `am_machine_step` is run **40,000 times**; before each step the level the poll will read is taken exactly as the machine takes it (`am_chipset_ipl`, `am_machine.c:410`), once PORTS has first been set.
- **Expected (from A1.D2, not from a run): every one of the 40,000 polls reads level 2 — zero exceptions.**
- **Not vacuous (asserted):** `/IRQ` low at every poll counted; the Copper executed **at least 1,000** `MOVE`s to INTREQ, counted as list passes (the chipset's `cop_pc`, sampled before each step, returning to the list's first address) × the MOVEs per pass the test wrote; every one writes `$0008` (SET/CLR clear, bit 3 set), i.e. is a PORTS clear by construction.
- **Controls, recorded at Gate 3, not pass criteria:** the next-CCK build (`x_level_next_cck.patch`) must give a **non-zero** count (the reviewer measured 2,264); the unchanged sources a count near 40,000. The mutant ML11 (§3.7) is killed by this test.

### 3.4 T-HANG — `run_hang_boot.sh`

Gated on `/home/francesco/Amiga_Floppy/card_wbtest_hang.adf` existing; **never writes it**: the script `cp`s it to a `mktemp -d` scratch directory, refuses to run unless the copy's sha256 begins `cd013e91f4472812` (so a different file is not silently used), records the original's sha256 before and after and fails if they differ, and passes only the copy to the exporters. The ROM is read in place (`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, the path `R0517 acceptance.sh` uses), never written. No ROM or ADF content byte is printed (hashes, field numbers, counts).

For each of the corrected **Reference** (`refexport`) and the corrected **new machine** (`refexport_new`), 4,000 fields with `golden/workbench_13/stages.txt`:
- the last `F` line's frame hash equals the last `F` line's frame hash of `golden/workbench_13/manifest.txt` (read from the file, not a literal), and it is constant over the last 50 fields (the Oracle's quiescence rule) — expected from field 3,299 (Gate 1 measured it on both variants; the test asserts only "reached by field 4,000");
- the new machine's `F` lines and rows equal the Reference's (`cmp`; `oracle frames` VERDICT PASS), and two new-machine runs give identical barrier streams (`oracle barriers`);
- **negative control**, run once at Gate 3 against the pre-change build (`build-r0529`'s tools or a build of HEAD before the edit): the same script reports the hang frame (`47db421e…`, constant from field 1,808) on both machines — recorded, so the test is shown able to fail.

### 3.5 T-GOLD and T-BAR — `run_goldens.sh` (Gate 4's instrument)

For each of *State of the Art* (12,800 fields), *Capricorn One* (12,000) and *Workbench 1.3* (6,000): the corrected `refexport` into a scratch directory; `F` lines `cmp`-equal to `golden/<title>/manifest.txt` (T-GOLD). **T-BAR**: the corrected `refexport_new`'s `--barriers` stream is byte-identical to the **unchanged** machine's (the pre-change tools, hash recorded in the log) for all three — Gate 1 measured this equal on the scratch build; Gate 4 repeats it on the committed tree. A difference on a title is **not** a failure by itself (the rule may legitimately move a state that no frame shows) but it is a finding that stops Gate 4 for Francesco, because A1's "What does not change" says it does not.

### 3.6 Structure — `check_level_latch_text.sh` and `check_reference_correction.sh`

- `check_level_latch_text.sh` (runs in `verify`): both trees contain the same two conditions (the text of `am_chipset_tick`'s block is byte-identical between `src/` and `reference/`); neither contains `irq_prev_a == 0u` or `irq_prev_b == 0u` as a condition; both still assign `irq_prev_*` once per colour clock; the comment names I-5; **both trees contain the INTREQ-write statements before the tail's `derive_ipl` — the same text in both, each guarded by `reg == AM_CHIPSET_CUSTOM_INTREQ` and reading `cia_a.irq_line` / `cia_b.irq_line` — and the comment at them names the second read of those lines, A1.D2 and R-0023-TIMING (§16.3: the coupling is named)**.
- `check_reference_correction.sh`: runs `tests/check_reference_frozen.sh` (retargeted, §2 item 6) on the tree as is (pass) and on tampered copies in a scratch directory — one byte changed in a `reference/` file; the patch deleted; the patch edited; an extra file under `reference/src`; **the README's correction list edited (a hash changed; an entry removed; a stale entry added); a second patch file added to `reference/corrections/` without a README entry; and the patch, the manifest and the `reference/` files changed together consistently** (a patch altered *and* the manifest and `reference/` regenerated to match, README untouched) — each must fail. The patch is also run against a base copy with one context line altered: strict application must refuse it.

### 3.7 Mutants — `mutate_irq_level.sh` (scratch copies of the tree; never the repository)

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
| **ML11** (C2) | **the write-path re-set removed** (the next-CCK form), in the new machine | T-COP (non-zero off-level polls), L2, L4, L13, L14 (the immediate-read checks), `check_level_latch_text.sh` |
| ML12 | the write-path re-set removed in the Reference only | T-COP (`_ref`), L2/L4/L13/L14 (`_ref`), `check_level_latch_text.sh` (trees differ) |
| ML13 | the write-path re-set for EXTER dropped (PORTS kept), new machine | L5, L14 |

Equivalent mutants, if any, are named with the reason, as in the repository's other runners.

### 3.8 The amended assertions, where they live (A1.D6)

Edited by Gate 3, in place: `tests/machine/test_machine_interrupts.c` — order A of `test_edge_detection_in_both_orders` (rename to `test_level_latch_in_both_orders`; section title `:726`; header `:20`; messages `:684-686`, `:752-756`, `:786`): the three failing checks (`INTREQR` reads 0 after the write; "THE BIT STAYS CLEAR AND THE INTERRUPT IS LOST"; "the CPU runs straight past") become: the program's clear is undone **in the same colour clock** — `INTREQR` reads `$0008` after the write through the bus, the level is 2, and `am_machine_step` takes the handler — **without** deleting the order-B half, which stands unchanged. `tests/machine/test_disk_drive.c:866-875`: comment reworded to the new reason the ordering matters (a FLAG still set when the mask is written leaves `/IRQ` low, so EXTER is already set and re-set after the clear; the INDEX under test then cannot show the one-colour-clock latency); no assertion changes. Gate 3 edits on top of HEAD (the tree is clean: revision 1's remark about uncommitted edits in this file was stale, N1). **Message-only edits in the same file** (A1.D6; no assertion changes): `:691`, `:697`, `:721`, `:777`, `:820`, `:839-840` — "the edge detector's memory" → "the previous-level memory", "/IRQ falling edge" → "/IRQ asserted", "so the first event after a RESET is a genuine edge" → "so the machine is in its power-on state" — and, in `tests/machine/test_disk_drive.c`, the "edge block" words at `:870`, `:878`, `:903` → "PORTS/EXTER block".

**Measured at Gate 1** (scratch tree `b6941168` + the next-CCK patch, Release, `ctest` 205): 204 pass; `machine_interrupts` fails exactly the three checks above, nothing else; the 23 argument-free `tests/check_*.sh` scripts pass; with the **same-CCK** patch the same suite, built and run alone, fails the same three checks (Gate 1 `results.txt`). Gate 2 attempt 1 re-ran the next-CCK case on HEAD and reproduced it. `verify` (Debug) was not run at Gate 1: it is Gate 3's, and any further failure is listed in `docs/gate3_implementation_notes.md` with its disposition.

## 4. Gate 4 — acceptance

1. **`verify`**: 0 `[FAIL]`; the `[PASS]` count recorded against **R0526's 30,326** (the latest freeze; N1 — revision 1 said R0529's 30,250), plus the new rows; `check_reference_frozen.sh` (retargeted) among them.
2. **R0517 `acceptance.sh`** (`releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>`) on the committed tree, ε = 0 on the three titles: the `F`-lines PASS against `golden/`; `oracle frames` and `oracle progress` PASS; **two new-machine runs identical at every barrier** (`oracle barriers`), at 3,993,600 / 3,744,735 / 1,872,000 barriers — the counts are properties of the titles, unchanged by the rule.
3. **The Reference's goldens reproduced by the corrected exporter** (T-GOLD) and `git diff --exit-code -- golden/` clean; the Reference run **twice** gives identical rows (v1.3's cycle-level determinism requirement for a Reference-correcting release, Manifest §28.5/§31.4).
4. **T-BAR, T-HANG, T-LEVEL (both builds), T-CHAIN (both), T-COP (both), the structure checks, the mutants** all as §3 requires; the controls fail where stated.
5. **Cost.** The rule replaces a comparison of two scalars by a test of one bit — no work added. Per Francesco's standing ruling that a chipset change owes a measurement, one host before/after `refexport_new --profile` on *Capricorn One* is recorded against R0512's run-to-run noise; if inside it, no extra board run is requested (the sitting reads the `ratio` line at no extra cost).
6. **Images** rebuilt clean from the committed tree (no `-dirty`): the bench image (`r0530-bench`) and the hash image (`r0530-hash`), each `tools/check_rpi4_boot_image.sh` **40 PASS / 0 FAIL**; each prints its own name on the UART (standing rule).
7. The documents of A1's Consequences 7.

**Is a board sitting owed? Yes — a short one, joining the next batched sitting** (Manifest §32.3: "Bare-Metal Target Validation where applicable"; the board image's `am_chipset.c` changes, and the finding was the board's). Proposed content, on the bench image with `wbtest.adf` = a copy of the card's `card_wbtest_hang.adf`: (1) boot it — the Workbench screen is reached and stays (the host reaches the golden's quiescent frame from field 3,299); (2) one **write-then-reboot repeat** of R0529's sequence on the card's diskette — the reboot reaches Workbench instead of stopping at the AmigaDOS window. Reading the `ratio` line is free. This confirms R-WB1 closed on the board; the run sheet (Italian, with power, grounds, preconditions and the gesture for each, per his standing rule) is written at Gate 4, not here. **Freeze:** the host evidence closes the release's own criteria; R-WB1 closes at the freeze with the sitting's result, as R0529's freeze carried its board half. If Francesco prefers to freeze on host evidence and carry the board half as a row, that is his word (A1 Consequences 6).

## 5. Points put to Francesco (the explanations are in A1, "Points for Francesco")

1. **The re-assert timing — decided by the orchestrator on the Gate 2 reviewer's evidence: the same colour clock** (inside the INTREQ write; T-COP pins it), unless Francesco reverses it; the next colour clock stays Alternative 4 (A1.D2).
2. `irq_prev_*` kept (recommended) or removed with a hash-layout change (A1.D4).
3. `golden/` left byte-unchanged (recommended) or regenerated with a new identity line (A1.D5).
4. The reading of §2.3.1's condition ("shown wrong against the Authorized Technical Ground Truth") — **already decided by Francesco ("correggi il riferimento")**; ratification is a confirmation, now on the firmer ground of C1 (A1.D5), together with the reading of §2.3.2's "copy at the named commit" as the named commit plus its corrections.
5. The tag `frozen-reference-r0530` and its authorisation at Gate 5.
6. Whether the freeze waits for the board half (§4).
