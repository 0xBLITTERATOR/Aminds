# R0549 — brief for the blind Gate 2 review (D6: `gate-architecture-review`, model override Opus)

For the orchestrating session to hand to the reviewer as it stands. It names **what to read**, not what to conclude: the review is blind, so the Gate 0 record's conclusions and the implementation notes are listed last, as material to check.

**The question.** Does ADR-0036 Amendment A3 (revision 2), with its specification and its implementation, hold up against the Manifest (v2.1: §4.3.1, §6.3, §6.4, §6.5, §7.2, §28.5, §31.4), the primary sources and the ratified procedure (ADR-0023 A1, `reference/README.md`)? In particular:

- Is each claim carried by its citation? (§6.4: a citation that does not carry its claim is BLOCKING.)
- Does the code do what the text says, in both trees?
- Are the re-derived assertions still asserting something?
- Does any finding change one of Francesco's decisions D1–D5?

**Francesco's decisions (fixed inputs, not under review), verbatim:** "R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì". The questions they answer are in `docs/domande_ratifica.md`.

**Read, in this order:**

1. The ratified text being amended: `docs/adr/0036-blitter.md` — D5, D6, D7, D10 (C-BL1, C-BL19), Amendment A2 — and `docs/adr/0023-*.md` Amendment A1.
2. The amendment and its specification:
   - `releases/R0549_Blitter_Idle_Correction/docs/adr_0036_a3.md`
   - `releases/R0549_Blitter_Idle_Correction/specs/blitter_idle.md`
3. The primary sources, at `/home/francesco/ahrm_adcd21/`:
   - AHRM nodes 002F, 0170, 012B, 0127, 012A, 023B, 023E and 0005, read in the `txt/` layer;
   - the reviewer's own sweep for BLTPRI, BLITHOG, nasty, steal and idle.
4. The code, in both trees:
   - `git diff b2557664 -- src include reference CMakeLists.txt tests releases/R0496_Blitter_Nasty_Unit releases/R0531_Lost_Sector releases/R0540_Cores_Allocation releases/R0541_Denise_Core1` on branch `r0549-gate0`;
   - `reference/corrections/R0549_blitter_idle.patch`.
5. The tests:
   - `releases/R0549_Blitter_Idle_Correction/tests/host/` — `test_idle_claim.c`, `mutate_idle_claim.sh`, `check_reference_correction_r0549.sh`, `declared/`.
6. Material to check, not to adopt:
   - `docs/gate0_research.md`
   - `docs/gate3_implementation_notes.md`
   - `docs/gate4_host.md`
   - `docs/correction_plan.md`

**Output.** `docs/gate2_blind_review_1.md`, as R0530's and R0531's were. The verdict is one of: PASS, PASS WITH CONDITIONS (conditions numbered), or FAIL. Each finding is marked BLOCKING or not, and any finding that would change D1–D5 is marked as such.
