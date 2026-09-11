# R0456 — ADR-0052 Amendment A1 history: proposed, reviewed, ratified, target-validated, shipped

**What it decided.** 2026-09-11. R0449's first target session showed dynamic
stale streaks on the Kickstart hand (G4T-F1). R0444's paced present flipped
halves that had not been cleaned from the ARM caches, and the GPU scans out
RAM. A diagnostic image confirmed the diagnosis (R0449 boot 3, clean,
photographed). It also found G4T-F2: the scale's bands flash, because the
flip alternated a drawn half with one never touched.

Amendment A1 decides:
- **A1.1:** the flip cleans the half it presents to the Point of Coherency,
  first;
- **A1.2:** a presenting stage clears the whole allocation at its start;
- **A1.3:** the pre-declared reading.

## Gate 2 — three blind Opus reviews

- **Attempt 1: FAIL, bounded.** The mechanism was endorsed. B-1: three
  citations did not carry their claims (`mmu.c`'s 1 GiB block, §28.3, and
  ADR-0044 D3, which has no coherency text). There were also conditions on
  the single-buffer fallback, which was not cleaned (N-1), and on the
  pre-declared reading. All were applied in revision 2.
- **Attempt 2: FAIL, bounded.** The design was endorsed. B-2: two citations
  in revision 2 did not carry their claims. Applied in revision 3.
- **Attempt 3: PASS WITH CONDITIONS.** One condition, N-6: the R-PO paced
  run must re-arm `g_gapo_armed`, or its audio counters would be the
  scale's. Revision 4 applied it with the ten minors.

The reviews are in this folder: `gate2_review_attempt1.md` to
`gate2_review_attempt3.md`.

**Gate model** (rule 14, a documented choice). Gate 0 found no new
architecture. The Gate 2 reviews ran on Opus because A1 amends a ratified
Platform Output decision. Gate 3 ran on Sonnet in the main session, the
policy's default (`gate3_notes.md`).

## Ratification

**RATIFIED by Francesco in writing, 2026-09-11 ("ratifico R0456"),**
revision 4, with A1.7's decisions:
1. the binding bar, capacity ≥ 1.15×, which he fixed earlier the same day
   ("Fissiamo la soglia a 1.15x");
2. the clear only, if that bar fails;
3. C-PC1, black.

## Gates 3–5

- **Gate 3** (`gate3_notes.md`): implemented as specified.
- **Gate 4, host** (`gate4_host_result.md`): every check passed, and the
  source-level check clause was proved by its mutation pair.
- **Gate 4, target**, by Francesco, 2026-09-11:
  - **boot 1** (`gate4_target_boot1.md`): all OK on screen. The bands were
    steady, the scale black and steady, the hand clean. G4T-F1 and G4T-F2
    are discharged. Kickstart's `fifo_empty_drains` is flat from t = 10 s.
  - **boot 2** (`gate4_target_boot2.md`): **capacity 125 ≥ 115**, binding
    and valid (`none` 137 ×4, `throttled` 0x0, identical workload). The
    clean's attributable share is 0.02×. The R-PO paced audio read 0 drains
    and 84 µs.
- **Gate 5:** merged to `main` as `11b69b79`, 2026-09-11. After the merge
  `verify` exited 0 with no FAIL. The default cross image is
  **byte-identical** to the validated `kernel8-r0456-rpo.img` (sha256
  `84957e5a…`). The boot-image check gave 16 PASS and 0 FAIL.
