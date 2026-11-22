# R0565 Gate 4: blind Gate 2 of addendum D-A3.1 (A3.2) to ADR-0026 A3, attempt 1

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Input:** `r0565-gate3` at `b12939a6`, read-only.
- **Record:** committed by the coordinating session from the reviewer's final message.

## Recommendation

**BLOCKED on B-1. PASS WITH CONDITIONS C-1 to C-4 once B-1 is fixed.**

The design, the code and the tests carry out his ratification faithfully. The block is in the text: two factual claims are contradicted by the investigation's own files (§6.4). Fixing it needs a document revision only. No `src/` change, no new image and no new boot.

## Independent checks that agree with the text

- **Equivalence, by hand.** `stop <= $D8` always holds before the test (clamp, then A1's rounding only when the result is at most $D8). Both clauses then agree, and nothing wraps.
- **Equivalence, run.**
  - `check_d_addendum_equiv.sh` passes: 0 of 2,097,152 cases differ, and the control differs on 140,800 (880 starts × 160 stops).
  - The reviewer's own harness, run over 6.4 M cases, finds 0 differences.
  - The test cannot pass vacuously.
- **Twins check.** It passes. A non-equivalent text with the comment kept fails both the twins check and the equivalence test.
- **Mutant pairs.** Equal on every input. D-M1 to D-M3 are killed in both trees.
- **c3 image.** `8d83b210…`, cmp-identical to the research image.
- **Layout, with `check_cck_structure.sh` strict against x1.**

  | Variant | SC1 |
  |---|---|
  | pD | 1,813 |
  | vall (= c1) | 1,827 |
  | t7c | 553 |

  In the audio path, t7c differs from x1 only by register renames.
- **`work_count`.** `wc-new` and `wc-t7c` are identical.
- **Board logs.** Re-read through `rule_l_reader.py`. c2's code equals the barrier baseline.
- **Smallest Correct Change.** Every other touched file is consequential: the B12 pin equals the file's sha256, and CS7 holds only this substitution.
- **§7.2.** The odd form is disclosed, the duplication is declared, and the cause is labelled INFERRED throughout.

## BLOCKING

### B-1 (§6.4): two claims are contradicted by `/home/francesco/aminds-build/r0565-t10-invest/`

**(a) The claim that t7c alone restores x1's block order.**

- **Where:** `adr0026_a3_addendum.md:123` and `:194`, and ADR-0026 `:1426` and `:1497`. They say t7c alone gives x1's block order back, and that none of the nine others do.
- **What the files show:** t7, t7b and t7d have x1's block order exactly (`attr-*` files). t7 and t7d are the same image, `e6629f03`. t4, t8 and t10 also put `aud_arc` first.
- **What actually selected t7c:** the smallest structural distance from x1. t7c is at 553, t7b at 604, t7 at 713.
- **Fix:**
  - state that selection rule;
  - the "553 to 2,589" range for the other texts becomes 604 to 2,589.

**(b) The claim that t7c's residual SC1 difference is B's.**

- **Where:** `:120` and `:140`, ADR `:1423` and `:1443`, `t10_investigation.md:71`, and `run_sheet_2.md:53`.
- **What the measurements show:**

  | Image | SC1 |
  |---|---|
  | base + B (`img-pB`) | 24 |
  | R0565 minus D (`imgg-nod`) | 24 |
  | t7c | 553 |

  About 95 % of t7c's residual is its own reshape of the tick (`blt_step` 55, `blt_line_pixel` 49, `memset` 21, `bpl_ddf_window` 10; `evidence_t7c/layout_vs_x1.txt`). `t7c_record.md` §8 already has this right.
- **Fix:**
  - correct all four places;
  - record that R0565 minus D (SC1 24) is closer to x1 than t7c is.

## CONDITIONS

### C-1: commit the investigation's evidence

As D-A3.8's review C-7 required, put it in `docs/gate4/evidence_t7c/investigation/` with a SHA256SUMS:

- the per-correction variant figures;
- `wc-*.out`;
- the `attr-*` files;
- the nine texts and their edit scripts.

Then:

- cite those files from "Why" and item 5;
- re-check the "21, B's only" figure at `:34`; the check reads 24.

The `sdiff.py` that `variant.sh` calls no longer exists.

### C-2: complete the pre-declared outcomes

The outcomes are at `:169-175` and `run_sheet_2.md:46-52`. Add or correct these cases:

- **t = 10 holds but another window fails.** This supports the inferred cause and reports a new failure. It does not refute the cause.
- **Rule L holds, but throttled ≠ 0 or he reports a slowdown or crackle.** State this outcome. The Italian CONFERMA must include his word.
- **The boot is invalid** (wrong banner or sha, FATAL, menu opened, truncated log, or `aw: fields` not 249/250). The boot is repeated; it is not a verdict.
- **The refuted case.** Add t7c's own residual reshape to the suspects, and name `imgg-nod` (SC1 24) as a control.

### C-3: put the c2 Oracle argument to him with its difference from D-A3.8

The argument is sound, and it is precedented by D-A3.8 item 9, "a: valgono". But it differs from D-A3.8 in two ways, and he must be told both:

- **One leg is missing.** D-A3.8's restored text had passed the board Oracle in every release up to R0564. t7c's code has never run under a board Oracle.
- **§17.8 says otherwise.** "Correctness under v2.x is measured, not argued", and "the same build" on the board.

State both next to the c4 cost (one boot, Workbench 1.3 to t ≥ 200), and record his answer before the freeze.

### C-4: the source comment overstates the layout result

`am_chipset.c:4315-4316` says "gives back R0563's sat layout there". SC1 still reads DIFFERS at 553. What comes back is the block order of the audio arcs, the Copper and the sprites.

Fix, option (a): item 5 states that "there" means the block order. The comment stays as it is, so the image is unchanged.

## NOTES

- **N-1** (`:32`): "the same in both machines" should be "comparable" (1,755,726 against 1,759,749).
- **N-2** (`:46`): "a few percent" has no basis. Derive it or say "not quantified".
- **N-3** (`:39`): the claim "the only window with period < 100" covers the whole title, but the source covers only 1,000 fields. Cite a source that covers the title.
- **N-4:** the c4 `config.txt` comment is declared (deviation 6).
- **N-5:** this is the second time the layout was steered through the code's text. Add a register row for the standing debt, beside R-IPL-STAMPS.

## Not verified

- The board.
- No full verify, mutants, Oracles, barrier streams or goldens were re-run; the reviewer relied on `evidence_t7c/`.
- DWARF accuracy. It is self-consistent: the `-g` image equals the plain image.
- The disk-LED figures, the 56-window median, and the R0563 seven-image correlation.
