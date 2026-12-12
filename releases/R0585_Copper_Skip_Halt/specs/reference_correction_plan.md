# R0585 - Gate 1 specification, section E: the Reference correction plan (ONE base-plus-patch, the eleventh, after R0584's tenth)

2026-12-10. Sonnet 5.5. Status: PROPOSED for ratification with the amendment text. Gate 1 writes NOTHING under `reference/`; this is the plan Gate 3 executes.

His Q5 a, as received (Gate 0, `docs/gate0/risposte.txt`): *"a: undicesima patch (Recommended)"*: one Reference correction patch for the release, the eleventh, tag `frozen-reference-r0585`, applied after R0584's tenth, "base piu' patch, ADR-0023 A1". Procedure: ADR-0023 Amendment A1; `reference/README.md` "The procedure", steps 1-6. Why a patch at all, and under which reading of Manifest 2.3.1: the Reference may be corrected only "to correct a behaviour shown wrong against the Authorized Technical Ground Truth (4.3.1) - never to follow the new machine". The primary ground truth is SILENT on this rule (ADR-0027 A2.2); so the plan does NOT say "the Reference is shown wrong against the AHRM". The reading offered for ratification (ratification question Q2): the Reference's Copper kills the display of Rainbow Islands, a game that runs on a real A500, the same admitted class (original software that runs) on which R0458's CC-18' and R0584's corrections rest, under the declared convention CC-50; it is a reading of 2.3.1, not a finding, argued as ADR-0023 A1.D5 and R0584's A4.4 argue theirs. Consequence stated: without the patch the machine would halt on Rainbow Islands' SKIP and the Reference would not, and the Oracle could not compare the title. **If he refuses the reading (Q2 b):** no Reference patch; the Oracle comparison of Rainbow Islands is not available; the acceptance for the game is the host tests only; the machine's hunk still lands (Q1).

## 0. The dependency on R0584, stated explicitly

**R0584's tenth patch is NOT frozen and NOT on `main` when this plan is written** (R0584 is in Gate 3, branch `r0584-gate0`; `main` has nine corrections, last `frozen-reference-r0580`). This plan is therefore conditional, in three steps:

1. **Gate 3 of R0585 is built on R0584's tip** (or on `main` after R0584 integrates, whichever is first). The eleventh patch is cut against the named commit `8aa205e5` plus the nine earlier patches PLUS R0584's tenth, applied strictly in order. If R0584's patch is still changing when R0585's Gate 3 starts, R0585 waits (rule 4: integration is serial; the eleventh cannot be cut against a tenth that moves).
2. **R0585's patch file name sorts after R0584's** (`R0585_copper_skip_halt.patch` > `R0584_games_campaign_corrections.patch`), so README's "corrections apply in file-name order" puts it last with no renaming.
3. **If R0584 does NOT freeze first** (its Gate 5 is refused, or it is reordered), R0585's patch becomes the TENTH: the file keeps its name, the count words ("ten", "eleven", the tag `frozen-reference-r0585`'s README row text "plus ... correction(s)") are re-read, and the hunks are re-cut against nine patches (only the context line numbers change: `am_chipset.c` is in no R0584 hunk). This is a mechanical re-cut, recorded at Gate 5; it is not a reason to open a new Gate 0.

Neither R0584's patch nor its tests touch `am_chipset.c` (`git diff --stat main..r0584-gate0` shows no chipset file at Gate 0 of R0585; re-read at the rebase). The one textual overlap is the count/guard files (section 3 item 8), where a rebase conflict is expected and mechanical.

## 1. The patch

- **Name:** `reference/corrections/R0585_copper_skip_halt.patch`.
- A unified diff with paths `a/src/machine/am_chipset.c` only (step 1: never a path outside `a/src/machine` and `a/include/aminds`).
- **ONE file, ONE hunk** (the `SKIP_CMP` block of `cop_tick`, `reference/src/machine/am_chipset.c` near `:4894-4898` before the patch; the hunk adds the comment and the guard of `specs/spec.md` section 3). The hunk count is recorded at Gate 3.
- **Cut against** the named commit `8aa205e5` plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580 and R0584 applied strictly in order. Like R0556's and its successors it is not required to apply to the named commit alone.
- **Not in the patch:** every other file; `cop_move_allowed`, `cop_execute` and the class table keep their text; no header change (no new state, field or enum value).
- **The text is the machine's, statement for statement, with NO declared form difference** (`check_r0585_twins.sh`). The Reference's `cop_tick` takes the same `storage` parameter as the machine's.

## 2. How it is made (Gate 3, step 2 of the order)

1. Write the change in the Reference tree's working copy, exactly the spec's text.
2. Produce the patch: extract the named commit with every earlier patch applied into a clean directory under `/home/francesco/aminds-build/`, then `diff -u` against (1), with `a/` and `b/` prefixes.
3. Strict application (step 2): on a second clean extract of `8aa205e5`, apply the ten earlier patches, then this one, `git apply --check` then `git apply` (no fuzz, whole or nothing). The result must equal (1) byte for byte.
4. `reference/src` is made equal to the result (step 3).
5. `MANIFEST.sha256` is regenerated (step 4).
6. The README correction table gains one row (step 5), in the form of R0565's and R0580's:
   > `corrections/R0585_copper_skip_halt.patch` | `<sha256>` | R0585 (ADR-0027 Amendment A2, CC-50, RATIFIED by Francesco `<date>`, `<his words>`; one file, `src/machine/am_chipset.c`, one hunk): a taken SKIP does not step over a MOVE whose destination `cop_move_allowed` refuses; the MOVE is fetched (two slots) and refused, the Copper halts (CC-18'); no new state; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580 and R0584 | `frozen-reference-r0585`
7. `tests/check_reference_frozen.sh` passes with `verify` (it counts patches generically; it is not edited).
8. A release check, `tests/host/check_reference_correction_r0585.sh` (R0584's harness extended to the eleventh patch, in this release's own file), asserts: the guard passes on the tree as it is ("plus 11 correction(s)") and FAILS on each tampered copy (a byte in `reference/src`, the eleventh patch deleted, edited, an extra file, the README row's hash changed, the row removed, a stale row added, a twelfth patch without a row, patch + manifest + tree changed consistently with the README untouched); strict application (the eleventh patch REFUSED against a base with one context line altered, ACCEPTED against the unaltered base, `patch --fuzz=0 -p1` likewise, no `.orig`/`.rej`); it touches exactly the one file under `a/src/machine`; the rule's signature line (`cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))`) is present in `reference/` exactly once.
9. Goldens: `specs/goldens_plan.md`, expected UNCHANGED.
10. **The older guards' counts (ten -> eleven)** are amended where they live, each annotated "(R0585: was ten)": `check_reference_correction_r0531.sh`, `r0549`, `r0551`, `r0556`, `r0557`, `r0563`, `r0565`, `r0580` and R0584's own `check_reference_correction_r0584.sh`, and the T-REFGUARD echo lines of R0563/R0565/R0580/R0584 in `CMakeLists.txt`. `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` is a frozen RECORD and is not amended. (If R0584 has not frozen, these say nine -> ten, see section 0 item 3.)

## 3. The tag and the freeze (Gate 5)

- The tag `frozen-reference-r0585` is placed on the commit that lands on `main` (R0563's D-A3.8 item 6 precedent). The tag `frozen-reference` stays at `8aa205e5`.
- The Frozen Reference's eleventh correction is recorded in `CLAUDE.md`'s "corrected N times" sentence (item 1), the milestone state file and the Reference's residual register.
- Rollback: the Reference is corrected by base plus patch; reverting R0585 is deleting one patch file and its README and manifest lines (the guard asserts the three together).

## 4. The rebase and integration obligations (what R0585 does after R0584 lands)

1. Rebase `r0585-gate0` onto `main` carrying R0584 and rerun Gate 3's steps 2-5; the source hunk is unchanged.
2. Raise the counts in the guards R0584 raised from nine to ten (item 10 above); resolve README and `MANIFEST.sha256` conflicts mechanically (the new row and line are appended last).
3. Re-read the CC- id (R0584 takes CC-49; this release takes CC-50) and the ADR-0027 amendment letter (A2; ADR-0027 has only A1 at `aff42c6a`).
4. Move `check_cck_structure.sh`'s base reading to R0584's F image for Gate 4's reading; at the freeze it moves to R0585's F Spooky image if rule L holds.
5. The bench (+3 %, spec section 10) is taken on R0584's tip.

## 5. What the Reference is NOT given

Nothing of the HAL; the new machine's own instruments (barrier hash, size pins, cores schedule); the any-instruction skip (row R-COP-SKIP-MOVEONLY); the scratch trace (`AM_R0585_TRACE`) and every `getenv`/`fprintf`.
