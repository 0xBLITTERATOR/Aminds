# R0450 — ADR-0036 Amendment A1: its Gate 2 history (moved out of the ratified text at Gate 5, 2026-09-10)

The ratified amendment (the end of `docs/adr/0036-blitter.md`) carries decisions, alternatives and consequences only. Its review history:

- **Gate 2 attempt 1** (blind Opus, `docs/gate2_review_attempt1.md`): FAIL — the engineering endorsed (both defects real and exactly located, AREA untouched, D11's oracles identical by execution); B-1 a node012D example misattributed; B-2 three on-topic nodes (001D, 001E, 001F) unread among the 35 sweep hits; C-1…C-9 (the reconciliation, C-BL13 narrowed by channel, the evidence class put to Francesco, alternatives, the continuation case, C-BL4 with node001F, the 28-program test and its oracle, the stale-comment sweep, implementation discipline); M-1…M-8 (351 not 430; LF $EA/$2A; 28 not 16; owners; C-BL6's case; BLTCPT/BLTDPT from one register; line drift; ROM words in the evidence). Revision 2 applied all.
- **Gate 2 attempt 2** (`docs/gate2_review_attempt2.md`): FAIL — the design and numbers confirmed by execution (both corrections together and neither alone enable the display; the 28 programs match the oracle, 0 mismatches over 340 pixels); B-1 three citation seams in the Gate 0 record; C-1 the refusal paragraph's ground; C-2 the evidence bound made exact; C-3 C-BL13's row drafted in full; C-4 the D pointer weighed node by node and a case-insensitive alias sweep (+13 nodes, node012C); C-5 the stale-comment sweep recorded; C-6 no instruction words in the write stream; M-1…M-10; O-1 119 `op=` instruction words still in two tracked evidence logs (withheld). Revision 3 applied all.
- **Gate 2 attempt 3** (`docs/gate2_review_attempt3.md`): PASS WITH CONDITIONS — R-1 the refusal paragraph's asymmetry stated as it is (the ratified renderings apply AREA/general statements literally; the amended ones, absent the class, answer only Manifest §4.3's rejected question); R-2 the single-correction runs carried into Gate 3/4; m-1…m-5. Applied; no fourth attempt.
- **Ratification** 2026-09-10 ("ratifico"), with the evidence-class ruling granted (recorded in the Gate 0 protocol, Family B); the eleven dated pointers into ADR-0036's superseded passages written in the ratification commit.

## The amendment's status block as it stood at ratification

## Amendment A1 (R0450) — the LINE datapath's start bit and D pointer, re-decided on the evidence of Kickstart 1.3's own line program

**Status:** **RATIFIED by Francesco 2026-09-10 ("ratifico") — with the evidence-class ruling of A1.5 granted as proposed and recorded in `docs/guides/GATE0_RESEARCH_PROTOCOL.md`.** Drafted as PROPOSED 2026-09-10, **revision 3**: Gate 2 attempt 1 (blind Opus) FAIL → revision 2; attempt 2
(blind Opus) FAIL — three citation seams in the Gate 0 record, C-1…C-6,
M-1…M-10 — all applied (`releases/R0450_Blitter_Line_Fidelity/docs/gate2_review_attempt1.md`,
`…attempt2.md`). The attempt-2 reviewer confirmed the design by
execution: both corrections together, and neither alone, let the ROM
enable its display; all 28 programs in the ROM's order match the j_k
oracle (0 mismatches over 340 pixels; 276–306 under the ratified model).
Attempt 3 (blind Opus, closure-scoped) PASS WITH
CONDITIONS — R-1, R-2 and m-1…m-5 applied; no fourth attempt needed
(`…attempt3.md`). **Ready for ratification, with the evidence-class
ruling.** Ratification Francesco's, **and it includes a
separate ruling of his on an evidence class (E below) without which the
amendment's hardware inference has no standing under §4.3.1.**

