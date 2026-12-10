# R0584 - Gate 1 specification, section E: the Reference correction plan (ONE base-plus-patch, the tenth, after R0580's)

2026-12-10. Sonnet 5.5. Status: PROPOSED for ratification with the amendment texts. Gate 1 writes NOTHING under `reference/`; this is the plan Gate 3 executes.

His Q6 a, as received (Gate 0, `docs/gate0/risposte.txt`): *"a: sì, una, come R0565 (Recommended)"*: one Reference correction patch for the release, the tenth, tag `frozen-reference-r0584` (R0556's and R0565's precedent). Procedure: ADR-0023 Amendment A1; `reference/README.md` "The procedure", steps 1-6. The macro of C: his Q4 a, *"a: con la macro di R0578 (Recommended)"*.

## 1. The patch

- **Name:** `reference/corrections/R0584_games_campaign_corrections.patch`. The file-name order (`R0580_right_edge.patch` < `R0584_...`) puts it last; README: corrections apply "in file-name order".
- A unified diff with paths `a/src/machine/...` and `a/include/aminds/...` only (step 1), never a path outside those two trees.
- **Cut against** the named commit `8aa205e5` plus every earlier correction applied strictly in order: R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580. Its line numbers are exact for the sequential application. Like R0556's, R0563's, R0565's and R0580's it is not required to apply to the named commit alone.
- **Five files**, by correction (rules and lines: `specs/spec.md` sections A-C, the Ref columns):

| file | A | B | C |
|---|---|---|---|
| `src/machine/am_drive.c` | the latch statement (:792) and its comment paragraph (:778-791) | | |
| `src/machine/am_memory.c` | | `cia_fold`, the early-out and the call in `cia_for_cycle` (:266), the fall-through fold in `resolve_cycle` (:166), the comment annotations (:139-140, the paragraph above `cia_for_cycle`) | |
| `include/aminds/am_memory.h` | | the map description's comment annotation (the CIA decode list, ~:375-376) | |
| `src/machine/am_pointing_model.c` | | | the six guarded blocks (machine :149-193, :231-235, :271-275, :336-341, :345-371, :409-426) |
| `include/aminds/am_pointing_model.h` | | | the two arg-description comment lines (machine :51-53, :55-59: two Reference lines replaced), the constants block (machine :62-71), the struct block (:135-139) |

The hunk count is recorded at Gate 3. **Not in the patch:** `am_pointing_model_hash` and its one guarded line (R0521's, the Reference is not hashed), the header's hash declaration, R0565's comment sentence in the header; no change to `am_chipset.c`, `am_cia.c`, `am_bus.c`, `am_machine.c`, `am_cpu.c`, `am_timing.c`.
- **C's lines removed from the Reference:** none but the two comment lines of the header that R0578's wording replaces (`Bits 6-7 reserved, ignored.` and `bit1 0 = pointing, 1 = switch device.`, whose text continues in the machine's). Every code line of the Reference stays; the machine's `#else` branches carry the Reference's own text.
- **The B/A texts in the Reference are the machine's, statement for statement**, with ONE declared form difference: the Reference's `cia_for_cycle` returns a pointer (`am_cia_t *`, `return NULL;`) where the machine's returns the CIA's index (`return -1;`, R0561). The early-out is `return NULL;` there. Declared in `check_r0584_twins.sh` as one exact substitution, required once in each tree (R0565's D-A3.1 form).

## 2. How it is made (Gate 3, step 2 of the order)

1. Write the change in the Reference tree's working copy (`reference/src/machine`, `reference/include/aminds`), exactly the spec's text.
2. Produce the patch: extract the named commit with every earlier patch applied into a clean directory under `/home/francesco/aminds-build/`, then `diff -u` that against (1), with `a/` and `b/` prefixes.
3. Strict application (step 2): on a second clean extract of `8aa205e5`, apply the nine earlier patches, then this one, with `git apply --check` then `git apply` (no fuzz, whole or nothing). The result must equal (1) byte for byte.
4. `reference/src` and `reference/include` are made equal to the result (step 3).
5. `MANIFEST.sha256` is regenerated: every file's hash plus one line per patch (step 4).
6. The README correction table gains one row (step 5), in the form of R0565's and R0580's:
   > `corrections/R0584_games_campaign_corrections.patch` | `<sha256>` | R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED by Francesco `<date>`, `<his words>`; one patch for the release, his Q6 a): the motor latch takes MTR\* low in the previous pin state or the new one (C-DM11'); the CIA windows repeat across $A00000-$BFFFFF by A13/A12 (node014B; CC-49, the corners A13 = A12 as before, R-CIA-CORNER-00/-11); the player-2 pointing model of R0578 under the same macro AM_CORES_USB_PAD2 (default build unchanged). No new state. Five files, `<N>` hunks; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565 and R0580 | `frozen-reference-r0584`
7. `tests/check_reference_frozen.sh` passes, with `verify`. It checks the manifest, the list against `corrections/`, and that the tree equals the named commit plus every patch (it counts patches generically; it is not edited).
8. A release check, `tests/host/check_reference_correction_r0584.sh` (R0580's harness extended to the tenth patch, in this release's own file), asserts:
   - the guard passes on the tree as it is ("plus 10 correction(s)") and FAILS on each tampered copy: a byte in `reference/src`, the tenth patch deleted, edited (a trailing line; a changed hunk), an extra file, the README row's hash changed, the row removed, a stale row added, an eleventh patch without a row, the patch + manifest + tree changed together consistently with the README untouched;
   - strict application: the tenth patch is REFUSED against a base (named commit plus nine) with one context line altered, ACCEPTED against the unaltered base, and base + ten = `reference/` exactly; GNU `patch --fuzz=0 -p1` likewise, no `.orig`/`.rej`;
   - it touches exactly the five files of the plan, under `a/src/machine` and `a/include/aminds` only;
   - each rule's signature line is present in `reference/` (the OR of the previous and the new MTR\*, `cia_fold`, the early-out, the `AM_CORES_USB_PAD2` blocks);
   - the twin check (`specs/spec.md` F item 6, `check_r0584_twins.sh`) and the macro-off identity (`check_r0584_off_identity.sh`) hold.
9. Goldens: step 6 is `specs/goldens_plan.md`: expected UNCHANGED.
10. The older guards' counts (nine -> ten) are amended where they live (`specs/spec.md` F item 7): `check_reference_correction_r0531.sh`, `r0549`, `r0551`, `r0556`, `r0557`, `r0563`, `r0565`, `r0580`, and the T-REFGUARD echo lines of R0563/R0565/R0580 in `CMakeLists.txt`. Each amendment is annotated "(R0584: was nine)". `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` is a frozen RECORD and is not amended.

## 3. The tag and the freeze (Gate 5)

- The tag `frozen-reference-r0584` is placed on the commit that lands on `main` (R0563's D-A3.8 item 6 precedent: the identity is taken on the merge commit). The tag `frozen-reference` stays at `8aa205e5`.
- The Frozen Reference's tenth correction is recorded in `CLAUDE.md`'s "corrected N times" sentence (item 1), the milestone state file and the Reference's residual register.

## 4. What the Reference is NOT given

- Nothing of the HAL. The macro's PAD2 libraries and exporters are CMake targets of the repository (`specs/spec.md` C, I), outside `reference/`.
- The new machine's own instruments: the barrier hash, the size pins, the cores schedule.
- D (the Copper's $1FA halt) and E (the audio `datpend`): out of the release; no scratch hunk (`AM_COPFIX`, `AM_AUDDATFIX`, `AM_COPCNT`, `getenv`) enters any file.
