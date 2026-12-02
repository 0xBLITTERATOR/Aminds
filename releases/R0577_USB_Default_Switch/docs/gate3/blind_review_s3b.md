# Blind review s3b: the narrow re-review of read_s3.py, inject_s3.py and the S3 run sheet after blind_review_s3 (R0577, before the sitting)

Worktree `/home/francesco/aminds-build/r0577-gate0-wt`, HEAD `b65acb69`. I read these files:
- `read_s3.py` sha256 ba5189727bcbdaebec7f95359968299e59f07a42153efe7d61be8e20209819cd;
- `inject_s3.py` ef1006b2464a991822a0a001ded21935464fbb1e1f2bca43fe489d9efc2f4821;
- the diff `13ada1ef..HEAD` of `tests/target` and `docs/gate3/run_sheet.txt`;
- `docs/gate3/blind_review_s3.md` and `response_s3.md`;
- `specs/usb_default_switch.md` DS-10.1..10.10, DS-11 and the coordinator's dated note 19.5.

How I worked:
- Every run used `python3 -I -B`.
- The board logs were read in place and never copied. The reviewer's `real1.py` rewrites the banner in memory only.
- I wrote nothing in the repository except this file.

Scratch, with the first reviewer's probes copied before any change: `/tmp/claude-1000/-home-francesco/8d703c65-af07-4c63-9210-3497afbd4964/scratchpad/s3r2/`.
- `adv1.py`..`adv6.py`, `real1.py`: the first reviewer's probes, unchanged.
- `p1.py`..`p5.py`: my probes. `p3.py` and `p5.py` run the full CLI.
- `proof/`: the "COME LEGGO I LOG" re-run.

## Summary

- **The runs:**
  - `--selftest` exits 0. It classifies 279 of 279 as declared. R0576's injections through the reader give 48/41/0, R0574's give 106/62/0.
  - `inject_s3.py --table` exits 0: 279 of 279, no WRONG or CRASH row.
  - `--qtext` gives T-QTEXT PASS, exit 0.
- **The first review's findings:** all fourteen are fixed as `response_s3.md` claims (the three MAJORs, the six MINORs, the four NITs and the closing remark). Each was re-run with the first reviewer's probe (table below).
- **The CLI:** I found no crash on any verdict class.
- **The sheet:** its command block runs as pasted.
- **New findings:** one MAJOR, one MINOR and three NITs. All of them sit around the new BOOT-NOT-COMPLETED holds (D12) and the sheet's wording. No new path makes a broken board read PASS or a healthy board read FAIL. The MAJOR makes a broken board read INVALID where the spec, after note 19.5 (3), says FAIL.

**Overall: PASS WITH CONDITIONS.** The condition is MAJOR-1: fix it before the sitting, or have the coordinator record it as an accepted residual risk.

## (1) The first review's findings: re-run

| finding | probe (first reviewer's) | now | fixed? |
|---|---|---|---|
| MAJOR-1 rule L on 0 windows | adv2 A1, A1b | INVALID RULE-L-SHORT, "RULE-L 0 windows"; HP1 NOT-REACHED. Three windows reads INVALID; three windows with a violation reads FAIL RULE-L | yes |
| MAJOR-2 DF1 swap not judged | adv2 A2 | FAIL MENU-REFUSED, row "eject NO, load NO, insert NO" | yes |
| MAJOR-3 a short capture reads FAIL | adv2 A3 / A3b / A3c | A3: INVALID BOOT-NOT-COMPLETED with MENU-NO-CHOICE held. A3b and A3c: INVALID LOG-NOT-DRAINED, with "RULE-L NOT COMPUTED" printed | yes for the menu rows; R0574's own rows: see MAJOR-1 below |
| MINOR-1 held by name | adv6 C1, adv5 C1/C2 | C1 with d skipped reads FAIL MENU-NO-CHOICE; C2 reads FAIL (IPX2, PX-MOUNT live) | yes |
| MINOR-2 HP5 on an unread boot 2 | adv5 C3; the CLI on the real logs | NOT-REACHED "(INVALID REBOOTED)" / "(INVALID WRONG-IMAGE)" | yes |
| MINOR-3 [BF] damage above the last user line | adv4 B1 | PASS "DAMAGED at [BF] 16000 ... meets the coverage" | yes |
| MINOR-4 DF0 refused / not inserted | adv2 A4, A5 | FAIL MENU-REFUSED (both) | yes |
| MINOR-5 the sheet's block | re-proof below | runs as pasted | yes |
| MINOR-6 host shortfall blamed on core 3 | adv4 B3 | FAIL ORACLE-HOST-SHORT, no phase, HP3/HP4 NOT-REACHED | yes |
| N1 dirty-build PASS | adv4 B2 | INVALID ORACLE-NOT-ADMISSIBLE | yes |
| N2 stale .cmp.out | adv4 B6 | PASS plus an INFORMATION line "names no capture", n against the [BH] count. This is the disposition, not a check | yes (as disposed) |
| N3, N4, the D4/G3-3 texts | the sheet: lines 26-27, 93, 185, 223-228 | worded as the response says. `/home/francesco/Amiga_Floppy/r0577/` now exists, empty | yes |
| the crash in `hypotheses()` | the CLI with q3 no, q5 no, MENU-NO-CHOICE (`p3.py`, `p5.py`) | verdicts printed, no Traceback | yes |

The real logs, read in place:
- **The CLI on three pairs** exits 3 with S3 VERDICT INVALID: `--f r0576_s4_f --h r0574_s3b_p`, `--f r0574_s3b_f --h r0574_s3b_p`, and the two swapped. Both boots read WRONG-IMAGE. HP1-HP7 are NOT-REACHED and HP5 is no longer CONFIRMED.
- **`real1.py` on r0576_s4_f:**
  - RULE-L reads 14 windows, 0 violated.
  - Its two real DF0 swaps (Wb13_1.adf, Bubble Bobble.adf) anchor as e and f with **no** MENU-REFUSED, so D10 does not misread the real swap grammar.
  - It reads FAIL MENU-NO-CHOICE (DF0 2 of 3, DF1 0 of 1), as before: information.
- **D11's three patterns (`read_s3.py:765-767`)** match R0572's real DF1 swap lines, checked by eye in `r0572_c3b_f_wb13_df1.log:181-187`.

## (2) New findings

### MAJOR-1: under two minutes, R0574's own FAIL rows are never computed. A broken board reads INVALID BOOT-NOT-COMPLETED, against note 19.5 (3)

**Where:**
- `read_s3.py:449-450`: R0574's `read_boot` is the source of every R0574 row.
- `read_s3b.py:450-452` (inherited): `if not fatal and last["T"] < 120 and not fails: return ... BOOT-NOT-COMPLETED`. It returns before the identities IP1-IP10b, STACK, ORPHAN, DUMP, the KB-/PTR-/PAD- rows and RULE-L are computed.
- `read_s3.py:642` and `:686`: `short_inv` then decides the boot.
- D9 handles only the missing RULE-L row (`:822-824`).

**Inputs** (`p1.py`): `good1(drain=0)` cut before step e's request, at T=30 s, drained. The healthy log reads INVALID BOOT-NOT-COMPLETED, as it should. Then one status token is edited:

| edit | short log | the same edit on the full `good1()` |
|---|---|---|
| `stk=5000` | **INVALID BOOT-NOT-COMPLETED** | FAIL STACK |
| `kb ... drop=3` | **INVALID BOOT-NOT-COMPLETED** | FAIL IP4 |
| `kbd_seq_gaps=4` | **INVALID BOOT-NOT-COMPLETED** | FAIL IP4 |
| `dm_orphan=2` | **INVALID BOOT-NOT-COMPLETED** | (ORPHAN) |

The full CLI gives the same: `p5.py` "short_stk" exits 3, S3 VERDICT INVALID.

Rule L has the same shape. adv2 A3b (a short log with `lead_min_us -60000` at t=10, four or more windows before the menu) reads INVALID. A log of two minutes or more with only three windows and the same violation reads FAIL RULE-L (inject row "MAJOR-1 ... three windows and a violated one"). "Rule L not computed" is the reader's choice here, not a fact of the log.

**What the spec says:**
- Note 19.5 (3): BOOT-NOT-COMPLETED "holds only the FAIL rows that the early end itself creates (a later choice missing, the Caps Lock LED not reached, the last swap cut off) ... every other FAIL is reported first and counts (DS-10.7)".
- `response_s3.md:25` and `read_s3.py:73` (D12) both claim "Any other FAIL stands".
- The first review named this exact path ("R0574 returns BOOT-NOT-COMPLETED before it computes any FAIL row, so its RULE-L and identity rows are not computed at all"). Only RULE-L was answered.

**Impact:**
- It needs a capture that ends before two minutes of guest time, so the likelihood is low.
- A FAIL becomes a repeat. If the repeat is full length, the FAIL shows then.
- If both captures are short, the boot reads INVALID twice and goes to him instead of FAIL.
- It is never a false PASS.

**Fix:**
- Compute R0574's rows on a short log too. For example, a private-instance wrapper on R (as `read_s4.py` already installs) that bypasses the 120 s early return, keeping BOOT-NOT-COMPLETED as `read_s3`'s own `short_inv`.
- Let D12 hold only its three shapes.
- Then decide in one sentence whether a rule-L violation on a short log is FAIL RULE-L. That is consistent with D9's "a FAIL first" and with note 19.5 (2), because rule L would then be computed.
- Add one injection per family: STACK, an IP identity, ORPHAN, RULE-L.

### MINOR-1: D12's LED-NOT-ACK hold is by name, not by shape

**Where:** `read_s3.py:663`, `(c == "LED-NOT-ACK" and not tr["past_c"])`.

**Input** (`p2.py`): `good1(drain=0)` cut before step d's `menu opened` (T=25 s, only step b's request), with the status token `led=` set to each of:
- `2/1/0/1/0` (a failed LED request);
- `1/0/0/0/0` (the mount's own request never acknowledged);
- `2/1/1/0/0` (a stall).

All three read **INVALID BOOT-NOT-COMPLETED** with `NOT-JUDGED LED-NOT-ACK`. The same full-length logs read FAIL LED-NOT-ACK.

**What the spec says:** note 19.5 (3) holds "the Caps Lock LED not reached". A failure, a stall, or a mount request that was never acknowledged (it happens at enumeration, before step c) is not "not reached". The MINOR-1 fix for a skip of c already uses the right shape (`:787`: `led_ok == 1`, no stall, no failure). D12 should use the same predicate. Same class as blind_review_s3 MINOR-1.

## NITs

- **N1. `run_sheet.txt:216-217`** says "UNICA ECCEZIONE, decisa prima: i FAIL che sono la conseguenza di un NON VALE del log (LOG-NOT-DRAINED, RECV-DROPPED) ... ogni altro FAIL viene prima". The same sheet now holds FAILs for BOOT-NOT-COMPLETED (`:212`), for step g with no trace (`:223-226`) and for a declared skip (`:231`). "UNICA" is stale. Suggested wording: "LE ECCEZIONI, decise prima: ... (LOG-NOT-DRAINED, RECV-DROPPED, il log sotto i due minuti, il passo g senza traccia, un passo che mi dici saltato)". The operator's reading of the verdict is not affected.
- **N2. D12's MENU-NO-CHOICE and MENU-REFUSED holds (`read_s3.py:816`, `:663-664`) do not look at whether the log runs past the step.**
  - `p4.py` M1: step d's `menu opened` with no DF1 request, then step e's `menu opened`, and the log ends at T=30 s. This holds MENU-NO-CHOICE, although the log goes past step d.
  - `p4.py` M2: DF1's request followed by several status lines and no eject/insert. This holds MENU-REFUSED.
  - Both are under two minutes only. Because an extra F12 is allowed, "a later choice missing" is arguably met, which is why this is a NIT. A tighter shape would hold only when no later `menu opened` and no complete status window follow the last request.
- **N3 (information for Gate 4).**
  - `board_compare.sh:536` "FAIL at field K: the host run skipped a script event as late" is still placed PERTURBED / AFTER-INPUT. Note 19.5 (4) names only the two shortfall texts, so this is not a defect against the spec.
  - D10 now turns a UART interleave on a DF0 swap line from INVALID into FAIL. In the nine real menu-era logs, 0 of 11 menu swaps have an interleaved swap line. The only interleave seen is a power-on line, `r0572_c3b_f_wb13_df1.log:134-135`: `[XD] df1 power-on: ARKANOID.ADF[R0463] storage: loaded ...`.

## Regression probes that found nothing

The full CLI (`p3.py`, `p5.py`) was run once per verdict class.

**Boot 1 cases** (exit 0 / 1 / 3 as declared; no Traceback):
- good: PASS
- RULE-L-SHORT with 0 and with 3 windows
- BOOT-NOT-COMPLETED
- DF1 with no swap lines, and a DF0 swap refused: FAIL MENU-REFUSED
- CAPTURE-LATE
- no trace of step g: INVALID CPRO-NOT-REPLUGGED
  - with q15 "no": FAIL
  - with an Oracle host-short: FAIL
  - with q3 "no" and boot 2 REBOOTED: INVALID / INVALID
- q3, q5, q15 "no"
- a declared skip of g; d skipped with f missing: FAIL MENU-NO-CHOICE
- q8 "no" with the LED acknowledged: PASS
- q1 / h1 "no"

**Boot 2 cases** (same):
- Oracle results: PASS, HOST-SHORT, NOT-ADMISSIBLE, PERTURBED
- no EXIT line, an empty .cmp.out: FAIL ORACLE-NO-EXIT
- REFUSED
- DAMAGED in [BH] or in [BF] with the coverage met: PASS
- boot 2 REBOOTED, and boot 2 shorter than its first status line
- h7 "no"

An empty boot-1 file reads UNREADABLE, exit 2.

**G3-3:**
- No trace of g with pd_lost 2 still reads FAIL PD-LOST: only PAD-NOT-ATTACHED and PX-MOUNT are held.
- `dm_orphan` is a parsed key of the status line, so the orphan condition is live.

**RULE-L-SHORT on a healthy board:**
- The sheet's step a counts thirty seconds "mentre gira la demo", that is after Kickstart and the demo's own load. That gives well above 4 windows.
- The six real menu-era logs gave 7 to 20 (`response_s3.md`).

## (3) The run sheet's "COME LEGGO I LOG"

**Extraction.** I extracted the block with awk, byte for byte: 22 lines, sha256 `5322ad7e638b933089b34b1a8c17b292af89f2d528005035f4154c784e137fea`. This equals `come_leggo_proof.txt`. `bash -n` is clean.

**The re-run.** Only the three prefixes were substituted by sed, into the scratch `proof/`, and nothing was run in `/home/francesco/projects/Aminds/logs`:
- `/home/francesco/projects/Aminds/logs/` became `proof/logs/` (`good1(wb_name="Wb13_mio.adf")`, `good2()`);
- `/home/francesco/Amiga_Floppy/r0577/` became `proof/floppy/` (copies of the PC's Shell diskette and ARKANOID.ADF);
- `/home/francesco/aminds-target-images/` became the deliver folder, read only.

The command was `env -i HOME PATH TMPDIR bash --noprofile --norc < block`. The result:
- bash exit 0.
- The .cmp.out reads `REFUSED: build id: the capture's 7777..., the exporter's ece978b0...` and `EXIT 2`, so `$HOST` was set.
- The reader gave BOOT 1 PASS, BOOT 2 INVALID ORACLE-REFUSED, every HP line, S3 VERDICT INVALID, "uscita del lettore: 3".
- This is identical to the proof.
- `oracle fnv` prints the bare hash: 5d9dca402ad328ee for ARKANOID.ADF, 85fbc970c28783f8 for the Shell diskette. So `--df1-fnv "$(...)"` is well formed.

**Steps and waits.**
- Every step is mandatory (`:7`, `:53`), and no question accepts "na".
- The waits say "guarda l'orologio": boot 1 a "ASPETTA ALMENO TRENTA SECONDI (guarda l'orologio)" (`:56`), boot 1 h (`:71`), boot 2 a (`:81`) and boot 2 e (`:90`).
- The ratified plan's boot-1 step a still reads about thirty seconds. The sheet is stricter by note 19.5 (2), as intended.

**The questions (T-QTEXT).**
- The 24 sentences are positive.
- They are word for word equal in the reader, the plan and the sheet. Besides `--qtext`, I checked this independently: I extracted the quoted q/h lines of the plan and of the sheet (`diff` empty) and compared them with `QUESTIONS_F` and `QUESTIONS_H` (equal).

## Verdict: PASS WITH CONDITIONS

**Condition:** MAJOR-1. Compute R0574's FAIL rows (and rule L) on a log under two minutes, so that note 19.5 (3)'s "every other FAIL is reported first and counts" holds. Add an injection per family. If it is not fixed before the sitting, the coordinator should record it as a residual risk next to the >2-minute bound already stated in `response_s3.md` ("Where the spec was followed", item 3).

**In the same pass:** MINOR-1, the LED hold by shape (`led_ok == 1`, no stall, no failure, as `:787` does).

**The NITs:** optional.

No step at the board changes.
