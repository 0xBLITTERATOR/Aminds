# R0490 — Gate 2 blind review of the chipset temporal analysis

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied.

## Attempt 1 — verdict FAIL (on revision 1; 68 citations and figures checked; the instrument rebuilt and both windows reproduced bit-identical)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the WAR table was read backwards in three places: `cpu->blt min=19` is the CPU reading a word the BLITTER then overwrites, not the CPU overwriting a blitter source; the true "another writer overwrote what the blitter read" rows are `blt->cpu` 1,491 / 120,931 | `run_chipdep.c` `war[reader][writer]`; the captures | §2.2 (ii) rewritten, the WAR table headed reader → writer, flush item (2) re-cited, the inversion recorded |
| B-2 | "never on the demo" false: 4-plane WAR blt→cpu 1,626 a frame | `chipdep_demo_4plane.txt` | corrected |
| B-3 | "inputs fixed at BLTSIZE" false: `blt_build_sequence` reads `blt_con0` at every word, `blt_area_word` the masks and width; F-D4 rested on it | `am_chipset.c:6690–6733`, `:6829` ff.; ADR-0036 D2 | inputs stated live; mid-blit register writes MEASURED (0.00 a frame, both-ends-busy proxy); F-D4 conditioned on it; flush item 5 is the guard |
| B-4 | three register-write breakdowns read from the wrong column or miscounted | the captures' per-offset lists | §2.3 recomputed by column with a script; categories named |
| B-5 | §3.11's crossing rates contradicted §2.3 | the captures | 619 / 84 / 18 / 33 / 66, CDANG-blocked MOVEs excluded |
| B-6 | audio register writes "13–20" against measured 0–9.3 | the captures | corrected |
| B-7 | F-D3's BZERO claim tagged [M] without measurement | `run_chipdep.c` (rev 1 recorded no `blt_zero`) | the instrument now classifies DMACONR reads by `blt_busy`/`blt_zero` at the step's end: heavy 48 / 848 / 118 — measured, with its granularity stated |

### Conditions, all applied

C-1 the instrument counts accesses, not obtained slots (IDLE slots,
`:7259`) — stated as a limit. C-2 the sub-frame density recomputed by one
method (RAW + WAR ≤ frame, all pairs): heavy 16,523, 4-plane 1,671, KS
boot ≈ 400, ≈ 0.1 inside a line. C-3 the pointer-match ambiguity now
counted per pair, excluded from the tables, the blitter's pointers matched
only while busy (heavy 3,000 bpl/blt; KS screen 1,000 bpl/cop at vpos 12 —
the Copper's, decoded); revision 1's Workbench Copper counts were wrong by
one instruction a frame because of it. C-4 self-overlap (item 7) and the
BLTEN/DMAEN gate (item 6) added to the flush set; self-RAW measured. C-5
the bitplane "of which" corrected (three self-time symbols). C-6 one class
per participant: blitter's per-slot work B, audio B; C/D marked [H]. C-7
F-D7 re-tagged [H]: no join-latency figure exists in the repository; H
measures it.

### Minors, all applied

M-1 1,015 not ~1,100. M-2 R0488's window 2236–2247, the intro window
stated as its extension. M-3 the tool's path given in full. M-4 D7's
mechanism at `:7395–7412`, the comment at `:7316–7345`. M-5 50,809 DMA
accesses (audio and Copper included). M-6 CPU byte accesses counted and
excluded from the tables. M-7 CDANG-blocked MOVEs reported separately and
excluded from the crossings. M-8 `cpu->bpl` 1,170 in the table. M-9 26.8 %
quoted as a lower bound. M-10 a citation pass recorded in the release
document.

## Attempt 2 — verdict FAIL (on revision 2; ≈ 180 citations and figures checked; three windows re-run bit-identical; three probes built from the instrument)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §2.1's CPU column was revision 1's (before the byte exclusion) | the rev-2 captures vs `git show b1003494` | recomputed from the rev-3 captures |
| B-2 | §2.3's KS screen Copper cell was revision 1's and did not sum to its total | the capture by column | the Copper decode itself was wrong (one word out of phase — the private phase flag started on whatever word the window opened at); revision 3 decodes by `cop_state` at the fetch and was checked against the two lists read statically from chip RAM: 54 MOVEs, 6 WAITs, none below $080 |
| B-3 | the 4-plane cell and its crossing figure (84 counted the CDANG-blocked MOVEs it said it excluded; BPLPT 4.3 not 8) | the capture | 14 MOVEs (BPLPT 8, BPLCON/DDF/DIW/modulo 6), crossings 82; no Copper MOVE below $080 exists in any window under the corrected decode |
| B-4 | F-D4's premise unmeasured for the Copper; the reviewer's probe found 70 Copper MOVEs to blitter registers while busy on KS boot | `run_chipdep.c` (rev 2 counted CPU writes only) | the instrument now counts Copper MOVEs to $040–$074 while `blt_busy`: **0.00 in every window** — the 70 were artefacts of revision 2's out-of-phase decode (the Workbench lists, read statically, contain no blitter MOVE); F-D4 scoped to both writers |
| B-5 | the ambiguity exclusion hid a 3-clock read→write at `$09458` | `note_read` returning before stamping | ambiguities resolved at the step's end by pointer movement (2,824 of 3,000 on heavy, 1,000 of 1,000 on KS screen); the residue (176 / 29 / 3 / 0 / 0) is line mode's own C-read of a dot the D-write rewrites three clocks later — the blitter's read-modify-write, not a cross-participant event; stated in §1 |
| B-6 | a fact attributed to the review record it does not carry (`$09458`) | `gate2_blind_review.md` | the attribution removed; the address named from the session's own analysis |

### Conditions and minors, all applied

C-1 the unsourced 24,364 removed. C-2 the WAR table's KS boot rows completed
(`cpu→dsk` 179, `bpl→cpu`, `cop→cpu`). C-3 a BLTSIZE write while busy is a
RESTART (`blt_start` `:6776–6798`), stated as such in flush item 5. C-4
INTREQ 3 on KS boot. C-5 the ambiguity shares restated from the counts.
M-1 the DMA total's parts. M-2 R0487 §5 `:242`/`:259`. M-3 serial 0.9
alone. M-4 JOY0DAT/POTGOR. M-5 the BLTCON0/1 CPU reads (< 0.05) named.
M-6 `:7395–7422`. M-7 the DMACONR step-end bound (≤ 99 of 1,015). M-8
"hpos 6" dropped (not recorded).
