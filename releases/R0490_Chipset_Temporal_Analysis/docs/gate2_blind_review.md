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
