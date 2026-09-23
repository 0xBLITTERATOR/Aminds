# R0495 — blind Gate 2 of ADR-0036 Amendment A2

Every finding is verified at source by the session before it is applied
(DTP-3/4/5/6); the errata are marked *[E-n]* in the ratified A2 text.

## Attempt 1 — A2 as drafted (2026-09-23, blind Opus 5, `gate-architecture-review`) — FAIL

Verdict: FAIL on the amendment's supporting text and its Gate 0 record; the
core finding (A2.1, the unit) endorsed. The ratification arrived while the
review ran; the reviewer converted its conditions to errata on the
ratified text, R0495's record and R0496's Gate 3 annotations — the
disposition A2's status line had promised. Model: Opus 5, no fallback.

| # | finding | verified by the session | applied |
|---|---|---|---|
| B-1 | `include/blitter.h:49` cited for `BLIT_NASTY_CPU_STEAL_CYCLE_COUNT 3`; at `975a167c` that line is a declaration, the macro is `include/custom.h:49` | fetched both files at the tag; the session's own earlier grep had read the macro out of a loop over `custom.h` and misattributed it | E-1: both citations corrected |
| B-2 | "its next available memory slot" read as "not its next even slot" against its own paragraph | node012B re-read: "do not match perfectly with the allocation of even cycles … its next available memory slot" | E-2: withdrawn as a ground in A2.1 and the record §4 |
| B-3 | "V1: 1,967 CCK against 1,655" counts the 243 CCK handler the miss caused; the loop's last body instruction begins at +1,661, the store would land ≈ +1,690 — a 0–40 CCK deficit inside the model's event-accuracy class | `istream_v1_7581.txt`: `$45E6` at 537087046 (+1,661), handler `$4C10`–`$4C3A` 243 CCK over 9 instructions, `$45EA` at +1,967 | E-B3: A2.3's V1 paragraph rewritten — V1 not rejected on the number; the grounds are the source's "one cycle" and Francesco's A500 |
| B-4 | A2.3 amends ADR-0015 D4 unnamed; never weighs "the 68000 uses only the even-numbered memory access cycles" / Figure 6-10; "smallest reading" circular; V1 mis-described; WinUAE enlisted where the primary speaks | ADR-0015 `:228–230` read; node012B's sentence and Figure 6-10 in the fetched text; V1's definition in the record §5 | E-B4: A2.3 rewritten with F-6 quoted, convention **C-BL22** (D10 row, owner, trigger), ADR-0015 D4 amendment note, V1 restated, WinUAE confined to A2.1; the ratification's scope stated in A2.4 |
| B-5 | four behaviours left to Gate 3: release below the pause gate; count holds at a closed slot; open test before release; the NULL-storage posture | R0496 spec §4 and `blt_tick` read | E-B5: clauses (i)–(iii) lifted into D7-A2.2, (iv) decided there |
| C-1 | 270 bus cycles → 273; "8 CCK every one" → 7.0–12.0, mean 8.4; 2,255 is the window, not a product | Python pass over `istream_3805.txt`: n = 112, cost 2,288, cyc 273 | E-C1 in A2.1 and the record §3 |
| C-2 | "4 CCK … 5 on average as the phase moves" → a constant 5 (3 unsatisfied + the access's 2), parity-independent; V2 measured 1,454/275 | `istream_v2_7581.txt` window 1,454, cyc 275 | E-C2 in A2.3, R0496 spec §1/§4 |
| C-3 | the variants "restated in the release document" were not; the V1/V2 experiment not reproducible from the repository | R0495 document read | E-C3: `evidence/variant_v1.patch`, `variant_v2.patch` against `a2e57586` |
| C-4 | C-BL2 rows in `CUSTOM_CHIPSET_MILESTONE_STATE.md:633`, `HISTORICAL_BOOT_MILESTONE_STATE.md:234`, D10; H-3 in `CORRECTNESS_CAMPAIGN_STATE.md:348` still state the old rule | grep for both spellings | E-C4: replacement text carried in A2.2 and appended to all four rows |
| C-5 | no corpus-wide sweep; Figure 6-10 not transcribed | — | E-C5: all 745 nodes mirrored to `/home/francesco/ahrm_adcd21/` (outside the repo), swept; record §4a with per-node dispositions; Figure 6-10 weighed in A2.3 |
| C-6 | three shipped comments state the removed bound (`am_bus.c` ~308, `am_chipset.h` ~2987, ~3110–3121) | read; also `blt_tick`'s block items 3–4 | E-C6: all replaced, plus the block comment |
| C-7 | "one flag clear" undercounts the uncontended-path cost: the odd-slot predicate read and the `waits++` setter call | `am_bus.c` read | E-C7 in A2.5 and R0496 spec §6 |
| M-1 | baseline `I` lines missing from `tick_traces.md` | `wtrace_3804.txt` | added |
| M-2 | the blitter's own side unmeasured | `bltprobe` re-run on the merged code | R0496 `docs/gate4_blit_spans_3804_3805.md`: the copy ends at vpos 280–281 (was 220–222), 20 lines before the next BLTSIZE |
| M-3 | "the count the code needs on any 68000" is the model's own | — | record §4 |
| M-4 | "Not shipped: the fix is the next release" stale in A2 and R0495's document | — | corrected |

**Not applied:** nothing. One reviewer statement corrected in passing: V2's
bus-cycle count over the 7581 window is 275 (the session's pass), the
review wrote 278; the rate is 5.3 either way.

Errata committed 2026-09-23; a confirming attempt 2 follows.

## Attempt 2 — the errata as committed at `9f08eaba` (2026-09-23, blind Opus) — FAIL

The unit endorsed a second time; the decision text and the code confirmed
to agree; every primary and cross-check citation verified as carrying its
claim. FAIL because the session's attempt-1 "applied" column was false for
E-C6's `am_chipset.h` half — the batch that wrote it aborted on a mismatched
anchor before the write, and the session read the failure as another
file's (DTP-9, the exact failure, this time the session's own) — and
because D7's body carried no annotation while A2.2's heading claimed one.

| # | finding | verified | applied |
|---|---|---|---|
| B-1 | `am_chipset.h` ~3110–3121 still "ONE CALL SITE … not reported … ONLY at CPU-eligible" | `git show 9f08eaba -- include/aminds/am_chipset.h` empty; grep | both paragraphs replaced; grep for the three phrases returns 0 |
| B-2 | `am_chipset.h` ~2987 "EVEN slots only" | grep | replaced |
| B-3 | D7 unannotated at `:87–89`, `:642–643`, `:652`, `:678` (R-4), `:687–688`, `:903`; A2.2's heading said "amended in place" | read | five `*[Amendment A2 …]*` marks in the A1 precedent's shape plus the R-4 note and the `:903` note; heading corrected; the D7-A2.n / A2.n label collision named |
| C-1 | `AM_SLOT_CPU_ELIGIBLE`'s "one place" block silent on the exception | read | the arbiter's rule stated there: the macro OR `am_chipset_blitter_released()`, the exception in one bus site |
| C-2 | ground (b) borrowed F-13 without saying R0411 adjudicated it for Figure 6-9 | `CUSTOM_CHIPSET_MILESTONE_STATE.md` "the outlier LOST" | restated: (b) shows only that the labels are not a physical phase; the deviation rests on (a) and (c) |
| C-3 | no C-BL22 row in the live register; R-AUD1's V1 clause still "1,967" | read | row added to `PLATFORM_INPUT_MILESTONE_STATE.md`; the clause restated as 0–40 CCK |
| C-4 | the two closed C-BL2 rows' trigger column lacked A2's second trigger | read | appended |
| M-1 | `am_chipset.h` ~1709–1717 (sprite claim "never" defers) and `am_bus.h:180` ("even slot") | read | one clause each |
| M-2 | `blt_tick` block item 6 silent on clause (iii) | read | sentence added |
| M-3 | "275 bus cycles" — the window boundary | re-derived: 275 to the store's first clock, 278 through it | boundary named in the ADR and the record |
| M-4 | the variant patches carried scratchpad paths; A2.5's `:1454–1491` vs `:1454–1495`; the label collision | `patch -p1 --dry-run` | re-emitted with `a/`/`b/` labels and dry-run applied clean against `a2e57586`; line range and labels fixed |

Attempt 3 follows, on the three B rows and the mirror check.

## Attempt 3 — the B rows and mirrors at `f77b1fff` (2026-09-23, blind Opus) — FAIL

Attempt 2's B-1/B-2 (the header) and all four C rows confirmed applied by
diff and grep; the patches apply clean out of tree. FAIL on D7's body: the
"Chipset (the monitor)" bullet — the very mechanism A2 reverses — carried
no mark while its neighbours did, and two comment mirrors were missed.

| # | finding | verified | applied |
|---|---|---|---|
| B-1 | D7 `:665–674` unmarked: "at every CPU-eligible CCK … reads and clears it ONLY at CPU-eligible CCKs … Gate 4 asserts the one-in-four pattern" | read | two marks: the bullet's lead clause and its end |
| B-2 | D7 `:658`, `:661` — "refused at a CPU-eligible slot", "one call site" — the §16.3 bound at its pre-A2 value | read | both marked (two call sites in one loop; either parity) |
| C-1 | `am_bus.c:266–268` doc comment: "if and only if hpos is EVEN" | read | "OR the blitter released this colour clock" |
| C-2 | D7's in-body C-BL2 definition `:693–697` unmarked | read | the rows' rewrite text appended |
| C-3 | `am_chipset.c:6531–6533` section header: "gives one CPU-eligible slot back" | read | restated |
| M-1 | the Context mark split a parenthetical and doubled "the" | read | moved to the sentence's end |
| M-2 | A2.5's file list omitted `include/aminds/am_bus.h` | read | added |
| M-3 | `am_chipset.c:42–44` F-13 block silent on the exception | read | one clause |

After applying, the whole of D7 (`:632–705`), the rest of the ADR's body
and `src/`+`include/` were swept for `one-in-four`, `four even`, `released
even`, `three consecutive CPU-eligible`, `release one CPU-eligible`: every
remaining hit sits in a sentence that carries an A2 mark in the same
paragraph. Attempt 4 follows.

## Attempt 4 — a full sweep at `f77b1fff`+ (2026-09-23/24, blind Opus) — FAIL

Attempt 3's eight items confirmed applied. FAIL on three more statements of
the old rule in contract positions, found by the sweep the attempt was
asked for.

| # | finding | verified | applied |
|---|---|---|---|
| B-1 | `tests/machine/test_blitter.c:25–28` file-header summary of the yield rule | read | restated (and `:58`'s C-BL range → C-BL22, M-5) |
| B-2 | `include/aminds/am_bus.h:30–31` "WHEN A GRANT IS POSSIBLE … iff EVEN" | read | the exception stated there |
| B-3 | the ADR's Amends block (`:53–56`) denies the ADR-0015 D4 amendment and states the old bus bounds | read | marked |
| C-1 | D1's inventory lacks `blt_released` | read | row added |
| C-2 | `check_blitter_structure.sh` does not guard `blt_released` | run | check (2b) added (two assignment sites), field added to check (4); 8 PASS |
| C-3 | Consequences `:996` "one predicate test and one setter call" | read | marked |
| C-4 | D6 `:627–628` "a sprite slot is … never CPU-eligible" | read | marked (a sprite transfer defers the released slot; test case 3) |
| M-1 | CC-24's cost now reaches the 68000 under a blit | read | one clause in the ADR and `blt_tick`'s comment |
| M-2 | the Future-implications trigger list omits C-BL22 and C-BL2's second trigger | read | added |
| M-3 | ADR-0015's note in inline form only | read | a blockquote banner after D4 in that file's own precedent |
| M-4 | D10's footer names the closed register as live | read | the active file named |
| M-5 | test file's "(C-BL1 .. C-BL19)" | read | → C-BL22 |

Attempt 5 follows.

## Attempt 5 — the full sweep, including the previously unswept files (2026-09-24, blind Opus) — FAIL

Every attempt-4 row confirmed applied by diff, grep and a live mutation
test of the new structural check; the code, the tests and the guard all
agree with D7-A2.1/A2.2/A2.3. FAIL on one contract statement no attempt
had swept — and it is the heaviest of the series, because it is about a
PROGRAM-VISIBLE VALUE.

| # | finding | verified by the session | applied |
|---|---|---|---|
| B-1 | `include/aminds/am_memory.h:422–427` guarantees "a CPU-visible beam read always lands on an even hpos"; under A2 a VHPOSR read granted in a released odd slot returns an odd hpos | **reproduced independently**: a probe on the shipped library, standing on $40 inside a BLTPRI = 0 blit, reads VHPOSR granted after 3 CCK with value `$0143` — hpos `$43`, `blt_released = 1` | the exception stated at that sentence, with the demonstration |
| C-1 | ADR-0028's R0426 discharge banner and D4 still say a sprite slot is "never CPU-eligible" | read | both marked (a transferring sprite defers the released slot by a clock, denying nobody; C-15 unaffected) |
| C-2 | ADR-0036's Alternatives `:984` still states the §16.3 bound as "one call site" | read | marked |
| C-3 | R0496's spec said `check_blitter_structure.sh` was "unchanged", and the release document did not list it | read | spec §5 restated (checks 2b and 4), the file added to the Gate 3 list |
| C-4 | A2.3's V1 ground undercut itself: V1's deficit is inside ADR-0013's accuracy class, so the A500 cannot adjudicate it — the real ground is that A2's margin is OUTSIDE that class | the record's own §5 (≈ 200 CCK, 12 %) | restated in A2.3 and mirrored in C-BL22's grounds |
| M-1 | "112 instructions, 273 bus cycles" are the stream's, not the window's | recomputed: file 112/273/2,288, window 111/269/2,256 | both boundaries named in the ADR and the record |
| M-2 | "all seven" conventions after the list gained C-BL22 | read | "all eight" |
| M-3 | the structural script's header did not document check (2b) | read | "Five facts", a (2b) entry, and "(2), (2b) AND (3)" in the reset exclusion |
| M-4 | the setter's "TWO call sites" bound was asserted in three places and enforced in none | — | **check (2c)** added: `am_chipset_note_cpu_denied(` appears exactly twice in `am_bus.c` — 9 checks, all PASS |
| M-5 | the two release documents' Gate 2 narratives stop at attempt 1/2 | read | deferred to Gate 5 with the log's move to `docs/adr_history.md`, where one line per attempt is written |

Host `verify` after the pass: **rc 0, 0 `[FAIL]`**. Attempt 6 follows.

