# ADR-0068 Amendment A2 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent, run on Sonnet 5.5 by explicit
override, blind, on 2026-10-04 against the amendment at `054648fb`. Recorded
verbatim below (extracted from the subagent's own final message, not retyped),
followed by the dispositions.

---

# Gate 2 — Architecture Review, attempt 1: Amendment A2 to ADR-0068 (R0525), blind

**Model and effort.** Sonnet 5.5, by the invoking override. Neither `/home/francesco/projects/Aminds/.claude/settings.json` nor `~/.claude/settings.json` sets an effort level for Sonnet. The only `effortLevel` anywhere is `high` under `claude-opus-5-5`, which is not in force here. Effort is therefore the platform default and not observable from the files. The Machine Timing override is closed and does not apply.

**Verdict: PASS WITH CONDITIONS (C1–C7), none blocking. This is a recommendation for Francesco's approval, not a gate-pass.** Nothing was edited.

## Does A2 change an observation, a timing or a visible outcome?

- **Guest and machine:** no. `src/machine/` is untouched, and no machine time passes in any host stop (ADR-0059 A2-W3).
- **User:** yes, in two narrow post-card-failure corners.
  - A swap can be refused, with a `[R0479] WARNING` line, where today's would proceed.
  - Which swap proceeds after a card failure depends on the retry phase.
  - A2 words both as "host side, not visible".
- **Verdict on the form of the change:** an amendment suffices, provided C1 and C2 remove or honestly name those corners and C3 is settled. If Francesco reads Manifest §15.6 strictly (C3), the lend protocol fails. The conforming design is then the host-owned spare buffer. That changes a failure outcome and would be a numbered ADR-0071, with Opus warranted.

## What I verified

- **Citations (§6.4):** I checked about 60 line citations and the 13 quoted ADR sentences against the tree. They carry their claims and the quotes are exact.
  - Checked: Manifest 1970/1971/1976, ADR-0059 A2.3(3) and A3.2(1), ADR-0061 `:611-613` and `:834`, ADR-0063 D3, ADR-0069 D4 and Register, ADR-0070 `:248-250`, `main.c`, `am_drive.c`, `am_storage_rpi4.c`, `guest.c`, the file hashes and the empty `git diff 833de0eb`.
  - One inexact quote: `adr_0068_a2.md:7` quotes the Roadmap as "observes nothing outside rule (a)-(d)". The text at Roadmap line 298 reads "observes nothing outside Manifest §17.3's rule (a)–(d)". Nit.
- **Exporter fix (item 4):** correct. I re-ran X1 on a scratch build: the new-machine build prints `3797d441e27a5c7f` and `ef63c0d64f8599bb` for both the original and the patched exporter. The goldens hold 0 `E` lines, `acceptance.sh` passes no `--script`, and no tree test has a second insert. I did not re-run the Reference build or the 12,800-field SotA run.
- **Persistence cases constructed:**
  - Card failure then retry, a refused swap with the same diskette re-inserted, a failed load (`g.loaded=0` and the zeroed buffer, nothing published while lent), and a load that succeeds with a refused insert.
  - /KBRST ending the run at `am_drive.c:657` before publish, which runs last as today, and a decode at the eject (`eject` publishes before it lends).
  - A power cut, which has the same cut points as today.
  - **No lost or mis-ordered committed sector found.**
  - Alignment is not an issue: the SD write assembles words byte-wise (`am_sd_rpi4.c:~1000`).
- **Ownership (item 5):** one writer per word holds, and the hand-off is in today's order (`main.c:2620` becomes publish then persist). One further gap is in C3.

## Conditions

**C1 — The revert corner (item 3). Design it away, or ratify it under its true name.**
- *The defect:* `pending = pub_gen != card_gen` (`adr_0068_a2.md:38`) drops today's predicate "live differs from the card's shadow" (`main.c:2305`). A pending sector that the guest restores to the card's content is rewritten. While the card still fails, the swap is refused, with the WARNING line, where today's proceeds (`:82`).
- *Why design it away:* a cheap exact fix exists. Keep `pub_gen`/`card_gen` as the candidate set and add a host-owned `card_img[901,120]`. Write a candidate only if `mirror[s] != card_img[s]`. On success copy it to `card_img` and set `card_gen`. On equal content set `card_gen` without a write.
  - This is exactly today's predicate, since mirror equals live at the boundary.
  - It costs +880 KB `.bss` (the project already accepted the same for the shadow, `main.c:1578`), one 512-byte compare per candidate, and one copy in the swap's stop.
  - It removes the T-DIFF-C carve-out (`spec:417-419`). A harness with a carve-out is weaker evidence for the non-negotiable.
- *If Francesco keeps it instead:* record this alternative in §Alternatives, where it is absent. Reword `:177` and `:82` so the swap refusal is named as a user-visible outcome, not "host side".
- *Either way:* ADR-0059 A3.2(6)'s "restated unchanged" (`:114`) is then true only in the first case.

**C2 — A third, undisclosed divergence from today's code.**
- HEAD retries whenever `generation` moves (`main.c:2336`). The spec's `persist` returns early when `card_seq == pub_seq` (`spec:88`), and `pub_seq` bumps only on a net change (`spec:83`, T-U3, V16).
- A generation move with no net change while a retry is pending (T-DIFF's `edit_and_restore` after `card_fail`) makes HEAD retry and the new code not.
- That is a retry outcome and a swap-refusal outcome, so T-DIFF's "everything required equal" (`spec:417`) fails on random seeds.
- *Fix:* make `publish` bump `pub_seq` on any generation move, and adjust T-U3, T-G5 and V16. Or disclose and equalise it.
- *Also state:* the phase change affects which swap proceeds after a card failure (the swap's `persist` retries only at `field_no%50==0`).
- *G3 understates today's guarantee:* G3 (`:64`) omits that a failed run is also retried at every commit boundary.

**C3 — Manifest §15.6 is never cited or reconciled.** The text is: "the drive and its medium … written only in its context", and the host-facing halves "read only what the bus process publishes … and publish only their inputs".
- A2.D1 lets the host half write the lent medium buffer. That is an ownership transfer, defensible as "no drive holds it".
- The reading must be stated and put to Francesco as a decision. It is his reading of his own Manifest, and the Manifest wins (§11.1). It also bears on Decision 1: a strict reading forces the second buffer.
- *Related note:* the load-then-insert pair (`card_gen` and `pub_gen` zeroed by different halves, I3) is a documented, T-U5-tested coupling and not enforced by the check. That is acceptable under §16.3 if kept in R-IC-OBS-X(h), as it is.

**C4 — §28.3 and ADR-0069 Decision 2.**
- Decision 2 (`0069:526-530`) says folding R-0069-M2 into another release "would need your explicit approval". The release document settles it "for the orchestrator" (`R0525_Disk_Image_IO.md:105`).
- Add it to "Decisions for Francesco" as a fourth item. The 14-line split-off option stays open.

**C5 — Amends completeness and consistency.**
- ADR-0059 A2.3(5) (`0059:1364`: "compared the medium against the card's shadow") is changed by the design but not annotated or restated. `0059:1405` (the shadow's `.bss` cost) is also affected.
- Add a precedence sentence: G1–G8 index ADR-0059 A2.3/A3.2, which stay authoritative. Today they are a second source of truth (C2 shows G3 has already diverged).
- Fix the Roadmap quote.

**C6 — Register.**
- No row exists for the disclosed differences (phase, revert corner) with owner and reopening trigger.
- The new retry and refusal code has no board evidence (`spec:488`, "disclosed limit"). That limit needs an owner and a trigger, for example the first sitting with `wt_failures>0`.

**C7 — Evidence timing.** A1's Gate 0 ran a scratch differential before ratification (0 divergences in about 3M boundaries). A2's did not, and reading alone has already produced three divergences (two disclosed, one mine).
- Either run a scratch prototype before Francesco ratifies, or state in A2 that "same bytes at the same boundaries" is a Gate 3 acceptance obligation.
- Any T-DIFF divergence outside the ratified list must then stop Gate 3 and return to Gate 1/2, not be "fixed in code".

## Notes (non-binding)

- **N1 (check):** nothing pins `ks_persist`'s second argument to `g_ks_field_no`, and `g_machine` is nameable throughout `main.c`. An O3 regression, passing `g_machine.timing.frame`, would not be caught by D01–D59. Add a pin and a mutant.
- **N2 (sitting):** Part B waits at least 5 s after the write (`spec:482-484`) but credits the eject-decode path. Add a swap straight after a write to exercise G4(i) on the board, or drop the claim.
- **N3:** the 0.82 s swap stop is a composite of boot-load, insert and write proxies. No recorded swap `stop=` exists.
- **N4:** `uint32 g_ks_field_no` wraps after about 2.7 years and shifts the cadence phase once, harmlessly.
- **N5:** the check's gaps are honestly listed (`spec:324`, §4.5). Rows (10)–(15) read as implementable.
- **N6 (§7.3):** priority order is respected. Fidelity and determinism are untouched, correctness improves, and per-boundary cost is about nil.

Files: `/home/francesco/projects/Aminds/releases/R0525_Disk_Image_IO/docs/adr_0068_a2.md`, `/home/francesco/projects/Aminds/releases/R0525_Disk_Image_IO/specs/disk_io.md`, `/home/francesco/projects/Aminds/releases/R0525_Disk_Image_IO/R0525_Disk_Image_IO.md`.

---

## Dispositions

Applied in **A2 revision 2, 2026-10-04** (`docs/adr_0068_a2.md`, `specs/disk_io.md`, the release document). Decided by the orchestrator; every line citation added was opened.

- **C1 — applied, by design.** A host-owned `card_img` (901,120 B, the card's content as last written or loaded) is added; a candidate (`pub_gen != card_gen`) is written only if `mirror[s] != card_img[s]`; an accepted run is copied into `card_img` and advances `card_gen`; equal content advances `card_gen` without a write; the load seeds `card_img`. This is today's predicate exactly (spec §1.4 I8), so the redundant write and the swap refused where today's proceeds disappear, ADR-0059 A3.2 (6)'s "unchanged" is true, and T-DIFF-C's carve-out is gone (the schedule now includes restorations to the card's content). **`.bss` read, not estimated:** +915,200 bytes over today's; R0524's images 3,564,904 (bench) and 4,089,640 (hash) become 4,480,104 and 5,004,840 against the boot check's 8,388,608 bound (`check_rpi4_boot_image.sh:146`); `_stack_top` 5,906,784 and 6,454,816 against `0x10000000` (`:174`); `kernel8.img` does not grow (NOLOAD). The board image affords it.
- **C2 — applied, equalised.** `publish` bumps `pub_seq` on any generation move, as HEAD retries whenever `generation` moves (`main.c:2336`); T-U3, T-G3 (now with the no-net-change retry), T-G5, V16 adjusted; G3 now says a failed run is retried at every commit boundary and on the cadence. The harness requires everything equal with no carve-out. The retry **phase** is now equalised by publication: the machine half copies `timing.frame` into a published `pub_frame` at every publish step and `persist` keys its `% 50` cadence on it, so the cadence is today's exactly, /KBRST's rewind included, and no difference from today's code remains (A2.D4; the earlier driver-count form and its register row R-IC-DISKPHASE are withdrawn).
- **C3 — applied as text and a decision.** Manifest §15.6 (`:1843`) cited in Context 9; the lending reading stated in A2.D1 (an eject-to-insert ownership transfer at the barrier, not a host write to the drive's medium); the strict reading's consequence stated (a host-owned spare, +901,120 B, one more copy, the lend protocol replaced); put to Francesco as Decision 3, recommending the lending reading. One correction to the framing: the spare-buffer design **can** keep today's failure outcome (a failed load zeroes the spare, the drive stays empty); the changed outcome and the numbered ADR-0071 you expected belong to the variant that leaves the outgoing diskette inserted, and A2 says it does not settle which, because it adopts neither. The I3 coupling stays in R-IC-OBS-X (h).
- **C4 — applied.** Decision 4: folding R-0069-M2 needs his explicit approval (`0069:526-530`); recommendation fold; the alternative (a release of its own, same patch) stated; the register row is conditional on it.
- **C5 — applied.** ADR-0059 A2.3 (5) (`0059:1359-1365`) and A2.6 (`:1401-1406`) quoted and annotated (Amends 10, 11), A2.3 (3)'s annotation now splits the shadow into mirror and `card_img`; the precedence sentence added to A2.D6 (G1–G8 index ADR-0059 A2.3/A3.2, which stay authoritative); the Roadmap quote corrected (`Aminds_Strategic_Roadmap_v2.1.md:298`).
- **C6 — applied.** R-IC-DISKBOARD (no board evidence for the retry and refusal code; owner the milestone; trigger the first sitting with `wt_failures>0`). C1, C2 and the published frame removed every difference from today's code, so no difference row exists.
- **C7 — applied, before ratification.** `docs/gate1_scratch/`: HEAD's `ks_write_through_arm`, `ks_sector_differs`, `ks_write_through` and `ks_disk_swap` extracted verbatim from `main.c` (sha256 `ffbaa92a…`) against a transcription of the revision-2 unit and driver, in a model harness (fake card and drive with the real storage unit's semantics), 400 seeds of 3,000 operations plus an epilogue: **0 divergent seeds of 400, 2,815,623 boundaries compared, on the real phase** — device writes (LBA, count, bytes, order), loads, prints, card digest after every boundary, swap outcomes and counters. On the real phase (HEAD reads the machine's frame, /KBRST rewinds it, nothing fed) the published-frame design diverges in no seed. Seeded variants of the transcription diverge (Revision 1's predicate 374 of 400; Revision 1's `pub_seq` rule 378; a driver-count cadence 398). It is the model's evidence, **not** T-DIFF's: A2.D6 and the specification now state that "same device writes at the same boundaries" is a Gate 3 acceptance obligation and that any divergence returns the release to Gate 1 and Gate 2.
- **N1 — applied:** R10 (j) pins `ks_persist`'s cadence input — with the published frame it is no argument at all: the call text `am_disk_io_persist(&g_disk_io)`, no machine object in `ks_persist`, no driver field count in `main.c` — with mutants D61 (the `g_machine.timing.frame` regression) and D62 (a driver count reintroduced); the check now has 62 mutants. **N2 — applied:** Part B step 1b, a swap straight after a write, with the capture's reading rule. **N3–N6 — noted, no change** (N3's composite stop stays disclosed; the second copy is added to it; N4 harmless; N5 and N6 no action).
