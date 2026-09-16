# ADR-0026 Amendment A1 — Gate 2 attempt 1, disposition of every finding

**Review:** blind, `gate-architecture-review` on Opus 5 at Max effort, against
commit `f073511d`. Verdict **FAIL**, three blockers and eight conditions plus
five minors. Reproduced verbatim in `gate2_review_attempt1.md`.

**Every finding was verified by the orchestrating session against the sources
and the code before being accepted. All were valid. None was rejected.**

**What the reviewer confirmed, and it is the part that matters:** it
re-implemented four spellings of the fetch stop itself, swept the **full raw
register range** (not the masked grid this session's checker used), and found
the diagnosis and the arithmetic correct — 552 differing windows on the masked
grid, all hires, all +1 word, all span ≡ 4 mod 8, no lores window anywhere, all
six AHRM figures kept. It viewed the three PNGs itself. **The rule survived;
this document did not.**

Two of the three blockers are against the session's own work rather than
against the rule.

---

## Blockers

| id | finding | session's verification | disposition |
|---|---|---|---|
| **B-1** | A1.3.5 claims three of NF-1's four supporting arguments "survive intact", but answers NF-1's **second** argument about **DDFSTRT's** H3 when NF-1 raised **DDFSTOP's**. Under the amendment DDFSTOP's H3 stops affecting the word count at DDFSTRT `$3C` | **Confirmed.** `node0092` prints `Bits 7-2 - pixel position H8-H3 (bit H3 only respected in Hires Mode.)` **twice** — `:100` under DDFSTRT and `:110` under DDFSTOP — and `gate2_review_attempt2.md:84` does raise DDFSTOP. At `$3C`, `$D0` and `$D4` both give 40 under the amendment, 39 and 40 today | **Repaired by argument, not by denial.** A1.3.5 rewritten: the tension is stated; it is shown **not removable** (`$3C/$D4` = 40 is printed, so keeping DDFSTOP's H3 operative at `$3C` *forces* `$3C/$D0` ≠ 40, i.e. the shear); the narrowing taken — *respected in the mask* ≠ *changes the count* — is named as an interpretation and **folded into I-8** with its own row and trigger |
| **B-2** | §6.4: all three WinUAE anchors point into a commit that is not the pinned one, and the quoted formula is absent from the pinned file | **Confirmed by reading both checkouts.** In `975a167c`, line 10437 is **empty** and `:9300-9360` is blitter register handling. The cited lines are `d9a702b5`'s, where `:10437` computes `l->bpllen` — a stored-bitplane-data length, not the stop rule | **Repaired by re-anchoring inside the pinned commit**, every line read there: `:1761` `fetchunits[] = { 8,8,8,0, … }`; **`:1983` `starting_last_block_at = (fetch_cycle_at_stop + fetchunit - 1) & ~(fetchunit - 1)` — the stop rounded UP to the fetch-unit grid, which is this amendment's own rule reached independently**; `:1976` the wrapped branch; `:1864` `HARD_DDF_STOP 0xd8`. The §6.4 failure is recorded in place rather than silently fixed: a citation that does not carry its claim is blocking whether or not the substance survives, and here it survives |
| **B-3** | The blast radius is incomplete: the test's own DDF oracle implements the superseded rule and is not declared | **Confirmed.** `ddf_units` (`:270-285`) transcribes today's rule deliberately (`:51`: *"A test that took its expectation from `am_chipset.c` would prove nothing"*), and group 5 checks the figure against it at `:962`. Changing `:949` alone makes group 5 **fail**. `ddf_end` (`:288-296`) feeds groups 1 and 3 at `:490` and `:734` | **Repaired.** A1.5 and the Gate 0 record now list all five places: `:949`, `ddf_units`, its header comment `:244-254`, the file description `:46-51`, and `ddf_end` |

## Conditions

| id | finding | session's verification | disposition |
|---|---|---|---|
| **C-1** | A1.2's sentence, read literally, rounds an **inverted** hires window into validity, against CC-15 | **Confirmed by arithmetic**: DDFSTRT `$3C`, DDFSTOP `$38` → span −4, ⌈−4/8⌉×8 = 0, rounded stop = `$3C` ≥ start. The measurement was safe only because the scratch patch sits after the CC-15 early return | **Applied.** A1.2 now opens *"In a window still valid after the clamp (CC-15's inverted case returns first and is untouched)"*, and the new full-range check demonstrates `$3C/$38`, `$40/$38` and `$D0/$38` reading 0 under both rules |
| **C-2** | A1.5's cost figure is wrong except at BPU ≥ 4, and A1.8(3) repeats it | **Confirmed on the code.** `bpl_claimed = 1` sits inside the per-plane loop and only on an actual fetch (`am_chipset.c:4200`) | **Applied.** A1.5 and A1.8(3) now read **`min(BPU, 4)`**, with **+2 at Kickstart's own BPU = 2** called out. The Gate 0 record is corrected the same way |
| **C-3** | Two of the "six printed figures" are derived, not printed | **Confirmed.** node0089 prints `DDFSTRT = $0030` and *"DDFSTOP remains unchanged"* and **no count** (zero occurrences of "21"); node008C prints neither register value nor number, only *"one extra word … 16 pixels before"* | **Applied.** A1.3.3's table relabels both rows. The distinction matters precisely because the argument turns on what the source prints |
| **C-4** | The corpus sweep could not have found what it was run to exclude: the AHRM writes `$003C`, the sweep searched `$3C` | **Confirmed, and it was the session's own sweep.** Re-run as `\$0*3C`/`\$0*D0`: **three** nodes match, all read, conclusion unchanged | **Applied** in the Gate 0 record, with the corrected sweep and the three nodes' dispositions |
| **C-5** | The record's "cannot discriminate" reason is arithmetically false | **Confirmed: `$D4 − $38 = 156 ≡ 4 mod 8`, not 0.** The session's own sentence | **Applied**, and the replacement is stronger: the scroll pair *is* in the discriminating class and still agrees, because its rounded stop lands exactly on the `$D8` clamp |
| **C-6** | The adopted form's equivalence is asserted; the committed checker implements only the block form, over the masked grid | **Confirmed** by reading `ddf_rule_check.c` | **Applied.** `docs/analysis/rule_equivalence_full_range.py` implements four spellings over the **full raw range 0..255 × 0..255**: **0 divergences**; 11,040 differing raw windows against today, 0 lores, 0 not +1, 0 with span ≠ 4 mod 8 |
| **C-7** | I-8's rows name no destination file | **Confirmed**: CC-14/CC-15/CC-16/SRC-1 live in two **closed** state files; the active register is `PLATFORM_INPUT_MILESTONE_STATE.md` | **Applied** in A1.7 |
| **C-8** | §24.2 is not invoked for a redefinition of validated behaviour | **Confirmed**: ADR-0026's own Amends block declares its redefinitions under §24.2; A1's did not | **Applied** in the Amends line |

## Minors

| id | disposition |
|---|---|
| **m-1** | **Applied.** A1.3.7 now pins the secondary evidence by hash — ROM `ee05862d…c113ca53`, diskette `921ccb7e…ad6dc4c5`, both read in place and never copied |
| **m-2** | **Applied, by withdrawing the appeal.** The first Gate 2's blocker concerned **`$3C/$D4`**, a pair the AHRM *does* print; it is not precedent for changing an unprinted window. Verified at `gate2_review_attempt1.md:13-16`, `:28` |
| **m-3** | **Applied.** A1.6b, Future implications, added |
| **m-4** | **Applied.** A1.5 declares comparability: at BPU 2 the Kickstart workload gains ~512 fetches per frame; and a sweep finds **no DDF literal in `src/hal/`**, so the RTF-3 stage is unaffected |
| **m-5** | **Applied**, folded into B-2's repair: the `d9a702b5` line is a stored-bitplane length, not "the summary formula" |

## The reviewer's two notes in the amendment's favour, both carried

- **The `$D8` guard keeps a ratified property of Decision 2 true** — because
  rounding is suppressed past `$D8`, `end ≤ $DC` always, so D2's "the clamp ends
  every window by `$DB` in hires" and its line-wrap backstop survive. **Added to
  A1.7**, as the reviewer suggested: it is the clause that keeps D2 true.
- The source reasoning was judged honest on its central move. The three places
  it fell short were B-1, C-3 and C-5, and all three are repaired above.

## The session's own errors in this round, recorded

Two of the three blockers and four of the eight conditions are defects in
artifacts the session wrote, not in the rule: a citation to the wrong checkout
(§6.4, blocking on its own terms), an incomplete blast radius, a primary-source
tension denied rather than argued, a false arithmetic claim, a sweep whose
spelling could not match the corpus, and an equivalence asserted without the
check that would show it. The pattern is the one this project keeps recording —
**claims written furthest from the artifact that must satisfy them**.
