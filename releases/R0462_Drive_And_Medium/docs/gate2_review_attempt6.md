> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-16, reviewing ADR-0061 draft revision 7 at `7468bed9`. Every finding and citation is kept.

## Gate 2 Architecture Review — attempt 6 (blind), ADR‑0061 draft revision 7 (R0462)

**Reviewed:** `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md` at `7468bed9`, against ADR‑0031 Amendment A1 revision 6 (RATIFIED 2026‑09‑16) in the same commit. I changed nothing in the repository; scratch dir `…/scratchpad/g2r462a6/` (unused — no simulation was needed this round).

**Model and effort, read from the settings files, not assumed:**
- This subagent runs on **Opus 5** (`claude-opus-5`), its own environment's report — the ordinary frontmatter default. The Machine Timing design‑phase override is closed (CLAUDE.md), so no Fable override applies and **no fallback occurred**.
- `/home/francesco/projects/Aminds/.claude/settings.json`: `permissions` only — **no `model`, no `effortLevel`**.
- `/home/francesco/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`, **no `effortLevel`**. That governs main sessions, not this subagent.
- **Effort is configured nowhere, so it is recorded as unknown** (same as attempts 1–5). Max effort cannot be asserted from the settings in force.

**Pinned sources re‑hashed, all matching:** WinUAE `disk.cpp` `9fa67318…`; vAmiga `DiskController.cpp` `a7007ec2…`, `DiskControllerEvents.cpp` `ab99e9a0…`, `FloppyDrive.cpp` `e30a593b…` (found under `…/scratchpad/r0462_g0/src/vamiga_db1d4e5a/Core/…`, not the `arch/` path the brief gave; both copies hash identically).

---

## Verdict: **PASS WITH CONDITIONS** (a recommendation for Francesco)

Both attempt‑5 blockers are genuinely repaired, and I could not break either repair. **No finding this round is blocking:** every citation new or changed in revision 7 carries its claim (§6.4 satisfied), and nothing in the ADR contradicts ratified A1 on substance. What remains is three conditions and five minors, all text‑level, applicable in place — and one of them is a *regression* introduced by revision 7's own repair.

The architecture itself has been stable since revision 4 and I re‑checked it against every boundary in force; it is sound. The release does **not** need to go back to Gate 0 or Gate 1.

---

## CONDITIONS

### A6‑C1: the only go/no‑go has no declared measurement configuration, and its blast radius omits what it needs

Francesco's option (b) settled the *form* of the criterion. It did not settle **where it is run**, and attempt 5's A5‑B1 item 5 (sequencing/ownership) survives unanswered.

- The criterion (`0061:456-457`): "RTF‑3, busy+output ≥ 1.15×, **with the drive tick live and a medium inserted**, against the frozen RTF‑3 workload."
- RTF‑3's workload is the **R‑PO +pacing stage** (`src/hal/rpi4/main.c:2022-2117`), whose one user is compiled **out of the Kickstart image** (`main.c:848`, `#ifndef AMINDS_KICKSTART`).
- The only insert site in the project is R0463's, in the **Kickstart** stage: ADR‑0059 D3, "`ks_on_start` (`main.c:945`), before `gov_prime()`" (`0059:212`). The HAL today has **no medium and no insert call** (`grep` over `src/hal/rpi4/*.c`: only `am_sha256.h` mentions "medium", in prose).
- So the R0462 Gate 4 reading requires a static `am_disk_medium_t` plus an insert in the **non‑Kickstart** image's R‑PO stage — a HAL `.c` change that **the Consequences blast radius does not list** (`0061:716-741`), with no named owner and no named image. Decision 7's "No HAL header changes" (`0061:860-861`) stays true, but the ADR nowhere says a HAL *source* change is needed.
- The same paragraph then says Gate 4 "reports the reading beside RTF‑3" (`0061:472-473`) — but `lead_min5_us` is a **Kickstart‑stage** instrument (its cited −8,535 µs comes from `releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log:45`). The two figures come from two different stages, in different images.

**Fix (one paragraph in D4.6, plus one blast‑radius bullet):** name the configuration — the R‑PO +pacing stage of the standard image, with a zero‑filled static `am_disk_medium_t` inserted before the stage (no SD card, no R0463), the drive tick live; say who adds it (R0462 Gate 3) and add "`src/hal/rpi4/main.c` gains a static medium and one insert call for the Gate 4 reading" to the blast radius; and state that the lead reading is the Kickstart stage's, read in the **same sitting**, not the same run. This keeps the criterion R0462's own and unblocked by R0463 — which is what "R0462 Gate 4" in the Register row (`0061:789`) currently asserts without support.

### A6‑C2: m‑4's repair regressed — four bullets revision 7 re‑indented now render wrong, two of them as code

Revision 7 changed Decision 2's Cost bullet from 6 spaces to **9** (`0061:817`). Under CommonMark/GFM, the containing `- **Alternatives:**` bullet (`:815`, indent 3) has its content column at 5; indent 9 is ≥ 5 + 4, i.e. an **indented code block**, and the continuation lines at indent 5 (`:818-819`) then close it and fold into "Alternatives". Revision 6's 6 spaces merely mis‑nested; 9 spaces is worse. (I could not run a renderer — no `pandoc`, no `python3-markdown` on this host — so I state the CommonMark rule and the measured indents, not a screenshot.)

The same defect hits the A5‑C1 repair itself:

| line | indent | containing content col | renders as |
|---|---|---|---|
| `0061:394` "What the emulators do" | 6 | 5 | nested under "The model's reading", not a sibling |
| `0061:407` "On the operative question the dissent is unanimous" | 10 | 5 | **indented code block** |
| `0061:817` Decision 2's "Cost" | 9 | 5 | **indented code block** |
| `0061:831` Decision 4's "Alternatives" | 6 | 5 | nested under "Why", not a sibling |

`:407` is the sentence written specifically so Francesco would see the dissent's true shape. **Fix:** set `:394`, `:817`, `:831` to indent 3 (siblings of the bullets they belong with) and `:407` to indent 5 (a continuation paragraph of its bullet).

### A6‑C3: the emulator table's admission split is right, but D4.3's own summary sentence still over‑reaches by one word

`0061:407-411` now says, correctly, that both emulators deliver *some* word in all three cases. But the sentence immediately before the table (`:396-399`) says rows 2–3 are "consulted and recorded here, **not admitted as evidence**" — and then `:408-411` uses rows 2–3's content ("repeated `$FF` bytes", "a repeated disk byte") to establish the practical scope, and `:418-420`'s "the emulators disagree with each other in two of the three cases" is *derived from the unadmitted rows*, as is Decision 4's Why (`:829-830`) and Cost (`:834-836`).

That is not a contradiction of ADR‑0060 S6 — a recorded, non‑admitted observation may legitimately motivate keeping an interpretation open under §6.5 — but the ADR should say so rather than leave the reader to reconcile "not admitted" with three later uses. **Fix:** one clause at `:418`: "…the emulators disagree with each other in two of the three cases (rows 2–3, recorded not admitted, are used here only to show that no emulator reading is safe to import, never to decide behaviour)."

---

## MINOR

- **m‑1 (new, stale status).** `0061:21` still calls A1 "**(R0464, proposed)**", twelve lines after `:9` records it RATIFIED. This is the one stale claim my sweep found inside the ADR. Fix: "(R0464, ratified 2026‑09‑16)".
- **m‑2 (m‑6 only partly applied).** D7.1(b) (`:601-606`) and D3.6 (`:318-321`) name only `test_disk_sense.c:384` as the `$38` site. The bulk of the changed assertions are the eight `SENSE_DF0` comparisons (`:180, 225, 266, 285, 287, 355, 420, 488`), whose macro is defined `#define SENSE_DF0 0x0Eu /* DF0 selected: CHNG* low, the rest high */` (`tests/machine/test_disk_sense.c:74`) — with a drive at cylinder 0 that comment is wrong (TK0\* is low too) and the value becomes `0x0A`; `:420` additionally asserts the cache `== 0xFBu`. Fix: name `SENSE_DF0` (`:74`) and `:420` beside `:384`. ("ADR‑0055 D5's **eleven** cases" is correct — `0055:250-280` lists eleven and the test prints "11 cases".)
- **m‑3 (m‑2 only partly applied).** D5.2 got the disarm qualifier (`:512-515`) but D7.1(d) (`:620-622`) still lists "a disarm" among cases that "each decodes its run", with no phase that exercises the run staying open. Fix: add "a disarm followed by a write armed ≤ 112 CCK later, whose run continues" to that list.
- **m‑4 (pre‑existing, never caught).** `0061:258-259` cites "**D4.5's** pre‑declared criterion"; D4.5 is FLAG (`:440`) and the criterion is D4.6. Present identically in revision 6, so not a regression — but wrong. Also `:454` still reads "**Criteria** (Gate 4)" where only one criterion survives.
- **m‑5 (release document, blast radius).** `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/R0462_Drive_And_Medium.md` is stale in two places the ADR contradicts: its Status block (`:123-137`) still reports "draft revision 2 / attempt 1 FAIL … Next: attempt 2", and `:165-167` says "this release therefore owes R0463 **four** things", where ADR‑0059 D10 (`0059:553-563`) and ADR‑0061 Context (`:56-62`) and D8 (`:668-675`) all say **six**. Fix both; `PLATFORM_INPUT_MILESTONE_STATE.md:52` is current and needs nothing.

---

## Claimed repair vs actual text (attempt 5's findings)

| id | claimed in `gate2_attempt5_disposition.md` | actual in revision 7 | status |
|---|---|---|---|
| **A5‑B1** | Option (b): RTF‑3 mean the only go/no‑go; worst case a Register residual; lead reported with its window, the −8,535 baseline and ADR‑0059 D3's stop placement | D4.6 `:458-473`, Register `:789` + `:790`, Decision 6 `:842-852` — all three consistent, no "≥ 0" criterion survives anywhere. Every supporting citation verified (below). Decision 7's "No HAL header changes" stands | **repaired**; the sequencing half of A5‑B1 item 5 survives → **A6‑C1** |
| **A5‑B2** | D4.2 now says the re‑arm runs check stored‑once, order and DSKBLK, **not** contiguity | `:379-383`. Checked against `fifo_rule_sweep_rev5.c:21-25, 100-107` (lost / order_bad / und / blk_bad / short2 / blk_before_store / stored_twice — no contiguity check) and `fifo_rule_sweep_rev4.c:32-34` (contiguity listed). The claim now matches both files exactly | **repaired, exactly** |
| **A5‑C1** | Unanimous on "does a read receive words"; content‑only disagreement; rows 2–3 recorded not admitted; Decision 4 corrected | `:394-417`, `:827-836`. Verified line by line against `disk.cpp:4209-4217, 4245-4277, 4299, 4310, 4646-4650, 4657-4660, 4666-4668`, `doreaddma` (`:4148-4179`, gated on `dma_enable`, which is 1 whenever WORDSYNC is clear, `:4511`), `DiskController.cpp:283-286, 383-406`, `FloppyDrive.cpp:799, 811-812`. The unanimity claim holds in all three cases | **applied**; framing note → **A6‑C3**, rendering → **A6‑C2** |
| m‑1 `wspan_last` in D3.1/D3.2 | applied | `:206` (field table), `:224` (reset row) | **applied** |
| m‑2 disarm qualifier | applied | `:512-515` — correct and consistent with A1 item 6 | **partly**: test list untouched → m‑3 |
| m‑3 one residual, two owners | owner R0462 in both | `0061:781` and `0031:958` both read R0462 | **applied** |
| m‑4 Decision 2 Cost indent | "indented as a bullet of the decision" | `:817` went 6 → **9** spaces | **REGRESSED** → A6‑C2 |
| m‑5 Alternative M's two routes | applied | `:705-709`, both routes, §6.5 and §14.2 | **applied** |
| m‑6 D7.1(b) re‑derived | applied | `:601-606` adds "re‑derived", `compose()` and the reason | **partly**: scope understated → m‑2 |
| m‑7 Status | applied | `:3-9`, no attempt‑pairing narration, A1 recorded ratified | **applied** (but `:21` missed → m‑1) |

---

## Citations new or changed in revision 7 — every one checked against the file it names

All carry their claim; **none fails §6.4.**

| citation | verified |
|---|---|
| `0052:184-190` | exact: "AVERAGE‑headroom necessary condition … recorded as a residual (owner: Platform Output track…)" — and it is a residual, not a gate, as claimed |
| `0059:221-225` | exact: stops "from the t = 65 s status onward"; `:225` "The window **[prime, t = 60 s]** never contains a stop" |
| `09-R0454a3b_boot4_ks_d8.log:45` | exact: `lead_min5_us=-8535` on line 45 |
| `main.c:895-907` | the paced‑field lead block, `am_audio_rpi4_field_lead` at `:904-906` |
| `am_audio_rs_window.h:66` | exact: `int32_t lead_min5_us; /* the smallest lead in the window */` |
| `fifo_rule_sweep_rev5_result.txt` / `rev4_result.txt` | both support what is now claimed of them, and only that |
| `0060:362`, `0060:347`, `0060:361` | exact (drive mechanics "**no**"; "only a convention with a hardware trigger"; G2b row) |
| ADR‑0027 A1.6(2) | `0027:721-734`, "chipset behaviour" — covers row 1 only, as the ADR now says |
| `FloppyDrive::read8` `:799`, `:811-812`; `DiskController.cpp:283-286`, `:343-346`, `:383-406`; `DiskControllerEvents.cpp:18-26`, `:46-47` | all exact at the pinned hashes |
| `disk.cpp:4299`, `:4310`, `:4657-4660`, `:4666-4668`, `:4646-4650`, `:107` | all exact |
| `paula_disk_data_path_g5.txt:289` | exact: the 2025‑08‑22 commit title |
| `test_disk_sense.c:124-127`, `:384` | exact (`compose()` = `am_machine_init` + ROM + `am_machine_reset`; `:384` asserts `$38`) |
| `am_chipset.c:3272-3273`, `:5568-5600`; `am_bus.c:96-98`; `am_timing.h:58` (3,546,895 Hz ⇒ "about 3.5 million") | all exact |

---

## Blast‑radius sweep (the words you asked for)

- **"contiguous"/"contiguity":** live claims now at `0061:380-382` (qualified, correct), `:495` (the run's definition — a different sense, fine), `:611` (a test's expectation, fine); `0031:647`, `:753`, `:879` are **ratified A1** text stating contiguity unqualified in its steady‑state paragraph — A1 read whole is consistent, because its own Register row discloses the re‑arm gaps, but **R0464's Gate 5 annotation should carry ADR‑0061's qualifier**, so the two documents do not read differently in isolation. Everything else is history (earlier reviews/dispositions) or unrelated (`am_chipset.c`, RKRM source text).
- **"lead"/`lead_min5`:** in ADR‑0061 only at `:465-469`, `:790`, `:847` — all in the reported‑not‑gated sense. **No "≥ 0" criterion survives** anywhere in the ADR, the release document, the dispositions or the state file.
- **"criterion":** every live occurrence is singular and means the RTF‑3 mean, except `:454`'s plural heading (m‑4).
- **`AMINDS_ENGINE_PROFILE`:** zero occurrences in ADR‑0061; only in attempt‑3/4 history documents, where it belongs.
- **`PLATFORM_INPUT_MILESTONE_STATE.md:52`** records Francesco's option (b), revision 7 and "Next: attempt 6" correctly — no stale claim.

---

## Consistency with ratified A1 revision 6 (whole ADR, not only the changed parts)

Checked and **consistent**: the boundary queries (`am_chipset_disk_input` / `_output` as a `const` query / `_write_state`) at `0061:340`, `:438-439` against A1 item 6; the 112‑CCK controller clock and its keep‑phase rule against `0061:357-360`, `:380-383`; run ends against A1 item 6's "usual, not rare" (≈ 94 %) at `0061:507`; `pending` ignoring read words against A1's "`pending` equals `writing`; read words are never pending" at `0061:552-553`; the equal‑period invariant registered on both sides (`0061:788`, `0031:961`); the disclosure row's owner now R0462 in both. Writes‑quiet's predicate (`0061:549-553`) is equivalent to A1's `writing`, and A1's own bench‑posture note ("an armed write keeps `writing` = 1 … keeps ADR‑0061's writes‑quiet false") is consistent with it. **The only A1‑related defect is the stale word "proposed" at `0061:21`** (m‑1).

---

## What is right and should survive

- **The A5‑B2 repair.** The sweep sentence is now precisely what the two files check, and nothing more.
- **Francesco's option (b), correctly stated in all three places** — D4.6, the Register (criterion row plus residual row with owner *and* a concrete trigger), and Decision 6 — with the reasons the lead instrument cannot gate stated honestly rather than dropped.
- **The per‑case emulator table and its new admission split.** Exact, pinned, and now graded correctly: row 1 admitted (Paula‑side), rows 2–3 recorded.
- **The unanimity framing.** "Both emulators deliver *some* word" is the operative question, and it is true in all three cases — I verified it down to `doreaddma`'s gate.
- **Unchanged and still sound:** D1's caller‑owned medium with ADR‑0016 B1 answered for removable media only; D3's placement in `am_machine_t` with a bus wiring pointer (§14.2, §15.6, §16.3 all respected — the drive reaches no chip internals, the chipset reads no drive field, the sense value crosses as a value with the `$38` bench default); the DRESB reset table field by field; the ESYNC step argument; D5.3's cyclic whole‑sector decoder and the seam after `wspan_last`; D8's mapping to ADR‑0059 D10; the independent‑vector and independent‑read‑back plan; I‑DM5 as an interpretation resting on §6.5 with a hardware trigger.

**Priority order (§7.3):** unchanged from attempt 5 — Historical Fidelity leads (AHRM/RKRM primary, emulators hypothesis‑grade and now correctly bounded), Architectural Correctness second (no boundary breached), and Performance sits last where it belongs: the cost criterion is a declared gate with a named fallback, not a design driver. **No new ADR is required beyond ADR‑0061 itself**, which satisfies §7.5/§30.7 in full (problem, alternatives A–M, chosen solution, consequences, future implications). **Nothing sends this release back to Gate 0 or Gate 1** — A6‑C1 is a Gate 4 configuration sentence inside the ADR, not a scope or specification change.

---

## Readiness and the minimum that remains

**The ADR is ready for ratification once A6‑C1, A6‑C2 and A6‑C3 are applied**, plus the five minors. All are edits to existing sentences; none changes a decision, and none needs new evidence. In my judgement **a seventh blind attempt is not warranted** — the remaining items are checkable by reading the diff, which is the same standard R0464's A1 was ratified under (attempt 5 PASS WITH CONDITIONS, conditions applied, no re‑review). That call is yours.

One thing worth your attention when you read it: **A6‑C1 is the second time this criterion has come back.** Attempts 4, 5 and now 6 have each found a different half of it under‑specified, while the architecture underneath has not moved since revision 4. The pattern says the cost gate is the part of this ADR written furthest from the code that must run it — worth one careful read before you ratify, rather than a third repair round.

## Gate 3 model

**Opus**, per Gate Model Policy rule 13: a new machine component with its own reset mapping, a new bus wiring pointer, an MFM encoder/decoder and a cyclic whole‑sector decode. Fable is not needed unless you want primary‑adjacent evidence on I‑DM5 (what Paula assembles from an undriven read line) — that is one question, and `gate-deep-investigation` is the right instrument for it, not a whole Gate.

**Final approval rests with Francesco.** This is a recommendation, not a gate‑pass.

---

**Files**
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md`
- `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/R0462_Drive_And_Medium.md`
- `/home/francesco/projects/Aminds/releases/R0462_Drive_And_Medium/docs/gate2_attempt5_disposition.md`
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev5.c`
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev4.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/am_audio_rs_window.h`
- `/home/francesco/projects/Aminds/tests/machine/test_disk_sense.c`
- `/home/francesco/projects/Aminds/releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log`
