# R0549 — Gate 3 implementation notes (2026-11-01)

**Model in force:** Opus 5.5 (`claude-opus-5-5`), a delegated fork of the orchestrating session. Rule 11 sets Gate 3 on Sonnet; this is a recorded deviation under rule 14. **Bounds:** A3.6 and `specs/blitter_idle.md`.

**Gate 2 was not run before Gate 3.** D6 asks for a blind review on Opus through `gate-architecture-review`. The fork that carried this step cannot start subagents, so the review is owed to the orchestrating session before the board sitting. Gate 3 went ahead on the decisions Francesco took (D1–D5); everything below is on the branch only. If the review finds something that would change a decision, it goes back to him before the sitting (`domande_ratifica.md`, Risposte).

## 1. Order of work, tests first

1. **`test_idle_claim.c` was written before the code.**
   - On the unchanged tree it fails 11 checks: T-IDLE1, T-IDLE0, T-DUR, T-DONLY, the word-0 D of T-ABCD, and the middle slots of T-LINE.
   - Against R0547's scratch rule-1 library it passes. One expectation, T-DUR's constant, was corrected from 8 to 7 on that run: BBUSY falls in the flush's own clock, $46.
2. **The hunk in `src/machine/am_chipset.c`**, `blt_tick`'s tail, is the measured form: R0507's rule 1 with the LINE D exception.
   - Three comments that stated the old C-BL1 are annotated in place, not rewritten.
   - The header comment on `blt_step_kind` in `include/aminds/am_chipset.h` is annotated too, because the scalar gains one reader, the claim.
   - `check_blitter_structure.sh` (2) still finds exactly two assignment sites of `blt_claimed`.
3. **The Reference** follows by base plus patch, §2 below.
4. **The re-derivations** are `test_blitter` group 6 (a)/(b) and R0496's cases 1, 2, 4 and 5. Each moves two clocks later and is annotated "R0549 / ADR-0036 A3".
   - Cases 3, 6 and 7 pass unedited.
   - Table 6-2's sequences against node0127 pass unedited: they assert the template, not the claim.
5. **`mutate_idle_claim.sh`**: M0 passes in both trees, and M1–M5 are each killed in both trees by the cases named in the spec. M5 is killed by T-IDLE1/T-IDLE0, not by T-ABCD as the first draft of the spec said; the spec is corrected.

## 2. The Reference patch

- **The file.** `reference/corrections/R0549_blitter_idle.patch`, sha256 `960cbd5d7949f80d2cf7819f7dbcf563167cd3658123cd4fe707e565624d3586`. It touches one file, `src/machine/am_chipset.c`, in four hunks: `blt_tick`'s tail and three comments.
- **Why it is cut against the named commit plus R0530 and R0531.** The first cut, against `8aa205e5` alone (sha256 `66dd3479…`), applied to the previous result with a 25-line offset, because R0530 adds lines earlier in the same file. `git apply` accepts that. R0540's board recipe uses GNU `patch -p1 --fuzz=0`, which **left `am_chipset.c.orig` behind** when the hunk applied at an offset, so its stage 4 `diff -r` failed. The re-cut has the same hunks, and only the line numbers change.
- **How it now applies:**
  - exactly in the sequential application that every consumer uses: `check_reference_frozen.sh` with `git apply`, and R0540's recipe with `patch`;
  - to the named commit alone, with an offset: `git apply --check`, README step 2.
- **The checks:**
  - `check_reference_frozen.sh`: "plus 3 correction(s)", 31 listed files.
  - `check_reference_correction_r0549.sh` (new, T-REFGUARD for the third patch): every tamper fails, and strict application is refused when one context line is altered.
  - R0540's `check_reference_recipe.sh`: RB1–RB12 PASS, after `reference_identity.out` was regenerated (§4).

## 3. `golden/`, regenerated and compared

The corrected `refexport` (build `/home/francesco/aminds-build/r0549-host/build`, `--commit 74c58ae4`, the commit holding the corrected tree) ran the three titles with the diskettes read in place. Two passes gave identical F lines.

| title | first F difference | END total |
|---|---|---|
| *State of the Art* | field 240 (frame and audio) | `c386ee166e60c529` → `a24f1cbf52f4a301` |
| *Capricorn One* | field 218 (audio), 219 (frame) | `9a15a5952fd664f8` → `15b04598f6018151` |
| *Workbench 1.3* | field 386 (audio), 526 (frame) | `04e0ce163638e4d1` → `e1ce9bfd845c532c` |

The END values are the ones R0547's scratch run predicted.

**Stage anchors**, by the recipe in spec §3. "Hash" means the old S frame hash was found again, at the same position in its run of equal fields. "Region" means the same offset into the same main-loop code region, from R0547's segment table.

| title | stage | old | new | rule |
|---|---|---|---|---|
| SotA | loader_text_screens | 1580 | 1530 | hash (2-field run, second field) |
| SotA | spaceballs_dragon | 1856 | 1806 | hash |
| SotA | dragon_faded_black | 2222 | 2172 | region 50000 (2220 → 2170, +2); the new S hash is the black field `8da697b7…` |
| SotA | first_dancer_scene | 2388 | 2338 | region 50000 (+168) |
| SotA | pastel_scenes | 3500 | 3449 | region 45000 (3009 → 2958, +491) |
| SotA | part_04C000 | 7760 | 7598 | hash |
| SotA | part_04F000 | 9670 | 9464 | region 4f000 (9668 → 9462, +2) |
| SotA | final_part_040000 | 11060 | 10854 | hash |
| SotA | end_page | 12770 | 12564 | hash (start of its 7-field run) |
| Capricorn | first_red_scene | 9000 | 8925 | hash |
| Capricorn | end | 11900 | 11825 | hash (start of its 2-field run) |
| Capricorn | the other six | — | unchanged | the same hash at the same field |
| Workbench | boot_blits_begin, screen_opens | — | unchanged | the same hash at the same field |
| Workbench | quiescent | 5000 | 5000 | kept: the settled desktop; its hash changes with the free-memory text (§5) |

`profile_host.txt` was regenerated with the same short titles as before, one title at a time. It records host time and is not compared.

## 4. Pins re-cut (each previous value recorded where it moves)

| pin | where | change |
|---|---|---|
| B12 | `tests/check_smp_barrier.sh` | The six R0549 files (`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`, `reference/src/machine/am_chipset.c`, `reference/MANIFEST.sha256`, `reference/README.md`, the new patch) are taken out of the base comparison and pinned by sha256 (`R0549_PINS`). The base `3219d4fd` is unchanged for every other file. |
| CS7 (OFF preprocessing) | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` | The base is `09558f1d` **plus R0549's declared hunk** (`tests/host/declared/src__machine__am_chipset.c.patch`, applied with `git apply`). Was: `09558f1d` alone. `cores_off_preprocessed_identity` and `cores_structure_check` read it. |
| RB5 | `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` | Regenerated by its own command. Was `IDENTITY: PASS named=8aa205e5 hal=40be259d patches=f2baed22,aa855b40 machine_files=11 include_files=17 manifest=ok`; now `patches=f2baed22,aa855b40,960cbd5d`. |
| R0531 T-REFGUARD | `releases/R0531_Lost_Sector/tests/host/check_reference_correction_r0531.sh` | Counts three corrections. Was "plus 2 correction". |

The blast-radius sweep's dispositions are in `gate4_host.md`, together with the ctest and `verify` results.

## 5. Workbench 1.3: why the title bar reads 887200 instead of 887144

**Instrument.** `docs/gate3_scratch/memlist.c` runs the Reference in the same posture as `refexport`: ROM, reset, `Wb13_1.adf`, keyboard and pointing models bound, a display sink counting fields. It then walks ExecBase's MemList. It was built against the old machine (R0544's comparison build, `62c53946`, which the Oracle holds equal to the old Reference) and against the corrected Reference. The dumps are in `logs/r0549_wbtrace/`, outside git; they hold only machine-state fields and no ROM or ADF content.

**Result.**
- **At field 5000 the totals are the title-bar figures**, 887,144 (old) and 887,200 (new). Chip memory is equal at 448,624 in both.
- **The whole difference is one 56-byte block in slow memory** at `$C012F8`. In the old run it is allocated, and the free chunk that follows starts at `$C01330` (40 bytes). In the new run `$C012F8` heads a free 96-byte chunk.
- **The same holds at fields 3,500 and 5,000.** At 1,500 the two runs are equal. At 2,500 they differ transiently, while boot is under way.
- **What the block is.**
  - **The message header:** an Exec message of type 7 (NT_REPLYMSG) whose reply port is Intuition's port named "IDCMP" (`$C09540`).
  - **The IntuiMessage fields:** the class word is 0x80000000. The window field is `$C0C640`, whose title is "Workbench". Its SpecialLink is set.
  - **The size:** the IntuiMessage of Intuition 1.3 is 52 bytes, and AllocMem rounds to 8, giving 56.

**Cause, as far as the evidence goes.**
- **Observed:** in the old timing Intuition still holds one more IntuiMessage, allocated for the Workbench window, when the boot settles; in the new timing it does not.
- **Inferred, not traced instruction by instruction:**
  - Intuition allocates a further message for a window when an event arrives while the window's previous message has not yet come back.
  - With rule 1 the 68000 gets the idle cycles of the blits that draw the Workbench screen, so Workbench answers sooner and the extra message is never needed.
- **What it means for the release:** this is a consequence of timing, not a defect of the rule. Francesco accepted it beforehand (D5: "sì"), and nothing in it calls for another question to him.
